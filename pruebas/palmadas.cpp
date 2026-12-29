#include <cstdio>
#include <vector>
#include <cstdlib>
#include <string>
#include "cabeza_robot/palmas.h"
int main(){ srand(5); auto R=[]{return (rand()%20001)/10000.f-1;}; int bien=0,n=0,irr=0,dos=0; float err=0;
 for(int k=0;k<200;k++){ float per=.28f+.55f*(rand()%100)/100, amp=1500+rand()%12000, rt=.02f+.05f*(rand()%100)/100, piso=20+rand()%80; for(int modo=0;modo<3;modo++){ std::vector<int16_t> s(16000*5); float lp=0; std::vector<float> on; float a=1.5f; int N=modo==2?2:3; for(int i=0;i<N;i++){on.push_back(a); a+=modo==1?(i?per*2.1f:per):per*(1+.08f*R());}
   for(size_t i=0;i<s.size();i++){ float t=i/16000.f,v=piso*R(); for(float o:on)if(t>o)v+=amp*expf(-(t-o)/rt*(t-o<.01f?1:1))*R(); lp+=(v-lp)*.7f; s[i]=lp>32000?32000:lp<-32000?-32000:lp; }
   palmas::Palmas P; float r=0; for(size_t i=0;i+256<=s.size();i+=256){float q=P.oye(&s[i],256); if(q>0)r=q;} if(modo==0){n++;bien+=r>0; if(r>0)err+=fabsf(r-per)/per;} if(modo==1)irr+=r>0; if(modo==2)dos+=r>0; } }
 int voces=0,tot=0; FILE*f=fopen("voz/lista.txt","r"); char l[200]; palmas::Palmas P; while(fgets(l,200,f)){ int i=atoi(l); char p[40]; sprintf(p,"voz/%d.raw",i); FILE*g=fopen(p,"rb"); if(!g)continue; std::vector<int16_t> s(80000); s.resize(fread(s.data(),2,80000,g)); fclose(g); bool y=false; for(size_t j=0;j+256<=s.size();j+=256)y|=P.oye(&s[j],256)>0; voces+=y; tot++; }
 printf("tres palmadas: %d de %d, error de ritmo %.1f%%; a destiempo %d de 200; solo dos %d de 200; voces que confunde %d de %d\n",bien,n,100*err/bien,irr,dos,voces,tot); }
