#pragma once
#include "modern_ui.h"
#include "stream_player_state.h"
#include "stream_viewport.h"
#include <vector>
#include <string>

inline std::vector<std::string> streamWrapLyric(const std::string&text,int width,int size){
 std::vector<std::string>rows;size_t at=0;
 while(at<text.size()){
  while(at<text.size()&&text[at]==' ')++at;
  if(at>=text.size())break;
  size_t begin=at,lastSpace=std::string::npos;int pixels=0,count=0;
  while(at<text.size()&&text[at]!='\n'){
   int end=(int)at;unsigned c=uiDecode(text.c_str(),end,(int)text.size());
   int next=currentUiSettings().font<3?((count+1)*18*size/24-count*18*size/24):uiGlyphAdvance(c,currentUiSettings().font,size);
   if(pixels+next>width&&at>begin)break;
   if(text[at]==' ')lastSpace=at;
   pixels+=next;++count;at=end;if(at-begin>=700)break;
  }
  if(at<text.size()&&text[at]!='\n'&&lastSpace!=std::string::npos&&lastSpace>begin)at=lastSpace;
  auto line=text.substr(begin,at-begin);while(!line.empty()&&line.back()==' ')line.pop_back();rows.push_back(line);
  if(at<text.size()&&(text[at]=='\n'||text[at]==' '))++at;
  if(at==begin)++at;
 }
 if(rows.empty())rows.push_back("");return rows;
}

struct StreamLyricLayout{
 std::vector<std::vector<std::string>>lines;std::vector<float>centres;
 int lineHeight=0;
 void build(const StreamingExtras&extras,int width,int size,int rowHeight,int padding){
  lines.clear();centres.clear();lineHeight=rowHeight;float y=0;
  for(auto&lyric:extras.lyrics){auto rows=streamWrapLyric(lyric.text,width,size);float height=rows.size()*lineHeight;centres.push_back(y+height/2);y+=height+padding;lines.push_back(std::move(rows));}
 }
 float offset(bool synced,double position)const{
  if(lines.empty())return 0;
  if(!synced){ // Scroll the whole wrapped text, including a single long paragraph.
   float first=lineHeight/2.f,last=centres.back()+(lines.back().size()-1)*lineHeight/2.f;
   return first+(last-first)*std::max(0.,std::min(1.,position));
  }
  position=std::max(0.,std::min((double)centres.size()-1,position));
  int index=(int)position,next=std::min((int)centres.size()-1,index+1);
  return centres[index]+(centres[next]-centres[index])*(position-index);
 }
 int estimatedLine(float offset)const{
  int index=0;for(unsigned i=1;i<lines.size();++i)if(offset>=centres[i]-lines[i].size()*lineHeight/2.f)index=i;
  return index;
 }
};

template<class Scene>struct StreamLyricClip{
 Scene*s;int left,top,right,bottom;
 void DrawRectangle(int x,int y,int w,int h,Color c){int r=std::min(right,x+w),b=std::min(bottom,y+h);x=std::max(left,x);y=std::max(top,y);if(r>x&&b>y)s->DrawRectangle(x,y,r-x,b-y,c);}
 Color TextBackground(int x,int y)const{return uiTextBackground(s,x,y,0);}
};

template<class Scene>void drawStreamLyrics(Scene*s,const StreamingUiState&u,const StreamingModel&m,uint64_t now,bool hudVisible=false){
 if(!m.extras||m.extras->lyrics.empty())return;
 const bool immersive=currentUiSettings().layout==1,large=u.fullscreen||immersive;
 const auto pane=streamVisualizerViewport(u.fullscreen);
 int width=u.fullscreen?1728:immersive?1584:pane.w-48,maximum=immersive?88:large?52:32,lineHeight=immersive?104:large?64:38,padding=immersive?28:large?36:20;
 int top=u.fullscreen?(hudVisible?164:72):immersive?164:pane.y+16,bottom=u.fullscreen?(hudVisible?816:1008):immersive?816:pane.y+pane.h-16,centre=u.fullscreen?540:(top+bottom)/2;
 StreamLyricClip<Scene>clip{s,u.fullscreen?96:immersive?240:pane.x+24,top,u.fullscreen?1824:immersive?1824:pane.x+pane.w-24,bottom};
 struct Cache{const StreamingExtras*key=nullptr;int width=0,size=0,font=-1;std::string id;StreamLyricLayout layout;};static Cache cache;
 if(cache.id!=m.extras->id||cache.key!=m.extras.get()||cache.width!=width||cache.size!=maximum||cache.font!=currentUiSettings().font){
  cache.key=m.extras.get();cache.id=m.extras->id;cache.width=width;cache.size=maximum;cache.font=currentUiSettings().font;
  cache.layout.build(*m.extras,width,maximum,lineHeight,padding);
 }
 const auto&layout=cache.layout;float offset=layout.offset(m.extras->synced,u.lyricPosition(m,now));
 if(!u.manualLyrics&&u.instrumental(m))return;
 int current=m.extras->synced?u.activeLyric(m):layout.estimatedLine(offset);
 for(unsigned i=0;i<layout.lines.size();++i){
  if(StreamingUiState::instrumentalText(m.extras->lyrics[i].text))continue;
  float y=centre+layout.centres[i]-offset-layout.lines[i].size()*lineHeight/2.f;
  int first=std::max(0,(int)std::floor((top-y)/lineHeight)),last=std::min((int)layout.lines[i].size(),(int)std::ceil((bottom-y)/lineHeight));
  if(first>=last)continue;
  int size=immersive?(i==(unsigned)current?88:44):large?(i==(unsigned)current?52:44):(i==(unsigned)current?32:25);
  Color c=uiColor(i==(unsigned)current?Color{0,200,230}:Color{160,180,190});
  int opacity=UiSettings::bound(u.lyricsOpacity,0,100)*(i==(unsigned)current?100:65)/100;c.r=c.r*opacity/100;c.g=c.g*opacity/100;c.b=c.b*opacity/100;
  for(int row=first;row<last;++row){const auto&line=layout.lines[i][row];int align=UiSettings::bound(u.lyricAlignment,0,2);uiBoxLabel(&clip,line.c_str(),{clip.left,(int)(y+row*lineHeight),clip.right-clip.left,lineHeight},size,c,align);}
 }
}
