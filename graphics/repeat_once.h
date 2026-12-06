#pragma once
// Mode 2 means one additional play per selected song, not infinite repeat-one.
struct RepeatOnce {
 int mode=0;bool used=false;
 void setMode(int value){if(mode!=value){mode=value;used=false;}}
 void newTrack(){used=false;}
 bool consume(int value,bool automatic){setMode(value);if(automatic&&mode==2&&!used){used=true;return true;}return false;}
};
