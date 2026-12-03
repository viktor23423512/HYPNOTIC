#pragma once
#include "../third_party/dr_mp3.h"
// SoundCloud MP3 HLS is packed audio, not MPEG-TS. Decode with the same
// dr_mp3 implementation as USB playback; retain one bounded segment at a time.
class StreamMp3Hls {
 Http*http=nullptr;drmp3 decoder{};bool decoded=false;std::string bytes;std::vector<std::string> urls;std::vector<double> durations;unsigned segment=0;double base=0,position=0;bool running=false;
 void closeDecoder(){if(decoded)drmp3_uninit(&decoder);decoded=false;bytes.clear();}
 static std::string absolute(const std::string&base,const std::string&ref){if(ref.find("https://")==0)return ref;auto scheme=base.find("://"),host=base.find('/',scheme+3);auto origin=base.substr(0,host);if(ref.find("//")==0)return "https:"+ref;if(!ref.empty()&&ref[0]=='/')return origin+ref;return base.substr(0,base.rfind('/')+1)+ref;}
 bool open(std::string&error){closeDecoder();if(segment>=urls.size())return false;if(!http->request(urls[segment],bytes,error))return false;if(!drmp3_init_memory(&decoder,bytes.data(),bytes.size(),nullptr)){error="SoundCloud did not return MP3 audio";return false;}decoded=true;if(decoder.channels<1||decoder.channels>2||decoder.sampleRate<8000||decoder.sampleRate>96000){error="Unsupported SoundCloud PCM layout";closeDecoder();return false;}return true;}
public:
 ~StreamMp3Hls(){stop();}bool active()const{return running;}unsigned rate()const{return decoder.sampleRate;}unsigned channels()const{return decoder.channels;}double seconds()const{return position;}
 void stop(){closeDecoder();urls.clear();durations.clear();running=false;segment=0;base=position=0;}
 bool begin(Http&client,const std::string&url,std::string&error){stop();http=&client;std::string manifest;if(!http->request(url,manifest,error))return false;if(manifest.find("#EXTM3U")!=0){error="SoundCloud returned no audio playlist";return false;}if(manifest.find("#EXT-X-KEY:")!=std::string::npos){error="Encrypted SoundCloud streams are unsupported";return false;}
  double duration=0;for(size_t at=0;at<manifest.size();){auto end=manifest.find('\n',at);std::string line=manifest.substr(at,end==std::string::npos?std::string::npos:end-at);if(!line.empty()&&line.back()=='\r')line.pop_back();if(line.find("#EXTINF:")==0)duration=atof(line.c_str()+8);else if(!line.empty()&&line[0]!='#'){auto address=absolute(url,line);if(address.find("https://")!=0||urls.size()>=4096){error="Invalid SoundCloud audio playlist";return false;}urls.push_back(address);durations.push_back(duration);duration=0;}if(end==std::string::npos)break;at=end+1;}
  if(urls.empty()){error="SoundCloud audio playlist is empty";return false;}running=open(error);return running;
 }
 unsigned read(short*out,unsigned frames,std::string&error){if(!running)return 0;for(;;){auto count=(unsigned)drmp3_read_pcm_frames_s16(&decoder,frames,out);if(count){position+=double(count)/decoder.sampleRate;return count;}closeDecoder();base+=durations[segment];++segment;if(segment>=urls.size()){running=false;return 0;}position=base;if(!open(error)){running=false;return 0;}}}
 bool seek(double target,std::string&error){if(urls.empty())return false;if(target<0)target=0;double offset=0;unsigned next=0;while(next+1<urls.size()&&offset+durations[next]<=target){offset+=durations[next++];}segment=next;base=offset;running=open(error);if(!running)return false;auto frames=(drmp3_uint64)((target-base)*decoder.sampleRate);if(!drmp3_seek_to_pcm_frame(&decoder,frames)){error="SoundCloud seek failed";return false;}position=target;return true;}
};
