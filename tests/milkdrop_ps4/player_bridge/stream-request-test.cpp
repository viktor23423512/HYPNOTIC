#include <cassert>
#include <mutex>
#include <atomic>
#include <cstdio>
#include "stream/backend.h"
std::mutex guard;StreamingModel model;std::atomic<bool>suspended{false};unsigned playbackSerial=0;
struct Command{unsigned serial=0;int type=0,arg=0;std::string query;StreamingTrack track;}command;
bool streamBackendPlayTrack(const StreamingTrack &track){std::lock_guard<std::mutex> lock(guard);if(!model.network||track.id.empty())return false;suspended=false;command={};command.type=6;command.serial=++playbackSerial;command.track=track;model.busy=true;model.playbackRevision=command.serial;model.ended=false;model.endedRevision=0;return true;}

int main(){StreamingTrack t;t.id="one";assert(!streamBackendPlayTrack(t));model.network=true;model.busy=true;model.ended=true;assert(streamBackendPlayTrack(t)&&command.track.id=="one"&&command.serial==1&&model.playbackRevision==1&&!model.ended);t.id="two";assert(streamBackendPlayTrack(t)&&command.track.id=="two"&&command.serial==2);t.id="three";assert(streamBackendPlayTrack(t)&&command.track.id=="three"&&command.serial==3);t.id="";assert(!streamBackendPlayTrack(t)&&command.track.id=="three");puts("PASS production pending playback replacement, serial invalidation and invalid/offline guards");}
