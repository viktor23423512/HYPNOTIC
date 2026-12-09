// Copyright (C) 2026 viktor23423512 (joomcs), HYPNOTIC contributions.
// GNU GPL version 3; author-attribution preservation under section 7(b).
// See ../ATTRIBUTION.md. Existing third-party notices and terms remain applicable.
#pragma once
// Mode 2 means one additional play per selected song, not infinite repeat-one.
struct RepeatOnce {
 int mode=0;bool used=false;
 void setMode(int value){if(mode!=value){mode=value;used=false;}}
 void newTrack(){used=false;}
 bool consume(int value,bool automatic){setMode(value);if(automatic&&mode==2&&!used){used=true;return true;}return false;}
};
