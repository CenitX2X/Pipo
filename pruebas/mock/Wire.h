#pragma once
#include "Arduino.h"
extern bool HAYIMU; extern float AX,AY,AZ;
struct W_{ int k=0; void begin(int,int){} void setClock(int){} void setTimeOut(int){} void beginTransmission(int){} void write(int){} int endTransmission(bool=true){return HAYIMU?0:2;} int requestFrom(int,int n){k=0;return HAYIMU?n:0;}
 int read(){ float v[7]={AX,AY,AZ,0,0,0,0}; int16_t q=(int16_t)(v[k/2]/9.81f*16384); int r=k%2?q&255:(q>>8)&255; k++; return r; } }; extern W_ Wire;