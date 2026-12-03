#pragma once
#include "audio_output_settings.h"
#include "audio_waveform.h"
#include "audio_spectrum.h"
#include "audio_stereo_scope.h"
bool streamingAudioSelected();
void selectStreamingAudio(bool selected);
bool streamingUsbPortReleased();
void streamingUsbPortOwned(bool owned);
void streamAudioSettings(const AudioOutputSettings &settings);
void streamProcessAudio(const int16_t *input,int16_t *output);
void streamResetAudio();
bool streamCopyWaveform(AudioWaveform &out);
bool streamCopySpectrum(AudioSpectrum &out);
bool streamCopyScope(AudioStereoScope &out);

void streamingUsbPortHandle(int port);
int streamingSharedPort();
