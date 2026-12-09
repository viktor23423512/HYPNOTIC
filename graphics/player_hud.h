// Copyright (C) 2026 viktor23423512 (joomcs), HYPNOTIC contributions.
// GNU GPL version 3; author-attribution preservation under section 7(b).
// See ../ATTRIBUTION.md. Existing third-party notices and terms remain applicable.
#pragma once
#include "status_text.h"
#include "modern_ui.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
struct PlayerHudData{const char *track,*visualizer;uint64_t position,total;bool shuffle;int repeat,selected;bool autoCycle=false;unsigned cycleSeconds=30;bool paused=true;int volume=100;bool muted=false;const char*artist=nullptr;bool artwork=false,songActions=false;const char*playbackSource=nullptr;};
#include "hud_icons.h"
inline std::string hudPlaybackInfo(const PlayerHudData&d){
 std::string info=d.playbackSource?d.playbackSource:"";
 if(d.selected==1){if(!info.empty())info+=" - ";info+=d.repeat==0?"Play list - wrap at end":d.repeat==1?"Loop current song":"Replay song once";}
 return info;
}

template<class Scene>void drawDockPlayerHud(Scene*s,const PlayerHudData&d){
 const auto sourceInfo=hudPlaybackInfo(d);const Color text{160,180,190},accent{0,200,230},dim{82,106,124};s->DrawRectangle(48,862,1824,170,Color{4,10,16});
 int left=d.artwork?208:80;if(d.artwork&&!uiArtwork(s,80,884,104,104,0)){s->DrawRectangle(80,884,104,104,Color{18,35,44});uiBoxLabel(s,"HY",{80,884,104,104},24,accent,1);}
 uiBoxLabel(s,d.track,{left,883,d.artwork?352:490,43},27,text);if(d.artist)uiBoxLabel(s,d.artist,{left,931,d.artwork?352:490,32},20,text);else uiBoxLabel(s,d.visualizer,{left,931,450,32},20,text);
 if(d.artwork){if(d.songActions)s->DrawRectangle(580,908,56,48,Color{0,55,72});for(int i=0;i<3;++i)s->DrawRectangle(590+i*14,930,4,4,text);}
 if(!sourceInfo.empty())uiBoxLabel(s,sourceInfo.c_str(),{680,874,1152,28},17,text,2);
 const int pos[]={720,1160,840,940,1040,1648,1776},kind[]={3,4,0,1,2,5,6};
 for(int i=0;i<7;++i){int x=pos[i];Color c=(i==0?!d.shuffle:i==1?!d.repeat:i==5?!d.autoCycle:false)?dim:accent;
  if(i==3&&currentUiSettings().modern()){if(d.selected==3)uiRounded(s,x-20,906,80,80,40,accent);uiRounded(s,x-17,909,74,74,37,text);uiRounded(s,x-14,912,68,68,34,Color{4,10,16});if(d.paused)hudModernPlay(s,x+2,931,accent,Color{4,10,16});else{s->DrawRectangle(x+7,931,7,30,accent);s->DrawRectangle(x+27,931,7,30,accent);}continue;}
  if(d.selected==i){if(i==3&&!d.paused)s->DrawRectangle(x-13,915,64,64,Color{0,55,72});else hudHighlight(s,i==6&&(d.muted||!d.volume)?7:kind[i],x,932);}
  if(i==3&&!d.paused){s->DrawRectangle(x+8,934,6,26,c);s->DrawRectangle(x+24,934,6,26,c);}else hudIcon(s,i==6&&(d.muted||!d.volume)?7:kind[i],x,932,c);
 }
 if(d.repeat==2)uiBoxLabel(s,"1",{1200,933,24,28},17,accent,1);
 uint64_t position=std::min(d.position,d.total);char value[32];snprintf(value,sizeof(value),"%llu:%02llu",(unsigned long long)(position/60000),(unsigned long long)(position/1000%60));uiBoxLabel(s,value,{80,993,75,25},18,text);snprintf(value,sizeof(value),"%llu:%02llu",(unsigned long long)(d.total/60000),(unsigned long long)(d.total/1000%60));uiBoxLabel(s,value,{1760,993,80,25},18,text,2);
 s->DrawRectangle(168,1003,1576,3,Color{20,35,44});int fill=d.total?(int)(position*1576/d.total):0;if(fill)s->DrawRectangle(168,1003,fill,3,accent);
 const char*leftHint=d.artwork?"\x80\x81 \x82\x83 Select  X Open  \x86 Back  L1 R1 Presets  L2 R2 Scrub  R3 Display":d.selected<0?"\x80\x81 \x82\x83 Select   X Open   \x86 Back":"\x82\x83 Select  X Apply  L1 R1 Presets  L2 R2 Scrub";
 uiBoxLabel(s,leftHint,{64,1042,1200,28},16,text);
 uiBoxLabel(s,d.artwork?"\x8f Search  \x87 Settings  L3 Pin HUD":"\x8f Music  \x87 Settings  \x84 Visualizers  L3 Pin HUD",{1290,1042,566,28},16,text,2);
}
template<class Scene> void drawPlayerHud(Scene *s,const PlayerHudData &d){
 if(currentUiSettings().layout==1){drawDockPlayerHud(s,d);return;}
 const auto sourceInfo=hudPlaybackInfo(d);
 if(currentUiSettings().modern()){
  const Color accent{0,200,230},muted{160,180,190},dark{0,20,26};s->DrawRectangle(88,800,1744,232,Color{4,10,16});uiLabel(s,d.track,128,824,27,muted,1000);uiLabel(s,d.visualizer,1792,828,23,muted,520,2);
  if(!sourceInfo.empty())uiBoxLabel(s,sourceInfo.c_str(),{128,855,1664,18},14,muted);
  uint64_t position=d.position<d.total?d.position:d.total;s->DrawRectangle(128,877,1664,5,Color{20,35,44});int fill=d.total?(int)((double)position/d.total*1664):0;if(fill)s->DrawRectangle(128,877,fill,5,accent);
  char text[40];snprintf(text,sizeof(text),"%llu:%02llu",(unsigned long long)(position/60000),(unsigned long long)(position/1000%60));uiLabel(s,text,128,893,20);snprintf(text,sizeof(text),"%llu:%02llu",(unsigned long long)(d.total/60000),(unsigned long long)(d.total/1000%60));uiLabel(s,text,1792,893,20,muted,180,2);
  const int x[]={128,240,840,940,1040,1620,1740},kinds[]={3,4,0,1,2,5,6};
  for(int i=0;i<7;++i)if(i!=3&&d.selected==i)hudHighlight(s,i==6&&(d.muted||d.volume==0)?7:kinds[i],x[i],945);
  hudIcon(s,3,128,945,d.shuffle?accent:muted);hudIcon(s,4,240,945,d.repeat?accent:muted);
  hudIcon(s,0,840,945,muted);hudIcon(s,2,1040,945,muted);
  if(d.selected==3)uiRounded(s,921,921,78,78,39,accent);uiRounded(s,924,924,72,72,36,d.selected==3?accent:muted);uiRounded(s,927,927,66,66,33,Color{4,10,16});
  if(d.paused)hudModernPlay(s,942,945,accent,Color{4,10,16});else{s->DrawRectangle(947,945,7,30,accent);s->DrawRectangle(967,945,7,30,accent);}
  hudIcon(s,5,1620,945,d.autoCycle?accent:muted);hudIcon(s,d.muted||d.volume==0?7:6,1740,945,muted);

  if(d.repeat==2)uiLabel(s,"1",281,947,17,accent,20);
  if(d.selected>=0)uiLabel(s,"\x82\x83 Select   X Apply   L1 R1 Presets   L2 R2 Scrub   L3 Pin HUD",960,1007,17,Color{119,144,161},1500,1);return;
 }
 s->DrawRectangle(48,820,1824,238,Color{4,10,16});drawStatusText(s,d.paused?"\x89":"\x88",840,80,1,Color{0,200,230});
 drawStatusText(s,d.track,840,112,52);char name[40];snprintf(name,sizeof(name),"%.38s",d.visualizer);drawStatusText(s,name,840,1856-uiTextWidth(name,38),38);
 if(!sourceInfo.empty())uiBoxLabel(s,sourceInfo.c_str(),{112,862,1744,20},14,Color{160,180,190});
 uint64_t position=d.position<d.total?d.position:d.total;s->DrawRectangle(80,884,1760,10,Color{20,35,44});int fill=d.total?(int)((double)position/d.total*1760):0;if(fill)s->DrawRectangle(80,884,fill,10,Color{0,200,230});
 char time[32];snprintf(time,sizeof(time),"%02llu:%02llu",(unsigned long long)(position/60000),(unsigned long long)(position/1000%60));drawStatusText(s,time,906,80,16);
 snprintf(time,sizeof(time),"%02llu:%02llu",(unsigned long long)(d.total/60000),(unsigned long long)(d.total/1000%60));drawStatusText(s,time,906,1856-uiTextWidth(time,16),16);
 const int positions[]={80,224,724,940,1156,1648,1792},icons[]={3,4,0,1,2,5,6};
 const Color accent{0,200,230},dim{82,106,124};
 for(int i=0;i<7;++i){int x=positions[i];if(d.selected==i){if(i==3&&!d.paused)s->DrawRectangle(x-13,937,64,64,Color{0,55,72});else hudHighlight(s,i==6&&(d.muted||d.volume==0)?7:icons[i],x,954);}bool enabled=i==0?d.shuffle:i==1?d.repeat!=0:i==5?d.autoCycle:true;Color c=enabled?accent:dim;
  if(i==3&&!d.paused){s->DrawRectangle(x+8,956,6,26,c);s->DrawRectangle(x+24,956,6,26,c);}else hudIcon(s,i==6&&(d.muted||d.volume==0)?7:icons[i],x,954,c);

 }
 if(d.repeat==2)drawStatusText(s,"1",955,270,1,accent);
 drawStatusText(s,d.selected<0?"\x8f MUSIC - \x87 SETTINGS - \x84 VISUALIZERS":d.paused?"\x89  \x82\x83 SELECT - X APPLY - L1 R1 PRESETS - L2 R2 SCRUB - L3 PIN HUD":"\x88  \x82\x83 SELECT - X APPLY - L1 R1 PRESETS - L2 R2 SCRUB - L3 PIN HUD",1030,80,98);
}

template<class Scene> void drawPresetCycleMenu(Scene *s,bool enabled,unsigned seconds,int row){
 s->DrawRectangle(624,568,672,244,Color{4,10,16});drawStatusText(s,"AUTO-CYCLE PRESETS",592,648,34);
 s->DrawRectangle(640,635+row*44,640,32,Color{0,55,72});uiBoxStatus(s,"MODE",{656,635,400,32},10);uiBoxStatus(s,enabled?"ON":"OFF",{1080,635,184,32},8);
 uiBoxStatus(s,"INTERVAL",{656,679,400,32},12);char value[20];snprintf(value,sizeof(value),"%u SEC",seconds);uiBoxStatus(s,value,{1080,679,184,32},10);
 drawStatusText(s,"UP DOWN SELECT - LEFT RIGHT ADJUST",728,648,34);drawStatusText(s,"X APPLY - CIRCLE CANCEL",770,648,34);
}

template<class Scene> void drawVolumePopover(Scene *s,const AudioOutputSettings &audio){
 const bool modern=currentUiSettings().modern();const int x=modern?1652:1692,y=modern?360:380,cx=x+90;const Color text{160,180,190},accent{0,200,230};
 s->DrawRectangle(x,y,180,420,Color{4,10,16});char label[16];snprintf(label,sizeof(label),"%d%%",audio.volume);uiLabel(s,label,cx,y+28,28,text,156,1);
 const int top=y+88,bottom=y+284,knob=bottom-audio.volume*196/100;s->DrawRectangle(cx-5,top,10,196,Color{20,35,44});if(knob<bottom)s->DrawRectangle(cx-5,knob,10,bottom-knob,audio.muted?text:accent);s->DrawRectangle(cx-23,knob-6,46,13,audio.muted?text:accent);
 auto speaker=[&](auto*target,int xx,int yy,Color color){hudIcon(target,audio.muted||audio.volume==0?7:6,xx,yy,color);};uiBoxIcon(s,{cx-32,y+290,64,48},audio.muted?text:accent,speaker);
 uiLabel(s,"\x80\x81 Adjust",cx,y+344,17,text,156,1);uiLabel(s,"\x86 Mute",cx,y+366,17,text,156,1);uiLabel(s,"X Close",cx,y+388,17,text,156,1);
}
