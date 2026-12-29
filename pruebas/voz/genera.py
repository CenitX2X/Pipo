import ctypes as C, espeakng_loader as E, numpy as np, random, os
L=C.CDLL(E.get_library_path()); CB=C.CFUNCTYPE(C.c_int,C.POINTER(C.c_short),C.c_int,C.c_void_p); buf=[]
@CB
def cb(w,n,e):
    if w and n>0: buf.append(np.ctypeslib.as_array(w,(n,)).copy())
    return 0
sr=L.espeak_Initialize(2,500,E.get_data_path().encode(),0); L.espeak_SetSynthCallback(cb)
def di(t,voz,tono,vel,rango=60):
    buf.clear(); L.espeak_SetVoiceByName(voz.encode()); 
    for p,v in((1,vel),(3,tono),(4,rango)): L.espeak_SetParameter(p,v,0)
    b=t.encode(); L.espeak_Synth(b,len(b)+1,0,1,0,1,None,None); L.espeak_Synchronize()
    x=np.concatenate(buf).astype(float) if buf else np.zeros(10)
    n=int(len(x)*16000/sr); return np.interp(np.arange(n)*sr/16000,np.arange(len(x)),x)
rng=np.random.default_rng(3); random.seed(3)
def esc(x,snr,g):
    s=np.concatenate([np.zeros(9600),x*g*3200/p0(x),np.zeros(9600)]); r=np.convolve(rng.standard_normal(len(s)),[.5,.3,.2],'same')
    return np.clip(s+r/np.std(r)*RUIDO,-32000,32000).astype('<i2')
import sys
RUIDO=float(sys.argv[1]) if len(sys.argv)>1 else 120
p0=lambda x:np.sqrt(np.mean(x**2))+1
Q={'nina':('es+f5',88),'madre':('es+f2',62),'padre':('es+m3',38),'primo':('es-419+f4',95),'abuela':('es+f3',48)}
def lote(nom,txts,quien,k,snr=(14,30)):
    o=[]
    for t in txts:
        for q in quien:
            for i in range(k):
                v,to=Q[q]; o.append((nom,t,q,esc(di(t,v,min(99,max(5,to+random.randint(-9,9))),random.randint(95,160),random.randint(30,90)),random.uniform(*snr),random.uniform(.5,1.2))))
    return o
T=lote('E1',['Pipo'],['nina'],5)+lote('E1',['¡Pipo!'],['madre','padre'],2)
T+=lote('E0',['papá','mamá','pelota','agua','pito'],['nina'],1)+lote('E0',['Luna, ven','perro'],['madre','padre'],1)
T+=lote('S1',['Pipo','¡Pipo!','Pipo, ven','Hola Pipo'],['nina','madre','padre'],6)+lote('SX',['Pipo','¡Pipo!'],['primo','abuela'],8)
T+=lote('N',['papá','mamá','pelota','agua','perro','pupa','pipí','pie','tito','quiero más','mira','no','sí','galleta','dame eso','a dormir','leche','vamos al parque','Pepa','globo','tomate','Hola','ven aquí','pollo','pico','niño'],['nina','madre','padre'],3)
with open('voz/lista.txt','w') as f:
    for i,(n,t,q,x) in enumerate(T): x.tofile(f'voz/{i}.raw'); f.write(f'{i}\t{n}\t{q}\t{t}\n')
print(len(T),sr)
