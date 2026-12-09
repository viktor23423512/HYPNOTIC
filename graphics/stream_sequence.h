// Copyright (C) 2026 viktor23423512 (joomcs), HYPNOTIC contributions.
// GNU GPL version 3; author-attribution preservation under section 7(b).
// See ../ATTRIBUTION.md. Existing third-party notices and terms remain applicable.
#pragma once
#include <algorithm>
#include <numeric>
#include <stdint.h>
#include <vector>
#include "repeat_once.h"

// A shuffle cycle visits every entry once; previous follows the same order.
// Entries are indices, so duplicate tracks remain separate queue items.
struct StreamSequence {
 std::vector<int> order;
 int position=-1;
 bool shuffled=false;
 RepeatOnce once;
 uint32_t random=0x72319a;
 uint32_t nextRandom(){random^=random<<13;random^=random>>17;random^=random<<5;return random;}
 void mix(int first){for(int i=(int)order.size()-1;i>first;--i)std::swap(order[i],order[first+nextRandom()%(i-first+1)]);}
 void reset(int count,int current,bool shuffle){
  once.newTrack();order.resize(count);std::iota(order.begin(),order.end(),0);shuffled=shuffle;position=current;
  if(shuffle&&count){if(current>=0&&current<count){std::swap(order[0],order[current]);position=0;mix(1);}else{position=-1;mix(0);}}
 }
 int current()const{return position>=0&&position<(int)order.size()?order[position]:-1;}
 // Normal playback wraps the list. 1 loops the current song, 2 replays once.
 // Explicit next/previous always move, even while the current song is looped.
 int advance(int direction,bool automatic,int repeat){
  if(order.empty())return -1;
  if(automatic&&repeat==1&&current()>=0){once.setMode(repeat);return current();}
  if(current()>=0&&once.consume(repeat,automatic))return current();
  once.setMode(repeat);
  int next=position+(direction<0?-1:1);
  if(next<0||next>=(int)order.size()){
   if(shuffled&&direction>0&&order.size()>1){int last=current();mix(0);if(order[0]==last)std::swap(order[0],order[1]);next=0;}
   else next=next<0?(int)order.size()-1:0;
  }
  position=next;once.newTrack();return current();
 }
 void append(int index){
  order.push_back(index);
  if(shuffled){int first=std::max(0,position+1);int at=first+nextRandom()%(order.size()-first);std::swap(order[at],order.back());}
 }
 void remove(int index){
  auto it=std::find(order.begin(),order.end(),index);if(it==order.end())return;
  int at=it-order.begin();order.erase(it);if(at<=position)--position;
  for(int&value:order)if(value>index)--value;
 }
 void reorder(int a,int b,int current){
  if(shuffled){for(int&value:order){if(value==a)value=b;else if(value==b)value=a;}}
  else if(current>=0)position=current; // Keep a removed-current cursor between its neighbours.
 }
};
