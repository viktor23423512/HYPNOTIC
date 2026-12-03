// One in-app keyboard serves USB/preset searches and every Streaming text field.
static int appTextOwner=0;static uint64_t appTextReleaseAfter=0;static AppKeyboardRepeat appTextRepeat;static bool appTextR2Down=false;
static bool appTextInputActive(int mode){return appTextReleaseAfter||appTextOwner||musicSearch.open||(mode==1&&streamingUi.keyboard.open);}
static void serviceAppTextEntry(int pad,VisualizerState&state,uint32_t&previous,int mode){
 OrbisPadData data{};if(pad<0||scePadReadState(pad,&data)<0||!data.connected){previous=0;return;}const auto now=sceKernelGetProcessTime();uint32_t pressed=data.buttons&~previous;previous=data.buttons;
 if(appTextReleaseAfter){if(!data.buttons&&data.analogButtons.r2<40&&data.analogButtons.l2<40&&now>=appTextReleaseAfter)appTextReleaseAfter=0;return;}
 if(!appTextOwner){if(musicSearch.open)appTextOwner=1;else if(mode==1&&streamingUi.keyboard.open)appTextOwner=2;else return;appTextRepeat.reset();appTextR2Down=data.analogButtons.r2>=80;return;}
 auto&k=appTextOwner==1?musicSearch:streamingUi.keyboard;state.hud.reveal(now);
 const uint32_t dirs=ORBIS_PAD_BUTTON_UP|ORBIS_PAD_BUTTON_DOWN|ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT;uint32_t nav=pressed|appTextRepeat.update(data.buttons,dirs|ORBIS_PAD_BUTTON_SQUARE,ORBIS_PAD_BUTTON_SQUARE,now);uint32_t direction=(pressed&dirs)?pressed&dirs:nav&dirs;
 if(direction&ORBIS_PAD_BUTTON_LEFT)k.move(-1,0);else if(direction&ORBIS_PAD_BUTTON_RIGHT)k.move(1,0);else if(direction&ORBIS_PAD_BUTTON_UP)k.move(0,-1);else if(direction&ORBIS_PAD_BUTTON_DOWN)k.move(0,1);
 bool triggerDown=appTextR2Down?data.analogButtons.r2>40:data.analogButtons.r2>=80,submitTrigger=triggerDown&&!appTextR2Down;appTextR2Down=triggerDown;
 int done=0;if((pressed&ORBIS_PAD_BUTTON_CIRCLE)||(appTextOwner==2&&streamingUi.keyboardPurpose==0&&(pressed&ORBIS_PAD_BUTTON_TOUCH_PAD))){done=-1;k.open=false;}else if(submitTrigger){done=1;k.open=false;}else if(pressed&ORBIS_PAD_BUTTON_CROSS)done=k.choose();
 else if(nav&ORBIS_PAD_BUTTON_SQUARE)k.erase();else if(pressed&ORBIS_PAD_BUTTON_TRIANGLE)k.append(" ");else if(pressed&ORBIS_PAD_BUTTON_L1)k.shift=!k.shift;else if(pressed&ORBIS_PAD_BUTTON_R1)k.page=(k.page+1)%3;
 if(!done)return;int owner=appTextOwner;appTextOwner=0;appTextReleaseAfter=now+60000;appTextRepeat.reset();
 if(done==1){if(owner==1){if(presetSearchTarget)visualizerLibrary.search(k.text,now);else musicNavigation.search(k.text,musicBrowser);}else streamSubmitText(k.text);}
}
