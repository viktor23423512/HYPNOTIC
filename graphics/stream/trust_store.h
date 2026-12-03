#pragma once
#include <string>
#include <vector>
#include <stdio.h>
#include <string.h>
#include "../milkdrop_file_io.h"
// sceHttpsLoadCert consumes pointers to {PEM pointer, byte count} records.
// Records, pointers and NUL-terminated CRLF PEM storage outlive the HTTP context.
struct StreamCaRecord {char* data;size_t size;};
struct StreamCaBundle {
 std::vector<std::string> pem;std::vector<StreamCaRecord> records;std::vector<void*> pointers;
 bool parse(const std::string&text){pem.clear();records.clear();pointers.clear();if(text.size()>1024*1024)return false;const std::string begin="-----BEGIN CERTIFICATE-----",end="-----END CERTIFICATE-----";size_t at=0;
  while((at=text.find(begin,at))!=std::string::npos){auto stop=text.find(end,at+begin.size());if(stop==std::string::npos||stop-at>16384||pem.size()>=256){pem.clear();return false;}stop+=end.size();std::string block;for(size_t i=at;i<stop;++i){char c=text[i];if(c=='\r')continue;if(c=='\n')block+='\r';block+=c;}block+="\r\n";pem.push_back(std::move(block));at=stop;}
  if(pem.empty())return false;records.reserve(pem.size());for(auto&s:pem)records.push_back({&s[0],s.size()+1});pointers.reserve(records.size());for(auto&r:records)pointers.push_back(&r);return true;
 }
 bool load(const char*path){if(!strncmp(path,"/app0/",6)){std::vector<char>bytes;std::string error;if(!readMilkdropFile(path,bytes,1024*1024,error)){printf("PSTM trust cache: %s\n",error.c_str());return false;}return parse(std::string(bytes.begin(),bytes.end()));}FILE*f=fopen(path,"rb");if(!f)return false;fseek(f,0,SEEK_END);long size=ftell(f);if(size<=0||size>1024*1024){fclose(f);return false;}rewind(f);std::string text(size,'\0');bool okay=fread(&text[0],1,size,f)==(size_t)size;fclose(f);return okay&&parse(text);}
};
