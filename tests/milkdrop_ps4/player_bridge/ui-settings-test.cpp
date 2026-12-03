#include <cassert>
#include <cstdio>
#include <cstring>
#include "visualizer_library.h"
int main(){
 MilkdropBrowser milk;const char *names[]={"WAVEFORM"};VisualizerLibrary a(milk,names,1),b(milk,names,1);
 assert(a.appearance.style==0&&a.appearance.font==3&&a.appearance.layout==1&&a.appearance.theme==0&&!a.appearance.gradient()&&a.appearance.playbackMode==-1);
 for(int style=0;style<3;++style)for(int theme=0;theme<UiSettings::themeCount;++theme)for(int font=0;font<UiSettings::fontCount;++font){
  a.appearance.setStyle(style);a.appearance.theme=theme;a.appearance.setFont(font);a.appearance.hudSeconds=15;a.appearance.stats=true;
  assert(b.decode(a.encode()));assert(b.appearance.style==style&&b.appearance.font==font&&b.appearance.theme==theme&&b.appearance.stats);
 }
 a.appearance.setStyle(0);a.appearance.setFont(2);a.appearance.setStyle(1);a.appearance.setFont(5);a.appearance.setStyle(0);assert(a.appearance.font==2);assert(b.decode(a.encode()));b.appearance.setStyle(1);assert(b.appearance.font==5);
 assert(b.decode("HYPNOTIC_UI_1\nU\t4,1,10,3,1\nF\tbuiltin:0\nR\tbuiltin:0\n"));assert(b.appearance.style==0&&b.appearance.font==1&&b.appearance.styleFonts[1]==3&&b.favorite(-1)&&b.recentCount==1);
 b.appearance.setStyle(1);assert(b.appearance.font==3);b.appearance.setStyle(0);assert(b.appearance.font==1);
 for(const char *bad:{"9,0,5,2,0","0,6,5,2,0","0,0,0,2,0","0,0,5,9,0","0,0,5,2,5","0,0,5,2,0oops"}){assert(b.decode(std::string("HYPNOTIC_UI_1\nU\t")+bad+"\n"));assert(b.appearance.theme==0&&b.appearance.font==0&&b.appearance.hudSeconds==5&&!b.appearance.stats);}
 for(const char *bad:{"2,0,3","1,0,6","1,-1,3","1,0,3oops"}){assert(b.decode(std::string("HYPNOTIC_UI_1\nS\t")+bad+"\n"));assert(b.appearance.style==0&&b.appearance.font==0);}
 a.appearance.audio.volume=35;a.appearance.audio.muted=true;a.appearance.audio.bands[0]=12;a.appearance.audio.bands[4]=-12;assert(b.decode(a.encode()));assert(b.appearance.audio.packed()==a.appearance.audio.packed());
 assert(b.decode("HYPNOTIC_UI_1\nU\t4,1,10,3,1\nF\tbuiltin:0\n"));assert(b.appearance.audio.volume==100&&!b.appearance.audio.muted&&b.appearance.audio.isFlat()&&b.favorite(-1));
 for(const char *bad:{"101,0,1,0,0,0,0,0","50,2,1,0,0,0,0,0","50,0,2,0,0,0,0,0","50,0,1,13,0,0,0,0","50,0,1,0,0,0,0,0extra"}){assert(b.decode(std::string("HYPNOTIC_UI_1\nA\t")+bad+"\n"));assert(b.appearance.audio.volume==100&&b.appearance.audio.isFlat());}


 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int enabled=0;enabled<2;++enabled){a.appearance.setStyle(style);a.appearance.layout=layout;a.appearance.gradients[style]=enabled;assert(b.decode(a.encode()));assert(b.appearance.style==style&&b.appearance.layout==layout&&b.appearance.gradient()==bool(enabled));}
 assert(b.decode("HYPNOTIC_UI_1\nS\t1,2,5\n"));assert(b.appearance.style==1&&b.appearance.layout==0&&b.appearance.font==5&&!b.appearance.gradient());b.appearance.setStyle(2);assert(b.appearance.font==3&&b.appearance.gradient());
 for(const char*bad:{"9,0,1","2,99,1","2,3,7","2,3,1junk"}){assert(b.decode(std::string("HYPNOTIC_UI_1\nN\t")+bad+"\n"));assert(b.appearance.style==0&&b.appearance.layout==0);}
 assert(b.decode("HYPNOTIC_UI_1\nS\t1,0,3\nN\t2,3,1\nG\t1\nE0\t1,1\nE1\t1,0\nE2\t1,1\n"));assert(b.appearance.style==2&&b.appearance.layout==1&&b.appearance.gradient());assert(a.decode(b.encode())&&a.appearance.gradient());assert(a.encode().find("E2\t0,1\n")!=std::string::npos);assert(a.encode().find("G\t")==std::string::npos);
 puts("PASS 162 colour/font/theme combinations, 12 independent layout/gradient states, old glass-record migration, three font memories and invalid records");
}
