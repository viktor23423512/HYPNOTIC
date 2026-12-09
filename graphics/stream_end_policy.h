// Copyright (C) 2026 viktor23423512 (joomcs), HYPNOTIC contributions.
// GNU GPL version 3; author-attribution preservation under section 7(b).
// See ../ATTRIBUTION.md. Existing third-party notices and terms remain applicable.
#pragma once
#include <stdint.h>
// IsActive represents the decoder state, not the availability of the next PCM
// frame. Require a drained/stopped decoder and a quiet interval, never merely a
// network timeout or the duration returned by a search provider.
inline bool streamNativeFinished(bool hadPcm,bool paused,bool active,bool failed,int64_t pendingSeek,uint64_t quietUs){
 return hadPcm&&!paused&&!active&&!failed&&pendingSeek<0&&quietUs>=500000;
}

inline bool streamFinishRequest(uint64_t current,uint64_t completed){return completed!=0&&current==completed;}
