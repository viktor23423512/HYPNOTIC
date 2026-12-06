#include <cassert>
#include <cstdio>
#include <vector>
#include <windows.h>
struct Color{unsigned char r,g,b;};
struct Rect{int x,y,w,h;Color c;};
struct Scene{std::vector<Rect> rects;void DrawRectangle(int x,int y,int w,int h,Color c){assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=1920&&y+h<=1080);rects.push_back({x,y,w,h,c});}};
#include "player_hud.h"
int main(){SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);UiSettings ui;activeUiSettings=&ui;unsigned cases=0;
 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int font=0;font<6;++font)for(int theme=0;theme<9;++theme){ui.style=style;ui.layout=layout;ui.font=font;ui.theme=theme;
  const char*label=u8"Playlist: Árvíztűrő favourites and late night listening  1024/1024";
  PlayerHudData d{"A title with descending letters gypq","Horizon",64000,200000,true,2,3,false,30,false};d.artwork=true;d.artist="An artist";
  Scene baseline;drawPlayerHud(&baseline,d);
  UiBox box=layout?UiBox{680,874,1152,28}:ui.modern()?UiBox{128,855,1664,18}:UiBox{112,862,1744,20};
  Scene source;uiBoxLabel(&source,label,box,layout?17:14,Color{160,180,190},layout?2:0);assert(!source.rects.empty());
  for(const auto&v:source.rects){assert(v.x>=box.x&&v.y>=box.y&&v.x+v.w<=box.x+box.w&&v.y+v.h<=box.y+box.h);
   for(const auto&b:baseline.rects){if(b.w>=80||b.h>=40)continue;assert(v.x>=b.x+b.w||v.x+v.w<=b.x||v.y>=b.y+b.h||v.y+v.h<=b.y);}}
  d.playbackSource=label;Scene active;drawPlayerHud(&active,d);assert(active.rects.size()>baseline.rects.size());d.selected=1;for(int mode=0;mode<3;++mode){d.repeat=mode;auto hint=hudPlaybackInfo(d);assert(hint.find(mode==0?"Play list - wrap at end":mode==1?"Loop current song":"Replay song once")!=std::string::npos);Scene focused;drawPlayerHud(&focused,d);}++cases;
 }
 printf("PASS %u playback-source label appearances with long accented names: visible, clipped to bounds and clear of existing HUD controls/text\n",cases);
}
