// ABI declarations adapted from shadPS4, Copyright 2024 shadPS4 Emulator Project.
// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
struct AvAudio {uint16_t channels;uint8_t reserved[2];uint32_t rate,size;char language[4];};
union AvDetails {uint8_t reserved[16];AvAudio audio;};
struct AvFrame {uint8_t* data;uint8_t reserved[4];uint64_t timestamp;AvDetails details;};
struct AvMemory {void* object;void*(*allocate)(void*,uint32_t,uint32_t);void(*deallocate)(void*,void*);void*(*allocateTexture)(void*,uint32_t,uint32_t);void(*deallocateTexture)(void*,void*);};
struct AvFile {void* object;int32_t(*open)(void*,const char*);int32_t(*close)(void*);int32_t(*read)(void*,uint8_t*,uint64_t,uint32_t);uint64_t(*size)(void*);};
struct AvEvent {void* object;void(*callback)(void*,uint32_t,int32_t,void*);};
struct AvInit {AvMemory memory;AvFile file;AvEvent event;uint32_t debug,priority;int32_t videoBuffers;bool autoStart;uint8_t reserved[3];const char* language;};
struct AvDecoder {uint8_t type[4],parameters[28];};
struct AvPost {uint32_t demuxVideoBufferSize;AvDecoder video,audio;uint32_t http,ssl;uint8_t reserved[56];};
struct AvUri {const char* name;uint32_t length;};
struct AvSource {AvUri uri;uint8_t reserved1[64];int32_t type;uint8_t reserved2[44];};
static_assert(sizeof(AvFrame)==40,"AvFrame ABI");
static_assert(sizeof(AvInit)==120,"AvInit ABI");
static_assert(sizeof(AvSource)==128,"AvSource ABI");
static_assert(offsetof(AvPost,http)==68,"AvPost HTTP ABI");
extern "C" {
int32_t sceAvPlayerSetLogCallback(int(*)(void*,const char*,va_list),void*);
void* sceAvPlayerInit(AvInit*);
int32_t sceAvPlayerPostInit(void*,AvPost*);
int32_t sceAvPlayerAddSourceEx(void*,uint32_t,AvSource*);
bool sceAvPlayerGetAudioData(void*,AvFrame*);
bool sceAvPlayerIsActive(void*);
uint64_t sceAvPlayerCurrentTime(void*);
int32_t sceAvPlayerPause(void*);
int32_t sceAvPlayerResume(void*);
int32_t sceAvPlayerStop(void*);
int32_t sceAvPlayerClose(void*);
int32_t sceAvPlayerJumpToTime(void*,uint64_t);
}
