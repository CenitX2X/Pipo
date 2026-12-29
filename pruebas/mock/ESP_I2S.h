#pragma once
#include "Arduino.h"
enum{I2S_MODE_PDM_RX,I2S_DATA_BIT_WIDTH_16BIT,I2S_SLOT_MODE_MONO}; extern std::vector<int16_t> SON; extern size_t KS;
struct I2SClass{ void setPinsPdmRx(int,int){} bool begin(int,int,int,int){return true;} size_t readBytes(char*b,size_t n){ int16_t*p=(int16_t*)b; for(size_t i=0;i<n/2;i++)p[i]=KS<SON.size()?SON[KS++]/4:0; T+=16000; return n; } };
inline void* ps_malloc(size_t n){return malloc(n);}
