#pragma once
#include <string>
#include <stdint.h>
#include <stddef.h>
inline void nativeTextTo16(const char*text,char16_t*out,size_t capacity){size_t n=0;const unsigned char*p=(const unsigned char*)text;while(*p&&n+1<capacity){uint32_t cp=*p++;int extra=0;if(cp>=0xc2&&cp<=0xdf){cp&=31;extra=1;}else if(cp>=0xe0&&cp<=0xef){cp&=15;extra=2;}else if(cp>=0xf0&&cp<=0xf4){cp&=7;extra=3;}else if(cp>=128){cp=0xfffd;}
 bool valid=true;for(int i=0;i<extra;++i){if((*p&0xc0)!=0x80){valid=false;break;}cp=(cp<<6)|(*p++&63);}if(!valid||(extra==1&&cp<128)||(extra==2&&cp<2048)||(extra==3&&cp<65536)||cp>0x10ffff||(cp>=0xd800&&cp<=0xdfff))cp=0xfffd;
 if(cp>=65536){if(n+2>=capacity)break;cp-=65536;out[n++]=(char16_t)(0xd800+(cp>>10));out[n++]=(char16_t)(0xdc00+(cp&1023));}else out[n++]=(char16_t)cp;}out[n]=0;}
inline std::string nativeTextFrom16(const char16_t*text,size_t units,size_t bytes){std::string out;for(size_t i=0;i<units&&text[i];++i){uint32_t cp=text[i];if(cp>=0xd800&&cp<=0xdbff){if(i+1<units&&text[i+1]>=0xdc00&&text[i+1]<=0xdfff){cp=65536+((cp-0xd800)<<10)+(text[++i]-0xdc00);}else cp=0xfffd;}else if(cp>=0xdc00&&cp<=0xdfff)cp=0xfffd;
 char b[4];int n;if(cp<128){b[0]=(char)cp;n=1;}else if(cp<2048){b[0]=(char)(0xc0|(cp>>6));b[1]=(char)(0x80|(cp&63));n=2;}else if(cp<65536){b[0]=(char)(0xe0|(cp>>12));b[1]=(char)(0x80|((cp>>6)&63));b[2]=(char)(0x80|(cp&63));n=3;}else{b[0]=(char)(0xf0|(cp>>18));b[1]=(char)(0x80|((cp>>12)&63));b[2]=(char)(0x80|((cp>>6)&63));b[3]=(char)(0x80|(cp&63));n=4;}if(out.size()+n>bytes)break;out.append(b,n);}return out;}
