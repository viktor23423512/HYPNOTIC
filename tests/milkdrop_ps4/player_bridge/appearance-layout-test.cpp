#include <cassert>
#include <cstdio>
#include <vector>
#include <set>
#include <queue>
struct Color{unsigned char r,g,b;};struct Rect{int x,y,w,h;Color c;};
struct Scene{std::vector<Rect>rects,art;int captures=0,glass=0,radius=-1;void DrawRectangle(int x,int y,int w,int h,Color c){assert(x>=0&&y>=0&&w>0&&h>0&&x+w<=1920&&y+h<=1080);rects.push_back({x,y,w,h,c});}bool DrawUiArtwork(int x,int y,int w,int h){assert(x>=0&&y>=0&&x+w<=1920&&y+h<=1080);art.push_back({x,y,w,h,{}});return true;}void BeginUiBackdrop(){++captures;}bool DrawFrostedPanel(int,int,int,int,int r,Color,bool){++glass;radius=r;return true;}};
#include "streaming_ui.h"
#include "settings_menu.h"
static void centre(const Scene&s,UiBox box){int left=10000,top=10000,right=-1,bottom=-1;for(auto&r:s.rects)if(r.x>=box.x&&r.y>=box.y&&r.x+r.w<=box.x+box.w&&r.y+r.h<=box.y+box.h&&!uiSame(r.c,Color{0,55,72})&&!uiSame(r.c,Color{4,10,16})){left=std::min(left,r.x);right=std::max(right,r.x+r.w);top=std::min(top,r.y);bottom=std::max(bottom,r.y+r.h);}if(!(right>left&&abs(left+right-(2*box.x+box.w))<=1&&abs(top+bottom-(2*box.y+box.h))<=2)){printf("FAIL style%d font%d colour%d box%d,%d ink%d,%d-%d,%d\n",currentUiSettings().style,currentUiSettings().font,currentUiSettings().theme,box.x,box.y,left,top,right,bottom);exit(1);}}
int main(){UiSettings ui;activeUiSettings=&ui;unsigned checks=0;
 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int font=0;font<6;++font)for(int colour=0;colour<9;++colour){ui.style=style;ui.layout=layout;ui.font=font;ui.theme=colour;StreamingUiState u;StreamingModel m;m.current.id="fixture";m.current.title="A long title with accents";m.current.artist="Artist";u.panelMode=3;Scene raw;ThemedScene<Scene>scene(&raw);scene.BeginUi();drawStreamingUi(&scene,u,m,"Horizon",ui.audio,3,false,30);
  bool centredCover=false;for(auto&a:raw.art)if(a.w>104){assert(a.w==a.h&&a.x+a.w/2==960&&a.y+a.h/2==480);centredCover=true;}assert(centredCover);++checks;
  if(layout){for(int i=0;i<4;++i){Scene labels;u.focusRow=0;u.focusColumn=i+1;drawImmersiveChrome(&labels,u,"Horizon");centre(labels,{64,204+i*126,132,96});++checks;}assert(streamVisualizerViewport(false).w==1920);}else assert(streamVisualizerViewport(false).w*9==streamVisualizerViewport(false).h*16);
  for(int page=0;page<3;++page)for(int k=0;k<40;++k){MusicSearchInput input;input.page=page;auto value=input.key(k);if(value==" ")continue;auto ink=uiTextInk(value.c_str(),26);assert(ink.width()>0&&ink.height()>0);++checks;}
 }

 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int enabled=0;enabled<2;++enabled)for(int theme=0;theme<9;++theme){ui.style=style;ui.layout=layout;ui.theme=theme;ui.gradients[style]=enabled;Scene ambient;drawUiAmbientBackground(&ambient);if(style==0&&layout==0)assert(ambient.rects.empty());else assert(ambient.rects.empty()==!enabled);Scene raw;ThemedScene<Scene>scene(&raw);scene.BeginUi();scene.DrawRectangle(100,100,400,240,Color{4,10,16});assert(!raw.captures&&!raw.glass);if(style==0&&!enabled)assert(raw.rects.size()==1&&raw.rects[0].x==100&&raw.rects[0].y==100);if(enabled)assert(raw.rects.size()<=240);}
 for(int style=0;style<3;++style)for(int font=0;font<6;++font)for(int theme=0;theme<9;++theme){ui.style=style;ui.font=font;ui.theme=theme;Scene brand;StreamingUiState u;u.focusRow=0;u.focusColumn=0;drawImmersiveChrome(&brand,u,"Horizon");centre(brand,{64,32,280,84});}
 for(int style=0;style<3;++style)for(int font=0;font<6;++font){ui.style=style;ui.font=font;MusicSearchInput input;input.start("test");Scene raw;drawAppKeyboard(&raw,input,"Search music");unsigned squares=0;for(auto&r:raw.rects)if(r.w==112&&r.h==112)++squares;assert(squares==46);}
 ui.layout=1;std::set<int>seen;std::queue<StreamingUiState>todo;StreamingUiState initial;todo.push(initial);while(!todo.empty()){auto u=todo.front();todo.pop();int key=u.focusRow*10+u.focusColumn;if(!seen.insert(key).second)continue;for(auto d:{std::pair<int,int>{-1,0},{1,0},{0,-1},{0,1}}){auto next=u;next.navigateImmersive(d.first,d.second);todo.push(next);}}assert(seen.size()==15);
 StreamingUiState u;u.fullscreen=true;u.focusRow=3;u.focusColumn=3;u.navigateFullscreen(-1,0,true);assert(u.focusColumn==2);u.navigateFullscreen(-1,0,true);assert(u.focusColumn==0);u.navigateFullscreen(1,0,true);assert(u.focusColumn==2);u.navigateFullscreen(0,-1,true);assert(u.focusRow==1);u.navigateFullscreen(0,1,true);assert(u.focusRow==3&&u.focusColumn==2);
 printf("PASS %u appearance/cover/rail/keyboard-glyph checks, black Retro Original background, no glass callbacks, 46 square keyboard keys, sharp Retro panels and bounded gradients and all 15 New controls reachable\n",checks);
}
