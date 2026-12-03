#include "stream_audio_bridge.h"
#include "audio_output_processor.h"
#include <atomic>
#include <string.h>
namespace {
std::atomic<bool> selected{false},usbReleased{true};std::atomic<int> sharedPort{-1};
std::atomic<uint64_t> controls{AudioOutputSettings{}.packed()};
std::atomic_flag lock=ATOMIC_FLAG_INIT;
AudioWaveform wave{};AudioSpectrum spectrum{};AudioStereoScope scope{};
SpectrumAnalyzer analyzer;AudioOutputProcessor processor;uint64_t sequence=0,epoch=1;
}
bool streamingAudioSelected(){return selected.load(std::memory_order_acquire);}
void selectStreamingAudio(bool enabled){selected.store(enabled,std::memory_order_release);}
bool streamingUsbPortReleased(){return usbReleased.load(std::memory_order_acquire);}
void streamingUsbPortOwned(bool owned){usbReleased.store(!owned,std::memory_order_release);}
void streamAudioSettings(const AudioOutputSettings &s){controls.store(s.packed(),std::memory_order_relaxed);}
void streamProcessAudio(const int16_t *input,int16_t *output){
 AudioWaveform w{};AudioSpectrum p{};AudioStereoScope s{};
 waveformFromStereo(input,1024,w);scopeFromStereo(input,1024,s);s.sequence=++sequence;s.epoch=epoch;
 bool updated=analyzer.process(input,1024,p);
 if(!lock.test_and_set(std::memory_order_acquire)){wave=w;scope=s;if(updated)spectrum=p;lock.clear(std::memory_order_release);}
 memcpy(output,input,2048*sizeof(int16_t));processor.configure(AudioOutputSettings::unpack(controls.load(std::memory_order_relaxed)));processor.process(output,1024);
}
void streamResetAudio(){processor.resetFilters();analyzer.reset();++epoch;if(!lock.test_and_set(std::memory_order_acquire)){wave={};spectrum={};scope={};scope.epoch=epoch;scope.sequence=++sequence;lock.clear(std::memory_order_release);}}
bool streamCopyWaveform(AudioWaveform &out){if(lock.test_and_set(std::memory_order_acquire))return false;out=wave;lock.clear(std::memory_order_release);return true;}
bool streamCopySpectrum(AudioSpectrum &out){if(lock.test_and_set(std::memory_order_acquire))return false;out=spectrum;lock.clear(std::memory_order_release);return true;}
bool streamCopyScope(AudioStereoScope &out){if(lock.test_and_set(std::memory_order_acquire))return false;out=scope;lock.clear(std::memory_order_release);return true;}

void streamingUsbPortHandle(int port){sharedPort.store(port,std::memory_order_release);}
int streamingSharedPort(){return streamingAudioSelected()&&streamingUsbPortReleased()?sharedPort.load(std::memory_order_acquire):-1;}
