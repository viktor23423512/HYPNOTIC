#include "aac_ts.h"
// SPDX-License-Identifier: GPL-3.0-or-later
// Included after Http: firmware reads short loopback URLs; HTTPS stays verified.
class HlsBridge {
 std::thread thread;std::atomic<bool> closing{false};std::atomic<int> peer{-1};
 int listener=-1;unsigned port=0;Http* http=nullptr;
 std::vector<std::string> urls;std::string initial;StreamAacTs aac;
 static std::string absolute(const std::string& base,const std::string& ref){
  if(ref.find("https://")==0)return ref;
  auto scheme=base.find("://");if(scheme==std::string::npos)return "";
  auto hostEnd=base.find('/',scheme+3);std::string origin=hostEnd==std::string::npos?base:base.substr(0,hostEnd);
  if(ref.find("//")==0)return "https:"+ref;
  if(!ref.empty()&&ref[0]=='/')return origin+ref;
  auto clean=base.substr(0,base.find('?'));auto slash=clean.rfind('/');
  return (slash==std::string::npos?origin+"/":clean.substr(0,slash+1))+ref;
 }
 std::string local(const std::string& remote){
  if(remote.find("https://")!=0||urls.size()>=4096)return "";
  size_t index=0;while(index<urls.size()&&urls[index]!=remote)++index;
  if(index==urls.size())urls.push_back(remote);
  return "http://127.0.0.1:"+std::to_string(port)+"/p/"+std::to_string(index);
 }
 std::string rewrite(const std::string& body,const std::string& base){
  std::string result;size_t pos=0;
  while(pos<body.size()){
   auto end=body.find('\n',pos);std::string line=body.substr(pos,end==std::string::npos?std::string::npos:end-pos);
   if(!line.empty()&&line.back()=='\r')line.pop_back();
   if(line.find("#EXT-X-MAP:")==0){auto a=line.find("URI=\"");if(a!=std::string::npos){a+=5;auto b=line.find('"',a);std::string init,error;if(b!=std::string::npos&&http->request(absolute(base,line.substr(a,b-a)),init,error)&&aac.configure(init)){logCode("AAC MP4 to TS initialized",1);line.clear();}else{logCode("AAC MP4 init rejected",-1);}}}
   else if(!line.empty()&&line[0]!='#')line=local(absolute(base,line));
   else {size_t at=0;while((at=line.find("URI=\"",at))!=std::string::npos){at+=5;auto stop=line.find('"',at);if(stop==std::string::npos)break;auto uri=local(absolute(base,line.substr(at,stop-at)));line.replace(at,stop-at,uri);at+=uri.size()+1;}}
   result+=line+'\n';if(end==std::string::npos)break;pos=end+1;
  }
  return result;
 }
 bool sendAll(int socket,const char* data,size_t size){while(size&&!closing){int n=sceNetSend(socket,data,size,0);if(n<=0)return false;data+=n;size-=n;}return size==0;}
 void serve(int socket){
  std::string request;char buffer[2048];
  while(request.find("\r\n\r\n")==std::string::npos&&request.size()<8192&&!closing){int n=sceNetRecv(socket,buffer,sizeof(buffer),0);if(n<=0)return;request.append(buffer,n);}
  bool head=request.find("HEAD ")==0;int id=-1;
  if(sscanf(request.c_str(),head?"HEAD /p/%d":"GET /p/%d",&id)!=1||id<0||(size_t)id>=urls.size())return;
  std::string base=urls[id],body,error;bool okay=false;
  if(id==0&&!initial.empty()){body=initial;okay=true;}else okay=http->request(base,body,error);
  logCode("Bridge resource",id);logCode("Bridge HTTPS success",okay?1:0);
  if(!okay){const char* fail="HTTP/1.1 502 Bad Gateway\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";sendAll(socket,fail,strlen(fail));return;}
  bool playlist=body.find("#EXTM3U")==0;if(playlist)body=rewrite(body,base);else if(aac.ready){std::string transport;if(!aac.convert(body,transport)){logCode("AAC MP4 fragment rejected",-1);return;}body.swap(transport);}
  size_t begin=0,end=body.size();bool range=false;
  auto at=request.find("Range: bytes=");if(at==std::string::npos)at=request.find("range: bytes=");
  if(at!=std::string::npos&&!playlist){const char* start=request.c_str()+at+13;char* tail=nullptr;unsigned long long offset=strtoull(start,&tail,10);if(tail!=start&&*tail=='-'&&offset<body.size()){begin=(size_t)offset;range=true;if(tail[1]>='0'&&tail[1]<='9'){auto last=strtoull(tail+1,nullptr,10);if(last>=begin&&last<body.size())end=(size_t)last+1;}}}
  std::string header=range?"HTTP/1.1 206 Partial Content\r\n":"HTTP/1.1 200 OK\r\n";
  header+="Content-Type: "+std::string(playlist?"application/vnd.apple.mpegurl":"application/octet-stream")+"\r\nContent-Length: "+std::to_string(end-begin)+"\r\nAccept-Ranges: bytes\r\nConnection: close\r\n";
  if(range)header+="Content-Range: bytes "+std::to_string(begin)+"-"+std::to_string(end-1)+"/"+std::to_string(body.size())+"\r\n";
  header+="\r\n";if(sendAll(socket,header.data(),header.size())&&!head)sendAll(socket,body.data()+begin,end-begin);
 }
public:
 ~HlsBridge(){stop();}
 void stop(){closing=true;if(listener>=0)sceNetSocketAbort(listener,0);int p=peer.load();if(p>=0)sceNetSocketAbort(p,0);if(thread.joinable())thread.join();if(listener>=0){sceNetSocketClose(listener);listener=-1;}urls.clear();initial.clear();aac.reset();}
 bool start(Http& client,const std::string& url,std::string& output){
  stop();closing=false;http=&client;std::string error;
  if(!http->request(url,initial,error)){logCode("Bridge initial playlist fetch",-1);status(error);return false;}
  if(initial.find("#EXTM3U")!=0){status("Stream response was not an HLS playlist");return false;}
  listener=sceNetSocket("PSTM HLS loopback",ORBIS_NET_AF_INET,ORBIS_NET_SOCK_STREAM,0);if(listener<0){status(codeText("Bridge socket",listener));return false;}
  OrbisNetSockaddr address={};address.len=sizeof(address);address.sa_family=ORBIS_NET_AF_INET;uint32_t loopback=sceNetHtonl(0x7f000001);memcpy(address.sa_data+2,&loopback,4);
  int result=sceNetBind(listener,&address,sizeof(address));if(result>=0)result=sceNetListen(listener,8);
  OrbisNetSocklen_t size=sizeof(address);if(result>=0)result=sceNetGetsockname(listener,&address,&size);
  if(result<0){status(codeText("Bridge bind/listen",result));stop();return false;}
  port=((unsigned char)address.sa_data[0]<<8)|(unsigned char)address.sa_data[1];output=local(url);logCode("Bridge listening port",port);
  thread=std::thread([this]{while(!closing){int socket=sceNetAccept(listener,nullptr,nullptr);if(socket<0){if(!closing)sceKernelUsleep(10000);continue;}peer.store(socket);if(!closing)serve(socket);peer.store(-1);sceNetSocketClose(socket);}});return true;
 }
};
