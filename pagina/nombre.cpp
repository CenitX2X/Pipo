#include "ojos_robot/cara.h"
#include "cabeza_robot/nombre.h"
static cara::Cara c; static cara::Entradas e; static uint16_t b[320*240]; static uint32_t px[320*240]; static oido::Oido o; static oido::Ejemplo M[oido::MAXE]; static int16_t s[1024];
#define X(n) __attribute__((export_name(#n))) extern "C"
X(ini) int16_t* ini(uint32_t r){c.semilla(r);o.empieza(M);return s;}
X(paso) uint32_t* paso(float dt,int toque,float tx,float ty){ e.toque=toque;e.tx=tx;e.ty=ty; c.paso(dt,e); c.pinta(b,0,0,320,240); for(int i=0;i<320*240;i++){uint16_t p=b[i];uint32_t r=p>>11,g=(p>>5)&63,l=p&31; px[i]=0xFF000000u|(l*255/31)<<16|(g*255/63)<<8|r*255/31;} return px; }
X(pon) void pon(int g,float t){c.pon((cara::Gesto)g,t);}
X(oye) int oye(int n){return o.oye(s,n);}
X(aprende) void aprende(int v){o.aprende(v);}
X(olvida) void olvida(){o.olvida();}
X(exige) void exige(float v){o.exigencia=v;}
X(dato) float dato(int i){return i==0?o.nivel:i==1?o.ruido:i==2?o.dNombre:i==3?o.limite*o.exigencia:i==4?o.dOtra:o.hablando;}
X(cuantos) int cuantos(int v){int k=0;for(int i=0;i<o.nej;i++)k+=M[i].bueno==v;return k;}
