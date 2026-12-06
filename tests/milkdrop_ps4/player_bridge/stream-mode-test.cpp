#include <cassert>
#ifdef _WIN32
#include <windows.h>
#endif
#include <cstdio>
#include <cstring>
#include <cmath>
#include <vector>
struct Color{unsigned char r,g,b;};static bool preview=false,hudOnly=false;static unsigned long draws=0;
struct Scene{bool DrawUiArtwork(int x,int y,int w,int h){DrawRectangle(x,y,w,h,Color{1,2,3});return true;}void DrawRectangle(int x,int y,int w,int h,Color c){assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=1920&&y+h<=1080);if(hudOnly)assert(y>=800);++draws;if(preview)printf("%d,%d,%d,%d,%d,%d,%d\n",x,y,w,h,c.r,c.g,c.b);}};
#include "streaming_ui.h"
#include "visualizer_library.h"
#include "app_settings_model.h"
#include "settings_menu.h"
static StreamingTrack played;static unsigned plays=0;bool streamBackendPlayTrack(const StreamingTrack&t){played=t;++plays;return true;}
int main(int argc,char**argv){
#ifdef _WIN32
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);
#endif
 UiSettings ui;activeUiSettings=&ui;StreamingUiState u;StreamingModel m;StreamingTrack first;first.source="yt";first.id="fixture-one";first.title="First light";first.artist="Interface test fixture";first.duration=200;StreamingTrack second=first;second.source="sc";second.id="fixture-two";second.title="Second light";
 m.current=first;m.tracks={first,second};m.playing=true;m.seconds=5;auto extras=std::make_shared<StreamingExtras>();extras->id="yt:fixture-one";extras->synced=true;extras->lyricsStatus="Synthetic timing fixture";extras->lyrics={{"A first line",0,3},{"Another line",4,7},{"A final line",9,12}};m.extras=extras;
 if(argc>1&&!strcmp(argv[1],"lyrics")){preview=true;ui.style=argc>2?atoi(argv[2]):0;ui.font=4;u.fullscreen=true;u.panelMode=2;extras->lyrics={{u8"\u00c1rv\u00edzt\u0171r\u0151 t\u00fck\u00f6rf\u00far\u00f3g\u00e9p",0,3},{u8"\u00c9kezetek: \u00e1 \u00e9 \u00ed \u00f3 \u00f6 \u0151 \u00fa \u00fc \u0171",4,7},{u8"K\u00f6z\u00e9pre igaz\u00edtott dalsz\u00f6veg",9,12}};m.seconds=5;Scene raw;ThemedScene<Scene>s(&raw);drawStreamingUi(&s,u,m,"Horizon",ui.audio,-1,false,30);return 0;}
 if(argc>1&&!strcmp(argv[1],"settings")){preview=true;ui.style=argc>2?atoi(argv[2]):1;ui.font=ui.style?4:0;ui.theme=3;Scene raw;ThemedScene<Scene>s(&raw);drawStreamingHud(&s,u,m,"Waveform",ui.audio,-1,false,30);drawAppSettings(&s,ui,0,true,false,2,argc>3?atoi(argv[3]):0);return 0;}
 if(argc>1&&!strcmp(argv[1],"render")){preview=true;ui.style=argc>2?atoi(argv[2]):1;ui.font=ui.style?3:0;if(argc>3)u.dialog=(StreamingUiState::Dialog)atoi(argv[3]);if(argc>5){u.focusRow=atoi(argv[4]);u.focusColumn=atoi(argv[5]);}if(argc>6)ui.font=atoi(argv[6]);if(argc>7)ui.theme=atoi(argv[7]);if(argc>8)ui.layout=atoi(argv[8]);if(argc>9)u.panelMode=atoi(argv[9]);if(argc>10&&atoi(argv[10]))u.keyboard.start("Search music");if(argc>11)ui.gradients[ui.style]=atoi(argv[11])!=0;Scene raw;drawUiAmbientBackground(&raw);ThemedScene<Scene>s(&raw);drawStreamingUi(&s,u,m,"Wormhole",ui.audio,3,false,30);return 0;}
 // Fullscreen toolbar visibility is independent of playback-row focus.
 if(argc>1&&!strcmp(argv[1],"fullscreen-controls")){preview=true;ui.style=argc>2?atoi(argv[2]):0;ui.font=ui.style?3:2;u.fullscreen=true;u.focusRow=1;u.focusColumn=0;Scene raw;ThemedScene<Scene>s(&raw);drawStreamingUi(&s,u,m,"Horizon",ui.audio,-1,false,30,false,10000000,true);return 0;}
 // Search pages and an search playback snapshot retain order, artist and provider.
 StreamingUiState search;std::vector<StreamingTrack> results(14,first);for(int i=0;i<14;++i)results[i].id="result-"+std::to_string(i);
 assert(search.playSearch(results,4)&&search.playbackIndex==4&&search.playbackTracks.size()==14&&search.queue.empty());assert(search.step(1)&&played.id=="result-5");assert(search.step(-1)&&played.id=="result-4");
 search.selection=2;search.pageSearch(1,14);assert(search.selection==8);search.pageSearch(1,14);assert(search.selection==13);search.pageSearch(1,14);assert(search.selection==13);search.pageSearch(-1,14);assert(search.selection==7);assert(search.searchPages(0)==1&&search.searchPages(14)==3);
 // UTF-8 accents remain one glyph, and native fullscreen sizes are available.
 ui.font=4;assert(uiTextWidth(u8"\u0151",1024,4,44)==uiGlyphAdvance(0x151,4,44));assert(uiFontSizes[uiFontIndex(4,52)%uiFontSizeCount]==52);assert(uiFontOffsets[uiFontIndex(4,44)][uiGlyphSlot(0x151)+1]>uiFontOffsets[uiFontIndex(4,44)][uiGlyphSlot(0x151)]);
 // Aspect fit keeps a circle circular and fullscreen addresses every pixel.
 ui.layout=0;auto pane=streamVisualizerViewport(false),full=streamVisualizerViewport(true);assert(pane.w*9==pane.h*16&&pane.x>=640&&pane.y>=170&&pane.x+pane.w<=1848&&pane.y+pane.h<=766);assert(full.x==0&&full.y==0&&full.w==1920&&full.h==1080);
 for(bool modern:{false,true}){for(int row=0;row<4;++row)for(int col=0;col<StreamingUiState::columns(row);++col){StreamingUiState n;n.focusRow=row;n.focusColumn=col;n.navigate(-1,0,modern);assert(n.focusRow==row&&n.focusColumn==std::max(0,col-1));n.navigate(1,0,modern);assert(n.focusRow==row);}
  StreamingUiState n;n.focusRow=0;n.focusColumn=4;n.navigate(0,1,modern);assert(n.focusRow==1&&n.focusColumn==1);n.navigate(0,1,modern);assert(n.focusRow==2&&n.focusColumn==0);n.navigate(0,1,modern);assert(n.focusRow==3&&n.focusColumn==5);n.navigate(0,-1,modern);n.navigate(0,-1,modern);assert(n.focusRow==1&&n.focusColumn==1);
 }
 assert(u.activeLyric(m)==1);m.seconds=3.5;assert(u.activeLyric(m)==-1);m.seconds=12;assert(u.activeLyric(m)==-1);m.seconds=5;
 assert(u.add(first)&&u.add(second));assert(u.playQueue(0));u.repeat=2;assert(u.step(1,true)&&played.id==first.id);u.repeat=0;assert(u.step(1)&&played.id==second.id);unsigned count=plays;assert(u.step(1,true)&&plays==count+1&&played.id==first.id);u.repeat=1;assert(u.step(1,true)&&played.id==first.id);
 u.selection=0;u.moveQueue(1);assert(u.queueIndex==1&&u.queue[1].id==first.id);u.removeQueue(0);assert(u.queueIndex==0);u.queue.assign(1024,first);count=plays;assert(u.play(second)&&plays==count+1&&u.queue.size()==1024);u.queue={first,second};
 const char *path="tests/milkdrop_ps4/player_bridge/stream-library-fixture.json";remove(path);u.libraryPath=path;u.playlists["Mixed <name> / safe"]={first,second};u.visualOpacity=45;u.lyricsOpacity=75;u.panelMode=0;u.lyricAlignment=2;u.shuffle=true;u.repeat=2;assert(u.saveLibrary());StreamingUiState restored;assert(restored.loadLibrary(path));assert(restored.playlists.begin()->second.size()==2&&restored.playlists.begin()->second[1].source=="sc");assert(restored.visualOpacity==45&&restored.lyricsOpacity==75&&restored.panelMode==0&&restored.lyricAlignment==2&&restored.shuffle&&restored.repeat==2);
 {std::string previous=nlohmann::json{{"playlists",nlohmann::json::array()},{"panelMode",2}}.dump();FILE*f=fopen(path,"wb");assert(f);fwrite(previous.data(),1,previous.size(),f);fclose(f);StreamingUiState migrated;assert(migrated.loadLibrary(path)&&migrated.lyricAlignment==1&&migrated.panelMode==2);}remove(path);
 MilkdropBrowser milk;const char*names[]={"WAVEFORM"};VisualizerLibrary a(milk,names,1),b(milk,names,1);assert(a.appearance.playbackMode==-1);for(int mode=0;mode<2;++mode){a.appearance.playbackMode=mode;a.appearance.audio.volume=65;a.appearance.theme=4;assert(b.decode(a.encode())&&b.appearance.playbackMode==mode&&b.appearance.audio.volume==65&&b.appearance.theme==4);}assert(b.decode("HYPNOTIC_UI_1\nF\tbuiltin:0\nR\tbuiltin:0\nU\t3,2,8,4,1\n"));assert(b.appearance.playbackMode==-1&&b.favorite(-1)&&b.recentCount==1&&b.appearance.theme==3&&b.appearance.font==2);for(const char *bad:{"2","-1","1junk",""}){assert(b.decode(std::string("HYPNOTIC_UI_1\nM\t")+bad+"\n")&&b.appearance.playbackMode==-1);}assert(appSettingsAction(0,2)==AppSetting::PlaybackMode);
 Scene raw;ThemedScene<Scene>s(&raw);for(int style=0;style<3;++style)for(int font=0;font<6;++font)for(int theme=0;theme<9;++theme){ui.style=style;ui.font=font;ui.theme=theme;s.BeginUi();drawModeChoice(&s,0,true);s.BeginUi();drawModeChoice(&s,1,false);for(int mode=0;mode<4;++mode){u.panelMode=mode;for(int d=0;d<=8;++d){u.dialog=(StreamingUiState::Dialog)d;u.selection=0;u.playlistName="Mixed <name> / safe";s.BeginUi();drawStreamingUi(&s,u,m,"Wormhole",ui.audio,3,false,30);}}u.dialog=StreamingUiState::None;for(int expanded=0;expanded<2;++expanded){u.fullscreen=expanded;u.artFullscreen=false;s.BeginUi();drawStreamingUi(&s,u,m,"Wormhole",ui.audio,-1,false,30);s.BeginUi();drawStreamingUi(&s,u,m,"Wormhole",ui.audio,3,false,30);}u.fullscreen=false;u.keyboard.start("TEST");s.BeginUi();drawStreamingUi(&s,u,m,"Wormhole",ui.audio,3,false,30);u.keyboard.open=false;}

 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int font=0;font<6;++font)for(int theme=0;theme<9;++theme){ui.style=style;ui.layout=layout;ui.font=font;ui.theme=theme;for(int mode=0;mode<4;++mode){u.panelMode=mode;u.fullscreen=false;for(int d=0;d<=8;++d){u.dialog=(StreamingUiState::Dialog)d;u.selection=0;s.BeginUi();drawStreamingUi(&s,u,m,"Horizon",ui.audio,3,false,30);}}u.dialog=StreamingUiState::None;u.keyboard.start("Accents and spaces");s.BeginUi();drawStreamingUi(&s,u,m,"Horizon",ui.audio,3,false,30);u.keyboard.open=false;}
 u.panelMode=3;assert(u.saveLibrary(path));assert(restored.loadLibrary(path)&&restored.panelMode==3);remove(path);ui.layout=0;
 // Shared menu underlay must contain HUD pixels only, never a second header
 // or any Streaming page controls behind Settings/EQ/preset browsers.
 for(int style=0;style<3;++style)for(int font=0;font<6;++font)for(int theme=0;theme<9;++theme){ui.style=style;ui.font=font;ui.theme=theme;s.BeginUi();hudOnly=true;drawStreamingHud(&s,u,m,"Wormhole",ui.audio,-1,false,30);hudOnly=false;for(int tab=0;tab<4;++tab){s.BeginUi();drawAppSettings(&s,ui,0,true,false,2,tab);}s.BeginUi();drawAudioEqualizer(&s,ui,1);}
 printf("PASS mode migration and persistence, real cue gaps, queue/repeat/capacity, mixed-source playlist roundtrip;324 theme/layout/font/colour combinations with all Streaming dialogs and cover view (%lu bounds-checked rectangles)\n",draws);
}
