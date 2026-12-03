#pragma once
#include <string>
#include <vector>
struct HomeIconStore {
 static constexpr int builtinCount=10,restoreChoice=builtinCount,choiceCount=builtinCount+1;
 static const char*assetFile(int choice);
 std::string assets,internal,external,backup;
 HomeIconStore(std::string a="/app0/assets/branding",std::string i="/user/appmeta/HYPN00001",std::string e="/user/appmeta/external/HYPN00001",std::string b="/data/hypnotic/icon-backup"):assets(a),internal(i),external(e),backup(b){}
 bool preview(int choice,std::vector<unsigned char>&rgba,std::string&error)const;
 bool apply(int choice,std::string&message)const;
 static const char*label(int choice);
 static std::vector<unsigned char> dds(const std::vector<unsigned char>&rgba);
};
struct HomeIconMenu {
 int selected=0;bool confirm=false;unsigned revision=0;std::string message;std::vector<unsigned char> rgba;HomeIconStore store;
 void open();void move(int direction);void apply();
};
extern HomeIconMenu homeIconMenu;
