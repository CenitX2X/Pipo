#include "Arduino.h"
#include <cstdlib>
uint32_t T=1000; int PIN[64]; int LUZ_=0,BRILLO=0; int LUZ=0; bool DEDO=false; S_ Serial,Serial1,Serial2; std::vector<int16_t> SON; size_t KS=0;
#include "esp_camera.h"
camera_fb_t*esp_camera_fb_get(){return nullptr;}
#define LUZ LUZ_PIN
#include "cabeza_robot/cabeza_robot.ino"
void toca(int i){ char p[40]; sprintf(p,"voz/%d.raw",i); FILE*g=fopen(p,"rb"); SON.assign(80000,0); SON.resize(fread(SON.data(),2,80000,g)); fclose(g); KS=0; while(KS<SON.size())loop(); }
int main(){ PIN[0]=1; Serial.eco=false; Serial1.eco=false; setup(); toca(3); FILE*f=fopen("voz/lista.txt","r"); char l[200]; quieto=true; int sustos=0,si=0,tot=0,mal=0,neg=0; bool re=false;
 while(fgets(l,200,f)){ int i; char t[20],q[20],w[99]; sscanf(l,"%d\t%[^\t]\t%[^\t]\t%[^\n]",&i,t,q,w); if(t[0]=='E'){Serial.in.push_back(t[1]=='1'?'e':'o');Serial.in.push_back('\n');} else if(!re){ re=true; pipo.olvida(); carga(); printf("recuperados del disco: %d\n",pipo.nej);} 
  Serial1.out.clear(); T+=2000000; toca(i); bool n=Serial1.out.find("<n")!=std::string::npos; sustos+=Serial1.out.find("<r")!=std::string::npos; if(t[0]=='S'){tot++;si+=n;} if(t[0]=='N'){neg++;mal+=n;} }
 { // endereza: girar la foto y deshacerlo con las cuatro posiciones
  std::vector<uint8_t> o(320*240); for(int y=0;y<240;y++)for(int x=0;x<320;x++)o[y*320+x]=(x*7+y*13)&255; int malos=0;
  for(int g=0;g<4;g++){ giro=g; int w=320,h=240; const uint8_t*p=endereza(o.data(),w,h); if(g==1||g==3){ for(int y=0;y<240;y++)for(int x=0;x<240;x++){int q=g==1?o[(239-x)*320+40+y]:o[x*320+40+239-y];malos+=q!=p[y*w+x];} } if(g==2)malos+=p[0]!=o[320*240-1]; }
  giro=0; printf("giros malos %d\n",malos); visto.cara=true;visto.x=.3f;visto.y=-.1f;visto.metros=.8f;vistoEn=5;Serial1.out.clear();cuentaVista();printf("cable: %s",Serial1.out.c_str()); }
 { // ruidos: palmada (golpe corto que se apaga), portazo, voz que sube poco a poco, y lo mismo andando
  auto prueba=[&](int tipo,bool q){ int c=0; for(int k=0;k<20;k++){ golpe=susto::Susto(); quieto=q; Serial1.out.clear(); SON.assign(16000*3,0); for(size_t i=0;i<SON.size();i++){ float a=60,t=(i-32000.f)/16000; if(tipo<2&&t>0)a+=tipo?7000*expf(-t*9):7900*expf(-t*40); if(tipo==2)a+=6000*fminf(1,fmaxf(0,(i-8000.f)/24000)); if(tipo==3)a+=1200*(sinf(i*.0009f)>0); SON[i]=a*((rand()%2001)/1000.f-1); } KS=0; while(KS<SON.size())loop(); c+=Serial1.out.find("<r")!=std::string::npos; } return c; };
  printf("sustos de 20: palmada %d, portazo %d, voz que sube %d, juego flojo %d, palmada andando %d\n",prueba(0,true),prueba(1,true),prueba(2,true),prueba(3,true),prueba(0,false)); { quieto=true; Serial1.out.clear(); SON.assign(16000*4,0); for(size_t i=0;i<SON.size();i++){ float t=i/16000.f,a=50; for(float o:{1.5f,2.f,2.5f})if(t>o)a+=9000*expf(-(t-o)*30); SON[i]=a*((rand()%2001)/1000.f-1); } KS=0; while(KS<SON.size())loop(); printf("palmadas por el cable: %s",Serial1.out.c_str()); }
  printf("sustos con las %d voces: %d\n",tot+neg,sustos); }
 printf("oye su nombre %d de %d; salta con otras palabras %d de %d\n",si,tot,mal,neg); }
