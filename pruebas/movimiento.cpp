#include <cstdio>
#include <vector>
#include <cstdlib>
#include <cmath>
#include "cabeza_robot/vista.h"
using namespace vista;
int main(){ static Vista V; V.minVotos=4; std::vector<uint16_t> m(321*241); V.empieza(m.data()); std::vector<uint8_t> f(320*240),g; srand(3);
 auto fondo=[&](int s){ srand(s); for(auto&p:f)p=110; for(int k=0;k<40;k++){int x=rand()%300,y=rand()%220,w=10+rand()%90,h=10+rand()%90,c=rand()%200+20; for(int j=y;j<y+h&&j<240;j++)for(int i=x;i<x+w&&i<320;i++)f[j*320+i]=c;} };
 auto foto=[&](int bx,float luz,int ruido){ g=f; if(bx>-100)for(int j=60;j<200;j++)for(int i=bx;i<bx+50;i++)if(i>=0&&i<320)g[j*320+i]=(i/12+j/12)&1?200:50; for(auto&p:g){float v=p*luz+(rand()%(2*ruido+1)-ruido);p=v<0?0:v>255?255:v;} };
 int si=0,tot=0,lado=0,falso=0,ft=0,luzf=0,lt=0,and_=0,at=0;
 for(int e=0;e<40;e++){ fondo(e+1);
  for(int i=0;i<20;i++){foto(-200,1,6);Visto v=V.mira(g.data(),320,240,true);if(i>6){ft++;falso+=v.mueve;}}
  for(int i=0;i<10;i++){foto(-200,1+.25f*(i>4),6);Visto v=V.mira(g.data(),320,240,true);lt++;luzf+=v.mueve;}
  for(int i=0;i<5;i++){foto(-200,1,6);V.mira(g.data(),320,240,true);}
  int d=e&1; for(int i=0;i<10;i++){int bx=d?170+i*9:100-i*9;foto(bx,1,6);Visto v=V.mira(g.data(),320,240,true);if(i>1){tot++;si+=v.mueve; if(v.mueve)lado+=(v.mx>0)==(bx+25>160);}}
  for(int i=0;i<10;i++){foto(100+i*9,1,6);Visto v=V.mira(g.data(),320,240,false);at++;and_+=v.mueve;} for(int i=0;i<6;i++){foto(-200,1,6);V.mira(g.data(),320,240,true);} }
 printf("movimiento visto %d de %d, lado bien %d; cuarto quieto salta %d de %d; cambio de luz %d de %d; andando %d de %d\n",si,tot,lado,falso,ft,luzf,lt,and_,at); }
