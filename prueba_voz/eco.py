# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# the real listen() of acceso.c, on the Lenovo: the system's voice (a recorded sentence) comes back through a simulated room;
# a person ("para", another voice level) speaks over it, or nobody does.
import sys,subprocess,re
from pathlib import Path
S=Path(sys.argv[1]);CL=sys.argv[2]
a=Path('modulos/acceso/acceso.c').read_bytes().decode('utf-8').replace('\r','')
g=lambda x,y:a[a.index(x):a.index(y,a.index(x))]
rms=g('static u32 rms(','static void transcribe(')
lis=g("/* The microphone's sound and, beside it",'static void oir_archivo(const char *name);\nstatic int libre')
if '/* ----' in lis: pass
src='''#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned u32;typedef unsigned long long u64;
#define SR 16000
#define PIECE 320
#define MAXS (15*SR)
#define M_NADA 0
#define LO_PAUSA 1
static float speech[MAXS+PIECE*2],*sp0;static short buf[4000];static u32 sens=3,quiet_ms=800,sigue_luego;static int c_eq(const char*a,const char*b){return !strcmp(a,b);}
static struct{char pedida[24];u32 boton,pulsado,estado,pausa;char error[64];}X;
static u64 now;static u64 ticks(){return now;}static void dormir(u32 m){now+=m;}static u64 findx(const char*n){return 0;}
static struct{u64(*ticks)();void(*dormir)(u32);u64(*find)(const char*);}KK={ticks,dormir,findx},*K=&KK;
static short *V;static int vn;static short *H;static int hn;   /* the system's voice and the person, 16 kHz */
static double gain,habla;static u64 t_play,t_h,t_cut=~0ull;static double noise=60;
static u64 rd;static int lat=30;   /* ms of delay between the speaker and the mic's sample */
static double voz_at(long s){long p=s-(long)t_play*16;if(p<0||p>=vn||(u64)s/16>=t_cut)return 0;return V[p];}
static u32 oir2(short*o,short*l,u32 m){u64 w=now*16;u32 n=0;while(rd<w&&n<m){long s=(long)rd;double e=0;static const int d[]={0,37,121,283,560,1100,1900};static const double c[]={.6,.35,.3,.22,.15,.1,.05};
 for(int i=0;i<7;i++)e+=c[i]*voz_at(s-lat*16-d[i]);e=e>6000?6000+(e-6000)*.6:e<-6000?-6000+(e+6000)*.6:e;double x=e*gain+((rand()&1023)-512)/512.0*noise;long q=s-(long)t_h*16;if(t_h&&q>=0&&q<hn)x+=H[q]*habla;
 o[n]=x>32767?32767:x<-32767?-32767:(short)x;if(l)l[n]=(short)voz_at(s);n++;rd++;}return n;}
static u32 oir(short*o,u32 m){return oir2(o,0,m);}static int escuchar(int on){return 1;}
static struct{u32 version,vol_mic;int(*escuchar)(int);u32(*oir)(short*,u32);u32(*oir2)(short*,short*,u32);char error[4];}AA={4,50,escuchar,oir,oir2},*AU=&AA;
static int talking(){return now>=t_play&&now<t_play+vn/16&&now<t_cut;}static void gestor(){}static void copy(char*a,u32 n,const char*b){}static void x_frase(const char*f){}static void s_frase(const char*f,const char*g){}
static void e9(const char*s){if(strstr(s,"[acc"))printf("  %llu ms %s",now,s);else printf("%s",s);}static void e9n(u64 v){printf("%llu",v);}
struct Libro{u32 leyendo;};static struct Libro*libro(){return 0;}static void libro_haz(int o){}static void corta(){if(talking()){t_cut=now;}}
#define VOZ_MAGIC 1
struct Voz{u32 magic;int(*hablando)();void(*callar)();};
static u32 rms(const short *s, u32 n);
static int s_ia_puesta(void){return getenv("IA")!=0;}static void s_di(const char*t){}static u64 hablo;static u32 encima;
#define LLAMAME ""
static const char*OUT;static void transcribe(u32 n){printf("  %llu ms -> frase de %u ms\\n",now,n/16);FILE*f=fopen(OUT,"wb");u32 r=SR,b=n*2,x;fwrite("RIFF",4,1,f);x=36+b;fwrite(&x,4,1,f);fwrite("WAVEfmt ",8,1,f);x=16;fwrite(&x,4,1,f);u16 h[2]={1,1};fwrite(h,4,1,f);fwrite(&r,4,1,f);x=r*2;fwrite(&x,4,1,f);u16 q[2]={2,16};fwrite(q,4,1,f);fwrite("data",4,1,f);fwrite(&b,4,1,f);for(u32 i=0;i<n;i++){short s=(short)(speech[i]*32767);fwrite(&s,2,1,f);}fclose(f);}
'''+rms+lis.replace('for (;;) {\n','for (;;) { if(now>32000){printf("  fin: eco %u\\n",eco);return;}\n',1)+'''
static short*wav(const char*p,int*n){FILE*f=fopen(p,"rb");static u8 b[4000000];int z=(int)fread(b,1,sizeof b,f);fclose(f);int ch=1,rate=16000;for(int a=12;a+8<=z;){u32 id=*(u32*)(b+a),m=*(u32*)(b+a+4);if(id==0x20746d66){ch=*(u16*)(b+a+10);rate=*(int*)(b+a+12);}else if(id==0x61746164){short*d=(short*)(b+a+8);long l=m/2/ch;*n=(int)((double)l*16000/rate);short*o=malloc(*n*2+2);for(int i=0;i<*n;i++)o[i]=d[(long)((double)i*rate/16000)*ch];return o;}a+=8+m+(m&1);}return 0;}
int main(int c,char**v){V=wav(v[1],&vn);H=wav(v[2],&hn);gain=atof(v[3]);habla=atof(v[4]);t_play=1000;t_h=atoi(v[5]);noise=atof(v[6]);OUT=v[7];loudspk=malloc(8000);eh=calloc(TAPS,4);ex=calloc(TAPS,16);eon=1;listen();return 0;}
'''
(S/'eco.c').write_text(src,'utf-8')
r=subprocess.run([CL,'-w','-O2','-mavx2','-mfma','-o',S/'eco.exe',S/'eco.c'],capture_output=True,text=True)
if r.returncode: print(r.stderr[:3000]);sys.exit(1)
W='../voz/salida_frases/'
import os
for ix,(nm,gain,h,at,no) in enumerate([('nadie habla, eco normal',.3,.0,0,60),('nadie habla, eco fuerte',1.0,.0,0,60),('nadie habla, eco debil y ruido',.08,.0,0,200),('persona encima, eco normal',.3,.9,9000,60),('persona encima, eco fuerte',.8,1.2,9000,60),('persona floja, eco normal',.3,.4,9000,60),('persona encima al empezar',.3,.9,2500,60),('persona tras el saludo',.3,.5,20000,60),('persona y ruido',.3,.9,9000,200)]):
    print('==',nm);o=subprocess.run([str(S/'eco.exe'),W+(sys.argv[4] if len(sys.argv)>4 else 'bienvenida2')+'.wav',sys.argv[3],str(gain),str(h),str(at),str(no),str(S/f'eco_out{ix}.wav')],capture_output=True,text=True,timeout=30,env={**os.environ,'PATH':str(Path(CL).parent)+';'+os.environ['PATH']});print(o.stdout[-700:])
