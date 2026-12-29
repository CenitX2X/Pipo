#pragma once
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <cstdlib>
#include <algorithm>
#include <vector>
#include <string>
using std::min; using std::max;
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 5
#define MSBFIRST 1
#define SPI_MODE0 0
#define HSPI 2
#define constrain(a,l,h) ((a)<(l)?(l):((a)>(h)?(h):(a)))
inline int MV=1950; extern uint32_t T; extern int PIN[64]; extern int LUZ, BRILLO; extern bool DEDO;
inline void pinMode(int,int){} 
inline void digitalWrite(int p,int v){PIN[p]=v;} inline int digitalRead(int p){ if(p==36) return !DEDO; if(p==39){static int k=0; return k++&1;} return PIN[p]; }
inline int analogRead(int){return LUZ;} inline void analogWrite(int,int v){BRILLO=v;}
inline void delay(int m){T+=m*1000;} inline void delayMicroseconds(int){} inline uint32_t micros(){return T;} inline uint32_t millis(){return T/1000;}
struct Stream{ virtual int available()=0; virtual char read()=0; };
#define SERIAL_8N1 0
#define IRAM_ATTR
#define RISING 1
#define ESP_ARDUINO_VERSION_MAJOR 3
inline void analogWriteFrequency(int,int){} inline int digitalPinToInterrupt(int p){return p;} inline void attachInterrupt(int,void(*)(),int){} inline void noInterrupts(){} inline void interrupts(){}
struct S_:Stream{ std::string out; std::vector<char> in; size_t k=0; void begin(int){} void begin(int,int,int,int){} void print(const char*s){out+=s;} int available(){return in.size()-k;} char read(){return in[k++];} void println(const char*s){if(eco)::puts(s);} int printf(const char*f,...){va_list a;va_start(a,f);char b[400];int n=vsnprintf(b,400,f,a);va_end(a);if(eco)::printf("%s",b);out+=b;return n;} bool eco=true; }; extern S_ Serial,Serial1,Serial2;

#include <functional>
inline void tone(int,int){} inline void noTone(int){} inline int analogReadMilliVolts(int){return MV;}
struct String{ std::string s; String(const char*c=""):s(c){} String(const std::string&c):s(c){} String(float v,int d){char b[32];snprintf(b,32,"%.*f",d,v);s=b;} size_t length()const{return s.size();} const char*c_str()const{return s.c_str();} float toFloat()const{return atof(s.c_str());}
 String&operator+=(const char*c){s+=c;return*this;} String&operator+=(char c){s+=c;return*this;} String&operator+=(const String&c){s+=c.s;return*this;} };
inline String operator+(const char*a,const String&b){return String(std::string(a)+b.s);} inline String operator+(const String&a,const char*b){return String(a.s+b);} inline String operator+(const String&a,const String&b){return String(a.s+b.s);}
#define F(x) x
struct E_{ int n=0; void restart(){n++;} }; inline E_ ESP;
inline void xTaskCreatePinnedToCore(void(*)(void*),const char*,int,void*,int,void*,int){}
