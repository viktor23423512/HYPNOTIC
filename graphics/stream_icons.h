#pragma once
#include "hud_icons.h"
// Song action glyphs share the HUD's cached coverage-span rendering, keeping
// Modern edges smooth without repeating expensive mask construction per frame.
struct StreamActionMask {
 struct Run {unsigned char x,y,width,coverage;};
 unsigned char coverage[32][40]{};Run runs[1280]{};unsigned count=0;
 static bool ink(int k,float x,float y){
  auto line=[&](float a,float b,float c,float d){return HudIconMask::line(x,y,a,b,c,d);};
  if(k==0)return line(3,5,27,5)||line(3,14,21,14)||line(3,23,15,23)||line(29,15,29,29)||line(22,22,36,22);
  if(k==1)return line(9,3,30,3)||line(9,3,9,29)||line(30,3,30,29)||line(9,29,19.5f,22)||line(19.5f,22,30,29);
  if(k==2)return line(4,12,4,4)||line(4,4,13,4)||line(27,4,36,4)||line(36,4,36,12)||line(4,20,4,28)||line(4,28,13,28)||line(27,28,36,28)||line(36,28,36,20);
  if(k==4){float dx=x-16,dy=y-13,r=dx*dx+dy*dy;return (r>=64&&r<=100)||line(23,20,32,29);}
  if(k==5)return line(6,7,32,7)||line(6,15,20,15)||line(6,23,20,23)||HudIconMask::triangle(x,y,27,15,36,23,27,29);
  if(k==6)return line(6,5,6,27)||line(14,5,14,27)||line(23,6,31,27)||line(23,6,31,3)||line(31,3,39,24)||line(31,27,39,24);
  if(k==7)return line(9,5,31,27)||line(31,5,9,27);
  if(k==8){float a=x-20,b=y-16,r=a*a+b*b;return r>=100&&r<=144;}
  if(k==9)return line(20,3,4,29)||line(4,29,36,29)||line(36,29,20,3);
  if(k==10)return line(8,4,32,4)||line(32,4,32,28)||line(32,28,8,28)||line(8,28,8,4);
  if(k==11)return line(5,5,35,5)||line(35,5,35,27)||line(35,27,5,27)||line(5,27,5,5);
  return x>=10&&x<=30&&y>=6&&y<=26;
 }
 StreamActionMask(int kind){for(int y=0;y<32;++y)for(int x=0;x<40;++x){int n=0;for(int yy=0;yy<3;++yy)for(int xx=0;xx<3;++xx)if(ink(kind,x+(xx+.5f)/3,y+(yy+.5f)/3))++n;coverage[y][x]=(unsigned char)n;}
  for(int level=1;level<=9;++level)for(int y=0;y<32;++y)for(int x=0;x<40;){int n=coverage[y][x],start=x++;while(x<40&&coverage[y][x]==n)++x;if(n==level)runs[count++]={(unsigned char)start,(unsigned char)y,(unsigned char)(x-start),(unsigned char)n};}
 }
};
inline const StreamActionMask &streamActionMask(int kind){static const StreamActionMask icons[]={StreamActionMask(0),StreamActionMask(1),StreamActionMask(2),StreamActionMask(3),StreamActionMask(4),StreamActionMask(5),StreamActionMask(6),StreamActionMask(7),StreamActionMask(8),StreamActionMask(9),StreamActionMask(10),StreamActionMask(11)};return icons[UiSettings::bound(kind,0,11)];}
template<class Scene> void streamActionIcon(Scene*s,int kind,int x,int y,Color color){const auto&m=streamActionMask(kind);
 if(currentUiSettings().style==0){for(int yy=0;yy<32;yy+=2)for(int xx=0;xx<40;xx+=2)if(m.coverage[yy][xx]>=4)s->DrawRectangle(x+xx,y+yy,2,2,color);return;}
 const Color fg=uiColor(color);for(unsigned i=0;i<m.count;++i){const auto&r=m.runs[i];int n=r.coverage;Color bg=uiTextBackground(s,x+r.x,y+r.y,0);Color mixed{(unsigned char)((fg.r*n+bg.r*(9-n))/9),(unsigned char)((fg.g*n+bg.g*(9-n))/9),(unsigned char)((fg.b*n+bg.b*(9-n))/9)};s->DrawRectangle(x+r.x,y+r.y,r.width,1,mixed);}
}

// Provider marks are vector primitives; Retro retains stepped edges.
template<class Scene> void streamProviderIcon(Scene*s,bool soundcloud,int x,int y){
 const Color orange{255,135,70},red{255,80,95},white{235,245,250};
 if(!soundcloud){if(currentUiSettings().style)uiRounded(s,x,y,36,24,5,red);else s->DrawRectangle(x,y,36,24,red);for(int row=0;row<14;++row){int w=1+(6-abs(row-6));if(w>0)s->DrawRectangle(x+14,y+5+row,w,1,white);}return;}
 for(int i=0;i<5;++i){int h=6+i*3;s->DrawRectangle(x+i*4,y+22-h,2,h,orange);}uiRounded(s,x+20,y+6,13,16,6,orange);uiRounded(s,x+27,y+12,11,10,5,orange);
}

inline UiInkBounds streamProviderBounds(bool soundcloud){UiInkBounds b;streamProviderIcon(&b,soundcloud,0,0);return b;}
template<class Scene>void streamProviderCentered(Scene*s,bool soundcloud,int left,int top,int width,int height){auto b=streamProviderBounds(soundcloud);streamProviderIcon(s,soundcloud,left+(width-b.width())/2-b.left,top+(height-b.height())/2-b.top);}
template<class Scene>void streamProviderTab(Scene*s,int provider,const char*label,int left,int top,int width,int height,bool active){
 const Color text{160,180,190},accent{0,200,230};if(active)s->DrawRectangle(left,top,width,height,Color{0,55,72});
 auto ink=uiTextInk(label,21);auto icon=streamProviderBounds(provider==1);int gap=provider<2?14:0,mark=provider<2?icon.width():0;
 int start=left+(width-mark-gap-ink.width())/2;
 if(provider<2)streamProviderCentered(s,provider==1,start,top,mark,height);
 uiLabel(s,label,start+mark+gap-ink.left,top+(height-ink.height())/2-ink.top,21,active?accent:text,width-mark-gap-24);
}
