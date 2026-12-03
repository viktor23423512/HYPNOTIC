#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
// Small, cached RGBA strips retain all eight colour bits. Ordered rounding
// distributes sub-byte steps over neighbouring pixels instead of making bands.
inline int uiGradientPowerOfTwo(int n){int result=1;while(result<n)result*=2;return result;}
inline unsigned char uiGradientChannel(int a,int b,int row,int height,int x){
 static const unsigned char bayer[64]={0,32,8,40,2,34,10,42,48,16,56,24,50,18,58,26,12,44,4,36,14,46,6,38,60,28,52,20,62,30,54,22,3,35,11,43,1,33,9,41,51,19,59,27,49,17,57,25,15,47,7,39,13,45,5,37,63,31,55,23,61,29,53,21};
 const double t=height>1?double(std::min(row,height-1))/(height-1):0.;
 const double value=a+(b-a)*t+(bayer[(row&7)*8+(x&7)]+.5)/64.;
 return (unsigned char)std::max(0,std::min(255,(int)std::floor(value)));
}
struct UiGradientPixels{
 int height=0,radius=0,textureHeight=0,edgeWidth=0;
 std::vector<unsigned char> centre,edges;
 void build(Color top,Color bottom,int h,int r){
  height=std::max(1,std::min(1080,h));radius=std::max(0,std::min(32,std::min(r,height/2)));
  textureHeight=uiGradientPowerOfTwo(height);edgeWidth=radius?uiGradientPowerOfTwo(radius*2):0;
  centre.resize(8*textureHeight*4);edges.resize(edgeWidth*textureHeight*4);
  for(int y=0;y<textureHeight;++y){int row=std::min(y,height-1);
   for(int x=0;x<8;++x){auto*p=&centre[(y*8+x)*4];p[0]=uiGradientChannel(top.r,bottom.r,row,height,x);p[1]=uiGradientChannel(top.g,bottom.g,row,height,x);p[2]=uiGradientChannel(top.b,bottom.b,row,height,x);p[3]=255;}
   for(int x=0;x<edgeWidth;++x){int column=std::min(x,radius*2-1);int mirrored=column<radius?column:radius*2-1-column;
    float a=1;int end=row<radius?row:row>=height-radius?height-1-row:radius;
    if(end<radius){float dx=radius-mirrored-.5f,dy=radius-end-.5f;a=std::max(0.f,std::min(1.f,radius+.5f-sqrtf(dx*dx+dy*dy)));}
    auto*p=&edges[(y*edgeWidth+x)*4];int alpha=(int)(a*255+.5f);
    p[0]=(uiGradientChannel(top.r,bottom.r,row,height,column)*alpha+127)/255;p[1]=(uiGradientChannel(top.g,bottom.g,row,height,column)*alpha+127)/255;p[2]=(uiGradientChannel(top.b,bottom.b,row,height,column)*alpha+127)/255;p[3]=alpha;
   }
  }
 }
};
struct UiGradientPatch{int x,y,w,h;float u0,v0,u1,v1;bool edge;};
inline unsigned uiGradientPatches(UiGradientPatch*out,int x,int y,int w,int h,int radius){
 int r=std::max(0,std::min(32,std::min(radius,std::min(w,h)/2))),th=uiGradientPowerOfTwo(h);float v=float(h)/th;unsigned count=0;
 if(w>r*2)out[count++]={x+r,y,w-r*2,h,0,0,float(w-r*2)/8,v,false};
 if(r){int tw=uiGradientPowerOfTwo(r*2);out[count++]={x,y,r,h,0,0,float(r)/tw,v,true};out[count++]={x+w-r,y,r,h,float(r)/tw,0,float(r*2)/tw,v,true};}
 return count;
}
