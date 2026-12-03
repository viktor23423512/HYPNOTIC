#include "home_icon.h"
#include "milkdrop_file_io.h"
#include <stb/stb_image.h>
#define STB_DXT_IMPLEMENTATION
#include <stb/stb_dxt.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#ifdef _WIN32
#include <windows.h>
#include <io.h>
#else
#define O_BINARY 0
#endif
namespace {
bool regular(const std::string&p){struct stat s{};
#ifdef _WIN32
 return stat(p.c_str(),&s)==0&&S_ISREG(s.st_mode);
#else
 return lstat(p.c_str(),&s)==0&&S_ISREG(s.st_mode);
#endif
}
bool directory(const std::string&p){struct stat s{};
#ifdef _WIN32
 return stat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#else
 return lstat(p.c_str(),&s)==0&&S_ISDIR(s.st_mode);
#endif
}
bool read(const std::string&p,std::vector<unsigned char>&bytes){bytes.clear();if(p.compare(0,6,"/app0/")==0){std::vector<char>cached;std::string error;if(!readMilkdropFile(p.c_str(),cached,2*1024*1024,error))return false;bytes.assign(cached.begin(),cached.end());return true;}if(!regular(p))return false;FILE*f=fopen(p.c_str(),"rb");if(!f)return false;fseek(f,0,SEEK_END);long n=ftell(f);if(n<=0||n>2*1024*1024){fclose(f);return false;}rewind(f);bytes.resize(n);bool ok=fread(bytes.data(),1,n,f)==(size_t)n;fclose(f);return ok;}
bool durable(int fd){
#ifdef _WIN32
 return _commit(fd)==0;
#else
 return fsync(fd)==0;
#endif
}
bool writeNew(const std::string&p,const std::vector<unsigned char>&bytes){int fd=open(p.c_str(),O_WRONLY|O_CREAT|O_EXCL|O_BINARY,0644);if(fd<0)return false;size_t at=0;bool ok=true;while(at<bytes.size()){auto n=write(fd,bytes.data()+at,bytes.size()-at);if(n<=0){ok=false;break;}at+=n;}if(ok)ok=durable(fd);close(fd);if(!ok)remove(p.c_str());return ok;}
bool replace(const std::string&p,const std::vector<unsigned char>&bytes){std::string tmp=p+".hypnotic-tmp";if(regular(tmp))remove(tmp.c_str());if(!writeNew(tmp,bytes))return false;
#ifdef _WIN32
 bool ok=MoveFileExA(tmp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
#else
 bool ok=rename(tmp.c_str(),p.c_str())==0;
#endif
 if(!ok)remove(tmp.c_str());return ok;}
std::string source(const HomeIconStore&s,int choice){if(choice>=0&&choice<HomeIconStore::builtinCount)return s.assets+"/"+HomeIconStore::assetFile(choice);std::vector<unsigned char>b;for(const char*tag:{"internal","external"}){std::string p=s.backup+"/"+tag+"-icon0.png";if(read(p,b))return p;}return {};}

bool decode(const std::string&p,std::vector<unsigned char>&rgba){std::vector<unsigned char>bytes;if(!read(p,bytes))return false;int w=0,h=0,c=0;if(!stbi_info_from_memory(bytes.data(),(int)bytes.size(),&w,&h,&c)||w!=512||h!=512)return false;auto*image=stbi_load_from_memory(bytes.data(),(int)bytes.size(),&w,&h,&c,4);if(!image)return false;rgba.assign(image,image+512*512*4);stbi_image_free(image);return true;}
struct Job{std::string path,save;std::vector<unsigned char> before,after;};
}
HomeIconMenu homeIconMenu;
const char*HomeIconStore::assetFile(int choice){const char*files[]={"hypnotic-cyan.png","menu-green.png","menu-amber.png","menu-purple.png","menu-monochrome.png","menu-ocean.png","menu-rose.png","menu-coral.png","menu-mint.png","menu-purple-stream.png"};return files[choice>=0&&choice<builtinCount?choice:0];}
const char*HomeIconStore::label(int choice){const char*names[]={"Neon cyan (default)","Matrix green","Amber","Violet","Monochrome","Ocean blue","Rose","Coral","Mint","Purple Streaming","Restore original"};return names[choice>=0&&choice<choiceCount?choice:0];}

bool HomeIconStore::preview(int choice,std::vector<unsigned char>&rgba,std::string&error)const{rgba.clear();error.clear();if(choice<0||choice>=choiceCount||!decode(source(*this,choice),rgba)){error=choice==restoreChoice?"No original backup yet.":"Icon preview could not be loaded.";return false;}return true;}
std::vector<unsigned char> HomeIconStore::dds(const std::vector<unsigned char>&rgba){if(rgba.size()!=512*512*4)return {};std::vector<unsigned char> out(128+512*512/2,0);auto u32=[&](int at,uint32_t n){for(int i=0;i<4;++i)out[at+i]=(unsigned char)(n>>(i*8));};u32(0,0x20534444);u32(4,124);u32(8,0x81007);u32(12,512);u32(16,512);u32(20,512*512/2);u32(76,32);u32(80,4);u32(84,0x31545844);u32(108,0x1000);size_t at=128;unsigned char block[64];for(int y=0;y<512;y+=4)for(int x=0;x<512;x+=4){for(int j=0;j<4;++j)memcpy(block+j*16,&rgba[((y+j)*512+x)*4],16);stb_compress_dxt_block(out.data()+at,block,0,STB_DXT_HIGHQUAL);at+=8;}return out;}
bool HomeIconStore::apply(int choice,std::string&message)const{if(choice<0||choice>=choiceCount){message="Invalid icon choice.";return false;}std::vector<unsigned char> pixels,png;if(!preview(choice,pixels,message))return false;if(choice<builtinCount&&!read(source(*this,choice),png)){message="Icon file could not be loaded.";return false;}auto texture=choice<builtinCount?dds(pixels):std::vector<unsigned char>{};std::vector<Job>jobs;
 const std::string roots[]={internal,external};const char*tags[]={"internal","external"};for(int root=0;root<2;++root){if(!directory(roots[root]))continue;for(const char*name:{"icon0.png","icon0.dds"}){std::string path=roots[root]+"/"+name;if(!regular(path)){if(!strcmp(name,"icon0.png")){message="HYPNOTIC metadata icon is unavailable.";return false;}continue;}Job job;job.path=path;job.save=backup+"/"+tags[root]+"-"+name;if(!read(path,job.before)){message="Could not read the current icon.";return false;}if(choice==restoreChoice){if(!read(job.save,job.after)){message="Original backup is incomplete; icon unchanged.";return false;}}else job.after=!strcmp(name,"icon0.png")?png:texture;jobs.push_back(std::move(job));}}
 if(jobs.empty()){message="HYPNOTIC menu icon is not accessible.";return false;}
 if(choice<builtinCount){
#ifndef _WIN32
 mkdir("/data/hypnotic",0777);
#endif
#ifdef _WIN32
 mkdir(backup.c_str());
#else
 mkdir(backup.c_str(),0700);
#endif
  if(!directory(backup)){message="Could not create the original-icon backup.";return false;}for(auto&j:jobs){std::vector<unsigned char>saved;if(regular(j.save)){if(!read(j.save,saved)){message="Original backup could not be read; icon unchanged.";return false;}}else if(!writeNew(j.save,j.before)){message="Original backup failed; icon unchanged.";return false;}}
 }
 for(size_t i=0;i<jobs.size();++i)if(!replace(jobs[i].path,jobs[i].after)){bool recovered=true;for(size_t j=0;j<i;++j)recovered=replace(jobs[j].path,jobs[j].before)&&recovered;message=recovered?"Could not apply icon; original restored.":"Icon update failed. Original files remain in the backup.";return false;}
 message="Icon saved. PS4 may show it after its next restart.";return true;
}
void HomeIconMenu::open(){confirm=false;message.clear();store.preview(selected,rgba,message);++revision;}
void HomeIconMenu::move(int direction){int next=selected+direction;if(next<0)next=0;if(next>=HomeIconStore::choiceCount)next=HomeIconStore::choiceCount-1;if(next==selected)return;selected=next;confirm=false;store.preview(selected,rgba,message);++revision;}
void HomeIconMenu::apply(){confirm=false;store.apply(selected,message);}
