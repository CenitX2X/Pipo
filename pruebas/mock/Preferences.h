#pragma once
#include "Arduino.h"
#include <map>
struct Preferences{ std::map<std::string,std::string> m; String getString(const char*k,const char*d){return m.count(k)?String(m[k]):String(d);} void putString(const char*k,const String&v){m[k]=v.s;} bool begin(const char*,bool){return true;} bool getBool(const char*,bool d){return d;} int getInt(const char*,int d){return d;} void putBool(const char*,bool){} float getFloat(const char*,float d){return d;} void putFloat(const char*,float){} void putBytes(const char*,const void*,size_t){} size_t getBytes(const char*,void*,size_t){return 0;} void putInt(const char*,int){} };
