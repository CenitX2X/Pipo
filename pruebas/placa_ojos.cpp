#include "Arduino.h"
#include "SPI.h"
uint32_t T=1000; int PIN[64]; int LUZ=40,BRILLO=0; bool DEDO=false; S_ Serial,Serial1,Serial2; uint16_t FB[240][320]; int cmd,arg,wx0,wx1,wy0,wy1,cx,cy,INV=0,MAD=0; long PIX=0;
#include "ojos_robot/ojos_robot.ino"
int main(){ PIN[0]=1; PIN[39]=1; for(auto&r:FB)for(auto&p:r)p=0xF81F; Serial2.eco=false; setup(); int g=-1; std::vector<uint16_t> ref(320*240); long mal=0;
 for(int i=0;i<30*60;i++){ float s=i/30.f; T+=33333; LUZ= s>10&&s<30 ? 900 : 40; DEDO= s>40&&s<43; PIN[0]= !((s>50&&s<50.2)||(s>54&&s<57.5)); if(i==47*30){const char*o="g 9\nm 0.5 -0.3\n?\n";Serial.in.insert(Serial.in.end(),o,o+strlen(o));} if(i==49*30){Serial.in.push_back('a');Serial.in.push_back('\n');}
  loop(); if(robot.gesto!=g){printf("%.1fs gesto %d brillo %d\n",s,robot.gesto,BRILLO);g=robot.gesto;}
  if(i%7==0){robot.pinta(ref.data(),0,0,320,240); for(int y=0;y<240;y++)for(int x=0;x<320;x++)mal+=ref[y*320+x]!=FB[y][x];} }
 printf("diferencias en pantalla: %ld, media de pixeles por imagen %ld, invertida %d\n",mal,PIX/1800,INV); }
