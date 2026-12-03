// Main-thread system keyboard service. Caller keeps presenting frames/audio,
// while consuming controller state so the confirmation press cannot leak out.
static int nativeTextOwner=0;
static uint64_t nativeTextReleaseAfter=0;
static bool nativeTextInputBlocked(){return nativeTextReleaseAfter!=0;}
static void serviceNativeTextEntry(int pad,VisualizerState&state,uint32_t&previous,int mode){
 if(nativeTextReleaseAfter){OrbisPadData data{};if(pad>=0&&scePadReadState(pad,&data)>=0&&data.connected){previous=data.buttons;if(!data.buttons&&sceKernelGetProcessTime()>=nativeTextReleaseAfter)nativeTextReleaseAfter=0;}else previous=0;return;}
 if(nativeTextOwner){OrbisPadData data{};if(pad>=0&&scePadReadState(pad,&data)>=0&&data.connected)previous=data.buttons;else previous=0;std::string text;int done=nativeTextEntryPoll(text);if(!done)return;int owner=nativeTextOwner;nativeTextOwner=0;nativeTextReleaseAfter=sceKernelGetProcessTime()+150000;
  if(owner==1){musicSearch.open=false;if(done==1){snprintf(musicSearch.text,sizeof(musicSearch.text),"%s",text.c_str());if(presetSearchTarget)visualizerLibrary.search(text.c_str(),sceKernelGetProcessTime());else musicNavigation.search(text.c_str(),musicBrowser);}}
  else{streamingUi.keyboard.open=false;if(done==1)streamSubmitText(text);}
  if(done==-2)reportFailure("PlayStation keyboard unavailable. Please try again.");return;
 }
 bool local=musicSearch.open,stream=mode==1&&streamingUi.keyboard.open;if(!local&&!stream)return;
 const char*title=local?(presetSearchTarget?"Search visualizers":"Search USB music"):streamingUi.keyboardPurpose==1?"New playlist":streamingUi.keyboardPurpose==2?"Rename playlist":"Search music";
 const char*initial=local?musicSearch.text:streamingUi.keyboard.text;size_t limit=local?sizeof(musicSearch.text)-1:sizeof(streamingUi.keyboard.text)-1;
 if(nativeTextEntryBegin(title,initial,limit,local||streamingUi.keyboardPurpose==0))nativeTextOwner=local?1:2;
 else{if(local)musicSearch.open=false;else streamingUi.keyboard.open=false;reportFailure("PlayStation keyboard unavailable. Please try again.");}
}
