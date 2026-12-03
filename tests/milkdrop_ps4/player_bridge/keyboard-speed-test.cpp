#include "music_search_input.h"
#include "menu_repeat.h"
#include <cassert>
#include <cstdio>
int main(){constexpr uint32_t right=1,erase=2;AppKeyboardRepeat faster;MenuRepeat old;int fastSteps=0,oldSteps=0;for(uint64_t t=0;t<=1000000;t+=8000){fastSteps+=bool(faster.update(right,right,erase,t)&right);oldSteps+=bool(old.update(right,right,right,t,0)&right);}assert(fastSteps>=14&&fastSteps>oldSteps*3);
 faster.reset();assert(!faster.update(erase,erase,erase,0));assert(!faster.update(erase,erase,erase,139999));assert(faster.update(erase,erase,erase,140000)==erase);assert(!faster.update(erase,erase,erase,184999));assert(faster.update(erase,erase,erase,185000)==erase);faster.update(0,erase,erase,200000);assert(!faster.update(erase,erase,erase,210000));assert(!faster.update(erase,erase,erase,349999));assert(faster.update(erase,erase,erase,350000)==erase);
 MusicSearchInput k;k.start("");assert(k.selected==10);k.selected=30+4;k.move(0,1);assert(k.selected==42);k.move(0,-1);assert(k.selected==34);k.selected=4;k.move(0,-1);assert(k.selected==42);k.move(0,1);assert(k.selected==4);
 printf("PASS keyboard: %d held-direction steps vs %d previous in one second; fast UTF-8 delete timing/release reset, Q-first selection and aligned vertical wrapping\n",fastSteps,oldSteps);
}
