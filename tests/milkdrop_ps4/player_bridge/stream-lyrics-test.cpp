#include <cassert>
#include <cstdio>
#include <cstring>
#include <windows.h>
#include <climits>
struct Color{unsigned char r,g,b;};
#include "streaming_ui.h"
struct Scene{
 int low=INT_MAX,high=-1,minX=INT_MAX,maxX=-1,draws=0;bool preview=false,clipped=false;int top=0,bottom=1080,left=0,right=1920;
 void DrawRectangle(int x,int y,int w,int h,Color c){assert(w>0&&h>0&&x>=0&&y>=0&&x+w<=1920&&y+h<=1080);if(clipped)assert(x>=left&&x+w<=right&&y>=top&&y+h<=bottom);low=std::min(low,y);high=std::max(high,y+h);minX=std::min(minX,x);maxX=std::max(maxX,x+w);++draws;if(preview)printf("%d,%d,%d,%d,%d,%d,%d\n",x,y,w,h,c.r,c.g,c.b);}
};
std::string compact(const std::string&s){std::string out;for(char c:s)if(c!=' '&&c!='\n')out+=c;return out;}
int main(int argc,char**argv){
 SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);UiSettings ui;ui.layout=0;activeUiSettings=&ui;
 const std::string text=u8"Hossz\u00fa sorok \u00e9s \u00e9kezetek: \u00e1rv\u00edzt\u0171r\u0151 t\u00fck\u00f6rf\u00far\u00f3g\u00e9p folytat\u00e1s a k\u00f6vetkez\u0151 sorban.\nNext line with averylongwordthatmustwrapwithoutlosingcharacters.";
 for(int font=0;font<6;++font){ui.font=font;for(int size:{25,32,44,52}){auto rows=streamWrapLyric(text,300,size);std::string joined;for(auto&r:rows){assert(uiTextWidth(r.c_str(),1024,-1,size)<=300);joined+=r;}assert(compact(joined)==compact(text));}
  for(const char*label:{"Make It Bun Dem",u8"\u00c1rv\u00edzt\u0171r\u0151", "PLAYLIST 123"}){Scene ink;uiLabel(&ink,label,200,uiTextCenteredY(label,380,46,24),24);assert(ink.high>=0&&abs((ink.low-380)-(426-ink.high))<=1);}
 }
 auto extras=std::make_shared<StreamingExtras>();extras->id="test-lyrics";extras->synced=true;extras->lyrics={{"First line",0,10},{"Second line",10,20},{"Third line",20,30}};
 StreamingModel m;m.current.source="yt";m.current.id="fixture";m.current.duration=30;m.extras=extras;StreamingUiState u;
 m.seconds=9.9;assert(u.lyricPosition(m,1000000)==0);m.seconds=10.1;double eased=u.lyricPosition(m,1016000);assert(eased>0&&eased<1);double after=u.lyricPosition(m,1116000);assert(after>eased&&after<1);
 m.seconds=25;assert(u.lyricPosition(m,1132000)==2);m.seconds=2;assert(u.lyricPosition(m,1148000)==0);m.current.id="another";m.seconds=15;assert(u.lyricPosition(m,1164000)==1);
 m.seconds=22;u.lyricPosition(m,1180000);u.scrollLyrics(-1,m,1196000);assert(u.manualLyrics&&u.lyricScroll==1&&u.lyricManualUntil==6196000);
 extras->synced=false;m.seconds=15;u.manualLyrics=false;assert(u.lyricPosition(m,1212000)==.5);u.scrollLyrics(1,m,1228000);assert(abs(u.lyricScroll-.55)<.00001);
 extras->lyrics={{text+" "+text+" "+text,-1,-1}};ui.font=4;StreamLyricLayout layout;layout.build(*extras,300,32,38,20);assert(layout.lines.size()==1&&layout.lines[0].size()>10);float early=layout.offset(false,0),middle=layout.offset(false,.5),late=layout.offset(false,1);assert(early<middle&&middle<late&&abs(middle-(early+late)/2)<.01);assert(early==19&&late==layout.lines[0].size()*38-19);
 extras->synced=true;extras->lyrics={{"Short",0,10},{text,10,20},{"Last",20,30}};layout.build(*extras,300,32,38,20);assert(layout.lines[1].size()>1);assert(abs(layout.offset(true,1)-layout.centres[1])<.01);assert(abs(layout.offset(true,.5)-(layout.centres[0]+layout.centres[1])/2)<.01);
 // Both viewport sizes, every font and HUD visibility: no glyph escapes the pane.
 for(int font=0;font<6;++font)for(bool full:{false,true})for(bool hud:{false,true}){ui.font=font;u.fullscreen=full;u.manualLyrics=false;m.seconds=12;Scene scene;auto pane=streamVisualizerViewport(full);scene.clipped=true;scene.left=full?96:pane.x+24;scene.right=full?1824:pane.x+pane.w-24;scene.top=full?(hud?164:72):pane.y+16;scene.bottom=full?(hud?816:1008):pane.y+pane.h-16;drawStreamLyrics(&scene,u,m,0,hud);assert(scene.draws>0);}

 // Aligned lyrics use the same pane margins in both view sizes.
 extras->id="alignment-fixture";extras->synced=true;extras->lyrics={{"Alignment sample",0,30}};m.seconds=5;m.playing=true;
 for(int font=0;font<6;++font)for(bool full:{false,true})for(int align=0;align<3;++align){ui.font=font;u.fullscreen=full;u.lyricAlignment=align;u.manualLyrics=false;Scene scene;drawStreamLyrics(&scene,u,m,0,false);auto pane=streamVisualizerViewport(full);int left=full?96:pane.x+24,right=full?1824:pane.x+pane.w-24;assert(scene.draws>0&&scene.minX>=left&&scene.maxX<=right);if(align==0)assert(scene.minX-left<12);if(align==1)assert(abs(scene.minX+scene.maxX-left-right)<16);if(align==2)assert(right-scene.maxX<12);}
 u.lyricAlignment=1;
 extras->id="gap-fixture";extras->lyrics={{"First",10,15},{"Second",20,25}};m.current.duration=30;
 for(double t:{0.,9.,15.,17.,26.,29.9}){m.seconds=t;assert(u.instrumental(m));}
 for(double t:{10.,14.,20.,24.,30.}){m.seconds=t;assert(!u.instrumental(m));}
 m.seconds=17;extras->synced=false;assert(!u.instrumental(m));extras->synced=true;m.playing=false;assert(!u.instrumental(m));m.playing=true;
 extras->lyrics={{"First",10,15},{"Second",17,25}};m.seconds=16;assert(!u.instrumental(m));
 extras->lyrics.clear();assert(!u.instrumental(m));extras->lyrics={{"[Instrumental]",0,30}};assert(u.instrumental(m));extras->lyrics={{"Music is a lyric",0,30}};assert(!u.instrumental(m));
 // Gaps/markers leave a blank lyric stage; fullscreen centres on the screen.
 for(int layout=0;layout<2;++layout)for(int font=0;font<6;++font)for(bool full:{false,true}){
  ui.layout=layout;ui.font=font;u.fullscreen=full;u.manualLyrics=false;extras->synced=true;extras->lyrics={{"[Instrumental]",0,30}};m.seconds=5;Scene blank;drawStreamLyrics(&blank,u,m,0,false);assert(blank.draws==0);
  extras->lyrics={{"First",0,5},{"Next",20,30}};m.seconds=12;Scene gap;drawStreamLyrics(&gap,u,m,0,false);assert(gap.draws==0);
  extras->lyrics={{"Centred fullscreen lyric",0,30}};extras->id="fullscreen-centre-"+std::to_string(layout)+"-"+std::to_string(font);m.seconds=5;u.lyricAlignment=1;Scene centre;drawStreamLyrics(&centre,u,m,0,false);assert(centre.draws>0);if(full&&!(abs(centre.minX+centre.maxX-1920)<=2&&abs(centre.low+centre.high-1080)<=2)){printf("CENTRE layout%d font%d x%d..%d y%d..%d\n",layout,font,centre.minX,centre.maxX,centre.low,centre.high);return 1;}
  extras->lyrics.clear();u.panelMode=0;Scene empty;drawStreamingUi(&empty,u,m,"Liquid Aura",ui.audio,-1,false,30);if(full)assert(empty.draws==0);
 }
 ui.layout=0;
 if(argc>1){ui.style=atoi(argv[1]);ui.font=ui.style?4:0;u.fullscreen=argc>2&&atoi(argv[2]);u.panelMode=0;u.lyricAlignment=argc>3?atoi(argv[3]):1;u.focusRow=1;u.focusColumn=0;u.manualLyrics=false;m.current.title="Interface test";m.current.artist="HYPNOTIC";m.current.duration=180;m.seconds=42;extras->lyrics={{"Every line has room to breathe",0,30},{"Long lyrics continue on the next line, keeping every word visible without stretching the visualizer or shrinking the text",30,60},{u8"\u00c1rv\u00edzt\u0171r\u0151 t\u00fck\u00f6rf\u00far\u00f3g\u00e9p",60,90},{"Scroll follows the playback clock",90,120}};extras->id="render-fixture";if(argc>4){extras->lyrics={{"Before the instrumental",0,20},{"After the instrumental",80,100}};m.seconds=42;extras->id="instrumental-render";}Scene scene;scene.preview=true;ThemedScene<Scene> themed(&scene);drawStreamingUi(&themed,u,m,"Dancer 140",ui.audio,-1,false,30);return 0;}
 puts("PASS Unicode wrapping, ink centring in all fonts, easing, seek/track resets, manual anchor, single-paragraph duration scrolling, native-size clipped lyric panes");
}
