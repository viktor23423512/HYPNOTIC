#include "artwork_policy.h"
#include "artwork_fit.h"
// Adapted from PSTubeMusic/desktop/providers.cjs; provider cues are never guessed.
static double streamNumber(const J& value){if(value.is_number())return value.get<double>();if(value.is_string()){char *end=nullptr;auto s=value.get<std::string>();double n=strtod(s.c_str(),&end);if(end&&!*end)return n;}return -1;}
static std::string streamThumbnail(const J& root){return streamBestThumbnail(root);}

static void streamLyrics(Http& http,const StreamingTrack &track,StreamingExtras &extras){
 if(track.source!="yt"){extras.lyricsStatus="Lyrics are not supplied by this SoundCloud integration.";return;}
 J next;std::string error;auto context=ytContext();std::vector<std::pair<std::string,std::string>> headers={{"Origin","https://music.youtube.com"},{"X-Youtube-Client-Name","67"},{"X-Youtube-Client-Version",version()}};
 if(!http.json("https://music.youtube.com/youtubei/v1/next?prettyPrint=false",next,error,{{"context",context},{"videoId",track.id}},headers)){extras.lyricsStatus="Could not load lyrics.";return;}
 std::vector<const J*> tabs;findNodes(next,"tabRenderer",tabs);std::string browse;
 for(auto p:tabs)if(str(*p,"title")=="Lyrics"&&(!field(*p,"unselectable").is_boolean()||!field(*p,"unselectable").get<bool>()))browse=str(field(field(*p,"endpoint"),"browseEndpoint"),"browseId");
 if(browse.empty()){extras.lyricsStatus="Lyrics are not available for this recording.";return;}
 J mobile=context;mobile["client"]["clientName"]="ANDROID_MUSIC";mobile["client"]["clientVersion"]="7.21.50";J timed;
 if(http.json("https://music.youtube.com/youtubei/v1/browse?prettyPrint=false",timed,error,{{"context",mobile},{"browseId",browse}},{{"Origin","https://music.youtube.com"}})){
  std::vector<const J*> nodes;findNodes(timed,"timedLyricsData",nodes);
  for(auto p:nodes)if(p->is_array())for(auto &line:*p){auto &cue=field(line,"cueRange");double start=streamNumber(field(cue,"startTimeMilliseconds"))/1000.,end=streamNumber(field(cue,"endTimeMilliseconds"))/1000.;if(std::isfinite(start)&&std::isfinite(end)&&start>=0&&end>start&&end<=86400&&extras.lyrics.size()<500)extras.lyrics.push_back({str(line,"lyricLine"),start,end});}
  if(!extras.lyrics.empty()){std::sort(extras.lyrics.begin(),extras.lyrics.end(),[](const StreamingLyric&a,const StreamingLyric&b){return a.start<b.start;});extras.synced=true;extras.lyricsStatus="YouTube Music - synced lyrics";return;}
 }
 J plain;if(http.json("https://music.youtube.com/youtubei/v1/browse?prettyPrint=false",plain,error,{{"context",context},{"browseId",browse}},headers)){
  std::vector<const J*> shelves;findNodes(plain,"musicDescriptionShelfRenderer",shelves);if(!shelves.empty()){auto text=allText(field(*shelves[0],"description"));size_t at=0;while(at<text.size()&&extras.lyrics.size()<500){auto end=text.find('\n',at);extras.lyrics.push_back({text.substr(at,end==std::string::npos?std::string::npos:end-at),-1,-1});if(end==std::string::npos)break;at=end+1;}}
 }
 extras.lyricsStatus=extras.lyrics.empty()?"Lyrics are not available for this recording.":"YouTube Music - timing unavailable; scroll manually";
}
static std::thread extrasWorker;static unsigned extrasRequested=0;
static unsigned searchRequested=0;static std::string searchQuery;static int searchSource=0;
static void scheduleStreamSearch(const std::string&q,int source){std::lock_guard<std::mutex> l(guard);searchQuery=q;searchSource=source;++searchRequested;}
static void runStreamExtras(){
 Http http;http.background=true;if(!http.init())return;unsigned handled=0,searchHandled=0;
 while(!quit){if(suspended){sceKernelUsleep(100000);continue;}unsigned job;std::string query;int source;{std::lock_guard<std::mutex> l(guard);job=searchRequested;query=searchQuery;source=searchSource;}
  if(job!=searchHandled){searchHandled=job;std::vector<StreamingTrack> tracks;std::string error,other;if(source==0||source==2)ytSearch(http,query,tracks,error);if(source==1||source==2){scSearch(http,query,tracks,other);if(!other.empty()){if(!error.empty())error+=" / ";error+=other;}}{std::lock_guard<std::mutex> l(guard);if(job==searchRequested&&!suspended){model.tracks=std::move(tracks);model.busy=false;model.status=model.tracks.empty()?(error.empty()?"No matching songs":error):std::to_string(model.tracks.size())+" search results";}}continue;}
  StreamingTrack track;unsigned request;{std::lock_guard<std::mutex> l(guard);request=extrasRequested;track=model.current;}if(!request||request==handled){sceKernelUsleep(100000);continue;}handled=request;
  auto result=std::make_shared<StreamingExtras>();result->id=track.source+":"+track.id;result->lyricsStatus="Loading lyrics...";
  if(!track.artwork.empty()){
   auto loadCover=[&](const std::string&url)->bool{std::string bytes,error;if(!http.request(url,bytes,error)||bytes.size()>2*1024*1024)return false;int w=0,h=0,c=0;if(!stbi_info_from_memory((const unsigned char*)bytes.data(),bytes.size(),&w,&h,&c)||w<=0||h<=0||w>2048||h>2048)return false;unsigned char*data=stbi_load_from_memory((const unsigned char*)bytes.data(),bytes.size(),&w,&h,&c,4);if(!data)return false;logCode("Artwork source width",w);logCode("Artwork source height",h);result->width=512;result->height=512;streamFitArtwork(data,w,h,result->cover,track.source=="yt");stbi_image_free(data);return true;};
   auto large=streamArtworkLargeUrl(track.artwork);if(!loadCover(large)&&large!=track.artwork)loadCover(track.artwork);
  }

  {std::lock_guard<std::mutex> l(guard);if(request==extrasRequested){model.extras=result;}}
  // Publish immutable snapshots: never mutate a vector after handing it to rendering.
  auto complete=std::make_shared<StreamingExtras>(*result);streamLyrics(http,track,*complete);
  {std::lock_guard<std::mutex> l(guard);if(request==extrasRequested)model.extras=complete;}
 }
}
