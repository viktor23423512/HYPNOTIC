// Copyright (C) 2026 viktor23423512 (joomcs), HYPNOTIC contributions.
// GNU GPL version 3; author-attribution preservation under section 7(b).
// See ../ATTRIBUTION.md. Existing third-party notices and terms remain applicable.
#pragma once
#include "stream_player_state.h"
#include "player_hud.h"
#include "stream_viewport.h"
#include "stream_icons.h"
#include "stream_lyrics.h"
#include "app_keyboard.h"
template<class Scene> void drawModeChoice(Scene *s,int selection,bool ready){
 s->DrawRectangle(360,260,1200,520,Color{4,10,16});uiLabel(s,"HYPNOTIC",960,300,36,Color{0,200,230},1000,1);uiLabel(s,ready?"Choose your mode":"Loading saved preferences...",960,365,27,Color{160,180,190},1000,1);
 const char*names[]={"USB","Streaming"};const char*detail[]={"Play USB music with visualizers","Search, artwork, lyrics and visualizers"};
 for(int i=0;i<2;++i){if(ready&&i==selection)s->DrawRectangle(408,428+i*116,1104,100,Color{0,55,72});auto nameInk=uiTextInk(names[i],28),detailInk=uiTextInk(detail[i],21);int top=428+i*116+(100-nameInk.height()-10-detailInk.height())/2;uiLabel(s,names[i],uiTextCenteredX(names[i],408,1104,28),top-nameInk.top,28);uiLabel(s,detail[i],uiTextCenteredX(detail[i],408,1104,21),top+nameInk.height()+10-detailInk.top,21);}
 uiLabel(s,"\x80\x81 Choose    X Continue    Change later in Settings",960,725,21,Color{160,180,190},1100,1);
}
template<class Scene> void streamButton(Scene*s,const char*label,int x,int y,int w,bool selected,bool on=false){if(selected)s->DrawRectangle(x-5,y-5,w+10,40,Color{0,55,72});uiLabel(s,label,uiTextCenteredX(label,x-5,w+10,21),uiTextCenteredY(label,y-5,40,21),21,on?Color{0,200,230}:Color{160,180,190},w);}
template<class Scene>void streamNavigationButton(Scene*s,int kind,const char*label,int x,int y,int w,bool selected){
 const UiBox box{x-5,y-5,w+10,40};if(selected)s->DrawRectangle(box.x,box.y,box.w,box.h,Color{0,55,72});
 auto icon=[kind](auto*target,int xx,int yy,Color color){streamActionIcon(target,kind+4,xx,yy,color);};
 uiBoxIconLabel(s,label,{box.x+6,box.y,box.w-12,box.h},21,Color{160,180,190},icon,12);
}
template<class Scene>void streamGlyphInk(Scene*s,int kind,int x,int y,Color color){
 if(kind==0){for(int i=0;i<3;++i)s->DrawRectangle(x+i*15,y+10,5,5,color);}
 else if(kind==1)hudIcon(s,8,x,y,color);
 else streamActionIcon(s,2,x,y,color);
}
template<class Scene>void streamGlyph(Scene*s,int kind,int x,int y,bool selected){
 const int left=x-10,top=y-10,width=64,height=48;const Color text{160,180,190};
 if(selected)s->DrawRectangle(left,top,width,height,Color{0,55,72});
 UiInkBounds ink;streamGlyphInk(&ink,kind,0,0,text);
 streamGlyphInk(s,kind,left+(width-ink.width())/2-ink.left,top+(height-ink.height())/2-ink.top,text);
}

template<class Scene>void drawImmersiveChrome(Scene*s,const StreamingUiState&u,const char*preset){
 const Color text{160,180,190},accent{0,200,230};
 const UiBox brandBox{64,32,280,84};if(u.focusRow==0&&u.focusColumn==0)s->DrawRectangle(brandBox.x,brandBox.y,brandBox.w,brandBox.h,Color{0,55,72});
 const auto brandInk=uiTextInk("HYPNOTIC",27),streamInk=uiTextInk("STREAM",17);int brandTop=brandBox.y+(brandBox.h-brandInk.height()-8-streamInk.height())/2;
 uiLabel(s,"HYPNOTIC",uiTextCenteredX("HYPNOTIC",brandBox.x,brandBox.w,27),brandTop-brandInk.top,27,accent,brandBox.w);
 uiLabel(s,"STREAM",uiTextCenteredX("STREAM",brandBox.x,brandBox.w,17),brandTop+brandInk.height()+8-streamInk.top,17,text,brandBox.w);
 const char*names[]={"Search","Queue","Playlists","Settings"};
 for(int i=0;i<4;++i){UiBox box{64,204+i*126,132,96};if(u.focusRow==0&&u.focusColumn==i+1)s->DrawRectangle(box.x,box.y,box.w,box.h,Color{0,55,72});auto icon=[i](auto*t,int x,int y,Color c){if(i==3)hudIcon(t,8,x,y,c);else streamActionIcon(t,i+4,x,y,c);};uiStackIconLabel(s,names[i],box,17,text,icon);}
 uiBoxLabel(s,preset,{1120,52,488,36},21,text,2);streamGlyph(s,1,1706,62,u.focusRow==1&&u.focusColumn==0);streamGlyph(s,2,1802,62,u.focusRow==1&&u.focusColumn==1);

}
template<class Scene>void drawAlbumStage(Scene*s,bool fullscreen,bool hasSong=false){
 int size=fullscreen?656:552,cx=960,cy=fullscreen?540:480;
 if(!uiArtwork(s,cx-size/2,cy-size/2,size,size,0)){s->DrawRectangle(cx-size/2,cy-size/2,size,size,Color{18,35,44});uiBoxLabel(s,hasSong?"Artwork unavailable":"Select a song",{cx-size/2,cy-30,size,60},30,Color{160,180,190},1);}
}
template<class Scene>void drawStreamSearchButton(Scene*s,UiBox box,bool selected){
 s->DrawRectangle(box.x,box.y,box.w,box.h,selected?Color{0,55,72}:Color{18,35,44});auto icon=[](auto*t,int x,int y,Color c){streamActionIcon(t,4,x,y,c);};uiBoxIconLabel(s,"Search",box,20,selected?Color{0,200,230}:Color{160,180,190},icon,12);
}
template<class Scene>void drawImmersiveBrowser(Scene*s,const StreamingUiState&u,const StreamingModel&m){
 const Color text{160,180,190},accent{0,200,230};s->DrawRectangle(224,150,1024,698,Color{4,10,16});
 const char*title=u.dialog==StreamingUiState::Search?"Search":u.dialog==StreamingUiState::Queue?"Queue":u.dialog==StreamingUiState::Playlists?"Playlists":u.playlistName.c_str();uiBoxLabel(s,title,{252,174,960,45},30,accent);
 bool search=u.dialog==StreamingUiState::Search;int start=search?StreamingUiState::searchPage(u.selection)*6:std::max(0,u.selection-2),count=0;
 if(search){const char*names[]={"YouTube Music","SoundCloud","All"};for(int i=0;i<3;++i)streamProviderTab(s,i,names[i],248+i*328,238,312,40,i==u.source);uiBoxLabel(s,u.query.empty()?"\x8f Search songs or artists":u.query.c_str(),{252,290,672,36},23,text);char page[32];snprintf(page,sizeof(page),"%d / %d",StreamingUiState::searchPage(u.selection)+1,StreamingUiState::searchPages(m.tracks.size()));uiBoxLabel(s,page,{1000,174,212,45},20,text,2);drawStreamSearchButton(s,{948,286,264,44},u.searchFieldFocus);count=m.tracks.size();}
 else{std::string subtitle=u.dialog==StreamingUiState::Queue?(u.playbackSource==StreamingUiState::ManualQueue?"Playing from this queue":"Manual queue - X to play"):u.dialog==StreamingUiState::PlaylistTracks&&u.playbackSource==StreamingUiState::Playlist&&u.playbackName==u.playlistName?"Playing this playlist":"Your music";uiBoxLabel(s,subtitle.c_str(),{252,254,920,36},22,text);}
 const std::vector<StreamingTrack>*tracks=search?&m.tracks:u.dialog==StreamingUiState::Queue?&u.queue:nullptr;if(u.dialog==StreamingUiState::PlaylistTracks){auto it=u.playlists.find(u.playlistName);if(it!=u.playlists.end())tracks=&it->second;}if(tracks)count=tracks->size();
 for(int row=0;row<6&&start+row<count;++row){int y=340+row*68;const auto&t=(*tracks)[start+row];if(start+row==u.selection&&(!search||!u.searchFieldFocus))s->DrawRectangle(240,y,992,62,Color{0,55,72});streamProviderCentered(s,t.source=="sc",252,y,48,62);uiBoxLabel(s,t.title.c_str(),{316,y+3,880,29},24,text);std::string info=t.artist.empty()?"Unknown artist":t.artist;char duration[32];if(t.duration>0){snprintf(duration,sizeof(duration)," - %d:%02d",(int)t.duration/60,(int)t.duration%60);info+=duration;}uiBoxLabel(s,info.c_str(),{316,y+33,880,25},18,text);}
 if(u.dialog==StreamingUiState::Playlists){int i=0;for(auto&item:u.playlists){if(i>=start&&i<start+6){int y=340+(i-start)*68;if(i==u.selection)s->DrawRectangle(240,y,992,62,Color{0,55,72});std::string name=item.first+(u.playbackSource==StreamingUiState::Playlist&&u.playbackName==item.first?"  [playing]":"");uiBoxLabel(s,name.c_str(),{260,y,936,62},25,text);}++i;}count=u.playlists.size();}
 if(!count)uiBoxLabel(s,search?"Search songs or artists to begin":u.dialog==StreamingUiState::Queue?"Queue is empty":"No tracks or playlists yet",{252,415,936,60},24,text,1);
 uiBoxLabel(s,search?"L1 R1 Provider   \x82\x83 Page":u.dialog==StreamingUiState::Queue?"\x82\x83 Reorder   \x85 Remove   \x84 Clear":u.dialog==StreamingUiState::Playlists?"\x85 Create   \x82 Rename   \x83 Delete":"\x85 Queue   \x84 Enqueue playlist",{252,772,936,28},18,text);
 uiBoxLabel(s,search?(u.searchFieldFocus?"X Search   \x86 Back":"X Play   \x85 Queue   \x86 Back"):"X Open / Play   \x86 Back",{252,810,936,26},18,text);
}
template<class Scene> void drawStreamingHud(Scene*s,const StreamingUiState&u,const StreamingModel&m,const char*preset,const AudioOutputSettings&audio,int focus,bool autoCycle,unsigned cycleSeconds){
 const char*track=m.current.title.empty()?"NO STREAM SELECTED":m.current.title.c_str();PlayerHudData data{track,preset,(uint64_t)(std::max(0.,m.seconds)*1000),(uint64_t)(std::max(0.,m.current.duration)*1000),u.shuffle,u.repeat,focus,autoCycle,cycleSeconds,!m.playing||m.paused,audio.volume,audio.muted};data.artist=m.current.artist.c_str();data.artwork=true;data.songActions=u.focusRow==2;std::string playback=u.playbackLabel();data.playbackSource=playback.c_str();drawPlayerHud(s,data);
}

template<class Scene> void drawStreamingUi(Scene*s,const StreamingUiState&u,const StreamingModel&m,const char*preset,const AudioOutputSettings&audio,int hudFocus,bool autoCycle,unsigned cycleSeconds,bool emptyArtworkIcon=false,uint64_t now=0,bool fullscreenControlsVisible=false){
 if(u.keyboard.open){drawAppKeyboard(s,u.keyboard,u.keyboardPurpose==1?"New playlist":u.keyboardPurpose==2?"Rename playlist":"Search music",u.keyboardPurpose==0);return;}
 const Color text{160,180,190},accent{0,200,230};bool cover=m.extras&&!m.extras->cover.empty();bool expanded=u.fullscreen||u.artFullscreen;bool immersive=currentUiSettings().layout==1;
 if(immersive&&!expanded)drawImmersiveChrome(s,u,preset);
 if(!expanded&&!immersive){
  s->DrawRectangle(48,22,1824,100,Color{4,10,16});if(u.focusRow==0&&u.focusColumn==0)s->DrawRectangle(68,32,330,76,Color{0,55,72});
  const char*subtitle=u.focusRow==0&&u.focusColumn==0?"X USB":"STREAM";auto brand=uiTextInk("HYPNOTIC",29),sub=uiTextInk(subtitle,16);int brandTop=32+(76-brand.height()-10-sub.height())/2;
  uiLabel(s,"HYPNOTIC",uiTextCenteredX("HYPNOTIC",68,330,29),brandTop-brand.top,29,Color{0,200,230},300);uiLabel(s,subtitle,uiTextCenteredX(subtitle,68,330,16),brandTop+brand.height()+10-sub.top,16,text,260);
  const char*nav[]={"Search","Queue","Playlists","\x87 Settings"};const int nx[]={790,1040,1290,1570};for(int i=0;i<4;++i){bool selected=u.focusRow==0&&u.focusColumn==i+1;if(i<3)streamNavigationButton(s,i,nav[i],nx[i],57,205,selected);else streamButton(s,nav[i],nx[i],57,260,selected);}
  if(u.panelMode!=3&&!cover&&(!m.current.id.empty()||!emptyArtworkIcon)){s->DrawRectangle(80,170,448,448,Color{18,35,44});uiLabel(s,m.current.id.empty()?"Select a song":"Artwork unavailable",304,370,24,text,410,1);}
  if(!m.current.id.empty())uiLabel(s,m.current.source=="sc"?"SOUNDCLOUD":"YOUTUBE MUSIC",80,650,17,text,440);
  uiLabel(s,m.current.title.empty()?"Choose music to stream":m.current.title.c_str(),80,686,28,text,410);uiLabel(s,m.current.artist.c_str(),80,734,21,text,440);streamGlyph(s,0,543,695,u.focusRow==2&&u.focusColumn==0);
 }
 if(!u.artFullscreen){
  auto fitted=streamVisualizerViewport(u.fullscreen);int x=u.fullscreen?72:fitted.x,w=u.fullscreen?1776:fitted.w;
  bool chrome=!u.fullscreen||hudFocus>=0||fullscreenControlsVisible;if(chrome&&(!immersive||u.fullscreen)){s->DrawRectangle(x+w-176,170,176,66,Color{4,10,16});
   streamGlyph(s,1,x+w-155,192,u.focusRow==1&&u.focusColumn==0);streamGlyph(s,2,x+w-72,192,u.focusRow==1&&u.focusColumn==1);
  }
  const auto lyricsPane=streamVisualizerViewport(u.fullscreen);
  if(u.panelMode==3)drawAlbumStage(s,u.fullscreen,!m.current.id.empty());
  else if(u.panelMode!=1){auto e=m.extras;
   if(e&&!e->lyrics.empty())drawStreamLyrics(s,u,m,now,hudFocus>=0||fullscreenControlsVisible);
  }

 }
 if(!expanded||hudFocus>=0||fullscreenControlsVisible)drawStreamingHud(s,u,m,preset,audio,hudFocus,autoCycle,cycleSeconds);
 if(!expanded){const bool failed=m.status.find("failed")!=std::string::npos||m.status.find("Failed")!=std::string::npos;const char*status=!u.notice.empty()?u.notice.c_str():failed?"Could not connect. Try Search again.":m.busy?"Loading...":"";if(*status)uiLabel(s,status,960,133,18,text,1720,1);}
 if(u.dialog==StreamingUiState::SongActions){
  const UiBox panel{245,400,432,184};s->DrawRectangle(panel.x,panel.y,panel.w,panel.h,Color{4,10,16});
  uiBoxLabel(s,"Song actions",{261,416,400,36},27,accent,1);const char*items[]={"Add to queue","Save to playlist"};
  for(int i=0;i<2;++i){UiBox row{261,464+i*56,400,48};if(u.selection==i)s->DrawRectangle(row.x,row.y,row.w,row.h,Color{0,55,72});
   auto draw=[i](auto*target,int x,int y,Color color){streamActionIcon(target,i,x,y,color);};uiBoxIconLabel(s,items[i],{row.x+16,row.y,row.w-32,row.h},21,u.selection==i?accent:text,draw);
  }
 }
 else if(u.dialog==StreamingUiState::DisplayOptions){
  s->DrawRectangle(1120,212,704,560,Color{4,10,16});uiLabel(s,"Display options",1160,236,28,accent,610);
  const char*labels[]={"View","Lyrics alignment","Visualizer intensity","Lyrics brightness","Preset","Edit visualizer"};
  const char*views[]={"Lyrics","Visualizer","Both","Album cover"};const char*alignments[]={"Left","Centre","Right"};
  for(int i=0;i<6;++i){int top=282+i*64;const int height=52;if(u.selection==i)s->DrawRectangle(1144,top,656,height,Color{0,55,72});
   uiLabel(s,labels[i],1160,uiTextCenteredY(labels[i],top,height,21),21,text,330);
   char number[24];snprintf(number,sizeof(number),"%d%%",i==2?u.visualOpacity:u.lyricsOpacity);
   const char*value=i==0?views[UiSettings::bound(u.panelMode,0,3)]:i==1?alignments[UiSettings::bound(u.lyricAlignment,0,2)]:i==4?preset:i==5?"X Open":number;
   uiLabel(s,value,1778,uiTextCenteredY(value,top,height,21),21,i<2?accent:text,i==4?420:240,2);
   if(i==2||i==3){int v=i==2?u.visualOpacity:u.lyricsOpacity;s->DrawRectangle(1160,top+47,610,3,Color{20,35,44});if(v>0)s->DrawRectangle(1160,top+47,v*610/100,3,accent);}
  }
  uiLabel(s,"\x80\x81 Select  \x82\x83 Adjust  X Open  \x86 Back",1160,660,18,text,610);
  if(m.extras&&!m.extras->synced)uiLabel(s,"Estimated lyric timing",1160,694,17,text,610);
 }
 else if(immersive&&(u.dialog==StreamingUiState::Search||u.dialog==StreamingUiState::Queue||u.dialog==StreamingUiState::Playlists||u.dialog==StreamingUiState::PlaylistTracks))drawImmersiveBrowser(s,u,m);
 else if(u.dialog!=StreamingUiState::None){
  s->DrawRectangle(170,180,1580,600,Color{4,10,16});const char*heading=u.dialog==StreamingUiState::Search?"Search":u.dialog==StreamingUiState::Queue?"Queue":u.dialog==StreamingUiState::Playlists?"Local playlists":u.dialog==StreamingUiState::PlaylistTracks?u.playlistName.c_str():u.dialog==StreamingUiState::Accounts?"Provider accounts":"Artwork";
  uiLabel(s,heading,210,210,30,accent,1400);
  if(u.dialog==StreamingUiState::Search){const char*source[]={"YouTube Music","SoundCloud","All"};for(int i=0;i<3;++i)streamProviderTab(s,i,source[i],202+i*440,254,420,40,i==u.source);uiLabel(s,u.query.empty()?"\x8f Search songs or artists":u.query.c_str(),210,305,24,text,1060);drawStreamSearchButton(s,{1320,299,220,40},u.searchFieldFocus);char page[48];snprintf(page,sizeof(page),"%d / %d",StreamingUiState::searchPage(u.selection)+1,StreamingUiState::searchPages(m.tracks.size()));uiLabel(s,page,1695,305,21,text,250,2);uiLabel(s,"Title",280,346,18,text,800);uiLabel(s,"Artist / duration",1180,346,18,text,500);int start=StreamingUiState::searchPage(u.selection)*6;for(int i=0;i<6&&start+i<(int)m.tracks.size();++i){auto&t=m.tracks[start+i];int y=382+i*54;if(start+i==u.selection&&!u.searchFieldFocus)s->DrawRectangle(196,y,1528,46,Color{0,55,72});streamProviderCentered(s,t.source=="sc",212,y,48,46);uiBoxLabel(s,t.title.c_str(),{280,y,860,46},24,text);std::string detail=t.artist.empty()?"Unknown artist":t.artist;char duration[32];if(t.duration>0){snprintf(duration,sizeof(duration)," - %d:%02d",(int)t.duration/60,(int)t.duration%60);detail+=duration;}uiBoxLabel(s,detail.c_str(),{1180,y,510,46},21,text);}uiLabel(s,u.searchFieldFocus?"L1 R1 Provider  \x82\x83 Page  X Search  \x86 Back":"L1 R1 Provider  \x82\x83 Page  X Play  \x85 Queue  \x86 Back",210,737,19,text,1500);}

  else if(u.dialog==StreamingUiState::Queue){int start=std::max(0,u.selection-3);for(int i=0;i<7&&start+i<(int)u.queue.size();++i){int y=282+i*55;auto&t=u.queue[start+i];if(start+i==u.selection)s->DrawRectangle(196,y,1528,46,Color{0,55,72});streamProviderCentered(s,t.source=="sc",212,y,48,46);uiBoxLabel(s,t.title.c_str(),{280,y,860,46},24,text);std::string detail=t.artist.empty()?"Unknown artist":t.artist;char duration[32];if(t.duration>0){snprintf(duration,sizeof(duration)," - %d:%02d",(int)t.duration/60,(int)t.duration%60);detail+=duration;}uiBoxLabel(s,detail.c_str(),{1180,y,510,46},21,text);}if(u.queue.empty())uiLabel(s,"Queue is empty. Add songs from Search.",210,360,27,text,1450);uiLabel(s,"X Play  \x82\x83 Reorder  \x85 Remove  \x84 Clear  \x86 Back",210,737,20,text,1500);}
  else if(u.dialog==StreamingUiState::Playlists){int index=0,start=std::max(0,u.selection-3);for(auto&p:u.playlists){if(index>=start&&index<start+7){int y=282+(index-start)*55;if(index==u.selection)s->DrawRectangle(196,y,1528,46,Color{0,55,72});std::string name=p.first+(u.playbackSource==StreamingUiState::Playlist&&u.playbackName==p.first?"  [playing]":"");uiBoxLabel(s,name.c_str(),{218,y,1400,46},24,text);}++index;}if(u.playlists.empty())uiLabel(s,"No local playlists yet. Press Square to create one.",210,360,26,text,1450);uiLabel(s,"X Open  \x85 Create  \x84 Accounts  \x82 Rename  \x83 Delete  \x86 Back",210,737,20,text,1500);}
  else if(u.dialog==StreamingUiState::PlaylistTracks){auto it=u.playlists.find(u.playlistName);if(it!=u.playlists.end()){int start=std::max(0,u.selection-3);for(int i=0;i<7&&start+i<(int)it->second.size();++i){int y=282+i*55;if(start+i==u.selection)s->DrawRectangle(196,y,1528,46,Color{0,55,72});auto&t=it->second[start+i];streamProviderCentered(s,t.source=="sc",212,y,48,46);uiBoxLabel(s,t.title.c_str(),{280,y,860,46},24,text);std::string detail=t.artist.empty()?"Unknown artist":t.artist;char duration[32];if(t.duration>0){snprintf(duration,sizeof(duration)," - %d:%02d",(int)t.duration/60,(int)t.duration%60);detail+=duration;}uiBoxLabel(s,detail.c_str(),{1180,y,510,46},21,text);}}uiLabel(s,"X Play  \x85 Add to queue  \x84 Enqueue playlist  \x86 Back",210,737,20,text,1500);}
  else if(u.dialog==StreamingUiState::Accounts){uiLabel(s,"YouTube Music: not connected",210,305,27,text,1400);uiLabel(s,"SoundCloud: not connected",210,365,27,text,1400);uiLabel(s,"Provider sign-in and remote playlists are not available yet.",210,460,24,text,1400);uiLabel(s,"Local mixed-source playlists work without an account.",210,515,24,text,1400);}
  else{uiLabel(s,"Static album artwork is supported.",210,320,28,text,1400);uiLabel(s,"Motion video previews are not implemented in the native PS4 player.",210,410,24,text,1400);uiLabel(s,"X Expand artwork   \x86 Back",210,737,20,text,1400);}
 }
 if(u.confirm){s->DrawRectangle(480,360,960,250,Color{4,10,16});uiLabel(s,u.confirm==1?"Clear the queue?":u.confirm==2?"Delete this local playlist?":"Switch playback to USB?",960,405,30,accent,880,1);uiLabel(s,u.confirm==3?"X Switch to USB    \x86 Cancel":"X Confirm    \x86 Cancel",960,522,24,text,850,1);}
 if(u.opacityEditing)uiLabel(s,"\x80\x81 Adjust opacity    X / \x86 Done",960,785,19,accent,1400,1);

}
