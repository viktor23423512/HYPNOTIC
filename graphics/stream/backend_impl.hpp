// SPDX-License-Identifier: GPL-3.0-or-later
#include "backend.h"
#include "../stream_end_policy.h"
#include <orbis/Audiodec.h>
#include <stb/stb_image.h>
#include "avplayer_abi.h"
#include "pcm_stream.h"
#define JSON_NOEXCEPTION 1
#include "json.hpp"
#include "search_metadata.h"
#include "../stream_audio_bridge.h"
#include "trust_store.h"
#include <orbis/Net.h>
#include <orbis/NetCtl.h>
#include <orbis/Http.h>
#include <orbis/Ssl.h>
#include <orbis/Sysmodule.h>
#include <orbis/AudioOut.h>
#include <orbis/libkernel.h>
#include <atomic>
#include <mutex>
#include <thread>
#include <algorithm>
#include <time.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
using J=nlohmann::json;
namespace {
std::atomic<bool> outputReleased{true};
std::mutex guard;StreamingModel model;std::thread worker;std::atomic<bool> quit(false),stopRequested(false),suspended(false);std::atomic<bool> avFailed(false);std::atomic<int> activeRequest(-1),backgroundRequest(-1),avEvent(0);
unsigned playbackSerial=0;
struct Command {unsigned serial=0;int type=0,arg=0;std::string query;StreamingTrack track;} command;
FILE* logFile=nullptr;
void logCode(const char* stage,int code){printf("PSTM %s: 0x%08x\n",stage,(unsigned)code);if(logFile){fprintf(logFile,"%s: 0x%08x\n",stage,(unsigned)code);fflush(logFile);}}
void status(const std::string& text,bool busy=false){if(text.find("http")==std::string::npos){printf("PSTM status: %s\n",text.c_str());if(logFile){fprintf(logFile,"status: %s\n",text.c_str());fflush(logFile);}}std::lock_guard<std::mutex> lock(guard);model.status=text;model.busy=busy;}
std::string codeText(const char* stage,int code){char text[180];snprintf(text,sizeof(text),"%s failed (0x%08x). See /data/hypnotic/stream/native.log",stage,(unsigned)code);logCode(stage,code);return text;}
std::string str(const J& j,const char* key){auto it=j.find(key);return it!=j.end()&&it->is_string()?it->get<std::string>():"";}
const J& field(const J& j,const char* key){static J empty;auto it=j.find(key);return it==j.end()?empty:*it;}
void findNodes(const J& j,const char* key,std::vector<const J*>& out){if(out.size()>5000)return;if(j.is_object()){auto it=j.find(key);if(it!=j.end())out.push_back(&*it);}if(j.is_structured())for(auto it=j.begin();it!=j.end();++it)findNodes(*it,key,out);}
std::string allText(const J& j){if(j.is_object()){auto t=str(j,"text");if(!t.empty())return t;}std::string r;if(j.is_structured())for(auto it=j.begin();it!=j.end();++it)r+=allText(*it);return r;}
std::string encode(const std::string& s){static const char h[]="0123456789ABCDEF";std::string r;for(unsigned char c:s){if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'||c=='~')r+=c;else{r+='%';r+=h[c>>4];r+=h[c&15];}}return r;}
const char* UA="Mozilla/5.0 (Macintosh; Intel Mac OS X 15_7_3) AppleWebKit/605.1.15 (KHTML, like Gecko) Version/26.0 Safari/605.1.15";
struct Http {
 int pool=-1,ssl=-1,ctx=-1;bool background=false;StreamCaBundle trust;
 bool init(){
  sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NET);sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_NETCTL);sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_SSL);sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_HTTP);
  int ret=sceNetInit();logCode("sceNetInit",ret);sceNetCtlInit();pool=sceNetPoolCreate("PSTMusic",4*1024*1024,0);if(pool<0){status(codeText("Network pool",pool));return false;}
  ssl=sceSslInit(4*1024*1024);if(ssl<0){status(codeText("SSL init",ssl));return false;}ctx=sceHttpInit(pool,ssl,4*1024*1024);if(ctx<0){status(codeText("HTTP init",ctx));return false;}
  if(!trust.load("/app0/assets/misc/streaming/cacert.pem")){status("HTTPS trust bundle could not be loaded.");return false;}
  logCode("Trusted CA records",(int)trust.pointers.size());ret=sceHttpsLoadCert(ctx,(int)trust.pointers.size(),trust.pointers.data(),nullptr,nullptr);logCode("HTTPS CA load",ret);if(ret<0){status(codeText("HTTPS trust setup",ret));return false;}return true;
 }
 ~Http(){if(ctx>=0)sceHttpTerm(ctx);if(ssl>=0)reinterpret_cast<int(*)(int)>(sceSslTerm)(ssl);if(pool>=0)sceNetPoolDestroy(pool);}
 bool request(const std::string& url,std::string& out,std::string& error,const std::string& body="",const std::vector<std::pair<std::string,std::string>>& headers={}){
  out.clear();if(quit||suspended)return false;if(url.size()>16000||url.compare(0,8,"https://")!=0){error="Invalid HTTPS URL";return false;}
  int tpl=sceHttpCreateTemplate(ctx,UA,ORBIS_HTTP_VERSION_1_1,0),conn=-1,req=-1;bool okay=false;int ret=tpl;
  if(tpl>=0){int verify=sceHttpsEnableOption(tpl,0xbd);if(verify<0)logCode("HTTPS verification flags",verify);sceHttpSetConnectTimeOut(tpl,10000000);sceHttpSetResolveTimeOut(tpl,10000000);sceHttpSetSendTimeOut(tpl,10000000);reinterpret_cast<int(*)(int,uint32_t)>(sceHttpSetRecvTimeOut)(tpl,10000000);conn=sceHttpCreateConnectionWithURL(tpl,url.c_str(),true);ret=conn;}
  if(conn>=0){req=sceHttpCreateRequestWithURL(conn,body.empty()?ORBIS_METHOD_GET:ORBIS_METHOD_POST,url.c_str(),body.size());ret=req;}
  if(req>=0){(background?backgroundRequest:activeRequest).store(req);sceHttpAddRequestHeader(req,"Accept-Encoding","identity",0);if(!body.empty())sceHttpAddRequestHeader(req,"Content-Type","application/json",0);for(auto& h:headers)sceHttpAddRequestHeader(req,h.first.c_str(),h.second.c_str(),0);
   ret=sceHttpSendRequest(req,body.empty()?nullptr:body.data(),body.size());
   if(ret<0){int sslError=0;uint32_t detail=0;int diagnostic=reinterpret_cast<int(*)(int,int*,uint32_t*)>(sceHttpsGetSslError)(req,&sslError,&detail);logCode("HTTPS SSL diagnostic",diagnostic);logCode("HTTPS SSL error",sslError);logCode("HTTPS verify detail",(int)detail);}
   if(ret>=0){int code=0;ret=sceHttpGetStatusCode(req,&code);if(ret>=0&&code==200){char buffer[16384];okay=true;while(!quit){ret=sceHttpReadData(req,buffer,sizeof(buffer));if(ret==0)break;if(ret<0){okay=false;break;}if(out.size()+(unsigned)ret>12*1024*1024){ret=-12;okay=false;break;}out.append(buffer,ret);}if(quit)okay=false;}else{logCode("Provider HTTP status",code);error="Provider HTTP "+std::to_string(code);okay=false;}}
  }
  (background?backgroundRequest:activeRequest).store(-1);if(req>=0)sceHttpDeleteRequest(req);if(conn>=0)sceHttpDeleteConnection(conn);if(tpl>=0)sceHttpDeleteTemplate(tpl);if(!okay&&error.empty())error=codeText("HTTPS request",ret);return okay;
 }
 bool json(const std::string& url,J& root,std::string& error,const J& body=J(),const std::vector<std::pair<std::string,std::string>>& headers={}){std::string data;if(!request(url,data,error,body.is_null()?"":body.dump(),headers))return false;root=J::parse(data,nullptr,false);if(root.is_discarded()){error="Invalid provider JSON response";return false;}return true;}
};
#include "hls_bridge.h"
#include "mp3_hls.h"
std::string version(){time_t now=time(nullptr);tm date={};gmtime_r(&now,&date);char s[50];strftime(s,sizeof(s),"1.%Y%m%d.01.00",&date);return s;}
static std::string streamThumbnail(const J& root);
J ytContext(){return {{"client",{{"clientName","WEB_REMIX"},{"clientVersion",version()},{"hl","en"}}},{"user",J::object()}};}
bool ytSearch(Http& http,const std::string& query,std::vector<StreamingTrack>& tracks,std::string& error){
 J root,body={{"context",ytContext()},{"query",query},{"params","EgWKAQIIAWoMEA4QChADEAQQCRAF"}};
 if(!http.json("https://music.youtube.com/youtubei/v1/search?prettyPrint=false",root,error,body,{{"Origin","https://music.youtube.com"},{"X-Youtube-Client-Name","67"},{"X-Youtube-Client-Version",version()}}))return false;
 std::vector<const J*> nodes;findNodes(root,"musicResponsiveListItemRenderer",nodes);for(auto node:nodes){std::string id=streamSearchVideoId(*node);if(id.size()!=11)continue;bool duplicate=false;for(auto&t:tracks)if(t.source=="yt"&&t.id==id)duplicate=true;if(duplicate)continue;const J& cols=field(*node,"flexColumns");if(!cols.is_array()||cols.empty())continue;StreamingTrack t;t.source="yt";t.id=id;t.title=allText(cols[0]);t.artwork=streamThumbnail(*node);for(unsigned col=1;col<cols.size();++col){auto artist=streamSearchArtist(cols[col]);if(!artist.empty()){t.artist=artist;break;}}t.duration=streamSearchDuration(*node);tracks.push_back(t);if(tracks.size()>=20)break;}return true;
}
std::string scClient;
bool discoverSC(Http& http,std::string& error){if(!scClient.empty())return true;std::string page;if(!http.request("https://soundcloud.com/",page,error))return false;std::vector<std::string> scripts;size_t pos=0;while((pos=page.find("<script",pos))!=std::string::npos){auto end=page.find('>',pos),src=page.find("src=\"",pos);if(end==std::string::npos)break;if(src<end){src+=5;auto close=page.find('"',src);if(close!=std::string::npos){auto url=page.substr(src,close-src);if(url.find("https://a-v2.sndcdn.com/")==0)scripts.push_back(url);}}pos=end+1;}
 logCode("SoundCloud discovery scripts",(int)scripts.size());for(auto it=scripts.rbegin();it!=scripts.rend()&&!quit;++it){std::string js;if(!http.request(*it,js,error))continue;size_t key=0;while((key=js.find("client_id",key))!=std::string::npos){size_t colon=js.find(':',key+9);if(colon==std::string::npos||colon-key>15){key+=9;continue;}size_t begin=js.find('"',colon+1);if(begin==std::string::npos||begin-colon>5){key+=9;continue;}auto end=js.find('"',begin+1);if(end-begin==33){auto value=js.substr(begin+1,32);if(value.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==std::string::npos){scClient=value;logCode("SoundCloud client discovered",1);return true;}}key+=9;}}
 error="SoundCloud public web client was not found";return false;
}
bool scApi(Http& http,const std::string& endpoint,J& root,std::string& error){if(!discoverSC(http,error))return false;return http.json(endpoint+(endpoint.find('?')==std::string::npos?"?":"&")+"client_id="+encode(scClient),root,error,J(),{{"Origin","https://soundcloud.com"}});}
bool scSearch(Http& http,const std::string& query,std::vector<StreamingTrack>& tracks,std::string& error){logCode("SoundCloud search started",1);J root;if(!scApi(http,"https://api-v2.soundcloud.com/search/tracks?q="+encode(query)+"&limit=10",root,error))return false;auto& list=field(root,"collection");if(!list.is_array()){error="SoundCloud search has no track list";return false;}for(auto& item:list){auto& id=field(item,"id");if(!id.is_number_unsigned()&&!id.is_number_integer())continue;StreamingTrack t;t.source="sc";t.id=id.dump();t.title=str(item,"title");t.artist=str(field(item,"user"),"username");t.artwork=str(item,"artwork_url");auto dur=field(item,"duration");if(dur.is_number())t.duration=dur.get<double>()/1000.;t.available=str(item,"policy")=="ALLOW";tracks.push_back(t);if(tracks.size()>=30)break;}return true;}
std::string audioUri(const std::string& master){std::vector<std::string> urls;size_t pos=0;while(pos<master.size()){auto end=master.find('\n',pos);auto line=master.substr(pos,end==std::string::npos?master.size()-pos:end-pos);if(line.find("#EXT-X-MEDIA:")==0&&line.find("TYPE=AUDIO")!=std::string::npos){auto a=line.find("URI=\"");if(a!=std::string::npos){a+=5;auto b=line.find('"',a);if(b!=std::string::npos)urls.push_back(line.substr(a,b-a));}}if(end==std::string::npos)break;pos=end+1;}for(auto& u:urls)if(u.find("/itag/234/")!=std::string::npos)return u;return urls.empty()?"":urls[0];}
bool ytResolve(Http& http,StreamingTrack& track,std::string& url,std::string& error){J body={{"context",{{"client",{{"clientName","VISIONOS"},{"clientVersion","1.02"},{"deviceMake","Apple"},{"deviceModel","RealityDevice17,1"},{"userAgent",UA},{"osName","visionOS"},{"osVersion","26.5.23O471"},{"hl","en"}}}}},{"videoId",track.id},{"contentCheckOk",true},{"racyCheckOk",true},{"playbackContext",{{"contentPlaybackContext",{{"html5Preference","HTML5_PREF_WANTS"}}}}}};
 J root;std::vector<std::pair<std::string,std::string>> headers={{"Origin","https://www.youtube.com"},{"X-Youtube-Client-Name","101"},{"X-Youtube-Client-Version","1.02"}};
 for(int i=0;i<2;++i){if(!http.json("https://www.youtube.com/youtubei/v1/player?prettyPrint=false",root,error,body,headers))return false;if(str(field(root,"playabilityStatus"),"status")=="OK")break;auto visitor=str(field(root,"responseContext"),"visitorData");if(visitor.empty())break;headers.push_back({"X-Goog-Visitor-Id",visitor});}
 if(str(field(root,"playabilityStatus"),"status")!="OK"){error="YouTube: "+str(field(root,"playabilityStatus"),"reason");return false;}if(track.artwork.empty())track.artwork=streamThumbnail(field(root,"videoDetails"));auto length=str(field(root,"videoDetails"),"lengthSeconds");track.duration=atof(length.c_str());auto master=str(field(root,"streamingData"),"hlsManifestUrl");if(master.empty()){error="YouTube returned no HLS stream";return false;}std::string manifest;if(!http.request(master,manifest,error))return false;url=audioUri(manifest);if(url.empty()){error="No audio-only HLS stream";return false;}return true;
}
bool scResolve(Http& http,const StreamingTrack& track,std::string& url,std::string& error){logCode("SoundCloud resolve started",1);J root;if(!scApi(http,"https://api-v2.soundcloud.com/tracks/"+track.id,root,error))return false;if(str(root,"policy")!="ALLOW"){error="SoundCloud track is restricted or preview-only";return false;}auto& formats=field(field(root,"media"),"transcodings");if(!formats.is_array()){error="No SoundCloud stream formats";return false;}for(auto& f:formats){auto format=field(f,"format");auto mime=str(format,"mime_type"),protocol=str(format,"protocol");status("SoundCloud format: "+protocol+" / "+mime,true);if(str(field(f,"format"),"protocol")!="hls"||(mime!="audio/mpeg"&&mime.find("audio/mp4")!=0)||(field(f,"snipped").is_boolean()&&field(f,"snipped").get<bool>()))continue;auto endpoint=str(f,"url");auto token=str(root,"track_authorization");if(endpoint.find("/preview/")!=std::string::npos||endpoint.find("/encrypted")!=std::string::npos)continue;if(!token.empty())endpoint+=(endpoint.find('?')==std::string::npos?"?":"&")+std::string("track_authorization=")+encode(token);J result;std::string attempt;if(scApi(http,endpoint,result,attempt)){auto value=str(result,"url");if(value.find("/preview/")==std::string::npos&&value.find("/playlist/0/30/")==std::string::npos&&!value.empty()){url=mime=="audio/mpeg"?"mp3:"+value:value;return true;}}error=attempt;}if(error.empty())error="No compatible SoundCloud HLS stream";return false;}
#include "metadata.hpp"
void* avAlloc(void*,uint32_t alignment,uint32_t bytes){
 // Firmware HLS AddSourceEx requests 0x23c0000 bytes (35.75 MiB).
 // The former 32 MiB cap silently rejected this required working buffer.
 if(bytes>=1024*1024)logCode("AvPlayer allocation bytes",bytes);
 if(!bytes||bytes>96*1024*1024){logCode("AvPlayer allocation size rejected",bytes);return nullptr;}
 alignment=std::max<uint32_t>(alignment,16);
 if((alignment&(alignment-1))||alignment>1024*1024){logCode("AvPlayer allocation alignment rejected",alignment);return nullptr;}
 void* p=nullptr;int result=posix_memalign(&p,alignment,bytes);
 if(result)logCode("AvPlayer allocation failed",result);
 return result==0?p:nullptr;
}
void avFree(void*,void* p){free(p);}
struct TextureAllocation {void* pointer;off_t physical;size_t size;};
std::mutex textureGuard;std::vector<TextureAllocation> textureMemory;
void* avTexture(void*,uint32_t alignment,uint32_t bytes){
 if(!bytes||bytes>32*1024*1024||alignment>0x200000)return nullptr;
 size_t size=(size_t(bytes)+0x1fffff)&~size_t(0x1fffff);off_t physical=0;void* pointer=nullptr;
 if(sceKernelAllocateDirectMemory(0,sceKernelGetDirectMemorySize(),size,0x200000,3,&physical)<0)return nullptr;
 if(sceKernelMapDirectMemory(&pointer,size,0x33,0,physical,0x200000)<0){sceKernelReleaseDirectMemory(physical,size);return nullptr;}
 std::lock_guard<std::mutex> lock(textureGuard);textureMemory.push_back({pointer,physical,size});return pointer;
}
void avTextureFree(void*,void* pointer){std::lock_guard<std::mutex> lock(textureGuard);for(auto it=textureMemory.begin();it!=textureMemory.end();++it)if(it->pointer==pointer){sceKernelMunmap(pointer,it->size);sceKernelReleaseDirectMemory(it->physical,it->size);textureMemory.erase(it);return;}}

int avLog(void*,const char* format,va_list args){
 char message[1024];int result=vsnprintf(message,sizeof(message),format,args);
 // Decoder diagnostics only: never expose signed URLs or authorization values.
 if(!strstr(message,"http")&&!strstr(message,"token")&&!strstr(message,"Authorization"))printf("PSTM AV: %s\n",message);
 return result;
}
void event(void*,uint32_t e,int32_t code,void*){avEvent.store((int)e);if(code<0)avFailed=true;logCode("AvPlayer event",e);logCode("AvPlayer event result",code);}
class Audio {
 void* av=nullptr;int port=-1,user;bool ownsPort=true;std::string source;PcmStream pcm;HlsBridge bridge;StreamMp3Hls software;uint64_t start=0,lastData=0,lastSeek=0;int64_t pendingSeek=-1;bool hadData=false;bool audioInitialized=false;unsigned serial=0;
public:
 explicit Audio(int userId):user(userId){}
 ~Audio(){stop();}
 void stop(){pendingSeek=-1;software.stop();if(av){sceAvPlayerStop(av);sceAvPlayerClose(av);av=nullptr;}if(port>=0){sceAudioOutOutput(port,nullptr);if(ownsPort)sceAudioOutClose(port);port=-1;}outputReleased.store(true,std::memory_order_release);bridge.stop();pcm.reset();streamResetAudio();hadData=false;std::lock_guard<std::mutex> lock(guard);model.playing=false;model.paused=false;model.ended=false;model.endedRevision=0;model.seconds=0;serial=0;}
 bool play(Http& http,const StreamingTrack& track,const std::string& url,unsigned requestSerial){stop();serial=requestSerial;int ret=sceSysmoduleLoadModule(ORBIS_SYSMODULE_AV_PLAYER);logCode("Load AvPlayer",ret);if(streamingSharedPort()<0&&!audioInitialized){ret=sceAudioOutInit();logCode("Audio init",ret);audioInitialized=true;}logCode("Audio user",user);
  port=streamingSharedPort();ownsPort=port<0;if(ownsPort)port=sceAudioOutOpen(user,ORBIS_AUDIO_OUT_PORT_TYPE_MAIN,0,1024,48000,ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);logCode("Audio open user",port);
  // Retain the bounded SYSTEM route used by the existing native player.
  if(port<0&&user!=ORBIS_USER_SERVICE_USER_ID_SYSTEM){port=sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM,ORBIS_AUDIO_OUT_PORT_TYPE_MAIN,0,1024,48000,ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);logCode("Audio open SYSTEM fallback",port);}
  if(port<0){status(codeText("Audio output",port));return false;}outputReleased.store(false,std::memory_order_release);
  if(track.source=="sc"&&url.find("mp3:")==0){std::string error;if(!software.begin(http,url.substr(4),error)){status(error);stop();return false;}std::lock_guard<std::mutex>l(guard);model.current=track;model.extras.reset();++extrasRequested;model.seconds=0;model.pcmFrames=0;model.playing=true;model.paused=false;model.busy=false;model.status="Playing SoundCloud MP3";return true;}
  int codecProbe=sceAudiodecInitLibrary(ORBIS_AUDIO_DEC_CODEC_M4AAC);logCode("AAC registration after USB access",codecProbe);if(codecProbe>=0)logCode("AAC playback probe release",sceAudiodecTermLibrary(ORBIS_AUDIO_DEC_CODEC_M4AAC));
  // HLS uses the firmware streaming companion, in addition to AvPlayer itself.
  if(!streamBackendPreload()){status("Native audio modules unavailable; see native.log");stop();return false;}
  logCode("AvPlayer log callback",sceAvPlayerSetLogCallback(avLog,nullptr));
  AvInit init={};init.memory={nullptr,avAlloc,avFree,avTexture,avTextureFree};init.event={nullptr,event};init.debug=2;init.priority=160;init.videoBuffers=5;init.autoStart=true;init.language="eng";av=sceAvPlayerInit(&init);if(!av){status("AvPlayer init returned no handle");stop();return false;}
  AvPost post={};post.demuxVideoBufferSize=4*1024*1024;post.http=http.ctx;post.ssl=http.ssl;ret=sceAvPlayerPostInit(av,&post);logCode("AvPlayer PostInit",ret);if(ret<0){status(codeText("Media HTTP context",ret));stop();return false;}
  if(!bridge.start(http,url,source)){stop();return false;}avFailed=false;avEvent=0;AvSource src={};src.uri.name=source.c_str();src.uri.length=source.size();src.type=8;ret=sceAvPlayerAddSourceEx(av,0,&src);logCode("AvPlayer AddSourceEx",ret);if(ret<0){status(codeText("Open HLS stream",ret));stop();return false;}start=lastData=sceKernelGetProcessTime();
  std::lock_guard<std::mutex> lock(guard);model.current=track;model.extras.reset();++extrasRequested;model.seconds=0;model.pcmFrames=0;model.playing=true;model.paused=false;model.status="Buffering native HLS...";model.busy=false;return true;
 }
 void pause(){if(software.active()){std::lock_guard<std::mutex>l(guard);model.paused=!model.paused;return;}if(!av)return;bool paused;{std::lock_guard<std::mutex> lock(guard);paused=model.paused;}int ret=paused?sceAvPlayerResume(av):sceAvPlayerPause(av);if(ret<0){status(codeText("Pause/resume",ret));return;}std::lock_guard<std::mutex> lock(guard);model.paused=!paused;model.status=paused?"Playing (native audio)":"Paused";lastData=sceKernelGetProcessTime();}
 void seek(int delta){if(software.active()){std::string error;if(!software.seek(software.seconds()+delta,error))status(error);pcm.reset();return;}if(!av)return;int64_t base=pendingSeek>=0?pendingSeek:(int64_t)sceAvPlayerCurrentTime(av);pendingSeek=std::max<int64_t>(0,base+(int64_t)delta*1000);lastSeek=sceKernelGetProcessTime();std::lock_guard<std::mutex>l(guard);if(model.current.duration>0)pendingSeek=std::min<int64_t>(pendingSeek,(int64_t)(model.current.duration*1000));model.seconds=pendingSeek/1000.;}

 void tick(){if(software.active()){{std::lock_guard<std::mutex>l(guard);if(model.paused)return;}short samples[2048];std::string error;unsigned count=software.read(samples,1024,error),produced=0;if(!count){double seconds=software.seconds();unsigned completed=serial;stop();std::lock_guard<std::mutex>l(guard);if(streamFinishRequest(model.playbackRevision,completed)){model.seconds=seconds;model.ended=error.empty();model.endedRevision=model.ended?completed:0;model.status=error.empty()?"Finished":error;logCode("SoundCloud completed revision",completed);}return;}
  auto sink=[](void*object,const short*input)->bool{auto self=(Audio*)object;short processed[2048];streamProcessAudio(input,processed);int result=sceAudioOutOutput(self->port,processed);if(result<0)logCode("SoundCloud PCM output",result);return result>=0;};if(!pcm.feed(samples,count,software.channels(),software.rate(),sink,this,produced)){status("SoundCloud PCM output failed");stop();return;}if(!hadData){logCode("SoundCloud decoded PCM frames",produced);hadData=true;}std::lock_guard<std::mutex>l(guard);model.seconds=software.seconds();model.pcmFrames+=produced;return;}
 if(!av)return;if(pendingSeek>=0&&sceKernelGetProcessTime()-lastSeek>=300000){int ret=sceAvPlayerJumpToTime(av,(uint64_t)pendingSeek);logCode("Coalesced seek",ret);if(ret>=0){pendingSeek=-1;pcm.reset();lastData=sceKernelGetProcessTime();}else lastSeek=sceKernelGetProcessTime();}{std::lock_guard<std::mutex> lock(guard);if(model.paused)return;}AvFrame frame={};if(sceAvPlayerGetAudioData(av,&frame)){
   auto& a=frame.details.audio;if(!frame.data||(a.channels!=1&&a.channels!=2)||a.rate<8000||a.rate>96000||!a.size||a.size>1024*1024||a.size%(2*a.channels)){status("Unsupported native PCM frame layout");stop();return;}
   const short* input=(const short*)frame.data;unsigned frames=a.size/(a.channels*2),produced=0;
   auto sink=[](void* object,const short* samples)->bool{auto self=(Audio*)object;alignas(16) short processed[2048];streamProcessAudio(samples,processed);int ret=sceAudioOutOutput(self->port,processed);if(ret<0)logCode("PCM output",ret);return ret>=0;};
   if(!pcm.feed(input,frames,a.channels,a.rate,sink,this,produced)){status("Native PCM output failed; see native.log");stop();return;}
   hadData=true;lastData=sceKernelGetProcessTime();std::lock_guard<std::mutex> lock(guard);model.pcmFrames+=produced;model.seconds=pendingSeek>=0?pendingSeek/1000.:(double)sceAvPlayerCurrentTime(av)/1000;model.status="Playing (native PCM decoded)";
  }else{auto now=sceKernelGetProcessTime();bool ended=false;double finish=0;{std::lock_guard<std::mutex> l(guard);ended=streamNativeFinished(hadData,model.paused,sceAvPlayerIsActive(av),avFailed.load(),pendingSeek,now-lastData);if(ended)finish=std::max(model.seconds,(double)sceAvPlayerCurrentTime(av)/1000.);}if(ended){unsigned completed=serial;stop();std::lock_guard<std::mutex> l(guard);if(streamFinishRequest(model.playbackRevision,completed)){model.ended=true;model.endedRevision=completed;model.seconds=finish;model.status="Finished";logCode("Native completed revision",completed);}return;}if((!hadData&&now-start>25000000)||(hadData&&now-lastData>12000000)){status(hadData?"Stream ended or stalled; select a track to retry":"No PCM from native HLS decoder (25s). Check native.log");logCode("No PCM timeout / last event",avEvent.load());stop();}}
 }
};
void run(int user){uint32_t sdk=0;auto sdkQuery=reinterpret_cast<int(*)(uint32_t*)>(&sceKernelGetCompiledSdkVersion);logCode("Compiled SDK query",sdkQuery(&sdk));logCode("Compiled SDK",sdk);Http http;if(!http.init()){std::lock_guard<std::mutex> lock(guard);model.busy=false;return;}{std::lock_guard<std::mutex> lock(guard);model.network=true;model.status="Ready. Square searches; Triangle edits the query.";}Audio audio(user);
 while(!quit){Command c;if(stopRequested.exchange(false)){audio.stop();{std::lock_guard<std::mutex> lock(guard);if(!command.type)model.busy=false;}}{std::lock_guard<std::mutex> lock(guard);c=command;command={};}
  if(c.type==1){scheduleStreamSearch(c.query,c.arg);}

  else if(c.type==2||c.type==6){StreamingTrack track=c.track;bool valid=c.type==6&&!track.id.empty();{std::lock_guard<std::mutex> lock(guard);if(c.type==2&&c.arg>=0&&(unsigned)c.arg<model.tracks.size()){track=model.tracks[c.arg];valid=true;}}if(valid){audio.stop();if(!track.available)status("This result is restricted or preview-only");else{status("Resolving "+track.title+"...",true);std::string url,error;bool okay=track.source=="yt"?ytResolve(http,track,url,error):scResolve(http,track,url,error);bool current;{std::lock_guard<std::mutex> l(guard);current=c.serial==playbackSerial;}if(current){if(okay&&!quit&&!suspended){audio.play(http,track,url,c.serial);{std::lock_guard<std::mutex> l(guard);current=c.serial==playbackSerial;}if(!current)audio.stop();}else status(error.empty()?"Playback cancelled":error);}}}else status("Select a search result first");}
  else if(c.type==3)audio.pause();else if(c.type==4){audio.stop();status("Stopped");}else if(c.type==5)audio.seek(c.arg);
  audio.tick();sceKernelUsleep(1000);
 }
 audio.stop();
}
bool enqueue(int type,int arg=0,const std::string& query=""){std::lock_guard<std::mutex> lock(guard);if((command.type&&!(type==1&&command.type==1))||!model.network||(type==2&&model.busy))return false;suspended=false;command.type=type;if(type==2)command.serial=++playbackSerial;command.arg=arg;command.query=query;if(type==1)model.tracks.clear();if(type==1||type==2)model.busy=true;if(type==2){model.playbackRevision=command.serial;model.ended=false;model.endedRevision=0;}return true;}
}
bool streamBackendPreload(){
 static bool ready=false;if(ready)return true;
 const OrbisSysModule ids[]={ORBIS_SYSMODULE_AUDIODEC,ORBIS_SYSMODULE_AUDIODEC_CPU,ORBIS_SYSMODULE_AUDIODEC_CPU_M4AAC,ORBIS_SYSMODULE_AV_PLAYER};
 const char*names[]={"Load Audiodec","Load Audiodec CPU","Load AAC decoder","Load AvPlayer preload"};
 for(unsigned i=0;i<4;++i){int ret=sceSysmoduleIsLoaded(ids[i]);if(ret<0)ret=sceSysmoduleLoadModule(ids[i]);logCode(names[i],ret);if(ret<0)return false;}
 int result=0;const char*sandbox=sceKernelGetFsSandboxRandomWord();if(!sandbox)return false;
 char path[256];snprintf(path,sizeof(path),"/%s/common/lib/libSceAvPlayerStreaming.sprx",sandbox);
 int handle=(int)sceKernelLoadStartModule(path,0,nullptr,0,nullptr,&result);logCode("Streaming module handle",handle);logCode("Streaming module start",result);
 ready=handle>=0&&result>=0;
 if(ready){int probe=sceAudiodecInitLibrary(ORBIS_AUDIO_DEC_CODEC_M4AAC);logCode("AAC registration before USB access",probe);if(probe>=0)logCode("AAC probe release",sceAudiodecTermLibrary(ORBIS_AUDIO_DEC_CODEC_M4AAC));}
 return ready;
}
bool streamBackendStart(int user){mkdir("/data/hypnotic",0777);mkdir("/data/hypnotic/stream",0777);logFile=fopen("/data/hypnotic/stream/native.log","w");quit=false;worker=std::thread(run,user);extrasWorker=std::thread(runStreamExtras);return true;}
void streamBackendShutdown(){quit=true;int request=activeRequest.load();if(request>=0)sceHttpAbortRequest(request);if(worker.joinable())worker.join();if(extrasWorker.joinable())extrasWorker.join();if(logFile){fclose(logFile);logFile=nullptr;}}
StreamingModel streamBackendSnapshot(){std::lock_guard<std::mutex> lock(guard);return model;}
bool streamBackendSearch(const std::string& query,int source){if(query.empty()||query.size()>120)return false;return enqueue(1,source,query);}
bool streamBackendPlay(int index){return enqueue(2,index);}
bool streamBackendPause(){return enqueue(3);}
bool streamBackendStop(){{std::lock_guard<std::mutex> lock(guard);model.playbackRevision=++playbackSerial;model.ended=false;model.endedRevision=0;command={};}suspended=true;stopRequested=true;int request=activeRequest.load();if(request>=0)sceHttpAbortRequest(request);request=backgroundRequest.load();if(request>=0)sceHttpAbortRequest(request);return true;}
bool streamBackendSeek(int deltaSeconds){return enqueue(5,deltaSeconds);}

bool streamBackendPlayTrack(const StreamingTrack &track){std::lock_guard<std::mutex> lock(guard);if(!model.network||track.id.empty())return false;suspended=false;command={};command.type=6;command.serial=++playbackSerial;command.track=track;model.busy=true;model.playbackRevision=command.serial;model.ended=false;model.endedRevision=0;return true;}

bool streamBackendOutputReleased(){return outputReleased.load(std::memory_order_acquire);}
