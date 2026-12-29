#include "Arduino.h"
#include "Wire.h"
#include "VL53L0X.h"
uint32_t T=1000; int PIN[64]; int LUZ=40,BRILLO=0; bool DEDO=false; S_ Serial,Serial1,Serial2; bool HAYIMU,HAYOJOS; float AX=0,AY=0,AZ=9.81f; int MM[5]={9000,20,20,20,20}; W_ Wire;
#include "cuerpo_robot/cuerpo_robot.ino"
void di(S_&s,const char*o){s.in.insert(s.in.end(),o,o+strlen(o));}
int main(int n,char**){ HAYIMU=HAYOJOS=n>1; Serial2.eco=false; setup(); int e=-1; di(Serial,n<2?"d\n":"?\n1\n"); int malo=0;
 for(int i=0;i<50*70;i++){ float s=i/50.f; T+=20000; if(i==50*2)di(Serial,"h\n"); if(i==50*6)di(Serial,"n\n"); MM[0]= s>8&&s<16?900-(int)((s-8)*80):9000; if(s>16)MM[0]=330;
  MM[1]=s>30&&s<31?300:20; if(s>40&&s<42){MM[1]=MM[2]=MM[3]=MM[4]=300;} else if(s>=31){MM[1]=20;MM[2]=MM[3]=MM[4]=20;} AX=s>50&&s<52?5:0; di(Serial2,"<l 0.9\n");
  loop(); pasosD+=signoD*O.vD/RUEDA*PULSOS_VUELTA*.02f; pasosI+=signoI*O.vI/RUEDA*PULSOS_VUELTA*.02f;
  if(!prueba&&((s>40.2f&&s<42)||(s>50.4f&&s<52))&&PIN[MOT_ON])malo++; if(n<2&&!prueba&&PIN[MOT_ON])malo++;
  if(L.estado!=e){e=L.estado;if(n<2)printf("%.1fs estado %d gesto %d\n",s,e,O.gesto);} }
 if(n<2){ const char*O_[]={"t\n","t\n","p\n","c\n","g\n","m\n","r\n","a\n"}; for(auto o:O_){ di(Serial,o); printf("orden %s",o); for(int i=0;i<50*17;i++){T+=20000; if(o[0]=='t'&&(i==25||i==50||i==75||i==100))di(Serial,"t\n"); di(Serial2,"<l 0.9\n"); loop(); if(O.gesto>=0)printf("  +%.1fs estado %d gesto %d\n",i/50.f,L.estado,O.gesto); if(PIN[MOT_ON])malo++; } } }
 di(Serial,"?\nk\n"); T+=20000; loop(); T+=20000; loop(); loop();
 if(n>1){ L.estado=QUIETO; for(int i=0;i<400;i++){T+=20000; if(i%10==0){di(Serial1,i<150?"<c 0.60 -0.20 1.10\n":"<c 0.05 -0.20 1.10\n");} if(i==5)di(Serial1,"<n\n"); MM[0]=9000; loop(); pasosD+=signoD*O.vD/RUEDA*PULSOS_VUELTA*.02f; pasosI+=signoI*O.vI/RUEDA*PULSOS_VUELTA*.02f; if(i==40||i==100||i==260)printf("con cara: estado %d, ruedas pedidas %.2f %.2f, mira %.2f\n",L.estado,O.vI,O.vD,O.mx);}
  di(Serial,"w\n"); T+=20000; loop(); T+=20000; loop(); auto&w=ajustes::web; w.r["/"](); printf("pagina de %zu letras, motores %d\n",w.out.size(),PIN[MOT_ON]); w.a={{"v","0.12"},{"d","9"},{"a","60"}}; w.r["/guarda"](); printf("guardado: velocidad %.2f, distancia %.2f, cada %.0f, sigue %d\n",L.g.velocidad,L.g.distancia,L.g.cadaMin,L.g.persigue);
  FILE*h=fopen("ajustes.html","w"); fputs(w.out.c_str(),h); fclose(h); w.up.currentSize=64; w.up.status=UPLOAD_FILE_START; w.u["/programa"](); w.up.status=UPLOAD_FILE_WRITE; for(int i=0;i<4;i++)w.u["/programa"](); w.up.status=UPLOAD_FILE_END; w.u["/programa"](); w.r["/programa"](); printf("reinicios %d\n",ESP.n); }
 if(n>1){ digitalWrite(MOT_ON,HIGH); latido=millis(); T+=200000; vigila(); int a=PIN[MOT_ON]; T+=400000; vigila(); printf("programa colgado: a 0,2 s motores %d, a 0,6 s motores %d%s\n",a,PIN[MOT_ON],a&&!PIN[MOT_ON]?"":"  ERROR"); }
 printf("motores encendidos cuando no debian: %d\n",malo); }