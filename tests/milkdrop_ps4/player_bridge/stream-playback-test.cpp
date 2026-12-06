#include <cassert>
#include <cstdio>
#include <set>
#include <windows.h>
#include "stream_player_state.h"
#include "stream_end_policy.h"
static StreamingModel backend;
static bool accepting=true;
static unsigned plays=0;
bool streamBackendPlayTrack(const StreamingTrack&t){if(!accepting||t.id.empty())return false;++plays;backend.current=t;backend.playing=true;backend.paused=false;backend.busy=false;backend.ended=false;++backend.playbackRevision;backend.endedRevision=0;return true;}
static StreamingTrack track(int n){StreamingTrack t;t.id=std::to_string(n);t.title="Track "+t.id;t.artist="Artist";t.source=n%2?"sc":"yt";t.duration=180;return t;}
static StreamingUiState collection(int context,int repeat,bool shuffle,int start=0){
 StreamingUiState u;u.repeat=repeat;u.shuffle=shuffle;std::vector<StreamingTrack> list;for(int i=0;i<5;++i)list.push_back(track(i));
 u.queue={track(99)};u.playlists["My playlist"]=list;
 if(context==0)assert(u.playSearch(list,start));
 else if(context==1)assert(u.playPlaylist("My playlist",start));
 else{u.clearQueue();for(auto&t:list)assert(u.add(t));assert(u.playQueue(start));}
 assert(u.activeIndex()==start);return u;
}
static void finish(StreamingUiState&u,uint64_t now){backend.ended=false;u.handleEnd(backend,now);backend.ended=true;backend.endedRevision=backend.playbackRevision;backend.playing=false;u.handleEnd(backend,now+1);}
int main(){SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);unsigned cases=0;
 for(int context=0;context<3;++context)for(int repeat=0;repeat<3;++repeat)for(bool shuffle:{false,true}){
  auto u=collection(context,repeat,shuffle);assert(u.playbackLabel().find(context==0?"Search results":context==1?"Playlist: My playlist":"Queue")!=std::string::npos);
  assert(u.queue.size()==(context==2?5:1));
  std::set<std::string> seen;seen.insert(backend.current.id);unsigned before=plays;
  if(repeat==2){std::vector<std::string> history={backend.current.id};for(int i=0;i<9;++i){finish(u,10000000+i*2000000);history.push_back(backend.current.id);}assert(plays==before+9);for(int i=0;i<10;i+=2){assert(history[i]==history[i+1]);if(i)assert(history[i]!=history[i-1]);}std::set<std::string> unique(history.begin(),history.end());assert(unique.size()==5);before=plays;finish(u,40000000);assert(plays==before+1);assert(u.step(1));}
  else if(repeat==1){for(int i=0;i<20;++i){finish(u,10000000+i*2000000);assert(backend.current.id=="0");}assert(plays==before+20);assert(u.step(1)&&backend.current.id!="0");}
  else{for(int i=1;i<5;++i){finish(u,10000000+i*2000000);assert(seen.insert(backend.current.id).second);if(!shuffle)assert(backend.current.id==std::to_string(i));}assert(seen.size()==5);before=plays;auto last=backend.current.id;finish(u,30000000);assert(plays==before+1&&backend.current.id!=last);if(!shuffle)assert(backend.current.id=="0");}
  // Explicit skips move for all repeat modes; a shuffle cycle has no duplicates.
  u=collection(context,repeat,shuffle);seen={backend.current.id};
  for(int i=1;i<5;++i){assert(u.step(1));assert(seen.insert(backend.current.id).second);if(!shuffle)assert(backend.current.id==std::to_string(i));}
  auto last=backend.current.id;assert(u.step(1));if(shuffle)assert(backend.current.id!=last);else assert(backend.current.id=="0");
  u=collection(context,repeat,shuffle);assert(u.step(1));auto second=backend.current.id;assert(u.step(1));assert(u.step(-1));assert(backend.current.id==second);++cases;
 }
 // Starting at a middle entry, one-entry and empty collections.
 for(int c=0;c<3;++c){auto u=collection(c,0,false,2);finish(u,1000000);assert(backend.current.id=="3");finish(u,3000000);assert(backend.current.id=="4");unsigned before=plays;finish(u,5000000);assert(plays==before+1&&backend.current.id=="0");}
 for(int repeat=0;repeat<3;++repeat){StreamingUiState u;u.shuffle=true;u.repeat=repeat;assert(u.play(track(0)));unsigned before=plays;finish(u,1000000);assert(plays==before+1);if(repeat==2){finish(u,3000000);assert(plays==before+2);}assert(u.queue.empty());}
 {StreamingUiState u;assert(!u.step(1)&&!u.playQueue(0)&&!u.playPlaylist("missing",0));}
 // Manual enqueue never replaces a playlist/search or changes its next song.
 for(int c:{0,1}){auto u=collection(c,0,false);auto context=u.playbackSource;assert(u.add(track(100)));assert(u.playbackSource==context);assert(u.step(1)&&backend.current.id=="1");u.playlists["Other"]={track(101)};u.playlistName="Other";assert(u.step(1)&&backend.current.id=="2");u.renamePlaylist("My playlist","Renamed");if(c==1)assert(u.playbackLabel().find("Renamed")!=std::string::npos);}
 // Search and playlist playback survive subsequent search edits/deletion.
 {auto u=collection(1,0,false);u.playlists.erase("My playlist");assert(u.step(1)&&backend.current.id=="1");}
 // Queue duplicate indices, edits and appended tracks preserve current identity.
 for(bool shuffle:{false,true}){auto u=collection(2,0,shuffle);assert(u.add(track(0)));assert(u.playQueue(5)&&u.queueIndex==5);u.selection=5;u.moveQueue(-1);assert(u.queueIndex==4&&u.queue[4].id=="0");u.removeQueue(0);assert(u.queueIndex==3&&u.queue[3].id=="0");assert(u.step(1));}
 {auto u=collection(2,2,false);u.removeQueue(0);assert(u.queueIndex==-1);finish(u,1000000);assert(backend.current.id=="1");u.clearQueue();unsigned before=plays;finish(u,3000000);assert(plays==before);}
 {auto u=collection(2,0,true);std::set<std::string> seen={backend.current.id};assert(u.add(track(5)));for(int i=1;i<6;++i){assert(u.step(1,true));assert(seen.insert(backend.current.id).second);}auto last=backend.current.id;assert(u.step(1,true)&&backend.current.id!=last&&seen.size()==6);}
 // Removing the current entry and then reordering preserves the next position.
 {auto u=collection(2,0,false,2);u.removeQueue(2);u.selection=2;u.moveQueue(1);finish(u,1000000);assert(backend.current.id=="4");}
 // Switching shuffle never changes the current song, and turning it off restores source order.
 {auto u=collection(1,0,false);u.shuffle=true;assert(u.step(1));int current=u.activeIndex();u.shuffle=false;if(current<4){assert(u.step(1,true));assert(u.activeIndex()==current+1);}else{assert(u.step(1,true));assert(u.activeIndex()==0);}}
 // Rejected requests do not consume the next item or corrupt the selected source.
 for(int c=0;c<3;++c){auto u=collection(c,1,true);int index=u.activeIndex();auto order=u.playbackOrder.order;accepting=false;assert(!u.step(1)&&u.activeIndex()==index&&u.playbackOrder.order==order);auto source=u.playbackSource;assert(!u.play(track(90))&&u.playbackSource==source);backend.ended=true;backend.endedRevision=backend.playbackRevision;backend.busy=false;u.handleEnd(backend,1000000);assert(!u.handledEnd);unsigned before=plays;accepting=true;u.handleEnd(backend,1500000);assert(plays==before);u.handleEnd(backend,2000000);assert(plays==before+1&&u.handledEnd);}
 // Busy/stale EOF snapshots are not consumed; successful EOF dispatch happens once.
 {auto u=collection(1,1,false);StreamingModel old=backend;old.ended=true;old.endedRevision=old.playbackRevision;old.busy=true;unsigned before=plays;u.handleEnd(old,1000000);assert(plays==before&&!u.handledEnd);old.busy=false;u.handleEnd(old,1000001);assert(plays==before+1);u.handleEnd(old,1000002);assert(plays==before+1);u.handleEnd(backend,1000003);assert(!u.handledEnd);}
 // A full explicit queue never prevents direct playback from another collection.
 {StreamingUiState u;u.queue.assign(1024,track(8));assert(u.play(track(9))&&u.queue.size()==1024);assert(!u.add(track(10)));}

 // Default list playback keeps cycling; current-song loop holds the song even with shuffle.
 for(int c=0;c<3;++c)for(bool shuffle:{false,true}){auto u=collection(c,0,shuffle);for(int i=0;i<100;++i){StreamingModel stale=backend;stale.ended=true;stale.endedRevision=stale.playbackRevision-1;unsigned before=plays;u.handleEnd(stale,1000000+i*3000000);assert(plays==before);finish(u,1000001+i*3000000);assert(plays==before+1&&u.activeIndex()>=0&&u.activeIndex()<5);}}
 // Changing shuffle after the extra replay does not grant another replay.
 {auto u=collection(1,2,false);finish(u,1000000);assert(backend.current.id=="0");u.shuffle=true;finish(u,3000000);assert(backend.current.id!="0");}
 assert(streamFinishRequest(9,9));assert(!streamFinishRequest(10,9));assert(!streamFinishRequest(0,0));

 // Every normal/fullscreen focus target remains reachable in every appearance.
 UiSettings ui;activeUiSettings=&ui;unsigned graphs=0;
 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int font=0;font<6;++font)for(int colour=0;colour<9;++colour){ui.style=style;ui.layout=layout;ui.font=font;ui.theme=colour;
  for(bool fullscreen:{false,true}){StreamingUiState first;first.focusRow=fullscreen?3:0;first.focusColumn=fullscreen?3:0;std::vector<StreamingUiState> todo={first};std::set<int> visited={first.focusRow*10+first.focusColumn};
   for(size_t at=0;at<todo.size();++at)for(auto delta:std::vector<std::pair<int,int>>{{-1,0},{1,0},{0,-1},{0,1}}){auto next=todo[at];if(fullscreen)next.navigateFullscreen(delta.first,delta.second,ui.modern());else if(layout)next.navigateImmersive(delta.first,delta.second);else next.navigate(delta.first,delta.second,ui.modern());assert(next.focusRow>=0&&next.focusRow<4&&next.focusColumn>=0&&next.focusColumn<StreamingUiState::columns(next.focusRow));if(visited.insert(next.focusRow*10+next.focusColumn).second)todo.push_back(next);}
   assert(visited.size()==(fullscreen?9:15));++graphs;
  }
 }
 printf("PASS %u complete normal/fullscreen focus graphs across all appearances\n",graphs);
 // Decoder state, not inaccurate/absent search metadata, decides natural EOF.
 assert(streamNativeFinished(true,false,false,false,-1,500000));
 assert(!streamNativeFinished(true,false,true,false,-1,12000000)); // network stall
 assert(!streamNativeFinished(false,false,false,false,-1,25000000)); // no audio ever started
 assert(!streamNativeFinished(true,true,false,false,-1,12000000)); // pause
 assert(!streamNativeFinished(true,false,false,true,-1,12000000)); // decoder error
 assert(!streamNativeFinished(true,false,false,false,20000,12000000)); // seek
 assert(!streamNativeFinished(true,false,false,false,-1,499999));
 printf("PASS %u source/repeat/shuffle combinations with manual skip and natural end; playlist isolation, duplicates, edits, retries, EOF guards, source labels and decoder end policy\n",cases);
}
