#pragma once
#include <vector>
#include <algorithm>
#include <cstring>
#include <cmath>
struct StreamArtworkBounds {int x,y,w,h;};
// Only remove the recognisable flat padding surrounding a square provider
// cover. Genuine landscape/portrait artwork continues to use aspect fitting.
inline bool streamArtworkFlatBand(const unsigned char*src,int stride,int x,int y,int w,int h,bool black=false){
 if(w<=0||h<=0)return false;int low[3]={255,255,255},high[3]={0,0,0};
 for(int yy=0;yy<h;yy+=std::max(1,h/40))for(int xx=0;xx<w;xx+=std::max(1,w/40)){auto*p=&src[((y+yy)*stride+x+xx)*4];for(int c=0;c<3;++c){low[c]=std::min(low[c],int(p[c]));high[c]=std::max(high[c],int(p[c]));}}
 for(int c=0;c<3;++c)if(high[c]-low[c]>16||(black&&high[c]>12))return false;return true;
}
inline bool streamArtworkHasDetail(const unsigned char*src,int stride,int x,int y,int size){
 int low[3]={255,255,255},high[3]={0,0,0};for(int yy=0;yy<size;yy+=std::max(1,size/24))for(int xx=0;xx<size;xx+=std::max(1,size/24)){auto*p=&src[((y+yy)*stride+x+xx)*4];for(int c=0;c<3;++c){low[c]=std::min(low[c],int(p[c]));high[c]=std::max(high[c],int(p[c]));}}return high[0]-low[0]>24||high[1]-low[1]>24||high[2]-low[2]>24;
}
inline StreamArtworkBounds streamArtworkBounds(const unsigned char*src,int w,int h,bool providerPadding){
 StreamArtworkBounds full{0,0,w,h};if(!providerPadding||!src||w<32||h<32)return full;
 int top=0,bottom=h;
 // A provider can wrap a padded video thumbnail in another square image.
 if(w==h){int t=0,b=0;while(t<h/3&&streamArtworkFlatBand(src,w,0,t,w,1,true))++t;while(b<h/3&&streamArtworkFlatBand(src,w,0,h-1-b,w,1,true))++b;if(t>0&&std::abs(t-b)<=2){top=t;bottom=h-b;}}
 int size=bottom-top,pad=(w-size)/2;if(pad<4||size<32||size>=w)return full;
 if(!streamArtworkFlatBand(src,w,0,top,pad-2,size)||!streamArtworkFlatBand(src,w,w-pad+2,top,pad-2,size)||!streamArtworkHasDetail(src,w,pad,top,size))return full;
 return {pad,top,size,size};
}
inline void streamFitArtwork(const unsigned char*src,int w,int h,std::vector<unsigned char>&out,bool providerPadding=false){
 const int size=512;out.assign(size*size*4,0);for(int i=0;i<size*size;++i)out[i*4+3]=255;if(!src||w<=0||h<=0)return;
 const auto crop=streamArtworkBounds(src,w,h,providerPadding);int cw=crop.w,ch=crop.h;
 int dw=cw>=ch?size:std::max(1,cw*size/ch),dh=ch>=cw?size:std::max(1,ch*size/cw),left=(size-dw)/2,top=(size-dh)/2;
 for(int y=0;y<dh;++y)for(int x=0;x<dw;++x){float sx=std::max(0.f,std::min(cw-1.f,(x+.5f)*cw/dw-.5f)),sy=std::max(0.f,std::min(ch-1.f,(y+.5f)*ch/dh-.5f));int x0=(int)sx+crop.x,y0=(int)sy+crop.y,x1=std::min(crop.x+cw-1,x0+1),y1=std::min(crop.y+ch-1,y0+1);float fx=sx-std::floor(sx),fy=sy-std::floor(sy);for(int c=0;c<4;++c){float upper=src[(y0*w+x0)*4+c]*(1-fx)+src[(y0*w+x1)*4+c]*fx,lower=src[(y1*w+x0)*4+c]*(1-fx)+src[(y1*w+x1)*4+c]*fx;out[((top+y)*size+left+x)*4+c]=(unsigned char)(upper*(1-fy)+lower*fy+.5f);}}
}
