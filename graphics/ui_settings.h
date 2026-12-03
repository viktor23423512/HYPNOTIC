#pragma once
#include "audio_output_settings.h"
struct UiSettings {
 AudioOutputSettings audio;
 int playbackMode=-1; // -1 asks on first launch;0 Legacy;1 Streaming.
 int theme=0,font=3,hudSeconds=5,sensitivity=2;bool stats=false;
 int style=0,layout=1,styleFonts[3]={3,3,3};
 bool gradients[3]={false,false,true};
 bool modern()const{return style!=0;}
 bool gradient()const{return gradients[bound(style,0,2)];}
 bool retroOriginal()const{return style==0&&layout==0;}
 bool backgroundGradient()const{return gradient()&&!retroOriginal();}
 static constexpr int themeCount=9,fontCount=6,styleCount=3,layoutCount=2,settingCount=12;
 static int bound(int n,int lo,int hi){return n<lo?lo:n>hi?hi:n;}
 void setStyle(int value){styleFonts[bound(style,0,2)]=bound(font,0,fontCount-1);style=bound(value,0,2);font=styleFonts[style];}
 void setFont(int value){font=bound(value,0,fontCount-1);styleFonts[bound(style,0,2)]=font;}
 const char *styleName()const{return style==2?"Modern 2":style==1?"Modern 1":"Retro";}
 const char *layoutName()const{return layout==1?"New":"Original";}
 const char *themeName()const{static const char *names[]={"NEON CYAN","MATRIX GREEN","AMBER","VIOLET","MONOCHROME","OCEAN BLUE","ROSE","CORAL","MINT"};return names[bound(theme,0,themeCount-1)];}
 const char *fontName()const{static const char *names[]={"PIXEL","TERMINAL","DOT MATRIX","ATKINSON HYPERLEGIBLE","JETBRAINS MONO","RAJDHANI"};return names[bound(font,0,fontCount-1)];}
};
inline const UiSettings *activeUiSettings=nullptr;
inline const UiSettings &currentUiSettings(){static const UiSettings fallback;return activeUiSettings?*activeUiSettings:fallback;}

inline int uiStepHudSelection(int selected,int direction){if(currentUiSettings().layout==0)return (selected+direction+7)%7;static const int order[]={0,2,3,4,1,5,6};int at=0;while(at<6&&order[at]!=selected)++at;return order[(at+direction+7)%7];}
