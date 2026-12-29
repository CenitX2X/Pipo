#pragma once
#include "Arduino.h"
#include <map>
enum{HTTP_GET,HTTP_POST,UPLOAD_FILE_START,UPLOAD_FILE_WRITE,UPLOAD_FILE_END,UPLOAD_FILE_ABORTED}; struct HTTPUpload{int status;uint8_t buf[64];size_t currentSize;};
struct WebServer{ std::map<std::string,std::function<void()>> r,u; std::map<std::string,std::string> a; HTTPUpload up; std::string out; WebServer(int){} void on(const char*p,int,std::function<void()>f){r[p]=f;} void on(const char*p,int,std::function<void()>f,std::function<void()>g){r[p]=f;u[p]=g;} void begin(){} void handleClient(){} bool hasArg(const char*k){return a.count(k);} String arg(const char*k){return String(a[k]);} void send(int,const char*,const String&s){out=s.s;} HTTPUpload& upload(){return up;} };