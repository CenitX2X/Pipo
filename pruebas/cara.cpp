#include "ojos_robot/cara.h"
#include <cstdio>
#include <vector>
#include <chrono>
using namespace cara;
int main(){ std::vector<uint16_t> b(320*240); FILE*f=fopen("hoja.ppm","wb"); int N=N_GESTOS, C=5, R=3; std::vector<uint8_t> o(C*320*R*240*3);
 auto poner=[&](int k,Cara&c){ c.pinta(b.data(),0,0,320,240); for(int y=0;y<240;y++)for(int x=0;x<320;x++){uint16_t p=b[y*320+x];uint8_t*q=&o[((k/C*240+y)*C*320+(k%C)*320+x)*3];q[0]=(p>>8)&0xF8;q[1]=(p>>3)&0xFC;q[2]=(p<<3)&0xF8;}};
 for(int g=0;g<N;g++){ Cara c; Entradas e; c.automatico=false; c.pon((Gesto)g); for(int i=0;i<90;i++){ c.mira(g==CURIOSA?.7f:0,g==CURIOSA?-.4f:0,9); c.paso(.033f,e);} poner(g,c);}
 // Fuera de zona no debe quedar nada pintado
 { Cara c; Entradas e; int X0,Y0,X1,Y1; int mal=0; double filas=0; uint32_t s=7; uint16_t f0=(14&0xF8)<<8|(22&0xFC)<<3|48>>3;
   for(int i=0;i<9000;i++){ s=s*1103515245+12345; if(i%60==0){ c.automatico=false; c.pon((Gesto)((s>>16)%N)); c.mira(((s>>8)%200)/100.f-1,((s>>12)%200)/100.f-1);} c.paso(.03f,e); c.zona(X0,Y0,X1,Y1); filas+=Y1-Y0; if(i%5==0){c.pinta(b.data(),0,0,320,240); for(int y=0;y<240;y++)for(int x=0;x<320;x++) if((x<X0||x>=X1||y<Y0||y>=Y1)&&b[y*320+x]!=f0){mal++; if(mal<6)printf("fuera %d,%d gesto %d\n",x,y,c.gesto);}}}
   printf("pixeles fuera: %d, filas medias %.0f\n",mal,filas/9000);
   // Por franjas debe salir igual que entero
   c.pinta(b.data(),0,0,320,240); std::vector<uint16_t> z(320*16); int dif=0; for(int y=0;y<240;y+=16){c.pinta(z.data(),14,y,292,16); for(int j=0;j<16;j++)for(int x=0;x<292;x++)dif+=z[j*292+x]!=b[(y+j)*320+x+14];} printf("franjas distintas: %d\n",dif); poner(13,c);}
 // Vida sola: a oscuras se duerme y con luz despierta
 { Cara c; Entradas e; int ult=-1; for(int i=0;i<30*60;i++){ float s=i/30.f; e.luz=(s>12&&s<34)?.05f:1; e.toque=(s>45&&s<48); e.tx=.6f; c.paso(1/30.f,e); if(c.gesto!=ult){printf("%.1fs->%d  ",s,c.gesto); ult=c.gesto;} if(i==30*30)poner(14,c);} puts(""); }
 fprintf(f,"P6 %d %d 255\n",C*320,R*240); fwrite(o.data(),1,o.size(),f); fclose(f); }
