#pragma once
#include "json.hpp"
#include <string>
// Read artist links rather than concatenating artist, album and duration.
inline std::string streamSearchArtist(const nlohmann::json& column){
 const auto& c=column.contains("musicResponsiveListItemFlexColumnRenderer")?column["musicResponsiveListItemFlexColumnRenderer"]:column;
 if(!c.is_object()||!c.contains("text")||!c["text"].is_object()||!c["text"].contains("runs"))return {};
 const auto& runs=c["text"]["runs"];if(!runs.is_array())return {};std::string result,fallback;
 for(const auto&run:runs){if(!run.is_object())continue;std::string text=run.value("text",std::string());if(fallback.empty()&&!text.empty()&&text!="Song"&&text!="Video"&&text!="Episode"&&text!="Artist"&&text.find(":")==std::string::npos&&text.find("\xe2\x80\xa2")==std::string::npos)fallback=text;
  if(!run.contains("navigationEndpoint"))continue;auto nav=run["navigationEndpoint"];if(!nav.contains("browseEndpoint"))continue;auto browse=nav["browseEndpoint"];std::string id=browse.value("browseId",std::string());std::string page;
  if(browse.contains("browseEndpointContextSupportedConfigs")){auto configs=browse["browseEndpointContextSupportedConfigs"];if(configs.contains("browseEndpointContextMusicConfig"))page=configs["browseEndpointContextMusicConfig"].value("pageType",std::string());}
  if(page=="MUSIC_PAGE_TYPE_ARTIST"||id.compare(0,2,"UC")==0){if(!result.empty())result+=" - ";result+=text;}
 }
 if(!result.empty())return result;auto end=fallback.find("\xc2\xb7");if(end!=std::string::npos)fallback.resize(end);return fallback;
}

inline std::string streamSearchVideoId(const nlohmann::json&node){
 if(node.contains("playlistItemData")&&node["playlistItemData"].is_object()){auto id=node["playlistItemData"].value("videoId",std::string());if(id.size()==11)return id;}
 if(node.contains("navigationEndpoint")){auto nav=node["navigationEndpoint"];if(nav.contains("watchEndpoint")){auto id=nav["watchEndpoint"].value("videoId",std::string());if(id.size()==11)return id;}}
 return {}; // Never turn an artist's 'start radio' menu into a song result.
}

inline double streamSearchDuration(const nlohmann::json&node){if(node.is_object()){auto it=node.find("text");if(it!=node.end()&&it->is_string()){auto text=it->get<std::string>();if(text.find(':')!=std::string::npos&&text.find_first_not_of("0123456789:")==std::string::npos){double result=0;for(size_t at=0;at<text.size();){auto end=text.find(':',at);result=result*60+atoi(text.c_str()+at);if(end==std::string::npos)break;at=end+1;}return result;}}}if(node.is_structured())for(auto&part:node){double result=streamSearchDuration(part);if(result>0)return result;}return 0;}
