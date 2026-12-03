// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
// No platform dependencies: also exercised in the Windows test harness.
struct PcmStream {
 double phase=0;unsigned used=0;short block[2048];
 void reset(){phase=0;used=0;}
 bool feed(const short* input,unsigned frames,unsigned channels,unsigned rate,
           bool(*sink)(void*,const short*),void* object,unsigned& produced){
  produced=0;if(!input||!sink||!frames||(channels!=1&&channels!=2)||rate<8000||rate>96000)return false;
  const double step=(double)rate/48000;
  for(;phase<frames;phase+=step){unsigned i=(unsigned)phase,j=i+1<frames?i+1:i;double mix=phase-i;
   for(unsigned c=0;c<2;c++){unsigned channel=c<channels?c:channels-1;block[used*2+c]=(short)(input[i*channels+channel]*(1-mix)+input[j*channels+channel]*mix);}
   used++;produced++;if(used==1024){used=0;if(!sink(object,block))return false;}
  }
  phase-=frames;return true;
 }
};
