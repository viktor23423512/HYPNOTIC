#pragma once
// A separate test build opens the real Sony dialog before USB access or audio
// workers exist. Normal builds do not compile or enter this loop.
[[noreturn]] static void runKeyboardDiagnostic(GpuScene*scene,int pad){
 printf("HYPNOTIC IME ISOLATION: original app context, USB worker and audio output not started\n");
 std::string text;int result=0;uint32_t previous=0;
 if(!nativeTextEntryBegin("Keyboard check","",63,true))result=-2;
 for(;;){
  OrbisPadData data{};uint32_t pressed=0;
  if(pad>=0&&scePadReadState(pad,&data)>=0&&data.connected){pressed=data.buttons&~previous;previous=data.buttons;}else previous=0;
  if(nativeTextEntryOpen()){int done=nativeTextEntryPoll(text);if(done){result=done;printf("HYPNOTIC IME ISOLATION RESULT %d\n",done);}}
  else if(pressed&ORBIS_PAD_BUTTON_OPTIONS){result=0;if(!nativeTextEntryBegin("Keyboard check","",63,true))result=-2;}
  scene->Begin();
  drawStatusText(scene,"HYPNOTIC - KEYBOARD CHECK",220,180,90,Color{0,200,230});
  drawStatusText(scene,"THIS TEST OPENS THE SONY KEYBOARD BEFORE USB SETUP",310,180,90);
  drawStatusText(scene,"CHECK X SELECT AND CIRCLE CANCEL",370,180,90);
  drawStatusText(scene,"OPTIONS - OPEN KEYBOARD AGAIN",430,180,90);
  drawStatusText(scene,result==1?"LAST RESULT: ACCEPTED":result==-1?"LAST RESULT: CANCELLED":result==-2?"LAST RESULT: KEYBOARD ERROR":"WAITING FOR KEYBOARD",550,180,90,Color{0,200,230});
  if(result==1)drawStatusText(scene,text.c_str(),610,180,80);
  drawStatusText(scene,"REINSTALL THE NORMAL BUILD TO RETURN TO THE MUSIC PLAYER",760,180,90);
  if(!scene->Present())holdStartupFailure(scene->error());
  sceKernelUsleep(1000);
 }
}
