// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <string>
#include <vector>
#include <stdint.h>
#include <memory>
struct StreamingTrack {std::string id,title,artist,source,artwork;double duration=0;bool available=true;};
struct StreamingLyric{std::string text;double start=-1,end=-1;};
struct StreamingExtras{std::string id,lyricsStatus;bool synced=false;int width=0,height=0;std::vector<unsigned char> cover;std::vector<StreamingLyric> lyrics;};
struct StreamingModel {std::vector<StreamingTrack> tracks;StreamingTrack current;std::shared_ptr<const StreamingExtras> extras;std::string status="Starting native services...";bool busy=false,playing=false,paused=false,network=false,ended=false;double seconds=0;uint64_t pcmFrames=0,playbackRevision=0,endedRevision=0;};
bool streamBackendPreload();
bool streamBackendStart(int user);
void streamBackendShutdown();
StreamingModel streamBackendSnapshot();
bool streamBackendSearch(const std::string& query,int source);
bool streamBackendPlay(int index);
bool streamBackendPause();
bool streamBackendStop();
bool streamBackendSeek(int deltaSeconds);

bool streamBackendPlayTrack(const StreamingTrack &track);

bool streamBackendOutputReleased();
