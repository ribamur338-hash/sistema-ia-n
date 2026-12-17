/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Windows test of speculative writing (2026-12-13, user: "podemos mejorar su velocidad?" -> la IA y coder):
 * the same prompt written greedily by the big model alone, then with a small draft model of the same family that
 * proposes K tokens checked by the big one in one batch (forward_batch_ids). Both texts must be the same; prints
 * the speed of each and how many drafted tokens were kept.
 * Usage: spec grande.gguf borrador.gguf @prompt.txt [tokens] [K] [hilos] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "../../nucleo2/modulos/ia/motor.h"
static void *pal_alloc(u64 bytes){return calloc(1,bytes);}
static u32 g_threads;static void (*g_fn)(void *,u32,u32);static void *g_arg;static volatile LONG g_gen,g_left;
static DWORD WINAPI worker(LPVOID p){u32 i=(u32)(uintptr_t)p;LONG seen=0;for(;;){while(g_gen==seen)_mm_pause();seen=g_gen;g_fn(g_arg,i,g_threads);InterlockedDecrement(&g_left);}return 0;}
static void pal_parallel(void (*fn)(void *,u32,u32),void *arg){g_fn=fn;g_arg=arg;g_left=(LONG)g_threads-1;InterlockedIncrement(&g_gen);fn(arg,0,g_threads);while(g_left)_mm_pause();}
static const u8 *map(const char *p,u64 *n){HANDLE f=CreateFileA(p,GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE)return 0;LARGE_INTEGER sz;GetFileSizeEx(f,&sz);*n=(u64)sz.QuadPart;HANDLE mp=CreateFileMappingA(f,0,PAGE_READONLY,0,0,0);return MapViewOfFile(mp,FILE_MAP_READ,0,0,0);}
static double now(void){LARGE_INTEGER f,t;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t);return (double)t.QuadPart/f.QuadPart;}
static int feed(struct Model *m,const u32 *t,u32 n){m->pos=0;for(u32 i=0;i<n;){u32 k=n-i>NB?NB:n-i;if(!forward_batch(m,t+i,k,i+k==n))return 0;i+=k;}return 1;}
int main(int c,char **v){
 if(c<4)return 2;u32 want=c>4?(u32)atoi(v[4]):200,K=c>5?(u32)atoi(v[5]):5;g_threads=c>6?(u32)atoi(v[6]):4;if(K+1>SPEC_MAX)K=SPEC_MAX-1;
 for(u32 i=1;i<g_threads;i++)CreateThread(0,0,worker,(LPVOID)(uintptr_t)i,0,0);
 static struct Model T,D;const char *err;u64 n1,n2;const u8 *f1=map(v[1],&n1),*f2=map(v[2],&n2);if(!f1||!f2){puts("no abre");return 3;}
 if(!model_load(&T,f1,n1,2048,g_threads,&err)){printf("grande: %s\n",err);return 4;}
 if(!model_load(&D,f2,n2,2048,g_threads,&err)){printf("borrador: %s\n",err);return 4;}
 if(T.v.count!=D.v.count)printf("aviso: vocabularios de %u y %u\n",T.v.count,D.v.count);
 static char pt[65536];FILE *pf=fopen(v[3]+(v[3][0]=='@'),"rb");if(!pf){puts("no abre prompt");return 6;}size_t pn=fread(pt,1,65535,pf);fclose(pf);pt[pn]=0;
 static u32 p[8192];u32 n=tokenize(&T.v,pt,strlen(pt),p,8192);printf("prompt %u tokens, K=%u, hilos %u\n",n,K,g_threads);
 /* 1. The big model alone. */
 static u32 a[4096];u32 an=0;feed(&T,p,n);double t0=now();
 for(;an<want;){u32 t=pick_greedy(&T);a[an++]=t;if(t==T.v.eos||!forward(&T,t,1))break;}
 double ta=now()-t0;printf("solo:      %u tokens, %.2f t/s\n",an,an/ta);
 /* 2. With the draft. */
 static u32 b[4096];u32 bn=0,rounds=0,kept=0;double td=0,tv=0,tq;feed(&T,p,n);feed(&D,p,n);t0=now();
 u32 t=pick_greedy(&T);b[bn++]=t;
 while(bn<want&&t!=T.v.eos){
  u32 base=T.pos;u32 seq[SPEC_MAX],ids[SPEC_MAX];seq[0]=t;
  /* the draft proposes K after t */
  tq=now();u32 dt=t;for(u32 i=0;i<K;i++){if(!forward(&D,dt,1))goto end;dt=pick_greedy(&D);seq[i+1]=dt;}
  td+=now()-tq;tq=now();if(!forward_batch_ids(&T,seq,K+1,1,ids))break;rounds++;tv+=now()-tq;
  u32 j=0;while(j<K&&seq[j+1]==ids[j])j++;kept+=j;
  for(u32 i=1;i<=j&&bn<want;i++){b[bn++]=seq[i];if(seq[i]==T.v.eos)goto end;}
  t=ids[j];if(bn<want)b[bn++]=t;
  T.pos=base+1+j;   /* the cache past the kept ones is written again later */
  if(j==K){if(!forward(&D,seq[K],0))break;}else D.pos=base+1+j;
 }
end:;
 double tb=now()-t0;printf("borrador:  %u tokens, %.2f t/s (%.2fx), %u rondas, aceptadas %.1f de %u por ronda\n",bn,bn/tb,(bn/tb)/(an/ta),rounds,rounds?(double)kept/rounds:0,K);
 if(rounds)printf("por ronda: borrador %.3f s (%u palabras), comprobar %u de una vez %.3f s; una palabra sola del grande %.3f s\n",td/rounds,K,K+1,tv/rounds,ta/an);
 u32 same=an==bn;for(u32 i=0;same&&i<an;i++)same=a[i]==b[i];
 if(!same){u32 i=0;while(i<an&&i<bn&&a[i]==b[i])i++;printf("DISTINTO desde el token %u\n",i);}else puts("texto IDENTICO");
 if(getenv("VER")){char o[256];SetConsoleOutputCP(65001);for(u32 i=0;i<an;i++){u32 k=detoken(&T.v,a[i],o,255,0);fwrite(o,1,k,stdout);}puts("");}
 return 0;
}
