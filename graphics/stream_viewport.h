#pragma once
#include "ui_settings.h"
// Visualizers render in a 1920x1080 coordinate system. Fit uniformly in the
// embedded pane; fullscreen uses the actual display, with chrome overlaid.
struct StreamViewport {int x,y,w,h;};
inline StreamViewport streamFitViewport(int x,int y,int w,int h){int units=w/16<h/9?w/16:h/9;int width=units*16,height=units*9;return {x+(w-width)/2,y+(h-height)/2,width,height};}
inline StreamViewport streamVisualizerViewport(bool fullscreen){return (fullscreen||currentUiSettings().layout==1)?StreamViewport{0,0,1920,1080}:streamFitViewport(640,236,1208,530);}
