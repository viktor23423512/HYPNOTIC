#pragma once
inline bool builtinSettingsAvailable(int preset){return preset>=0&&preset<10;}
inline int builtinSettingsRowCount(int preset){return preset==5?3:preset==6?4:preset==9?10:2;}
inline const char*builtinSettingsName(int preset){static const char*names[]={"WAVEFORM","NEON HALO","WORMHOLE","KALEIDOSCOPE","MATRIX EQ","CYMATICS SAND","OSCILLOSCOPE","LIQUID AURA","STORM SKY","CUBE ORBIT EQ"};return builtinSettingsAvailable(preset)?names[preset]:"VISUALIZER";}
