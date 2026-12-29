#pragma once
#include "Arduino.h"
struct SPISettings{SPISettings(uint32_t,int,int){}};
extern uint16_t FB[240][320]; extern int cmd,arg,wx0,wx1,wy0,wy1,cx,cy; extern long PIX; extern int INV,MAD;
struct SPIClass{ SPIClass(int){} void begin(int,int,int,int){} void beginTransaction(SPISettings){} void endTransaction(){}
 void write(uint8_t c){ cmd=c; if(c==0x2C){cx=wx0;cy=wy0;} if(c==0x21)INV=1; if(c==0x20)INV=0; }
 void writeBytes(const uint8_t*d,uint32_t n){ if(cmd==0x2A){wx0=d[0]<<8|d[1];wx1=d[2]<<8|d[3];} if(cmd==0x2B){wy0=d[0]<<8|d[1];wy1=d[2]<<8|d[3];} if(cmd==0x36)MAD=d[0]; (void)n; }
 void writePixels(const void*d,uint32_t n){ const uint16_t*p=(const uint16_t*)d; for(uint32_t i=0;i<n/2;i++){ if(cx>319||cy>239||cy>wy1){puts("FUERA");return;} FB[cy][cx]=p[i]; if(++cx>wx1){cx=wx0;cy++;} } PIX+=n/2; } };
