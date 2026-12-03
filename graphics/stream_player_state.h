#pragma once
#include "stream/backend.h"
#include "ui_settings.h"
#define JSON_NOEXCEPTION 1
#include "stream/json.hpp"
#include "music_search_input.h"
#include <algorithm>
#include <map>
#include <stdio.h>
#include <sys/stat.h>
#include <cmath>
struct StreamingUiState {
 enum Dialog {None,Search,Queue,Playlists,PlaylistTracks,Accounts,Artwork,SongActions,DisplayOptions};
 Dialog dialog=None;MusicSearchInput keyboard;
 std::string query,notice,playlistName,libraryPath="/data/hypnotic/stream/playlists.json";int source=0,selection=0,queueIndex=-1,focusRow=3,focusColumn=3,panelMode=2,lyricAlignment=1;
 bool searchPending=false,searchFieldFocus=false;int keyboardPurpose=0,opacityEditing=0,confirm=0;bool pendingSave=false,manualLyrics=false;int64_t scrubMs=0;
 uint64_t lyricManualUntil=0;mutable double lyricVisual=-1,lyricPreviousSeconds=-1;mutable uint64_t lyricFrameTime=0;mutable std::string lyricVisualTrack;
 int lastLyric=-1;std::string lyricTrack;
 double lyricScroll=0;int visualOpacity=28,lyricsOpacity=100,repeat=0;bool shuffle=false,fullscreen=false,artFullscreen=false,handledEnd=false;
 std::vector<StreamingTrack> searchPlayback;int searchPlaybackIndex=-1;bool fromSearch=false;
 std::vector<StreamingTrack> queue;std::map<std::string,std::vector<StreamingTrack>> playlists;uint32_t random=0x72319a;
 static bool same(const StreamingTrack&a,const StreamingTrack&b){return a.source==b.source&&a.id==b.id;}
 bool add(const StreamingTrack &track){if(track.id.empty()||queue.size()>=1024)return false;queue.push_back(track);return true;}
 bool play(const StreamingTrack &track){fromSearch=false;bool known=false;for(auto&t:queue)known|=same(t,track);if(!known&&queue.size()>=1024){notice="Queue is full.";return false;}if(!streamBackendPlayTrack(track)){notice="Please wait for the current request.";return false;}int at=-1;for(unsigned i=0;i<queue.size();++i)if(same(queue[i],track)){at=i;break;}if(at<0){if(!add(track))return false;at=queue.size()-1;}queueIndex=at;handledEnd=false;notice.clear();return true;}
 bool playSearch(const std::vector<StreamingTrack>&results,int at){if(at<0||at>=(int)results.size())return false;if(!streamBackendPlayTrack(results[at])){notice="Please wait for the current request.";return false;}searchPlayback=results;searchPlaybackIndex=at;fromSearch=true;handledEnd=false;notice.clear();return true;}
 static int searchPage(int selection){return std::max(0,selection)/6;}
 static int searchPages(int count){return std::max(1,(count+5)/6);}
 void pageSearch(int direction,int count){int page=std::max(0,std::min(searchPages(count)-1,searchPage(selection)+direction));selection=std::min(std::max(0,count-1),page*6+selection%6);}
 bool step(int direction,bool automatic=false){auto&sequence=fromSearch?searchPlayback:queue;int&index=fromSearch?searchPlaybackIndex:queueIndex;if(sequence.empty())return false;int next=index;if(automatic&&repeat==2){}else if(shuffle&&sequence.size()>1){random^=random<<13;random^=random>>17;random^=random<<5;next=(index+1+random%(sequence.size()-1))%sequence.size();}else{next+=direction;if(next<0||next>=(int)sequence.size()){if(automatic&&repeat==0)return false;next=(next+(int)sequence.size())%sequence.size();}}if(next<0)next=0;if(!streamBackendPlayTrack(sequence[next]))return false;index=next;notice.clear();return true;}
 void removeQueue(unsigned at){if(at>=queue.size())return;queue.erase(queue.begin()+at);if((int)at<queueIndex)--queueIndex;else if((int)at==queueIndex)queueIndex=-1;if(selection>=(int)queue.size())selection=queue.empty()?0:queue.size()-1;}
 void moveQueue(int direction){int target=selection+direction;if(selection<0||selection>=(int)queue.size()||target<0||target>=(int)queue.size())return;std::swap(queue[selection],queue[target]);if(queueIndex==selection)queueIndex=target;else if(queueIndex==target)queueIndex=selection;selection=target;}
 static nlohmann::json trackJson(const StreamingTrack&t){return {{"source",t.source},{"id",t.id},{"title",t.title},{"artist",t.artist}};}
 static bool readTrack(const nlohmann::json&j,StreamingTrack&t){if(!j.is_object())return false;for(auto key:{"source","id","title","artist"})if(!j.contains(key)||!j[key].is_string()||j[key].get<std::string>().size()>1024)return false;t.source=j["source"];t.id=j["id"];t.title=j["title"];t.artist=j["artist"];return !t.id.empty()&&(t.source=="yt"||t.source=="sc");}
 bool saveLibrary(const char *path=nullptr)const{if(!path)path=libraryPath.c_str();nlohmann::json all=nlohmann::json::array();for(auto&p:playlists){nlohmann::json tracks=nlohmann::json::array();for(auto&t:p.second)tracks.push_back(trackJson(t));all.push_back({{"name",p.first},{"tracks",tracks}});}auto text=nlohmann::json{{"version",1},{"playlists",all},{"visualOpacity",visualOpacity},{"lyricsOpacity",lyricsOpacity},{"panelMode",panelMode},{"lyricAlignment",lyricAlignment},{"shuffle",shuffle},{"repeat",repeat}}.dump();if(text.size()>2*1024*1024)return false;
#ifndef _WIN32
 mkdir("/data/hypnotic",0777);mkdir("/data/hypnotic/stream",0777);
#endif
 std::string temporary=std::string(path)+".tmp";FILE*f=fopen(temporary.c_str(),"wb");if(!f)return false;bool okay=fwrite(text.data(),1,text.size(),f)==text.size();okay=fclose(f)==0&&okay;if(okay)okay=rename(temporary.c_str(),path)==0;return okay;}
 bool loadLibrary(const char *path=nullptr){if(path)libraryPath=path;else path=libraryPath.c_str();FILE*f=fopen(path,"rb");if(!f)return false;fseek(f,0,SEEK_END);long size=ftell(f);if(size<0||size>2*1024*1024){fclose(f);return false;}rewind(f);std::string text(size,'\0');bool okay=fread(&text[0],1,size,f)==(size_t)size;fclose(f);if(!okay)return false;auto json=nlohmann::json::parse(text,nullptr,false);if(json.is_object()){auto root=json;if(!root.contains("playlists"))return false;json=root["playlists"];auto bounded=[&](const char*key,int fallback,int hi){auto it=root.find(key);if(it==root.end()||!it->is_number_integer())return fallback;int n=it->get<int>();return n>=0&&n<=hi?n:fallback;};visualOpacity=bounded("visualOpacity",28,100);lyricsOpacity=bounded("lyricsOpacity",100,100);panelMode=bounded("panelMode",2,3);lyricAlignment=bounded("lyricAlignment",1,2);repeat=bounded("repeat",0,2);shuffle=root.contains("shuffle")&&root["shuffle"].is_boolean()?root["shuffle"].get<bool>():false;}if(!json.is_array()||json.size()>64)return false;decltype(playlists) next;for(auto&p:json){if(!p.is_object()||!p.contains("name")||!p["name"].is_string()||!p.contains("tracks")||!p["tracks"].is_array()||p["tracks"].size()>1024)return false;std::string name=p["name"];if(name.empty()||name.size()>120)return false;for(auto&j:p["tracks"]){StreamingTrack t;if(!readTrack(j,t))return false;next[name].push_back(t);}if(!next.count(name))next[name]={};}playlists=std::move(next);return true;}
 bool createPlaylist(std::string name){if(name.empty()||name.size()>120||playlists.size()>=64||playlists.count(name))return false;playlists[name]={};return saveLibrary();}
 bool saveToPlaylist(const StreamingTrack&t){if(t.id.empty())return false;if(playlists.empty())playlists["Liked songs"]={};auto &list=playlists.begin()->second;if(list.size()>=1024)return false;for(auto&p:list)if(same(p,t))return true;list.push_back(t);return saveLibrary();}
 static bool instrumentalText(const std::string&text){
  std::string value;for(unsigned char c:text)if(c>' ')value+=(c>='A'&&c<='Z')?char(c-'A'+'a'):char(c);
  return value.empty()||value=="[instrumental]"||value=="(instrumental)"||value=="[music]"||value=="(music)"||value=="\xe2\x99\xaa"||value=="\xe2\x99\xab";
 }
 bool instrumental(const StreamingModel&m)const{
  if(!m.playing||m.ended||!m.extras||!m.extras->synced||m.extras->lyrics.empty()||!std::isfinite(m.seconds)||m.seconds<0)return false;
  if(m.current.duration>0&&m.seconds>=m.current.duration)return false;
  bool marker=false,valid=false;double previous=0,next=m.current.duration>m.seconds?m.current.duration:-1;
  for(const auto&line:m.extras->lyrics){if(line.start<0||line.end<=line.start)continue;valid=true;
   if(m.seconds>=line.start&&m.seconds<line.end){if(!instrumentalText(line.text))return false;marker=true;}
   if(line.end<=m.seconds)previous=std::max(previous,line.end);
   if(line.start>m.seconds&&(next<0||line.start<next))next=line.start;
  }
  return marker||(valid&&next>=0&&next-previous>=3.);
 }
 int activeLyric(const StreamingModel&m)const{if(!m.extras||m.extras->lyrics.empty())return -1;if(!m.extras->synced){if(m.current.duration<=0)return -1;return std::max(0,std::min((int)m.extras->lyrics.size()-1,(int)(m.seconds/m.current.duration*m.extras->lyrics.size())));}for(unsigned i=0;i<m.extras->lyrics.size();++i){auto&l=m.extras->lyrics[i];if(m.seconds>=l.start&&m.seconds<l.end)return i;}return -1;}
 // Timed lyrics use cue indices; untimed lyrics use track progress (0..1).
 // The renderer maps that progress across every wrapped row, even one paragraph.
 double lyricPosition(const StreamingModel&m,uint64_t now)const{
  if(!m.extras||m.extras->lyrics.empty())return 0;
  double maximum=m.extras->synced?m.extras->lyrics.size()-1:1, target=0;
  if(manualLyrics)target=lyricScroll;
  else if(!m.extras->synced){if(m.current.duration>0)target=m.seconds/m.current.duration;}
  else for(unsigned i=0;i<m.extras->lyrics.size();++i)if(m.extras->lyrics[i].start<=m.seconds)target=i;
  target=std::max(0.,std::min(maximum,target));
  auto key=m.current.source+":"+m.current.id+(m.extras->synced?":timed":":estimated");
  bool jump=lyricPreviousSeconds>=0&&(m.seconds<lyricPreviousSeconds-.5||m.seconds>lyricPreviousSeconds+2);
  if(lyricVisual<0||key!=lyricVisualTrack||jump||!now)lyricVisual=target;
  else{double dt=std::min(.1,(now>lyricFrameTime?(now-lyricFrameTime)/1000000.:0));lyricVisual+=(target-lyricVisual)*(1-std::exp(-dt/.18));}
  lyricFrameTime=now;lyricVisualTrack=key;lyricPreviousSeconds=m.seconds;
  return lyricVisual;
 }
 void scrollLyrics(int direction,const StreamingModel&m,uint64_t now){
  if(!m.extras||m.extras->lyrics.empty())return;
  if(!manualLyrics)lyricScroll=lyricPosition(m,now);
  double maximum=m.extras->synced?m.extras->lyrics.size()-1:1;
  lyricScroll=std::max(0.,std::min(maximum,lyricScroll+direction*(m.extras->synced?1.:.05)));
  manualLyrics=true;lyricManualUntil=now+5000000;
 }

 static int columns(int row){const int cols[]={5,2,1,7};return cols[std::max(0,std::min(3,row))];}
 static int focusX(int row,int column,bool modern=false){
  static const int x[4][7]={{220,890,1140,1390,1700},{1575,1658},{563,1000},{100,244,744,960,1176,1668,1812}};
  static const int hud[]={148,260,860,960,1060,1640,1760};column=std::max(0,std::min(columns(row)-1,column));return row==3&&modern?hud[column]:x[row][column];
 }
 int navigationX=-1,navigationRow=-1,navigationColumn=-1;
 void navigate(int x,int y,bool modern=false){
  focusRow=std::max(0,std::min(3,focusRow));focusColumn=std::max(0,std::min(columns(focusRow)-1,focusColumn));
  if(navigationRow!=focusRow||navigationColumn!=focusColumn)navigationX=focusX(focusRow,focusColumn,modern);
  if(x){focusColumn=std::max(0,std::min(columns(focusRow)-1,focusColumn+x));navigationX=focusX(focusRow,focusColumn,modern);}
  else if(y){int target=std::max(0,std::min(3,focusRow+y)),best=0;for(int i=1;i<columns(target);++i)if(abs(focusX(target,i,modern)-navigationX)<abs(focusX(target,best,modern)-navigationX))best=i;focusRow=target;focusColumn=best;}
  navigationRow=focusRow;navigationColumn=focusColumn;
 }
 // Fullscreen exposes only the display toolbar and playback row. Preserve the
 // horizontal anchor when moving vertically, so Down returns to the same control.
 bool navigateFullscreen(int x,int y,bool modern=false){
  if(focusRow!=1&&focusRow!=3){focusRow=3;focusColumn=3;}
  focusColumn=std::max(0,std::min(columns(focusRow)-1,focusColumn));
  auto position=[&](int row,int column){static const int dock[]={740,1180,860,960,1060,1668,1796};return row==1?1715+83*column:currentUiSettings().layout==1?dock[column]:focusX(row,column,modern);};
  if(navigationRow!=focusRow||navigationColumn!=focusColumn)navigationX=position(focusRow,focusColumn);
  if(x){if(currentUiSettings().layout==1&&focusRow==3){static const int order[]={0,2,3,4,1,5,6};int at=0;while(at<6&&order[at]!=focusColumn)++at;focusColumn=order[std::max(0,std::min(6,at+x))];}else focusColumn=std::max(0,std::min(columns(focusRow)-1,focusColumn+x));navigationX=position(focusRow,focusColumn);}
  else if((y<0&&focusRow==3)||(y>0&&focusRow==1)){
   int target=focusRow==3?1:3,best=0;
   for(int i=1;i<columns(target);++i)if(abs(position(target,i)-navigationX)<abs(position(target,best)-navigationX))best=i;
   focusRow=target;focusColumn=best;
  }else return false;
  navigationRow=focusRow;navigationColumn=focusColumn;return true;
 }

 void navigateImmersive(int x,int y){
  static const int order[]={0,2,3,4,1,5,6};
  if(focusRow==0){if(y)focusColumn=std::max(0,std::min(4,focusColumn+y));if(x>0){focusRow=1;focusColumn=0;}}
  else if(focusRow==1){if(x<0&&focusColumn==0){focusRow=0;focusColumn=1;}else if(x)focusColumn=std::max(0,std::min(1,focusColumn+x));if(y>0){focusRow=3;focusColumn=3;}if(y<0){focusRow=0;focusColumn=0;}}
  else if(focusRow==2){if(x>0){focusRow=3;focusColumn=0;}else if(x<0||y<0){focusRow=0;focusColumn=4;}}
  else{focusRow=3;int at=0;while(at<6&&order[at]!=focusColumn)++at;if(x<0&&at==0){focusRow=2;focusColumn=0;}else if(x)focusColumn=order[std::max(0,std::min(6,at+x))];if(y<0){focusRow=1;focusColumn=0;}}
  navigationRow=-1;
 }

};
