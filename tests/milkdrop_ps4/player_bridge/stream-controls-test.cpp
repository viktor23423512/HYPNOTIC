#include <cstdint>
#include <windows.h>
#include <stdlib.h>
#include <cstdio>
#include <cassert>
#include "music_search_input.h"
#include "touchpad_routing.h"
static TouchpadRouting touchpadRouting;
#include "cube_orbit.h"
#include "builtin_settings_model.h"
static CubeOrbitSettings cubeOrbitSettings;
#include "music_navigation.h"
#include "visualizer_library.h"
#include "app_settings_model.h"
#include "menu_repeat.h"
#include "trigger_scrub.h"
#include "preset_cycle.h"
enum {ORBIS_PAD_BUTTON_UP=1,ORBIS_PAD_BUTTON_DOWN=2,ORBIS_PAD_BUTTON_LEFT=4,ORBIS_PAD_BUTTON_RIGHT=8,ORBIS_PAD_BUTTON_CROSS=16,ORBIS_PAD_BUTTON_CIRCLE=32,ORBIS_PAD_BUTTON_SQUARE=64,ORBIS_PAD_BUTTON_TRIANGLE=128,ORBIS_PAD_BUTTON_OPTIONS=256,ORBIS_PAD_BUTTON_TOUCH_PAD=512,ORBIS_PAD_BUTTON_L1=1024,ORBIS_PAD_BUTTON_R1=2048,ORBIS_PAD_BUTTON_L3=4096,ORBIS_PAD_BUTTON_R3=8192};
struct OrbisPadData{bool connected=true;uint32_t buttons=0;struct{unsigned char l2=0,r2=0;}analogButtons;struct{unsigned char fingers=0;struct{unsigned short x=0,y=0;}touch[2];}touch;};
static OrbisPadData fake;static uint64_t clockUs=10000000;static int steps=0,plays=0;static bool finished=false;
uint64_t sceKernelGetProcessTime(){return clockUs;}
int scePadReadState(int,OrbisPadData *out){*out=fake;return 0;}
static MusicSearchInput musicSearch;static MusicFolderBrowser musicBrowser;static MusicNavigation musicNavigation;static bool presetSearchTarget=false;static PresetCycleTimer presetCycle;
static MilkdropBrowser milkdropBrowser;
struct {void adjust(int,int){}}matrixSettings;
#include "milkdrop_bridge_timing.h"
static MilkdropBridgeTiming milkdropBridgeTiming;
bool milkdropPlayerRequestHD(bool){return true;}
static bool micPausedTest=true;static int micStartsTest=0;void pauseUsbAudio(bool){}void pauseMicrophone(bool p){micPausedTest=p;}void startMicrophone(){++micStartsTest;}void seekUsbAudio(int){}void seekUsbAudioMs(int64_t){}
void stepUsbTrack(int d){steps+=d;}void toggleUsbShuffle(){}void cycleUsbRepeat(){}void playUsbTrack(int){++plays;finished=false;}bool usbAudioFinished(){return finished;}
int usbActiveTrack(){return 0;}bool usbLibraryReady(){return true;}int usbFolderCount(){return 0;}int usbTrackCount(){return 0;}int usbFolderParent(int){return -1;}int usbTrackFolder(int){return -1;}const char *usbFolderPath(int){return "";}const char *usbTrackName(int){return "track";}
struct VisualizerState
{
    bool paused = false;
    int hudSelection=3;
    HudVisibility hud;
    bool diagnostics=false;
    bool microphone=false;
    bool menuOpen = true;
    bool visualizerMenuOpen = false;
    bool appIconOpen=false;
    bool appSettingsOpen=false,appCreditsOpen=false,appMicTestOpen=false,settingsReturnMusic=false,settingsReturnVisualizers=false;int appSettingsRow=0,appSettingsTab=0,appSettingsRows[4]={},appEqRow=0;bool appEqOpen=false,volumeOpen=false;
    bool matrixSettingsOpen=false,matrixSettingsReturn=false;
    bool builtinSettingsOpen=false,builtinSettingsReturn=false;int builtinSettingsPreset=5,builtinSettingsRow=0;
    int matrixSettingSelection=0;
    int selection = 0;
    int presetSelection = 0;
    bool milkdropLibrary=false;
    int pendingMilkdrop=-1;
    bool cancelMilkdrop=false,presetPreparing=false;
    bool milkdropFault=false;
    int palette = 0;
    int preset = 0;
    int sensitivity = 2; // Visual gain: 0.5x through 2x, default 1x
    int sandVariation=1;
    uint64_t sandHintUntil=0;
    bool scopeMidSide=true;
    int scopeTrail=2;
    uint64_t scopeHintUntil=0;
    bool stormRain=true;
    uint64_t stormHintUntil=0;
};

static constexpr int presetCount=10;
static const char *presetNames[presetCount]={"WAVEFORM","NEON HALO","WORMHOLE","KALEIDOSCOPE","MATRIX EQ","CYMATICS SAND","OSCILLOSCOPE","LIQUID AURA","STORM SKY","CUBE ORBIT EQ"};

static VisualizerLibrary visualizerLibrary(milkdropBrowser,presetNames,presetCount);
static void recordVisualizer(VisualizerState &state){visualizerLibrary.applied(state.preset==11?visualizerLibrary.resolve(milkdropBrowser.activePath):-state.preset-1,sceKernelGetProcessTime());}

static void cycleVisualizer(VisualizerState &state,int direction){
 if(state.preset==11){int next=milkdropBrowser.cycle(direction);if(next>=0)state.pendingMilkdrop=next;}
 else{state.cancelMilkdrop=true;state.preset=(state.preset+presetCount+direction)%presetCount;state.presetSelection=state.preset;recordVisualizer(state);}
 presetCycle.reset();
}

#include "home_icon.h"
static int iconOpens=0,iconApplies=0;HomeIconMenu homeIconMenu;
void HomeIconMenu::open(){++iconOpens;confirm=false;rgba.assign(4,255);}
void HomeIconMenu::move(int d){selected=UiSettings::bound(selected+d,0,HomeIconStore::choiceCount-1);}
void HomeIconMenu::apply(){++iconApplies;confirm=false;}
void updateControls(int pad, VisualizerState &state, uint32_t &previousButtons)
{
    static TriggerScrub scrub;
    static MenuRepeat repeat;
    static uint64_t lastInputTime = 0;
    const uint64_t now = sceKernelGetProcessTime();
    const uint64_t delta = lastInputTime ? now - lastInputTime : 0;
    lastInputTime = now;
    OrbisPadData data = {};
    if (pad < 0 || scePadReadState(pad, &data) < 0 || !data.connected)
    {
        previousButtons = 0;touchpadRouting.reset();
        repeat.reset();
        scrub.reset();
        return;
    }
    touchpadRouting.observe(data.touch.fingers,data.touch.touch[0].x,now);
    // Act only on new presses, rather than repeating every rendered frame.
    const uint32_t pressed = data.buttons & ~previousButtons;
    previousButtons = data.buttons;
    const uint32_t directions=ORBIS_PAD_BUTTON_UP|ORBIS_PAD_BUTTON_DOWN|ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT;
    int context=state.volumeOpen?7:musicSearch.open?1:presetCycle.menuOpen?2:(state.matrixSettingsOpen||state.builtinSettingsOpen||state.appSettingsOpen)?3:state.visualizerMenuOpen?4:state.menuOpen?5:6;
    const uint32_t nav=pressed|repeat.update(context!=6?data.buttons:0,directions,ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT,now,context);
    const bool noMenu=!state.volumeOpen&&!state.menuOpen&&!state.visualizerMenuOpen&&!state.matrixSettingsOpen&&!state.builtinSettingsOpen&&!state.appSettingsOpen&&!musicSearch.open&&!presetCycle.menuOpen;
    const bool wasHud=state.hud.visible(now,state.paused);
    if(noMenu && (pressed||data.analogButtons.l2>24||data.analogButtons.r2>24)){
        if(!wasHud)state.hudSelection=3;state.hud.reveal(now);
    }
    if((data.buttons&(ORBIS_PAD_BUTTON_L3|ORBIS_PAD_BUTTON_R3))==(ORBIS_PAD_BUTTON_L3|ORBIS_PAD_BUTTON_R3) && (pressed&(ORBIS_PAD_BUTTON_L3|ORBIS_PAD_BUTTON_R3))){state.diagnostics=!state.diagnostics;milkdropBridgeTiming.debug(state.diagnostics,now);scrub.reset();return;}
    if(noMenu && (pressed&ORBIS_PAD_BUTTON_L3)){state.hud.toggle(now);scrub.reset();return;}
    if(noMenu&&state.diagnostics&&(pressed&ORBIS_PAD_BUTTON_SQUARE)){visualizerLibrary.renderHD=!visualizerLibrary.renderHD;visualizerLibrary.touch(now);milkdropPlayerRequestHD(visualizerLibrary.renderHD);return;}
    if(pressed&(ORBIS_PAD_BUTTON_OPTIONS|ORBIS_PAD_BUTTON_TOUCH_PAD|ORBIS_PAD_BUTTON_TRIANGLE))state.volumeOpen=false;
    if(pressed&ORBIS_PAD_BUTTON_OPTIONS){
        state.appIconOpen=false;state.appEqOpen=false;
        if(state.appMicTestOpen){pauseMicrophone(!state.microphone);state.appMicTestOpen=false;}
        
    if(state.appSettingsOpen){state.appSettingsOpen=false;state.appCreditsOpen=false;state.menuOpen=state.settingsReturnMusic;state.visualizerMenuOpen=state.settingsReturnVisualizers;}
        else{state.settingsReturnMusic=state.menuOpen;state.settingsReturnVisualizers=state.visualizerMenuOpen;state.appSettingsOpen=true;state.appCreditsOpen=false;state.menuOpen=state.visualizerMenuOpen=false;state.matrixSettingsOpen=state.builtinSettingsOpen=false;musicSearch.open=false;presetCycle.menuOpen=false;}
        scrub.reset();return;
    }
    if((pressed&ORBIS_PAD_BUTTON_TOUCH_PAD)||((pressed&ORBIS_PAD_BUTTON_L3)&&(state.menuOpen||state.visualizerMenuOpen))){
        const bool search=(pressed&ORBIS_PAD_BUTTON_L3)||touchpadRouting.searchSide(now);
        const bool visualSearch=state.visualizerMenuOpen;
        if(state.appMicTestOpen){pauseMicrophone(!state.microphone);state.appMicTestOpen=false;}
        state.appIconOpen=false;state.appSettingsOpen=state.appCreditsOpen=state.appEqOpen=false;state.matrixSettingsOpen=state.builtinSettingsOpen=false;presetCycle.menuOpen=false;
        if(search){presetSearchTarget=visualSearch;if(!visualSearch){state.menuOpen=true;state.visualizerMenuOpen=false;}musicSearch.start(presetSearchTarget?visualizerLibrary.query.c_str():musicNavigation.searchResults?musicBrowser.query:"");}
        else{state.menuOpen=true;state.visualizerMenuOpen=false;musicSearch.open=false;}
        scrub.reset();return;
    }
    if(state.volumeOpen){scrub.reset();auto &audio=visualizerLibrary.appearance.audio;if(nav&(ORBIS_PAD_BUTTON_UP|ORBIS_PAD_BUTTON_DOWN)){audio.adjustVolume((nav&ORBIS_PAD_BUTTON_UP)?1:-1);visualizerLibrary.touch(now);}if(pressed&ORBIS_PAD_BUTTON_CIRCLE){audio.muted=!audio.muted;visualizerLibrary.touch(now);}if(pressed&ORBIS_PAD_BUTTON_CROSS)state.volumeOpen=false;state.hud.reveal(now);return;}
    if(state.appSettingsOpen){
        scrub.reset();
        if(state.appIconOpen){if(homeIconMenu.confirm){if(pressed&ORBIS_PAD_BUTTON_CIRCLE)homeIconMenu.confirm=false;else if(pressed&ORBIS_PAD_BUTTON_CROSS)homeIconMenu.apply();return;}if(nav&ORBIS_PAD_BUTTON_UP)homeIconMenu.move(-1);if(nav&ORBIS_PAD_BUTTON_DOWN)homeIconMenu.move(1);if(pressed&ORBIS_PAD_BUTTON_CIRCLE)state.appIconOpen=false;if((pressed&ORBIS_PAD_BUTTON_CROSS)&&!homeIconMenu.rgba.empty())homeIconMenu.confirm=true;return;}
        if(state.appMicTestOpen){if(pressed&(ORBIS_PAD_BUTTON_CIRCLE|ORBIS_PAD_BUTTON_CROSS)){pauseMicrophone(!state.microphone);state.appMicTestOpen=false;}return;}
        if(state.appCreditsOpen){if(pressed&(ORBIS_PAD_BUTTON_CIRCLE|ORBIS_PAD_BUTTON_CROSS))state.appCreditsOpen=false;return;}
        auto &ui=visualizerLibrary.appearance;
        if(state.appEqOpen){
            if((nav&ORBIS_PAD_BUTTON_LEFT)&&state.appEqRow>0)--state.appEqRow;
            if((nav&ORBIS_PAD_BUTTON_RIGHT)&&state.appEqRow<4)++state.appEqRow;
            int gain=(nav&ORBIS_PAD_BUTTON_UP)?1:(nav&ORBIS_PAD_BUTTON_DOWN)?-1:0;
            if(gain){ui.audio.bands[state.appEqRow]=UiSettings::bound(ui.audio.bands[state.appEqRow]+gain,-12,12);visualizerLibrary.touch(now);}
            if(pressed&ORBIS_PAD_BUTTON_SQUARE){ui.audio.flat();visualizerLibrary.touch(now);}
            if(pressed&ORBIS_PAD_BUTTON_TRIANGLE){ui.audio.eqEnabled=!ui.audio.eqEnabled;visualizerLibrary.touch(now);}
            if(pressed&ORBIS_PAD_BUTTON_CIRCLE)state.appEqOpen=false;return;
        }
        if(pressed&(ORBIS_PAD_BUTTON_L1|ORBIS_PAD_BUTTON_R1)){state.appSettingsRows[state.appSettingsTab]=state.appSettingsRow;state.appSettingsTab=(state.appSettingsTab+((pressed&ORBIS_PAD_BUTTON_R1)?1:3))%4;state.appSettingsRow=state.appSettingsRows[state.appSettingsTab];return;}
        if((nav&ORBIS_PAD_BUTTON_UP)&&state.appSettingsRow>0)--state.appSettingsRow;
        if((nav&ORBIS_PAD_BUTTON_DOWN)&&state.appSettingsRow<appSettingsRowCount(state.appSettingsTab)-1)++state.appSettingsRow;
        const auto setting=appSettingsAction(state.appSettingsTab,state.appSettingsRow);const int d=(nav&ORBIS_PAD_BUTTON_RIGHT)?1:(nav&ORBIS_PAD_BUTTON_LEFT)?-1:0;
        if(d){switch(setting){case AppSetting::Volume:ui.audio.adjustVolume(d);break;case AppSetting::Layout:ui.layout=1-ui.layout;break;case AppSetting::Gradients:ui.gradients[ui.style]=!ui.gradients[ui.style];break;case AppSetting::Style:ui.setStyle((ui.style+UiSettings::styleCount+d)%UiSettings::styleCount);break;case AppSetting::Colour:ui.theme=(ui.theme+UiSettings::themeCount+d)%UiSettings::themeCount;break;case AppSetting::Font:ui.setFont((ui.font+UiSettings::fontCount+d)%UiSettings::fontCount);break;case AppSetting::HudTimeout:ui.hudSeconds=UiSettings::bound(ui.hudSeconds+d,3,15);state.hud.delay=(uint64_t)ui.hudSeconds*1000000;break;case AppSetting::Sensitivity:state.sensitivity=UiSettings::bound(state.sensitivity+d,0,6);ui.sensitivity=state.sensitivity;break;case AppSetting::Quality:visualizerLibrary.renderHD=!visualizerLibrary.renderHD;milkdropPlayerRequestHD(visualizerLibrary.renderHD);break;case AppSetting::Stats:ui.stats=!ui.stats;break;case AppSetting::PlaybackMode:ui.playbackMode=ui.playbackMode==1?0:1;break;case AppSetting::DebugComparison:state.diagnostics=!state.diagnostics;milkdropBridgeTiming.debug(state.diagnostics,now);break;default:break;}visualizerLibrary.touch(now);}
        if(pressed&ORBIS_PAD_BUTTON_CROSS){switch(setting){case AppSetting::Layout:ui.layout=1-ui.layout;visualizerLibrary.touch(now);break;case AppSetting::Gradients:ui.gradients[ui.style]=!ui.gradients[ui.style];visualizerLibrary.touch(now);break;case AppSetting::Style:ui.setStyle((ui.style+1)%UiSettings::styleCount);visualizerLibrary.touch(now);break;case AppSetting::MenuIcon:state.appIconOpen=true;homeIconMenu.open();break;case AppSetting::Volume:ui.audio.muted=!ui.audio.muted;visualizerLibrary.touch(now);break;case AppSetting::PlaybackMode:ui.playbackMode=ui.playbackMode==1?0:1;visualizerLibrary.touch(now);break;case AppSetting::Equalizer:state.appEqOpen=true;state.appEqRow=0;break;case AppSetting::DebugComparison:state.diagnostics=!state.diagnostics;milkdropBridgeTiming.debug(state.diagnostics,now);break;case AppSetting::Credits:state.appCreditsOpen=true;break;case AppSetting::MicTest:state.appMicTestOpen=true;pauseMicrophone(false);startMicrophone();break;default:visualizerLibrary.touch(now);break;}}
        if(pressed&ORBIS_PAD_BUTTON_CIRCLE){state.appSettingsOpen=false;state.menuOpen=state.settingsReturnMusic;state.visualizerMenuOpen=state.settingsReturnVisualizers;}
        return;
    }
    if(presetCycle.menuOpen){
        if(nav&ORBIS_PAD_BUTTON_UP)presetCycle.move(-1);
        if(nav&ORBIS_PAD_BUTTON_DOWN)presetCycle.move(1);
        if(nav&ORBIS_PAD_BUTTON_LEFT)presetCycle.adjust(-1);
        if(nav&ORBIS_PAD_BUTTON_RIGHT)presetCycle.adjust(1);
        if(pressed&ORBIS_PAD_BUTTON_CROSS){presetCycle.apply();printf("HYPNOTIC AUTO PRESET MODE %u INTERVAL %u\n",presetCycle.enabled,presetCycle.seconds);}
        if(pressed&ORBIS_PAD_BUTTON_CIRCLE)presetCycle.cancel();scrub.reset();return;
    }
    if(musicSearch.open){scrub.reset();return;} // System keyboard captures typing.

    if (pressed & ORBIS_PAD_BUTTON_TRIANGLE)
    {
        state.visualizerMenuOpen = !state.visualizerMenuOpen;
        if(state.visualizerMenuOpen&&!milkdropBrowser.scanned){milkdropBrowser.rescan();visualizerLibrary.rebuild();}
        state.menuOpen = false;
        state.matrixSettingsOpen=false;state.builtinSettingsOpen=false;state.appSettingsOpen=false;
        scrub.reset();
        return;
    }
    if(state.builtinSettingsOpen){
        scrub.reset();const int count=builtinSettingsRowCount(state.builtinSettingsPreset);
        if((nav&ORBIS_PAD_BUTTON_UP)&&state.builtinSettingsRow>0)--state.builtinSettingsRow;
        if((nav&ORBIS_PAD_BUTTON_DOWN)&&state.builtinSettingsRow<count-1)++state.builtinSettingsRow;
        int d=(nav&ORBIS_PAD_BUTTON_RIGHT)?1:(nav&ORBIS_PAD_BUTTON_LEFT)?-1:0;
        if(d){int row=state.builtinSettingsRow;if(state.builtinSettingsPreset==5){if(row==0)state.sandVariation=(state.sandVariation+4+d)%4;else if(row==1)state.sensitivity=CubeOrbitSettings::bound(state.sensitivity+d,0,6);else state.palette=(state.palette+4+d)%4;}else if(state.builtinSettingsPreset==6){if(row==0)state.scopeMidSide=!state.scopeMidSide;else if(row==1)state.scopeTrail=(state.scopeTrail+4+d)%4;else if(row==2)state.sensitivity=CubeOrbitSettings::bound(state.sensitivity+d,0,6);else state.palette=(state.palette+4+d)%4;}else if(state.builtinSettingsPreset==9){if(row<8)cubeOrbitSettings.adjust(row,d);else if(row==8)state.sensitivity=CubeOrbitSettings::bound(state.sensitivity+d,0,6);else state.palette=(state.palette+4+d)%4;}else{if(row==0){if(state.builtinSettingsPreset==8)state.stormRain=!state.stormRain;else state.palette=(state.palette+4+d)%4;}else state.sensitivity=CubeOrbitSettings::bound(state.sensitivity+d,0,6);}}
        if(pressed&(ORBIS_PAD_BUTTON_CIRCLE|ORBIS_PAD_BUTTON_SQUARE)){state.builtinSettingsOpen=false;state.visualizerMenuOpen=state.builtinSettingsReturn;}
        return;
    }
    if(state.matrixSettingsOpen)
    {
        scrub.reset();
        if((nav&ORBIS_PAD_BUTTON_UP) && state.matrixSettingSelection>0)--state.matrixSettingSelection;
        if((nav&ORBIS_PAD_BUTTON_DOWN) && state.matrixSettingSelection<8)++state.matrixSettingSelection;
        if(nav&ORBIS_PAD_BUTTON_LEFT)matrixSettings.adjust(state.matrixSettingSelection,-1);
        if(nav&ORBIS_PAD_BUTTON_RIGHT)matrixSettings.adjust(state.matrixSettingSelection,1);
        if(pressed&(ORBIS_PAD_BUTTON_CIRCLE|ORBIS_PAD_BUTTON_SQUARE))
        { state.matrixSettingsOpen=false; state.visualizerMenuOpen=state.matrixSettingsReturn; }
        return;
    }
    if(state.visualizerMenuOpen)
    {
        scrub.reset();
        if(!milkdropBrowser.scanned){milkdropBrowser.rescan();visualizerLibrary.rebuild();}
        if(nav&ORBIS_PAD_BUTTON_LEFT)visualizerLibrary.changeTab(-1,now);
        if(nav&ORBIS_PAD_BUTTON_RIGHT)visualizerLibrary.changeTab(1,now);
        if(nav&ORBIS_PAD_BUTTON_UP)visualizerLibrary.move(-1,now);
        if(nav&ORBIS_PAD_BUTTON_DOWN)visualizerLibrary.move(1,now);
        if(pressed&ORBIS_PAD_BUTTON_R3)visualizerLibrary.toggleFavorite(now);
        const int chosen=visualizerLibrary.selected();
        if(pressed&ORBIS_PAD_BUTTON_SQUARE){
            if(chosen==-6||chosen==-7||chosen==-10){state.builtinSettingsOpen=true;state.builtinSettingsPreset=-chosen-1;state.builtinSettingsRow=0;state.builtinSettingsReturn=true;state.visualizerMenuOpen=false;return;}
            if(chosen==-5){state.matrixSettingsOpen=true;state.matrixSettingsReturn=true;state.visualizerMenuOpen=false;return;}
            if(chosen==-9)state.stormRain=!state.stormRain;
            else if(visualizerLibrary.tab==13){milkdropBrowser.rescan();visualizerLibrary.rebuild();}
        }
        if(pressed&ORBIS_PAD_BUTTON_CROSS){
            milkdropBrowser.error.clear();
            if(chosen>=0 && chosen<(int)milkdropBrowser.count){state.pendingMilkdrop=chosen;state.milkdropLibrary=true;}
            else if(chosen<0 && chosen!=VisualizerLibrary::none){state.cancelMilkdrop=true;state.preset=-chosen-1;state.presetSelection=state.preset;state.milkdropLibrary=false;recordVisualizer(state);presetCycle.reset();state.visualizerMenuOpen=false;state.hud.reveal(now);}
        }
        if(pressed&ORBIS_PAD_BUTTON_CIRCLE){if(visualizerLibrary.searching)visualizerLibrary.endSearch();else{state.visualizerMenuOpen=false;state.hud.reveal(now);}}
        return;
    }
    if (state.menuOpen)
    {
        if(pressed&ORBIS_PAD_BUTTON_SQUARE)
        {
            state.microphone=!state.microphone;state.paused=false;
            pauseUsbAudio(state.microphone);pauseMicrophone(!state.microphone);
            if(state.microphone)startMicrophone();
            scrub.reset();return;
        }
        if(state.microphone)
        {
            if(pressed&(ORBIS_PAD_BUTTON_CIRCLE|ORBIS_PAD_BUTTON_CROSS))state.menuOpen=false;
            scrub.reset();return;
        }
        musicNavigation.refresh(musicBrowser);
        if (nav & ORBIS_PAD_BUTTON_UP) musicBrowser.move(-1);
        if (nav & ORBIS_PAD_BUTTON_DOWN) musicBrowser.move(1);
        if (nav & ORBIS_PAD_BUTTON_LEFT) musicNavigation.changeSource(-1,musicBrowser);
        if (nav & ORBIS_PAD_BUTTON_RIGHT) musicNavigation.changeSource(1,musicBrowser);
        if (pressed & ORBIS_PAD_BUTTON_CROSS){const int track=musicNavigation.apply(musicBrowser);if(track>=0){
            state.paused=false;pauseUsbAudio(false);playUsbTrack(track);state.menuOpen=false;
        }}
        if (nav & ORBIS_PAD_BUTTON_L1) musicBrowser.move(-6);
        if (nav & ORBIS_PAD_BUTTON_R1) musicBrowser.move(6);
        if (state.menuOpen)
        {
            const int milliseconds = scrub.updateMs(data.analogButtons.l2, data.analogButtons.r2, delta);
            if (milliseconds) seekUsbAudioMs(milliseconds);
        }
        if (pressed & ORBIS_PAD_BUTTON_CIRCLE){if(!musicNavigation.back(musicBrowser))state.menuOpen=false;scrub.reset();}
        return; // Menu buttons cannot also trigger visualization controls.
    }
    if(!state.microphone){const int ms=scrub.updateMs(data.analogButtons.l2,data.analogButtons.r2,delta);if(ms)seekUsbAudioMs(ms);}else scrub.reset();
    if(pressed&(ORBIS_PAD_BUTTON_L1|ORBIS_PAD_BUTTON_R1)){
        cycleVisualizer(state,pressed&ORBIS_PAD_BUTTON_L1?-1:1);return;
    }
    // Settings must remain reachable while paused or while the HUD owns arrows.
    if((pressed&ORBIS_PAD_BUTTON_SQUARE)&&(state.preset==5||state.preset==6||state.preset==9)){state.builtinSettingsOpen=true;state.builtinSettingsPreset=state.preset;state.builtinSettingsRow=0;state.builtinSettingsReturn=false;return;}
    if(!state.microphone && state.hud.visible(now,state.paused)){
        if(wasHud&&(nav&ORBIS_PAD_BUTTON_LEFT))state.hudSelection=uiStepHudSelection(state.hudSelection,-1);
        if(wasHud&&(nav&ORBIS_PAD_BUTTON_RIGHT))state.hudSelection=uiStepHudSelection(state.hudSelection,1);
        if(pressed&ORBIS_PAD_BUTTON_CROSS){switch(state.hudSelection){
          case 0:toggleUsbShuffle();break;
          case 1:cycleUsbRepeat();break;
          case 2:stepUsbTrack(-1);break;
          case 3:if(usbAudioFinished() && usbActiveTrack()>=0){playUsbTrack(usbActiveTrack());state.paused=false;}else state.paused=!state.paused;state.hud.reveal(now);break;
          case 4:stepUsbTrack(1);break;
          case 5:presetCycle.begin();break;
          case 6:state.volumeOpen=true;break;
        }}if(state.paused || (pressed&ORBIS_PAD_BUTTON_CROSS) || (wasHud&&(pressed&(ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT))))return;
    }
    if(state.diagnostics && state.preset==11 && (pressed&ORBIS_PAD_BUTTON_R3)){milkdropBridgeTiming.manual(now);printf("HYPNOTIC MILKDROP BRIDGE MANUAL MODE %u\n",milkdropBridgeTiming.mode);return;}
    if(state.preset==6)
    {
        if(pressed&(ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT))state.scopeMidSide=!state.scopeMidSide;
        if(pressed&(ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT|ORBIS_PAD_BUTTON_TOUCH_PAD))
            state.scopeHintUntil=sceKernelGetProcessTime()+4000000;
    }
    if(state.preset==5)
    {
        if(nav&ORBIS_PAD_BUTTON_LEFT)state.sandVariation=(state.sandVariation+3)%4;
        if(nav&ORBIS_PAD_BUTTON_RIGHT)state.sandVariation=(state.sandVariation+1)%4;
        if(pressed&(ORBIS_PAD_BUTTON_LEFT|ORBIS_PAD_BUTTON_RIGHT))state.sandHintUntil=sceKernelGetProcessTime()+2500000;
    }
    if (pressed & ORBIS_PAD_BUTTON_CROSS)
        {state.paused=!state.paused;if(state.paused)state.hudSelection=3;}
    if (pressed & ORBIS_PAD_BUTTON_SQUARE)
    {
        if(state.preset==4) { state.matrixSettingsOpen=true; state.matrixSettingsReturn=false; return; }
        else if(state.preset==8)
        { state.stormRain=!state.stormRain;state.stormHintUntil=sceKernelGetProcessTime()+2500000; }
        else state.palette = (state.palette + 1) % 4;
    }
    if ((nav & ORBIS_PAD_BUTTON_UP) && state.sensitivity < 6)
        ++state.sensitivity;
    if ((nav & ORBIS_PAD_BUTTON_DOWN) && state.sensitivity > 0)
        --state.sensitivity;
}
#include "stream_player_state.h"
static StreamingModel fakeStream;static int searches=0,streamPlays=0,streamSeeks=0;static std::string searched;
StreamingModel streamBackendSnapshot(){return fakeStream;}
bool streamBackendSearch(const std::string&q,int){++searches;searched=q;return true;}
bool streamBackendPlayTrack(const StreamingTrack&t){fakeStream.current=t;fakeStream.playing=true;fakeStream.paused=false;fakeStream.ended=false;++fakeStream.playbackRevision;fakeStream.endedRevision=0;fakeStream.busy=false;++streamPlays;return true;}
bool streamBackendPause(){fakeStream.paused=!fakeStream.paused;return true;}
bool streamBackendStop(){fakeStream.playing=false;return true;}
bool streamBackendSeek(int d){streamSeeks+=abs(d);return true;}
#include "stream_controls_impl.hpp"
#include "app_text_routing.hpp"

int main(){SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX);VisualizerState state;state.menuOpen=false;visualizerLibrary.appearance.playbackMode=1;visualizerLibrary.appearance.layout=0;visualizerLibrary.appearance.font=0;activeUiSettings=&visualizerLibrary.appearance;uint32_t previous=0;
 streamingUi.libraryPath="tests/milkdrop_ps4/player_bridge/app-keyboard-fixture.json";
 auto frame=[&](uint32_t buttons,uint64_t dt=200000){clockUs+=dt;fake.buttons=buttons;if(!appTextInputActive(1))updateStreamingControls(0,state,previous);serviceAppTextEntry(0,state,previous,1);};auto press=[&](uint32_t b){frame(0);frame(b);};auto submit=[&](){frame(0);fake.analogButtons.r2=255;frame(0);};
 StreamingTrack track;track.source="yt";track.id="one";track.title="First";fakeStream.tracks={track};
 press(ORBIS_PAD_BUTTON_TOUCH_PAD);assert(streamingUi.dialog==StreamingUiState::Search&&!streamingUi.keyboard.open&&searches==0);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.searchFieldFocus);press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.keyboard.open&&appTextOwner==2&&searches==0);press(ORBIS_PAD_BUTTON_CROSS);assert(!strcmp(streamingUi.keyboard.text,"q")&&streamingUi.queue.empty());press(ORBIS_PAD_BUTTON_SQUARE);assert(!*streamingUi.keyboard.text&&streamingUi.queue.empty());
 streamingUi.keyboard.selected=10;press(ORBIS_PAD_BUTTON_L1);press(ORBIS_PAD_BUTTON_CROSS);assert(!strcmp(streamingUi.keyboard.text,"Q"));press(ORBIS_PAD_BUTTON_TRIANGLE);assert(!strcmp(streamingUi.keyboard.text,"Q "));press(ORBIS_PAD_BUTTON_R1);press(ORBIS_PAD_BUTTON_R1);streamingUi.keyboard.selected=0;press(ORBIS_PAD_BUTTON_CROSS);assert(std::string(streamingUi.keyboard.text)==u8"Q \u00e1");press(ORBIS_PAD_BUTTON_SQUARE);assert(!strcmp(streamingUi.keyboard.text,"Q "));
 submit();assert(searches==1&&searched=="Q "&&!streamingUi.keyboard.open);frame(ORBIS_PAD_BUTTON_SQUARE,20000);assert(streamingUi.queue.empty());fake.analogButtons.r2=0;frame(0);press(ORBIS_PAD_BUTTON_CROSS);assert(streamPlays==1&&streamingUi.dialog==StreamingUiState::None);
 press(ORBIS_PAD_BUTTON_TOUCH_PAD);assert(streamingUi.dialog==StreamingUiState::Search&&!streamingUi.keyboard.open);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.searchFieldFocus);press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.keyboard.open);int searchCount=searches;press(ORBIS_PAD_BUTTON_CIRCLE);assert(!streamingUi.keyboard.open&&searches==searchCount);frame(ORBIS_PAD_BUTTON_CROSS,20000);assert(streamPlays==1);frame(0);
 streamingUi.keyboardPurpose=1;streamingUi.keyboard.start(u8"Caf\u00e9");frame(0);submit();assert(streamingUi.playlists.count(u8"Caf\u00e9"));fake.analogButtons.r2=0;frame(0);
 musicSearch.start("worm");presetSearchTarget=true;frame(0);submit();assert(visualizerLibrary.query=="worm"&&!musicSearch.open);fake.analogButtons.r2=0;frame(0);visualizerLibrary.endSearch();
 press(ORBIS_PAD_BUTTON_OPTIONS);assert(state.appSettingsOpen);state.appSettingsTab=2;state.appSettingsRow=0;
 for(int style:{1,2,0}){press(ORBIS_PAD_BUTTON_RIGHT);assert(visualizerLibrary.appearance.style==style);}
 state.appSettingsRow=1;press(ORBIS_PAD_BUTTON_RIGHT);assert(visualizerLibrary.appearance.layout==1);state.appSettingsRow=4;bool gradient=visualizerLibrary.appearance.gradient();press(ORBIS_PAD_BUTTON_LEFT);assert(visualizerLibrary.appearance.gradient()!=gradient);press(ORBIS_PAD_BUTTON_CIRCLE);
 streamingUi.dialog=StreamingUiState::None;streamingUi.focusRow=3;streamingUi.focusColumn=3;press(ORBIS_PAD_BUTTON_LEFT);assert(streamingUi.focusColumn==2);press(ORBIS_PAD_BUTTON_LEFT);assert(streamingUi.focusColumn==0);press(ORBIS_PAD_BUTTON_LEFT);assert(streamingUi.focusRow==2);press(ORBIS_PAD_BUTTON_LEFT);assert(streamingUi.focusRow==0&&streamingUi.focusColumn==4);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.focusColumn==3);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.focusColumn==2);press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.dialog==StreamingUiState::Queue);press(ORBIS_PAD_BUTTON_CIRCLE);
 press(ORBIS_PAD_BUTTON_R3);assert(streamingUi.dialog==StreamingUiState::DisplayOptions);streamingUi.selection=0;streamingUi.panelMode=2;press(ORBIS_PAD_BUTTON_RIGHT);assert(streamingUi.panelMode==3);press(ORBIS_PAD_BUTTON_RIGHT);assert(streamingUi.panelMode==0);press(ORBIS_PAD_BUTTON_CIRCLE);
 streamingUi.focusRow=1;streamingUi.focusColumn=1;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.fullscreen);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.focusRow==1);press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.dialog==StreamingUiState::DisplayOptions);press(ORBIS_PAD_BUTTON_CIRCLE);press(ORBIS_PAD_BUTTON_CIRCLE);assert(!streamingUi.fullscreen);
 bool pin=state.hud.pinned;press(ORBIS_PAD_BUTTON_L3);assert(state.hud.pinned!=pin);press(ORBIS_PAD_BUTTON_R3);assert(streamingUi.dialog==StreamingUiState::DisplayOptions);press(ORBIS_PAD_BUTTON_CIRCLE);
 fake.analogButtons.r2=255;for(int i=0;i<30;++i)frame(0,50000);fake.analogButtons.r2=0;assert(streamSeeks>0);
 streamingUi.focusRow=3;streamingUi.focusColumn=6;press(ORBIS_PAD_BUTTON_CROSS);assert(state.volumeOpen);press(ORBIS_PAD_BUTTON_CROSS);assert(!state.volumeOpen);

 // Touchpad returns to existing results, never starts typing or resets the page.
 StreamingTrack second=track,third=track;second.id="two";third.id="three";fakeStream.tracks={track,second,third};streamingUi.selection=2;streamingUi.dialog=StreamingUiState::None;press(ORBIS_PAD_BUTTON_TOUCH_PAD);assert(streamingUi.selection==2&&!streamingUi.keyboard.open);press(ORBIS_PAD_BUTTON_TOUCH_PAD);assert(streamingUi.selection==2&&!streamingUi.keyboard.open);
 press(ORBIS_PAD_BUTTON_UP);press(ORBIS_PAD_BUTTON_UP);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.searchFieldFocus);size_t queued=streamingUi.queue.size();press(ORBIS_PAD_BUTTON_SQUARE);assert(streamingUi.queue.size()==queued);press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.keyboard.open);press(ORBIS_PAD_BUTTON_OPTIONS);assert(streamingUi.keyboard.open);int beforeR2=searches,beforeSeek=streamSeeks;submit();assert(searches==beforeR2+1&&!streamingUi.keyboard.open);for(int i=0;i<8;++i)frame(0,200000);assert(searches==beforeR2+1&&streamSeeks==beforeSeek);fake.analogButtons.r2=0;frame(0);
 press(ORBIS_PAD_BUTTON_TOUCH_PAD);press(ORBIS_PAD_BUTTON_UP);press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.keyboard.open);press(ORBIS_PAD_BUTTON_TOUCH_PAD);assert(!streamingUi.keyboard.open&&streamingUi.dialog==StreamingUiState::Search);frame(0);
 // Clicking the logo asks before leaving Streaming. Cancel keeps playback and
 // queue intact; a fresh X confirms, then persists the requested USB mode.
 streamingUi.dialog=StreamingUiState::None;streamingUi.focusRow=0;streamingUi.focusColumn=0;
 int playBefore=streamPlays,seekBefore=streamSeeks;size_t queueBefore=streamingUi.queue.size();
 press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.confirm==3&&visualizerLibrary.appearance.playbackMode==1);
 press(ORBIS_PAD_BUTTON_OPTIONS);assert(streamingUi.confirm==3&&!state.appSettingsOpen);
 press(ORBIS_PAD_BUTTON_TOUCH_PAD);assert(streamingUi.confirm==3&&streamingUi.dialog==StreamingUiState::None);
 press(ORBIS_PAD_BUTTON_CIRCLE);assert(!streamingUi.confirm&&visualizerLibrary.appearance.playbackMode==1&&streamPlays==playBefore&&streamSeeks==seekBefore&&streamingUi.queue.size()==queueBefore);
 press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.confirm==3);frame(ORBIS_PAD_BUTTON_CROSS);assert(visualizerLibrary.appearance.playbackMode==1);press(ORBIS_PAD_BUTTON_CROSS);assert(!streamingUi.confirm&&visualizerLibrary.appearance.playbackMode==0&&visualizerLibrary.dirty);visualizerLibrary.appearance.playbackMode=1;
 // R3 / the display icon exposes the built-in visualizer editor in Streaming.
 for(int preset:{0,1,2,3,4,5,6,7,8,9,11}){state.preset=preset;streamingUi.dialog=StreamingUiState::None;press(ORBIS_PAD_BUTTON_R3);streamingUi.selection=5;press(ORBIS_PAD_BUTTON_CROSS);
  if(preset==4){assert(state.matrixSettingsOpen);press(ORBIS_PAD_BUTTON_CIRCLE);assert(!state.matrixSettingsOpen);}
  else if(preset!=11){assert(state.builtinSettingsOpen&&state.builtinSettingsPreset==preset);if(preset==7||preset==0||preset==1||preset==2||preset==3){int before=state.palette;press(ORBIS_PAD_BUTTON_RIGHT);assert(state.palette==(before+1)%4);press(ORBIS_PAD_BUTTON_DOWN);int gain=state.sensitivity;press(ORBIS_PAD_BUTTON_RIGHT);assert(state.sensitivity==std::min(6,gain+1));}if(preset==8){bool rain=state.stormRain;press(ORBIS_PAD_BUTTON_RIGHT);assert(state.stormRain!=rain);}press(ORBIS_PAD_BUTTON_CIRCLE);assert(!state.builtinSettingsOpen);}
  else{assert(!state.builtinSettingsOpen&&!state.matrixSettingsOpen&&streamingUi.dialog==StreamingUiState::DisplayOptions&&!streamingUi.notice.empty());press(ORBIS_PAD_BUTTON_CIRCLE);}
 }

 // Actual controller routes keep playlist/search playback separate from explicit queue actions.
 state.appSettingsOpen=state.visualizerMenuOpen=state.builtinSettingsOpen=state.matrixSettingsOpen=state.volumeOpen=false;
 streamingUi=StreamingUiState{};streamingUi.libraryPath="tests/milkdrop_ps4/player_bridge/app-keyboard-fixture.json";
 streamingUi.playlists["Controller playlist"]={track,second,third};streamingUi.playlistName="Controller playlist";
 streamingUi.queue={third};streamingUi.dialog=StreamingUiState::PlaylistTracks;streamingUi.selection=0;
 press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.playbackSource==StreamingUiState::Playlist&&streamingUi.queue.size()==1&&fakeStream.current.id==track.id);
 streamingUi.focusRow=3;streamingUi.focusColumn=4;press(ORBIS_PAD_BUTTON_CROSS);assert(fakeStream.current.id==second.id);
 fakeStream.ended=true;fakeStream.endedRevision=fakeStream.playbackRevision;fakeStream.playing=false;streamingUi.handleEnd(fakeStream,clockUs);assert(fakeStream.current.id==third.id);
 streamingUi.focusColumn=1;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.repeat==1);
 streamingUi.handleEnd(fakeStream,clockUs+1);fakeStream.ended=true;fakeStream.endedRevision=fakeStream.playbackRevision;fakeStream.playing=false;streamingUi.handleEnd(fakeStream,clockUs+2);assert(fakeStream.current.id==third.id);
 press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.repeat==2);streamingUi.handleEnd(fakeStream,clockUs+3);fakeStream.ended=true;fakeStream.endedRevision=fakeStream.playbackRevision;fakeStream.playing=false;streamingUi.handleEnd(fakeStream,clockUs+4);assert(fakeStream.current.id==third.id);
 streamingUi.focusColumn=4;press(ORBIS_PAD_BUTTON_CROSS);assert(fakeStream.current.id==track.id);
 streamingUi.focusColumn=0;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.shuffle);streamingUi.focusColumn=4;press(ORBIS_PAD_BUTTON_CROSS);assert(fakeStream.current.id!=track.id);
 streamingUi.dialog=StreamingUiState::Queue;streamingUi.selection=0;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.playbackSource==StreamingUiState::ManualQueue&&streamingUi.queueIndex==0);
 streamingUi.dialog=StreamingUiState::Search;streamingUi.selection=0;streamingUi.searchFieldFocus=false;press(ORBIS_PAD_BUTTON_SQUARE);assert(streamingUi.queue.size()==2&&streamingUi.playbackSource==StreamingUiState::ManualQueue);
 press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.playbackSource==StreamingUiState::SearchResults&&streamingUi.queue.size()==2);
 fakeStream.playing=false;streamingUi.dialog=StreamingUiState::None;streamingUi.focusRow=3;streamingUi.focusColumn=3;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.playbackSource==StreamingUiState::SearchResults&&fakeStream.current.id==track.id);

 // Exercise real D-pad and loop controls in every theme/layout/font/colour.
 unsigned appearanceCases=0;
 for(int style=0;style<3;++style)for(int layout=0;layout<2;++layout)for(int font=0;font<6;++font)for(int colour=0;colour<9;++colour){
  visualizerLibrary.appearance.style=style;visualizerLibrary.appearance.layout=layout;visualizerLibrary.appearance.font=font;visualizerLibrary.appearance.theme=colour;
  streamingUi.dialog=StreamingUiState::None;streamingUi.fullscreen=streamingUi.artFullscreen=false;streamingUi.focusRow=0;streamingUi.focusColumn=4;
  press(ORBIS_PAD_BUTTON_DOWN);if(layout){assert(streamingUi.focusRow==3&&streamingUi.focusColumn==0);press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.focusRow==0&&streamingUi.focusColumn==4);press(ORBIS_PAD_BUTTON_DOWN);}else{press(ORBIS_PAD_BUTTON_DOWN);press(ORBIS_PAD_BUTTON_DOWN);assert(streamingUi.focusRow==3);}
  streamingUi.playlists["Modes"]={track,second,third};streamingUi.shuffle=false;streamingUi.setRepeat(0);assert(streamingUi.playPlaylist("Modes",0));
  streamingUi.focusRow=3;streamingUi.focusColumn=1;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.repeat==1);
  for(int n=0;n<9;++n){streamingUi.handleEnd(fakeStream,clockUs+n*2);fakeStream.ended=true;fakeStream.endedRevision=fakeStream.playbackRevision;fakeStream.playing=false;streamingUi.handleEnd(fakeStream,clockUs+n*2+1);assert(streamingUi.activeIndex()==0);}
  press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.repeat==2);assert(streamingUi.playPlaylist("Modes",0));
  for(int n=0;n<5;++n){streamingUi.handleEnd(fakeStream,clockUs+n*2);fakeStream.ended=true;fakeStream.endedRevision=fakeStream.playbackRevision;fakeStream.playing=false;streamingUi.handleEnd(fakeStream,clockUs+n*2+1);assert(streamingUi.activeIndex()==(n+1)/2);}
  int beforeEnd=streamPlays;streamingUi.handleEnd(fakeStream,clockUs+20);fakeStream.ended=true;fakeStream.endedRevision=fakeStream.playbackRevision;fakeStream.playing=false;streamingUi.handleEnd(fakeStream,clockUs+21);assert(streamPlays==beforeEnd+1&&streamingUi.activeIndex()==0);
  // Manual skip works even after the replay-once budget is spent.
  streamingUi.focusRow=3;streamingUi.focusColumn=4;press(ORBIS_PAD_BUTTON_CROSS);assert(streamingUi.activeIndex()==1);
  // Both fullscreen layouts expose HUD and toolbar; expanded artwork uses spatial dock order.
  streamingUi.fullscreen=true;streamingUi.focusRow=3;streamingUi.focusColumn=3;press(ORBIS_PAD_BUTTON_UP);assert(streamingUi.focusRow==1);press(ORBIS_PAD_BUTTON_DOWN);assert(streamingUi.focusRow==3);
  streamingUi.fullscreen=false;streamingUi.artFullscreen=true;streamingUi.focusColumn=3;press(ORBIS_PAD_BUTTON_RIGHT);assert(streamingUi.focusColumn==4);press(ORBIS_PAD_BUTTON_LEFT);assert(streamingUi.focusColumn==3);
  ++appearanceCases;
 }
 printf("PASS %u real-controller theme/layout/font/colour cases: sidebar-to-HUD, default list wrapping, current-song loop, exactly one replay, skip and fullscreen/artwork navigation\n",appearanceCases);
 remove(streamingUi.libraryPath.c_str());remove((streamingUi.libraryPath+".tmp").c_str());puts("PASS touchpad results/Search button, R2 submission/release guard, square-key in-app keyboard: X select, Circle cancel, UTF-8 delete, case/symbols/accents, R2 search, no button leakage into queue/play, playlist/preset text, all themes/layout/gradients, spatial New navigation, cover view, fullscreen, R3/L3, volume and scrub");
}
