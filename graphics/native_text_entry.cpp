#include "native_text_entry.h"
#include "native_text_codec.h"
#include <orbis/ImeDialog.h>
#include <orbis/CommonDialog.h>
#include <orbis/Sysmodule.h>
#include <orbis/UserService.h>
#include <orbis/SystemService.h>
#include <stdio.h>
#include <string.h>
#include <stddef.h>
namespace {
bool opened=false,modules=false,commonReady=false;size_t limit=63;unsigned missingFrames=0;int32_t dialogUser=-1;
// Explicit UTF-16 storage: the target C++ wchar_t ABI is not assumed.
alignas(8) char16_t input[2049]={},titleText[128]={},placeholder[2]={};
static_assert(sizeof(OrbisImeDialogSetting)==96,"IME dialog ABI size");
static_assert(offsetof(OrbisImeDialogSetting,inputTextBuffer)==40,"IME text buffer ABI");
}
bool nativeTextEntryOpen(){return opened;}
bool nativeTextEntryPreload(){
 if(commonReady&&modules&&dialogUser>=0)return true;
 // CommonDialog/IME establish their client context under the app's original
 // identity, before the USB worker elevates filesystem access process-wide.
 int32_t user=-1;int userResult=sceUserServiceGetInitialUser(&user);
 if(userResult<0||user<0){printf("HYPNOTIC IME preload user unavailable 0x%08x\n",(unsigned)userResult);return false;}
 if(!commonReady){int ret=sceSysmoduleLoadModuleInternal(ORBIS_SYSMODULE_INTERNAL_COMMON_DIALOG);printf("HYPNOTIC common dialog module 0x%08x\n",(unsigned)ret);if(ret<0)return false;ret=sceCommonDialogInitialize();printf("HYPNOTIC common dialog init 0x%08x\n",(unsigned)ret);if(ret<0)return false;commonReady=true;}
 if(!modules){int ret=sceSysmoduleLoadModule(ORBIS_SYSMODULE_IME_DIALOG);printf("HYPNOTIC keyboard module 0x%08x\n",(unsigned)ret);if(ret<0)return false;ret=sceSysmoduleLoadModule(ORBIS_SYSMODULE_IME_BACKEND);printf("HYPNOTIC keyboard backend 0x%08x\n",(unsigned)ret);if(ret<0)return false;modules=true;}
 dialogUser=user;
 int32_t assignment=-1;int result=sceSystemServiceParamGetInt(ORBIS_SYSTEM_SERVICE_PARAM_ID_ENTER_BUTTON_ASSIGN,&assignment);
 printf("HYPNOTIC IME preload v1 ready user %d assignment %d query 0x%08x\n",dialogUser,assignment,(unsigned)result);
 return true;
}
bool nativeTextEntryBegin(const char* title,const char* initial,size_t byteLimit,bool search){
 if(opened||!byteLimit||!nativeTextEntryPreload())return false;limit=byteLimit<2048?byteLimit:2048;
 int32_t assignment=-1;int assignmentResult=sceSystemServiceParamGetInt(ORBIS_SYSTEM_SERVICE_PARAM_ID_ENTER_BUTTON_ASSIGN,&assignment);printf("HYPNOTIC keyboard button assignment %d query 0x%08x (0 Circle, 1 Cross)\n",assignment,(unsigned)assignmentResult);
 memset(input,0,sizeof(input));nativeTextTo16(initial,input,limit+1);nativeTextTo16(title,titleText,128);
 OrbisImeDialogSetting p={};p.userId=dialogUser;p.type=ORBIS_TYPE_DEFAULT;p.enterLabel=search?ORBIS_BUTTON_LABEL_SEARCH:ORBIS_BUTTON_LABEL_DEFAULT;p.maxTextLength=limit;p.inputTextBuffer=reinterpret_cast<wchar_t*>(input);p.title=reinterpret_cast<const wchar_t*>(titleText);p.placeholder=reinterpret_cast<const wchar_t*>(placeholder);p.posx=960;p.posy=540;p.horizontalAlignment=ORBIS_H_CENTER;p.verticalAlignment=ORBIS_V_CENTER;
 int ret=sceImeDialogInit(&p,nullptr);printf("HYPNOTIC keyboard open 0x%08x\n",(unsigned)ret);opened=ret>=0;missingFrames=0;return opened;
}
int nativeTextEntryPoll(std::string&text){if(!opened)return -2;auto status=sceImeDialogGetStatus();if(status==ORBIS_DIALOG_STATUS_RUNNING){missingFrames=0;return 0;}if(status==ORBIS_DIALOG_STATUS_NONE&&++missingFrames<300)return 0;
 OrbisDialogResult result={};int ret=status==ORBIS_DIALOG_STATUS_STOPPED?sceImeDialogGetResult(&result):-1;int end=sceImeDialogTerm();printf("HYPNOTIC keyboard result 0x%08x end %d term 0x%08x\n",(unsigned)ret,(int)result.endstatus,(unsigned)end);opened=false;if(ret<0)return -2;if(result.endstatus!=ORBIS_DIALOG_OK)return -1;text=nativeTextFrom16(input,2049,limit);return 1;
}
