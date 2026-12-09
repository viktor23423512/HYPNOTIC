// Copyright (C) 2026 viktor23423512 (joomcs), HYPNOTIC contributions.
// GNU GPL version 3; author-attribution preservation under section 7(b).
// See ../ATTRIBUTION.md. Existing third-party notices and terms remain applicable.
#pragma once
#include "track_library.h"
#include "repeat_once.h"
struct TrackSequence {
 int order[TrackLibrary::capacity]={},count=0,position=0,folder=-2;bool shuffled=false;unsigned random=0x4859504e;
 RepeatOnce once;int onceTrack=-1;unsigned repeatRevision=0;
 void observeRepeat(unsigned revision){if(revision!=repeatRevision){repeatRevision=revision;once.newTrack();}}
 unsigned nextRandom(){random^=random<<13;random^=random>>17;random^=random<<5;return random;}
 void mix(){for(int i=count-1;i>1;--i){int j=1+nextRandom()%i;int t=order[i];order[i]=order[j];order[j]=t;}}
 void prepare(const TrackLibrary &tracks,int current,bool shuffle){
  if(current<0 || current>=tracks.count){count=0;return;}
  if(onceTrack!=current){onceTrack=current;once.newTrack();}
  const int parent=tracks.folder[current];
  if(folder!=parent || shuffled!=shuffle || !count){folder=parent;shuffled=shuffle;count=0;
   for(int i=0;i<tracks.count;++i)if(tracks.folder[i]==parent)order[count++]=i;
   if(shuffle){for(int i=0;i<count;++i)if(order[i]==current){int t=order[0];order[0]=current;order[i]=t;break;}mix();}
  }
  for(int i=0;i<count;++i)if(order[i]==current){position=i;return;}
 }
 // Normal playback wraps the album/folder. 1 loops this song, 2 replays once.
 // Manual next/previous always move.
 int advance(const TrackLibrary &tracks,int current,int delta,bool shuffle,int repeat,bool automatic){
  prepare(tracks,current,shuffle);if(!count)return -1;if(automatic&&repeat==1){once.setMode(repeat);return current;}if(once.consume(repeat,automatic))return current;if(!automatic)once.newTrack();
  int next=position+delta;
  if(automatic && next>=count && shuffle && count>1){int last=order[position];order[position]=order[0];order[0]=last;mix();position=0;return order[++position];}
  next%=count;if(next<0)next+=count;position=next;return order[position];
 }
};
