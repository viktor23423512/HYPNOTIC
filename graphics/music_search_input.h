#pragma once
#include <string.h>
#include <stdio.h>
#include <string>
#include <stdint.h>
struct MusicSearchInput {
 bool open=false,shift=false;int selected=0,page=0;char text[64]={};
 static const char *keys(){return "1234567890qwertyuiopasdfghjkl'zxcvbnm,.-";}
 std::string key(int index)const{
  static const char*pages[]={"1234567890qwertyuiopasdfghjkl'zxcvbnm,.-","!@#$%^&*()[]{}<>+=/\\:;\"_?`~|  0123456789",u8"áéíóöőúüűßÁÉÍÓÖŐÚÜŰß£¥¢©®°±×÷§0123456789"};
  const char*s=pages[page%3];int at=0;for(int i=0;s[at];++i){int n=((unsigned char)s[at]<128)?1:((unsigned char)s[at]<224)?2:((unsigned char)s[at]<240)?3:4;if(i==index){std::string value(s+at,n);if(shift&&n==1&&value[0]>='a'&&value[0]<='z')value[0]-=32;return value;}at+=n;}return " ";
 }
 void append(const std::string&value){size_t n=strlen(text);if(n+value.size()<sizeof(text)){memcpy(text+n,value.data(),value.size());text[n+value.size()]=0;}}
 void start(const char*query){text[0]=0;for(size_t at=0;query&&query[at];){unsigned char c=query[at];size_t n=c<128?1:c<224?2:c<240?3:4;if(strlen(text)+n>=sizeof(text)||strlen(query+at)<n)break;append(std::string(query+at,n));at+=n;}selected=10;page=0;shift=false;open=true;}
 void erase(){size_t n=strlen(text);if(n){--n;while(n&&((unsigned char)text[n]&0xc0)==0x80)--n;text[n]=0;}}
 void clear(){text[0]=0;}
 void move(int x,int y){int row=selected>=40?4:selected/10,col=selected>=40?selected-40:selected%10;
  if(x){int cols=row==4?6:10;col=(col+x+cols)%cols;}
  if(y){int next=(row+y+5)%5;if(next==4){col=col<2?0:col>7?5:col-2;}else if(row==4)col+=2;row=next;}
  selected=row==4?40+col:row*10+col;
 }
 // X chooses a key; action row: Space, Shift, Symbols/Accents, Delete, Done, Cancel.
 int choose(){switch(selected){case 40:append(" ");break;case 41:shift=!shift;break;case 42:page=(page+1)%3;break;case 43:erase();break;case 44:open=false;return 1;case 45:open=false;return -1;default:if(selected>=0&&selected<40)append(key(selected));break;}return 0;}
};

// Keyboard-only repeat timings; ordinary menus retain their original pacing.
struct AppKeyboardRepeat{
 uint32_t held=0;uint64_t started[32]={},next[32]={};
 void reset(){held=0;}
 uint32_t update(uint32_t buttons,uint32_t mask,uint32_t erase,uint64_t now){uint32_t result=0;buttons&=mask;
  for(unsigned i=0;i<32;++i){uint32_t bit=uint32_t(1)<<i;if(!(buttons&bit))continue;if(!(held&bit)){started[i]=now;next[i]=now+((erase&bit)?140000:190000);}else if(now>=next[i]){result|=bit;bool fast=now-started[i]>=650000;next[i]=now+((erase&bit)?(fast?30000:45000):(fast?40000:65000));}}
  held=buttons;return result;
 }
};
