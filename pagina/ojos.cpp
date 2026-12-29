#include "ojos_robot/cara.h"
using namespace cara;
static Cara c; static Entradas e; static uint16_t b[ANCHO*ALTO]; static uint32_t px[ANCHO*ALTO];
#define X(n) __attribute__((export_name(#n))) extern "C"
X(semilla) void semilla(uint32_t s){c.semilla(s);}
X(paso) uint32_t* paso(float dt,float luz,int toque,float tx,float ty){ e.luz=luz;e.toque=toque;e.tx=tx;e.ty=ty; c.paso(dt,e); c.pinta(b,0,0,ANCHO,ALTO);
  for(int i=0;i<ANCHO*ALTO;i++){uint16_t p=b[i];uint32_t r=p>>11,g=(p>>5)&63,l=p&31; px[i]=0xFF000000u|(l*255/31)<<16|(g*255/63)<<8|r*255/31;} return px; }
X(pon) void pon(int g,float s){c.pon((Gesto)g,s);}
X(gesto) int gesto(){return c.gesto;}
