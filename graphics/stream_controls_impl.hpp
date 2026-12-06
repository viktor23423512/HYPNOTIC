#include "builtin_settings_model.h"
static StreamingUiState streamingUi;
static void streamSubmitText(const std::string&text){auto &u=streamingUi;auto notice=[&](const char*message){u.notice=message;};if(u.keyboardPurpose==1){if(!u.createPlaylist(text))notice("Playlist could not be created.");}else if(u.keyboardPurpose==2){auto it=u.playlists.find(u.playlistName);if(it!=u.playlists.end()&&!text.empty()&&!u.playlists.count(text)){u.renamePlaylist(u.playlistName,text);u.playlists[text]=std::move(it->second);u.playlists.erase(it);u.playlistName=text;if(!u.saveLibrary())notice("Playlist could not be saved.");}else notice("Choose a different playlist name.");}else{u.query=text;u.dialog=StreamingUiState::Search;u.selection=0;u.searchFieldFocus=false;u.searchPending=!u.query.empty();if(u.searchPending&&streamBackendSearch(u.query,u.source))u.searchPending=false;u.notice.clear();}}

static void streamOpenSettings(VisualizerState &state){state.appSettingsOpen=true;state.appIconOpen=false;state.appCreditsOpen=state.appEqOpen=state.appMicTestOpen=false;state.settingsReturnMusic=state.settingsReturnVisualizers=false;state.menuOpen=state.visualizerMenuOpen=false;streamingUi.dialog=StreamingUiState::None;}
static void updateStreamingControls(int pad,VisualizerState &state,uint32_t &previous){
 auto &u=streamingUi;OrbisPadData data{};if(pad<0||scePadReadState(pad,&data)<0||!data.connected){previous=0;return;}const auto now=sceKernelGetProcessTime();uint32_t pressed=data.buttons&~previous;
 // Shared dialogs continue using the original handlers, including EQ and HUD popovers.
 if(state.appSettingsOpen||state.visualizerMenuOpen||state.builtinSettingsOpen||state.matrixSettingsOpen||state.volumeOpen||presetCycle.menuOpen||musicSearch.open){updateControls(pad,state,previous);if(state.menuOpen){state.menuOpen=false;u.dialog=StreamingUiState::Search;u.keyboardPurpose=0;u.keyboard.start(u.query.c_str());}return;}
 previous=data.buttons;static MenuRepeat repeat;const uint32_t dirs=ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT|ORBIS_PAD_BUTTON_UP|ORBIS_PAD_BUTTON_DOWN;uint32_t nav=pressed|repeat.update(data.buttons,dirs,ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT,now,20+(int)u.dialog);
 // A fresh direction supersedes held repeats; resolve diagonal presses once.
 uint32_t direction=(pressed&dirs)?pressed&dirs:nav&dirs,oneDirection=0;
 for(uint32_t bit:{(uint32_t)ORBIS_PAD_BUTTON_LEFT,(uint32_t)ORBIS_PAD_BUTTON_RIGHT,(uint32_t)ORBIS_PAD_BUTTON_UP,(uint32_t)ORBIS_PAD_BUTTON_DOWN})if(direction&bit){oneDirection=bit;break;}
 nav=(nav&~dirs)|oneDirection;if(pressed||data.analogButtons.l2>24||data.analogButtons.r2>24)state.hud.reveal(now);
 if(u.searchPending&&streamBackendSearch(u.query,u.source)){u.searchPending=false;u.notice.clear();}
 auto m=streamBackendSnapshot();auto notice=[&](const char*text){u.notice=text;};auto open=[&](StreamingUiState::Dialog d){u.dialog=d;u.selection=0;u.notice.clear();};
 if(u.confirm){if(pressed&ORBIS_PAD_BUTTON_CIRCLE)u.confirm=0;else if(pressed&ORBIS_PAD_BUTTON_CROSS){if(u.confirm==1){u.clearQueue();}else if(u.confirm==2){u.playlists.erase(u.playlistName);u.saveLibrary();u.selection=0;}else if(u.confirm==3){visualizerLibrary.appearance.playbackMode=0;visualizerLibrary.touch(now);}u.confirm=0;}return;}
 if(pressed&ORBIS_PAD_BUTTON_OPTIONS){streamOpenSettings(state);return;}
 if(u.opacityEditing){if(nav&ORBIS_PAD_BUTTON_UP)(u.opacityEditing==1?u.visualOpacity:u.lyricsOpacity)=UiSettings::bound((u.opacityEditing==1?u.visualOpacity:u.lyricsOpacity)+5,0,100);if(nav&ORBIS_PAD_BUTTON_DOWN)(u.opacityEditing==1?u.visualOpacity:u.lyricsOpacity)=UiSettings::bound((u.opacityEditing==1?u.visualOpacity:u.lyricsOpacity)-5,0,100);if(pressed&(ORBIS_PAD_BUTTON_CIRCLE|ORBIS_PAD_BUTTON_CROSS)){u.opacityEditing=0;u.saveLibrary();}return;}
 if(u.keyboard.open)return; // The system keyboard owns input until completion.

 if(u.dialog!=StreamingUiState::None){
  if(pressed&ORBIS_PAD_BUTTON_CIRCLE){u.dialog=u.dialog==StreamingUiState::PlaylistTracks||u.dialog==StreamingUiState::Accounts?StreamingUiState::Playlists:StreamingUiState::None;u.pendingSave=false;u.selection=0;return;}
  if(u.dialog==StreamingUiState::SongActions){if(nav&ORBIS_PAD_BUTTON_UP)u.selection=(u.selection+1)%2;if(nav&ORBIS_PAD_BUTTON_DOWN)u.selection=(u.selection+1)%2;if(pressed&ORBIS_PAD_BUTTON_CROSS){if(u.selection==0){notice(u.add(m.current)?"Added to queue.":"Select a song first, or clear the queue.");u.dialog=StreamingUiState::None;}else if(u.selection==1){u.pendingSave=true;open(StreamingUiState::Playlists);}}return;}
  if(u.dialog==StreamingUiState::DisplayOptions){
   if(nav&ORBIS_PAD_BUTTON_UP)u.selection=(u.selection+5)%6;if(nav&ORBIS_PAD_BUTTON_DOWN)u.selection=(u.selection+1)%6;
   int direction=(nav&ORBIS_PAD_BUTTON_RIGHT?1:0)-(nav&ORBIS_PAD_BUTTON_LEFT?1:0);
   if((pressed&ORBIS_PAD_BUTTON_CROSS)&&u.selection==4){state.visualizerMenuOpen=true;visualizerLibrary.rebuild();return;}
   if((pressed&ORBIS_PAD_BUTTON_CROSS)&&u.selection==5){
    if(state.preset==4){state.matrixSettingsOpen=true;state.matrixSettingsReturn=false;u.dialog=StreamingUiState::None;}
    else if(builtinSettingsAvailable(state.preset)){state.builtinSettingsOpen=true;state.builtinSettingsPreset=state.preset;state.builtinSettingsRow=0;state.builtinSettingsReturn=false;u.dialog=StreamingUiState::None;}
    else notice("This preset has no edit menu. Choose a configurable built-in preset.");
    return;
   }
   if((pressed&ORBIS_PAD_BUTTON_CROSS)&&u.selection<2)direction=1;
   if(direction){if(u.selection==0){u.panelMode=(u.panelMode+direction+4)%4;u.manualLyrics=false;}
    else if(u.selection==1)u.lyricAlignment=(u.lyricAlignment+direction+3)%3;
    else if(u.selection<4){int&value=u.selection==2?u.visualOpacity:u.lyricsOpacity;value=UiSettings::bound(value+direction*5,0,100);}
    u.saveLibrary();}
   return;
  }
  int count=u.dialog==StreamingUiState::Search?(int)m.tracks.size():u.dialog==StreamingUiState::Queue?(int)u.queue.size():u.dialog==StreamingUiState::Playlists?(int)u.playlists.size():u.dialog==StreamingUiState::PlaylistTracks?(int)u.playlists[u.playlistName].size():0;
  if(u.dialog==StreamingUiState::Search){if(!count)u.searchFieldFocus=true;if(nav&ORBIS_PAD_BUTTON_UP){if(u.selection==0)u.searchFieldFocus=true;else if(!u.searchFieldFocus)--u.selection;}if(nav&ORBIS_PAD_BUTTON_DOWN){if(u.searchFieldFocus&&count){u.searchFieldFocus=false;u.selection=0;}else if(!u.searchFieldFocus)u.selection=std::min(std::max(0,count-1),u.selection+1);}}
  else{if(nav&ORBIS_PAD_BUTTON_UP)u.selection=std::max(0,u.selection-1);if(nav&ORBIS_PAD_BUTTON_DOWN)u.selection=std::min(std::max(0,count-1),u.selection+1);}
  if(u.dialog==StreamingUiState::Search){if(pressed&(ORBIS_PAD_BUTTON_L1|ORBIS_PAD_BUTTON_R1)){u.source=(u.source+(pressed&ORBIS_PAD_BUTTON_L1?2:1))%3;u.selection=0;u.searchPending=!u.query.empty();if(u.searchPending&&streamBackendSearch(u.query,u.source))u.searchPending=false;u.notice.clear();}if(nav&ORBIS_PAD_BUTTON_LEFT)u.pageSearch(-1,count);if(nav&ORBIS_PAD_BUTTON_RIGHT)u.pageSearch(1,count);if(u.searchFieldFocus&&(pressed&ORBIS_PAD_BUTTON_CROSS)){u.keyboardPurpose=0;u.keyboard.start(u.query.c_str());return;}if(!u.searchFieldFocus&&u.selection>=0&&u.selection<count){if(pressed&ORBIS_PAD_BUTTON_SQUARE){if(!u.add(m.tracks[u.selection]))notice("Queue is full.");else notice("Added to queue.");}if(pressed&ORBIS_PAD_BUTTON_CROSS){if(u.playSearch(m.tracks,u.selection))u.dialog=StreamingUiState::None;}}}
  else if(u.dialog==StreamingUiState::Queue){if(nav&ORBIS_PAD_BUTTON_LEFT)u.moveQueue(-1);if(nav&ORBIS_PAD_BUTTON_RIGHT)u.moveQueue(1);if(pressed&ORBIS_PAD_BUTTON_SQUARE)u.removeQueue(u.selection);if(pressed&ORBIS_PAD_BUTTON_TRIANGLE)u.confirm=1;if((pressed&ORBIS_PAD_BUTTON_CROSS)&&u.selection<count){if(u.playQueue(u.selection))u.dialog=StreamingUiState::None;}}
  else if(u.dialog==StreamingUiState::Playlists){if(pressed&ORBIS_PAD_BUTTON_SQUARE){u.keyboardPurpose=1;u.keyboard.start("");}if(pressed&ORBIS_PAD_BUTTON_TRIANGLE)open(StreamingUiState::Accounts);if(u.selection<count){auto it=u.playlists.begin();std::advance(it,u.selection);if(pressed&ORBIS_PAD_BUTTON_CROSS){if(u.pendingSave){if(!m.current.id.empty()&&it->second.size()<1024){it->second.push_back(m.current);if(u.saveLibrary()){u.pendingSave=false;u.dialog=StreamingUiState::None;}else notice("Playlist could not be saved.");}}else{u.playlistName=it->first;u.selection=0;u.dialog=StreamingUiState::PlaylistTracks;}}if(pressed&ORBIS_PAD_BUTTON_LEFT){u.playlistName=it->first;u.keyboardPurpose=2;u.keyboard.start(it->first.c_str());}if(pressed&ORBIS_PAD_BUTTON_RIGHT){u.playlistName=it->first;u.confirm=2;}}}
  else if(u.dialog==StreamingUiState::PlaylistTracks){auto &list=u.playlists[u.playlistName];if((pressed&ORBIS_PAD_BUTTON_CROSS)&&u.selection<count){if(u.playPlaylist(u.playlistName,u.selection))u.dialog=StreamingUiState::None;}if((pressed&ORBIS_PAD_BUTTON_SQUARE)&&u.selection<count){u.add(list[u.selection]);notice("Added to queue.");}if(pressed&ORBIS_PAD_BUTTON_TRIANGLE){for(auto&t:list)u.add(t);notice("Playlist added to queue.");}}
  else if(u.dialog==StreamingUiState::Artwork&&(pressed&ORBIS_PAD_BUTTON_CROSS)){u.artFullscreen=true;u.dialog=StreamingUiState::None;}
  return;
 }
 if(pressed&ORBIS_PAD_BUTTON_CIRCLE){u.fullscreen=u.artFullscreen=false;return;}
 if(pressed&(ORBIS_PAD_BUTTON_TOUCH_PAD|ORBIS_PAD_BUTTON_SQUARE)){u.dialog=StreamingUiState::Search;u.notice.clear();u.keyboardPurpose=0;u.selection=std::max(0,std::min(u.selection,std::max(0,(int)m.tracks.size()-1)));u.searchFieldFocus=m.tracks.empty();return;}
 if(pressed&ORBIS_PAD_BUTTON_TRIANGLE){open(StreamingUiState::Queue);return;}
 if(pressed&ORBIS_PAD_BUTTON_R3){open(StreamingUiState::DisplayOptions);return;}
 if(pressed&ORBIS_PAD_BUTTON_L3){state.hud.toggle(now);return;}
 if(pressed&(ORBIS_PAD_BUTTON_L1|ORBIS_PAD_BUTTON_R1)){cycleVisualizer(state,pressed&ORBIS_PAD_BUTTON_L1?-1:1);return;}
 static TriggerScrub scrub;static uint64_t last=0;int64_t ms=scrub.updateMs(data.analogButtons.l2,data.analogButtons.r2,last?now-last:0);last=now;u.scrubMs+=ms;if(u.scrubMs>=1000||u.scrubMs<=-1000){int delta=u.scrubMs/1000;if(streamBackendSeek(delta))u.scrubMs-=delta*1000;}
 if(u.fullscreen){
  const bool modern=currentUiSettings().modern();
  if(nav&ORBIS_PAD_BUTTON_LEFT)u.navigateFullscreen(-1,0,modern);if(nav&ORBIS_PAD_BUTTON_RIGHT)u.navigateFullscreen(1,0,modern);
  if((nav&ORBIS_PAD_BUTTON_UP)&&!u.navigateFullscreen(0,-1,modern))u.scrollLyrics(-1,m,now);
  if((nav&ORBIS_PAD_BUTTON_DOWN)&&!u.navigateFullscreen(0,1,modern))u.scrollLyrics(1,m,now);
 }else if(currentUiSettings().layout==1&&!u.artFullscreen){
  if(nav&ORBIS_PAD_BUTTON_LEFT)u.navigateImmersive(-1,0);if(nav&ORBIS_PAD_BUTTON_RIGHT)u.navigateImmersive(1,0);if(nav&ORBIS_PAD_BUTTON_UP)u.navigateImmersive(0,-1);if(nav&ORBIS_PAD_BUTTON_DOWN)u.navigateImmersive(0,1);
 }else{
  if(u.artFullscreen){u.focusRow=3;if(nav&ORBIS_PAD_BUTTON_UP)u.scrollLyrics(-1,m,now);if(nav&ORBIS_PAD_BUTTON_DOWN)u.scrollLyrics(1,m,now);}
  if(nav&ORBIS_PAD_BUTTON_LEFT){if(u.artFullscreen)u.navigateFullscreen(-1,0,currentUiSettings().modern());else u.navigate(-1,0,currentUiSettings().modern());}if(nav&ORBIS_PAD_BUTTON_RIGHT){if(u.artFullscreen)u.navigateFullscreen(1,0,currentUiSettings().modern());else u.navigate(1,0,currentUiSettings().modern());}if(!u.artFullscreen){if(nav&ORBIS_PAD_BUTTON_UP)u.navigate(0,-1,currentUiSettings().modern());if(nav&ORBIS_PAD_BUTTON_DOWN)u.navigate(0,1,currentUiSettings().modern());}
 }
 if(!(pressed&ORBIS_PAD_BUTTON_CROSS))return;
 if(u.focusRow==0){switch(u.focusColumn){case 0:u.confirm=3;break;case 1:open(StreamingUiState::Search);u.keyboardPurpose=0;u.keyboard.start(u.query.c_str());break;case 2:open(StreamingUiState::Queue);break;case 3:open(StreamingUiState::Playlists);break;case 4:streamOpenSettings(state);break;}}
 else if(u.focusRow==1){if(u.focusColumn==0)open(StreamingUiState::DisplayOptions);else{u.fullscreen=!u.fullscreen;u.artFullscreen=false;u.manualLyrics=false;u.lyricManualUntil=0;if(u.fullscreen){u.focusRow=3;u.focusColumn=3;}}}
 else if(u.focusRow==2)open(StreamingUiState::SongActions);
 else switch(u.focusColumn){case 0:u.shuffle=!u.shuffle;u.saveLibrary();break;case 1:u.setRepeat((u.repeat+1)%3);u.saveLibrary();break;case 2:u.step(-1);break;case 3:if(m.playing)streamBackendPause();else if(u.replay()){}else open(StreamingUiState::Search);break;case 4:u.step(1);break;case 5:presetCycle.begin();break;case 6:state.volumeOpen=true;break;}
}
