// El robot ya cerrado: sin USB, todo se hace desde la WiFi de ajustes
#include "Arduino.h"
#include "Wire.h"
#include "VL53L0X.h"
uint32_t T=1000; int PIN[64]; int LUZ=40,BRILLO=0; bool DEDO=false; S_ Serial,Serial1,Serial2; bool HAYIMU,HAYOJOS; float AX=0,AY=0,AZ=9.81f; int MM[5]={9000,20,20,20,20}; W_ Wire;
#include "cuerpo_robot/cuerpo_robot.ino"
void di(S_&s,const char*o){s.in.insert(s.in.end(),o,o+strlen(o));}
int mal=0; void mira(const char*q,bool ok){ printf("%s: %s\n",q,ok?"bien":"ERROR"); mal+=!ok; }
int motores=0; void corre(float seg){ for(int i=0;i<seg*50;i++){ T+=20000; di(Serial2,"<l 0.9\n"); loop(); pasosD+=signoD*O.vD/RUEDA*PULSOS_VUELTA*.02f; pasosI+=signoI*O.vI/RUEDA*PULSOS_VUELTA*.02f; motores+=PIN[MOT_ON]; } }
int main(int n,char**){ HAYIMU=HAYOJOS=true; Serial.eco=Serial1.eco=Serial2.eco=false; auto&w=ajustes::web; setup();
 if(n>1){ puesto=true; g0[0]=g0[1]=0; g0[2]=1; for(float&x:nivel)x=.02f; AX=9.81f; AZ=0; corre(4); mira("tumbado, a los 4 s aun no abre",!ajustes::abierto); corre(3); mira("tumbado, a los 7 s abre los ajustes",ajustes::abierto); corre(20); mira("tumbado, motores siempre sin corriente",motores==0); return mal; }
 corre(3); mira("sin calibrar, a los 3 s aun no abre",!ajustes::abierto); corre(4); mira("sin calibrar, abre los ajustes solo",ajustes::abierto);
 di(Serial1,"<n\n"); corre(5); mira("sin calibrar no se mueve aunque le llamen",motores==0);
 w.r["/"](); mira("la pagina dice que falta calibrar",w.out.find("NO est")!=std::string::npos);
 MM[2]=300; w.r["/calibra"](); mira("en el borde de una mesa no se deja calibrar",!puesto&&w.out.find("No me convence")!=std::string::npos); MM[2]=20;
 HAYOJOS=true; ojoBien[3]=false; w.r["/calibra"](); mira("si falta un sensor no se deja calibrar",!puesto&&w.out.find("NO RESPONDE")!=std::string::npos); ojoBien[3]=true;
 w.r["/calibra"](); mira("en el suelo se calibra",puesto&&w.out.find("Calibrado")!=std::string::npos); corre(5); mira("calibrado, sigue sin moverse hasta reiniciar",motores==0);
 ajustes::abierto=false; corre(3); di(Serial1,"<n\n"); corre(3); mira("tras reiniciar, le llaman y se mueve",motores>0);
 FILE*f=fopen("ajustes.html","w"); fputs(w.out.c_str(),f); fclose(f); return mal; }
