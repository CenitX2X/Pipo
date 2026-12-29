#pragma once
#include <vector>
static std::vector<uint8_t> DISCO; struct File{ bool ok=true; size_t k=0; explicit operator bool()const{return ok;} bool operator!()const{return !ok;} size_t write(const uint8_t*p,size_t n){DISCO.insert(DISCO.end(),p,p+n);return n;} size_t read(uint8_t*p,size_t n){ if(k+n>DISCO.size())n=DISCO.size()-k; memcpy(p,DISCO.data()+k,n);k+=n;return n;} void close(){} };
struct LF_{ bool begin(bool){return true;} File open(const char*,const char*m){ if(*m=='w')DISCO.clear(); File f; f.ok=*m=='w'||DISCO.size(); return f;} }; static LF_ LittleFS;
