#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <vector>
#include <set>
#include <algorithm>
struct Color{unsigned char r,g,b;};
#include "ui_gradient.h"
using GLuint=unsigned;static constexpr unsigned GL_TEXTURE_2D=1,GL_TEXTURE_WRAP_S=2,GL_REPEAT=3;
static unsigned uploads=0,deletes=0,draws=0,nextId=1;static bool allocationFailure=false;static std::set<unsigned>live;
void glDeleteTextures(int,const GLuint*p){assert(live.erase(*p));++deletes;}
void glTexParameteri(unsigned target,unsigned param,unsigned value){assert(target==GL_TEXTURE_2D&&param==GL_TEXTURE_WRAP_S&&value==GL_REPEAT);}
struct GpuScene{
 struct Sprite{float x,y,w,h,u0,v0,u1,v1,opacity;};
 struct UiGradientCache{GLuint centre=0,edges=0;unsigned top=0,bottom=0;int height=0,radius=0;uint64_t used=0;};
 UiGradientCache uiGradients[16];uint64_t uiGradientSerial=0;bool uiGradientUnavailable=false;
 void flush(){}
 GLuint createTexture(int w,int h,const unsigned char*rgba,bool repeat){assert(w>0&&h>0&&!(w&(w-1))&&!(h&(h-1))&&rgba&&!repeat);++uploads;if(allocationFailure)return 0;live.insert(nextId);return nextId++;}
 void drawSprites(GLuint id,const Sprite*p,unsigned n,bool additive){assert(live.count(id)&&n==1&&!additive&&p->opacity==1&&p->w>0&&p->h>0&&p->u1>=p->u0&&p->v0==0&&p->v1>0&&p->v1<=1);++draws;}
 bool DrawUiGradient(int,int,int,int,Color,Color,int);
};
bool GpuScene::DrawUiGradient(int x,int y,int w,int h,Color top,Color bottom,int radius){
 if(w<=0||h<=0||h>1080||uiGradientUnavailable)return false;
 const int r=std::max(0,std::min(32,std::min(radius,std::min(w,h)/2)));
 const unsigned a=(unsigned(top.r)<<16)|(unsigned(top.g)<<8)|top.b,b=(unsigned(bottom.r)<<16)|(unsigned(bottom.g)<<8)|bottom.b;
 UiGradientCache*entry=nullptr;
 for(auto&candidate:uiGradients)if(candidate.centre&&candidate.top==a&&candidate.bottom==b&&candidate.height==h&&candidate.radius==r){entry=&candidate;break;}
 flush();
 if(!entry){
  entry=&uiGradients[0];for(auto&candidate:uiGradients)if(candidate.used<entry->used)entry=&candidate;
  if(entry->centre)glDeleteTextures(1,&entry->centre);if(entry->edges)glDeleteTextures(1,&entry->edges);*entry=UiGradientCache{};
  UiGradientPixels pixels;pixels.build(top,bottom,h,r);
  entry->centre=createTexture(8,pixels.textureHeight,pixels.centre.data(),false);
  if(entry->centre)glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
  if(r)entry->edges=createTexture(pixels.edgeWidth,pixels.textureHeight,pixels.edges.data(),false);
  if(!entry->centre||(r&&!entry->edges)){if(entry->centre)glDeleteTextures(1,&entry->centre);if(entry->edges)glDeleteTextures(1,&entry->edges);*entry=UiGradientCache{};uiGradientUnavailable=true;return false;}
  entry->top=a;entry->bottom=b;entry->height=h;entry->radius=r;
 }
 entry->used=++uiGradientSerial;UiGradientPatch patches[3];unsigned count=uiGradientPatches(patches,x,y,w,h,r);
 for(unsigned i=0;i<count;++i){const auto&p=patches[i];Sprite sprite{float(p.x),float(p.y),float(p.w),float(p.h),p.u0,p.v0,p.u1,p.v1,1};drawSprites(p.edge?entry->edges:entry->centre,&sprite,1,false);}
 return true;
}

int main(){unsigned checks=0;
 for(int h:{1,2,43,84,240,832,1080})for(int radius:{0,6,10,24,32}){
  UiGradientPixels p;p.build({4,31,43},{11,12,15},h,radius);assert(p.textureHeight>=h&&!(p.textureHeight&(p.textureHeight-1)));
  assert(p.centre.size()==8u*p.textureHeight*4&&p.edges.size()==(unsigned)p.edgeWidth*p.textureHeight*4);
  for(int x=0;x<8;++x){auto*top=&p.centre[x*4];assert(top[0]==4&&top[1]==31&&top[2]==43&&top[3]==255);auto*bottom=&p.centre[((h-1)*8+x)*4];if(h>1)assert(bottom[0]==11&&bottom[1]==12&&bottom[2]==15&&bottom[3]==255);}
  for(size_t i=0;i<p.edges.size();i+=4)for(int c=0;c<3;++c)assert(p.edges[i+c]<=p.edges[i+3]);
  if(p.radius>2)assert(p.edges[3]==0);
  UiGradientPatch patches[3];auto n=uiGradientPatches(patches,70,100,600,h,p.radius);assert(n>=1&&n<=3);int total=0;for(unsigned i=0;i<n;++i){auto&s=patches[i];assert(s.y==100&&s.h==h&&s.x>=70&&s.x+s.w<=670);total+=s.w;}assert(total==600);++checks;
 }
 // Neighbouring full-colour rows change by at most two byte levels, including
 // ordered rounding; RGB565 previously jumped by up to eight levels.
 UiGradientPixels p;p.build({4,31,43},{11,12,15},1080,24);
 for(int y=1;y<1080;++y)for(int x=0;x<8;++x)for(int c=0;c<3;++c)assert(abs(int(p.centre[(y*8+x)*4+c])-p.centre[((y-1)*8+x)*4+c])<=2);
 for(int y=0;y<1072;y+=8)for(int c=0;c<3;++c){double sum=0;for(int yy=y;yy<y+8;++yy)for(int x=0;x<8;++x)sum+=p.centre[(yy*8+x)*4+c];int a[]={4,31,43},b[]={11,12,15};double expected=a[c]+(b[c]-a[c])*(y+3.5)/1079;assert(fabs(sum/64-expected)<.6);}
 GpuScene gpu;Color top{4,31,43},bottom{11,12,15};assert(gpu.DrawUiGradient(100,100,600,240,top,bottom,24));assert(uploads==2&&draws==3);
 unsigned warmUploads=uploads;for(int frame=0;frame<1000;++frame)assert(gpu.DrawUiGradient(100,100,600,240,top,bottom,24));assert(uploads==warmUploads&&draws==3003);
 assert(gpu.DrawUiGradient(0,0,1920,1080,top,bottom,0));assert(uploads==3&&draws==3004);
 // Reuse is independent of panel width. More than sixteen distinct keys evict
 // old entries and retain a bounded maximum of two textures per cache slot.
 assert(gpu.DrawUiGradient(10,20,900,240,top,bottom,24));assert(uploads==3);
 for(int i=1;i<40;++i)assert(gpu.DrawUiGradient(10,20,600,240,Color{4,(unsigned char)(31+i),43},bottom,24));assert(live.size()<=32&&deletes>0);
 GpuScene failed;allocationFailure=true;unsigned before=uploads;assert(!failed.DrawUiGradient(0,0,100,100,top,bottom,10));unsigned after=uploads;assert(after>before);assert(!failed.DrawUiGradient(0,0,100,100,top,bottom,10)&&uploads==after);
 printf("PASS %u gradient geometries, full-colour endpoints, smooth dither averages, premultiplied round corners; 1000 warm frames with zero uploads; at most 3 draws/panel; bounded cache and allocation-failure fallback\n",checks);
}
