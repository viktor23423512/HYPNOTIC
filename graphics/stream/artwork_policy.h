#pragma once
#include "json.hpp"
#include <string>
#include <algorithm>
#include <stdint.h>
#include <cstdlib>
#include <cctype>
// Prefer the actual cover renderer, not a nested menu/avatar thumbnail.
inline std::string streamBestThumbnail(const nlohmann::json&root){
 using Json=nlohmann::json;const Json* images=nullptr;
 if(root.is_object()&&root.contains("thumbnail")){const auto&t=root["thumbnail"];if(t.is_object()&&t.contains("musicThumbnailRenderer")){const auto&r=t["musicThumbnailRenderer"];if(r.contains("thumbnail")&&r["thumbnail"].contains("thumbnails"))images=&r["thumbnail"]["thumbnails"];}else if(t.is_object()&&t.contains("thumbnails"))images=&t["thumbnails"];}
 std::string best;uint64_t area=0;
 auto choose=[&](const Json&list){if(!list.is_array())return;for(const auto&t:list){if(!t.is_object()||!t.contains("url")||!t["url"].is_string())continue;auto url=t["url"].get<std::string>();if(url.find("https://")!=0)continue;unsigned w=t.contains("width")&&t["width"].is_number_unsigned()?t["width"].get<unsigned>():t.contains("width")&&t["width"].is_number_integer()?(unsigned)std::max(0,t["width"].get<int>()):0;unsigned h=t.contains("height")&&t["height"].is_number_integer()?(unsigned)std::max(0,t["height"].get<int>()):0;uint64_t size=(uint64_t)w*h;if(size>=area){area=size;best=url;}}};
 if(images){choose(*images);if(!best.empty())return best;}
 auto scan=[&](auto&&self,const Json&node)->void{if(node.is_object()){auto it=node.find("thumbnails");if(it!=node.end())choose(*it);}if(node.is_structured())for(const auto&part:node)self(self,part);};scan(scan,root);return best;
}
inline std::string streamArtworkLargeUrl(std::string url){
 auto slash=url.find('/',8);if(url.find("https://")!=0||slash==std::string::npos)return url;auto host=url.substr(8,slash-8);
 if(host=="lh3.googleusercontent.com"||host=="lh3.ggpht.com"||host=="yt3.googleusercontent.com"||host=="yt3.ggpht.com"){
  auto w=url.rfind("=w");if(w!=std::string::npos){size_t end=w+2;while(end<url.size()&&isdigit((unsigned char)url[end]))++end;int width=atoi(url.c_str()+w+2);size_t hp=end;if(url.compare(hp,2,"-h")==0){size_t he=hp+2;while(he<url.size()&&isdigit((unsigned char)url[he]))++he;int height=atoi(url.c_str()+hp+2);if(width>0&&height>0&&std::max(width,height)<1024){int longest=std::max(width,height);url.replace(w+2,he-w-2,std::to_string(std::max(1,width*1024/longest))+"-h"+std::to_string(std::max(1,height*1024/longest)));}}}
 }else if(host=="i1.sndcdn.com"||host=="i2.sndcdn.com"){auto p=url.rfind("-large.");if(p!=std::string::npos)url.replace(p,7,"-t500x500.");}
 return url;
}
