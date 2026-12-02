#pragma once
#include <map>
#include <string>
#include <vector>
#include <cstring>
class Preferences {
 static inline std::map<std::string,std::vector<uint8_t>> db;
public:
 bool begin(const char*,bool){return true;}void end(){}
 size_t getBytesLength(const char* key){return db[key].size();}
 size_t getBytes(const char* key,void* out,size_t n){n=std::min(n,db[key].size());memcpy(out,db[key].data(),n);return n;}
 size_t putBytes(const char* key,const void* p,size_t n){const auto* b=(const uint8_t*)p;db[key]=std::vector<uint8_t>(b,b+n);return n;}
};
