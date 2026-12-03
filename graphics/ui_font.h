#pragma once
#include "ui_font_data.h"
inline unsigned uiFontIndex(int font,int size=24){unsigned best=0;int distance=1000;for(unsigned i=0;i<uiFontSizeCount;++i){int d=(int)uiFontSizes[i]-size;if(d<0)d=-d;if(d<distance){best=i;distance=d;}}return (font-3)*uiFontSizeCount+best;}
inline unsigned uiDecode(const char*text,int&n,int limit=1024){unsigned c=(unsigned char)text[n++];if(c<0xc2)return c;unsigned count=c<0xe0?1:c<0xf0?2:3,value=c&((1u<<(6-count))-1);int at=n;for(unsigned i=0;i<count;++i){if(n>=limit||!text[n]||((unsigned char)text[n]&0xc0)!=0x80){n=at;return '?';}value=(value<<6)|((unsigned char)text[n++]&63);}return value;}
inline int uiGlyphSlot(unsigned c){return c>=32&&c<=126?(int)c-32:c>=160&&c<384?95+(int)c-160:-1;}
inline int uiGlyphAdvance(unsigned c,int font,int size=24){int slot=uiGlyphSlot(c);return font>=3&&font<6&&slot>=0?uiFontAdvances[uiFontIndex(font,size)][slot]:18*size/24;}
inline int uiTextWidth(const char*text,int maxChars=1024,int font=-1,int size=24){if(font<0)font=currentUiSettings().font;int width=0,count=0;for(int n=0;n<maxChars&&text[n];){unsigned c=uiDecode(text,n,maxChars);++count;width+=uiGlyphAdvance(c,font,size);}return font<3?count*18*size/24:width;}

// Native-size raster coverage, grouped by ink colour. No runtime font parser,
// texture allocation, bitmap enlargement or GPU ownership changes.
template<class Scene> inline void drawUiFont(Scene *scene,const char *text,int y,int startX,int maxChars,Color ink,int font,int size=24){
 if(font<3||font>5)return;const unsigned index=uiFontIndex(font,size);
 for(unsigned level=1;level<=8;++level){int cursor=startX;for(int n=0;n<maxChars&&text[n];){
  const unsigned c=uiDecode(text,n,maxChars);const int slot=uiGlyphSlot(c);const int x=cursor;cursor+=uiGlyphAdvance(c,font,size);if(slot<0)continue;
  const Color bg=uiTextBackground(scene,x,y+size/2,0);
  const Color color={(unsigned char)((ink.r*level+bg.r*(8-level)+4)/8),(unsigned char)((ink.g*level+bg.g*(8-level)+4)/8),(unsigned char)((ink.b*level+bg.b*(8-level)+4)/8)};
  const auto *offset=uiFontOffsets[index];for(unsigned i=offset[slot];i<offset[slot+1];++i){const auto &run=uiFontRuns[i];if(run.coverage==level)scene->DrawRectangle(x+run.x,y+run.y,run.width,1,color);}
 }}
}
