#define JSON_NOEXCEPTION 1
#include "stream/search_metadata.h"
#include "stream/artwork_fit.h"
#include <cassert>
#include <cstdio>
int main(){using J=nlohmann::json;J runs=J::array();auto artist=[&](const char*name,const char*id){return J{{"text",name},{"navigationEndpoint",{{"browseEndpoint",{{"browseId",id}}}}}};};runs.push_back(artist("Kevin","UC1"));runs.push_back({{"text"," \xc2\xb7 "}});runs.push_back(artist("VINI","UC2"));runs.push_back({{"text"," \xc2\xb7 "}});runs.push_back(artist("Album title","MPRE1"));runs.push_back({{"text","3:07"}});J c={{"musicResponsiveListItemFlexColumnRenderer",{{"text",{{"runs",runs}}}}}};assert(streamSearchArtist(c)=="Kevin - VINI");
 for(auto dims:{std::pair<int,int>{160,90},{90,160},{100,100}}){int w=dims.first,h=dims.second;std::vector<unsigned char>src(w*h*4,255),out;streamFitArtwork(src.data(),w,h,out);assert(out.size()==512*512*4);int l=512,t=512,rr=0,b=0;for(int y=0;y<512;++y)for(int x=0;x<512;++x)if(out[(y*512+x)*4]){l=std::min(l,x);rr=std::max(rr,x+1);t=std::min(t,y);b=std::max(b,y+1);}assert(abs((rr-l)*h-(b-t)*w)<=std::max(w,h));assert(abs(l-(512-rr))<=1&&abs(t-(512-b))<=1);}
 assert(streamSearchVideoId(J{{"playlistItemData",{{"videoId","abcdefghijk"}}}})=="abcdefghijk");assert(streamSearchVideoId(J{{"menu",{{"videoId","abcdefghijk"}}}}).empty());
 puts("PASS artist links exclude album/duration, plain line separators, landscape/portrait/square artwork keeps proportions");}
