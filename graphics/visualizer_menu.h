#pragma once
#include "status_text.h"
#include "visualizer_library.h"
#include "modern_ui.h"
template<class Scene> void drawVisualizerLibrary(Scene *scene,const VisualizerLibrary &v,int active,const char *error){
 if(currentUiSettings().modern()){
  uiModernPanel(scene,"Visualizers",v.count?v.selection+1:0,v.count);int first=v.tab<3?3:v.tab;if(first>11)first=11;int x=128;
  for(int t=0;t<6;++t){int id=t<3?t:first+t-3;x+=uiModernTab(scene,v.tabName(id),x,id==v.tab&&!v.searching);}
  uiLabel(scene,"\x82  \x83",1792,214,24,Color{160,180,190},130,2);scene->DrawRectangle(128,280,1664,1,Color{27,45,55});
  const int start=v.selection/6*6;for(int row=start;row<v.count&&row<start+6;++row){int y=302+(row-start)*60;bool selected=row==v.selection;if(selected){scene->DrawRectangle(116,y-2,1688,54,Color{0,55,72});scene->DrawRectangle(116,y+11,3,26,Color{0,200,230});}char number[16];snprintf(number,sizeof(number),"%02d",row+1);uiBoxLabel(scene,number,{143,y-2,50,54},21,selected?Color{0,200,230}:Color{119,144,161});uiBoxLabel(scene,v.name(v.rows[row]),{210,y-2,1400,54},28);if(v.rows[row]==active)uiBoxLabel(scene,"\x88",{1650,y-2,48,54},24,Color{0,200,230},1);uiModernStar(scene,1757,y+25,v.favorite(v.rows[row]));}
  if(!v.count)uiLabel(scene,v.searching?"No matching presets":v.tab==1?"Press R3 on a preset to add a favorite":v.tab==2?"Your recent visualizers will appear here":"No presets in this folder",128,345,26);
  if(error&&*error)uiLabel(scene,error,128,661,20,Color{160,180,190},1600);else if(v.searching)uiLabel(scene,v.query.c_str(),128,661,20);
  uiModernFooter(scene,"\x80\x81 Browse      \x82\x83 Category      X Apply      R3 Favorite      \x8e Search");return;
 }
 scene->DrawRectangle(48,164,1824,636,Color{4,10,16});drawStatusText(scene,"HYPNOTIC / VISUALIZERS",194,72,45);
 char text[120];snprintf(text,sizeof(text),"%u / %u",v.count?v.selection+1:0,v.count);drawStatusText(scene,text,194,1620,12);
 int first=v.tab-2;if(first<0)first=0;if(first>VisualizerLibrary::tabCount-5)first=VisualizerLibrary::tabCount-5;
 drawStatusText(scene,"\x82",254,72,1);drawStatusText(scene,"\x83",254,1812,1);
 for(int t=first;t<first+5;++t){int x=120+(t-first)*330;bool selected=t==v.tab&&!v.searching;uiFolderTab(scene,v.tabName(t),x,selected);}
 scene->DrawRectangle(64,288,1792,3,Color{0,200,230});
 const int start=v.selection/6*6;
 if(v.searching){snprintf(text,sizeof(text),"SEARCH: %.72s",v.query.c_str());drawStatusText(scene,text,310,80,88);}
 for(int row=start;row<v.count&&row<start+6;++row){int y=356+(row-start)*54;bool selected=row==v.selection;if(selected){scene->DrawRectangle(64,y-10,1792,44,Color{0,55,72});scene->DrawRectangle(64,y-10,4,44,Color{0,200,230});}
  snprintf(text,sizeof(text),"%02u",row+1);uiBoxStatus(scene,text,{80,y-10,72,44},4);uiBoxStatus(scene,v.name(v.rows[row]),{164,y-10,1422,44},79);
  if(v.rows[row]==active)uiBoxStatus(scene,"\x88",{1716,y-10,40,44},1,Color{0,200,230},1);if(v.favorite(v.rows[row]))uiBoxStatus(scene,"\x8b",{1780,y-10,40,44},1,Color{0,200,230},1);
 }
 if(!v.count)drawStatusText(scene,v.searching?"NO MATCHING PRESETS":v.tab==1?"NO FAVORITES - PRESS R3 ON A PRESET TO ADD ONE":v.tab==2?"APPLIED VISUALIZERS WILL APPEAR HERE":"NO IMPORTS - USB / HYPNOTIC / PRESETS",402,80,94);
 if(error&&*error){snprintf(text,sizeof(text),"PRESET UNAVAILABLE - %.77s",error);drawStatusText(scene,text,700,80,96);}
 else if(v.searching)drawStatusText(scene,"\x86 BACK TO FOLDER - \x8e EDIT SEARCH",700,80,88);
 else{const int id=v.selected();if(id==-5)drawStatusText(scene,"\x85 MATRIX SETTINGS",700,80,35);else if(id==-6||id==-7||id==-10)drawStatusText(scene,"\x85 SETTINGS",700,80,35);else if(id==-9)drawStatusText(scene,"\x85 RAIN ON / OFF",700,80,35);else if(v.tab==13)drawStatusText(scene,"\x85 RESCAN IMPORTS",700,80,35);}
 scene->DrawRectangle(64,744,1792,2,Color{27,45,55});drawStatusText(scene,"\x82\x83 FOLDERS  \x80\x81 PRESETS  X APPLY  R3 FAVORITE  \x8e SEARCH  \x86 CLOSE",768,80,98);
}
