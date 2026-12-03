#pragma once
#include "hud_icons.h"
// Native-size coverage masks avoid depending on a font's music-symbol glyphs.
struct StreamLyricNoteMask{
 struct Run{int x,y,w,n;};std::vector<Run>runs;unsigned char coverage[64][80]{};
 UiInkBounds bounds[2];int scale;
 static bool ink(float x,float y){
  float a=(x-8.5f)/6.5f,b=(y-26.f)/4.7f,c=(x-26.5f)/6.5f,d=(y-23.f)/4.7f;
  return a*a+b*b<=1||c*c+d*d<=1||HudIconMask::line(x,y,14,5,14,26,2.4f)||HudIconMask::line(x,y,32,2,32,23,2.4f)||HudIconMask::triangle(x,y,13,4,33,0,33,5)||HudIconMask::triangle(x,y,13,4,33,5,13,9);
 }
 StreamLyricNoteMask(int s):scale(s){
  for(int y=0;y<32*s;++y)for(int x=0;x<40*s;++x){int n=0;for(int a=0;a<3;++a)for(int b=0;b<3;++b)if(ink((x+(a+.5f)/3)/s,(y+(b+.5f)/3)/s))++n;coverage[y][x]=n;
   if(n)bounds[1].DrawRectangle(x,y,1,1,Color{});
   if(!(x%2)&&!(y%2)&&n>=4)bounds[0].DrawRectangle(x,y,2,2,Color{});
  }
  for(int n=1;n<=9;++n)for(int y=0;y<32*s;++y)for(int x=0;x<40*s;){int at=x++;while(x<40*s&&coverage[y][x]==coverage[y][at])++x;if(coverage[y][at]==n)runs.push_back({at,y,x-at,n});}
 }
};
template<class Scene>void drawStreamLyricNote(Scene*s,int cx,int cy,bool fullscreen,int opacity){
 static const StreamLyricNoteMask small(1),large(2);const auto&m=fullscreen?large:small;int style=currentUiSettings().modern()?1:0;const auto&b=m.bounds[style];
 int x=cx-b.left-b.width()/2,y=cy-b.top-b.height()/2;Color fg=uiColor(Color{0,200,230});opacity=UiSettings::bound(opacity,0,100);fg.r=fg.r*opacity/100;fg.g=fg.g*opacity/100;fg.b=fg.b*opacity/100;
 if(!style){for(int yy=0;yy<32*m.scale;yy+=2)for(int xx=0;xx<40*m.scale;xx+=2)if(m.coverage[yy][xx]>=4)s->DrawRectangle(x+xx,y+yy,2,2,fg);return;}
 for(const auto&r:m.runs){Color bg=uiTextBackground(s,x+r.x,y+r.y,0);Color color{(unsigned char)((fg.r*r.n+bg.r*(9-r.n))/9),(unsigned char)((fg.g*r.n+bg.g*(9-r.n))/9),(unsigned char)((fg.b*r.n+bg.b*(9-r.n))/9)};s->DrawRectangle(x+r.x,y+r.y,r.w,1,color);}
}
