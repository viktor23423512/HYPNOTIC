#pragma once
#include <string>
#include <stddef.h>
// Initialize system keyboard services before USB access changes the app context.
// Does not open a dialog or consume controller input. Failed setup can retry.
bool nativeTextEntryPreload();
bool nativeTextEntryBegin(const char* title,const char* initial,size_t byteLimit,bool search);
bool nativeTextEntryOpen();
// 0 pending, 1 accepted, -1 canceled, -2 platform error. Never blocks rendering.
int nativeTextEntryPoll(std::string& text);
