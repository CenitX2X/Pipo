#include "Arduino.h"
#include "SPI.h"
uint32_t T=1000; int PIN[64]; int LUZ=40,BRILLO=0; bool DEDO=false; S_ Serial,Serial1,Serial2; uint16_t FB[240][320]; int cmd,arg,wx0,wx1,wy0,wy1,cx,cy,INV=0,MAD=0; long PIX=0;
#include "ojos_robot/ojos_robot.ino"
void di(const char*o){Serial2.in.insert(Serial2.in.end(),o,o+strlen(o));}
int main(){ PIN[0]=1; PIN[39]=1; Serial2.eco=Serial.eco=false; setup(); int risas=0,g=-1,toques=0; auto corre=[&](float seg){ for(int i=0;i<seg*30;i++){ T+=33333; loop(); if(robot.gesto!=g){g=robot.gesto;risas+=g==2;} } };
 corre(4); di(">g 2 1\n"); corre(1); for(int k=0;k<5;k++){di(">g 2 1\n");corre(1);} printf("risas tras una orden y 5 recordatorios: %d\n",risas); di(">g 2 2\n"); corre(4); printf("risas con la segunda orden: %d\n",risas);
 for(int k=0;k<10;k++){ di(">g 0 3\n"); Serial2.out.clear(); DEDO=true; corre(.17f); DEDO=false; corre(.8f); size_t p=0; while((p=Serial2.out.find("<t",p))!=std::string::npos){toques++;p++;} } printf("toques cortos contados: %d de 10\n",toques);
 { di(">g 0 3\n"); Serial2.out.clear(); DEDO=true; corre(3); DEDO=false; corre(.5f); int a=0; size_t p=0; while((p=Serial2.out.find("<a",p))!=std::string::npos){a++;p++;} printf("caricia de 3 s: %d avisos\n",a); for(int q:{10,11,12}){char b[20];sprintf(b,">g %d %d\n",q,q+20);di(b);corre(1);printf("gesto %d ",robot.gesto);} puts(""); }
 di(">g 6 4\n"); LUZ=900; corre(3); for(int k=0;k<20;k++){di(">g 6 4\n");corre(1);} printf("dormido %d, brillo %d\n",robot.duerme(),BRILLO); }
