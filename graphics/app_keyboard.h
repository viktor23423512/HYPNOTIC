#pragma once
#include "modern_ui.h"
#include "stream_icons.h"
#include "music_search_input.h"
template<class Scene>void appKeyboardControlIcon(Scene*s,int kind,int x,int y,Color color){
 if(kind==0)streamActionIcon(s,9,x,y,color); // Triangle: Space.
 else if(kind==1||kind==2||kind==4){streamActionIcon(s,11,x,y,color);uiBoxLabel(s,kind==1?"L1":kind==2?"R1":"R2",{x+6,y+6,28,20},16,color,1);}
 else streamActionIcon(s,kind==3?10:8,x,y,color); // Square: Delete; Circle: Cancel.
}
template<class Scene>void drawAppKeyboard(Scene*s,const MusicSearchInput&k,const char*title,bool search=true){
 const Color text{160,180,190},accent{0,200,230};s->DrawRectangle(0,0,1920,1080,currentUiSettings().retroOriginal()?Color{0,0,0}:Color{4,10,16});s->DrawRectangle(268,124,1384,832,Color{4,10,16});uiBoxLabel(s,title,{304,148,1312,44},30,accent);
 s->DrawRectangle(304,208,1312,64,Color{18,35,44});uiBoxLabel(s,k.text[0]?k.text:"Type here...",{326,208,1268,64},27);
 for(int i=0;i<40;++i){UiBox box{346+(i%10)*124,300+(i/10)*124,112,112};s->DrawRectangle(box.x,box.y,box.w,box.h,k.selected==i?Color{0,55,72}:Color{18,35,44});auto value=k.key(i);uiBoxLabel(s,value.c_str(),box,32,k.selected==i?accent:text,1);if(k.selected==i)streamActionIcon(s,7,box.x+72,box.y+4,accent);}
 const char*actions[]={"Space",k.shift?"Upper":"Lower",k.page==0?"Symbols":k.page==1?"Accents":"Letters","Delete",search?"Search":"Save","Cancel"};
 for(int i=0;i<6;++i){UiBox box{594+i*124,816,112,112};s->DrawRectangle(box.x,box.y,box.w,box.h,k.selected==i+40?Color{0,55,72}:Color{18,35,44});auto icon=[i](auto*t,int x,int y,Color c){appKeyboardControlIcon(t,i,x,y,c);};uiStackIconLabel(s,actions[i],{box.x+4,box.y,box.w-8,box.h},18,i==4||k.selected==i+40?accent:text,icon,12);}
}
