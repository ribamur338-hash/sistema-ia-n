/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Windows test host for the engine: runs a prompt greedily and reports speed.
 * Usage: motor modelo.gguf "texto" [tokens] [hilos] [contexto] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include "motor.h"
static void *pal_alloc(u64 bytes){return calloc(1,bytes);}
static u32 g_threads;static void (*g_fn)(void *,u32,u32);static void *g_arg;static volatile LONG g_gen,g_left;
/* Workers spin between jobs, as they will on the free cores of the real system. */
static DWORD WINAPI worker(LPVOID p){u32 i=(u32)(uintptr_t)p;LONG seen=0;for(;;){while(g_gen==seen)_mm_pause();seen=g_gen;g_fn(g_arg,i,g_threads);InterlockedDecrement(&g_left);}return 0;}
static void pal_parallel(void (*fn)(void *,u32,u32),void *arg){g_fn=fn;g_arg=arg;g_left=(LONG)g_threads-1;InterlockedIncrement(&g_gen);fn(arg,0,g_threads);while(g_left)_mm_pause();}
int main(int c,char **v){
 if(c<3)return 2;u32 want=c>3?(u32)atoi(v[3]):32;g_threads=c>4?(u32)atoi(v[4]):4;u32 ctx=c>5?(u32)atoi(v[5]):1024;
 for(u32 i=1;i<g_threads;i++)CreateThread(0,0,worker,(LPVOID)(uintptr_t)i,0,0);
 HANDLE f=CreateFileA(v[1],GENERIC_READ,FILE_SHARE_READ,0,OPEN_EXISTING,0,0);if(f==INVALID_HANDLE_VALUE){puts("no abre");return 3;}LARGE_INTEGER sz;GetFileSizeEx(f,&sz);HANDLE mp=CreateFileMappingA(f,0,PAGE_READONLY,0,0,0);const u8 *d=MapViewOfFile(mp,FILE_MAP_READ,0,0,0);
 static struct Model m;const char *err;LARGE_INTEGER fr,t0,t1,t2;QueryPerformanceFrequency(&fr);QueryPerformanceCounter(&t0);
 if(!model_load(&m,d,(u64)sz.QuadPart,ctx,g_threads,&err)){printf("error: %s\n",err);return 4;}
 QueryPerformanceCounter(&t1);printf("capas=%u embd=%u ff=%u cabezas=%u/%u dim=%u vocab=%u merges=%u carga=%.2fs\n",m.layers,m.embd,m.ff,m.heads,m.heads_kv,m.dim,m.v.count,m.v.merges,(double)(t1.QuadPart-t0.QuadPart)/fr.QuadPart);
 /* "@archivo" reads the prompt as UTF-8 bytes; console arguments would arrive in the local code page. */
 static char ptext[65536];const char *prompt=v[2];if(v[2][0]=='@'){FILE *pf=fopen(v[2]+1,"rb");if(!pf){puts("no abre prompt");return 6;}size_t pn=fread(ptext,1,65535,pf);fclose(pf);ptext[pn]=0;prompt=ptext;}
 m.no_q8=getenv("NOQ8")!=0;
 static u32 toks[8192];u32 n=tokenize(&m.v,prompt,strlen(prompt),toks,8192);printf("tokens:");for(u32 i=0;i<n;i++)printf(" %u",toks[i]);printf("\n");
 /* LOTES=1 reads the prompt as IA.MOD does on the HP: forward_batch, NB tokens at a time. */
 int lotes=getenv("LOTES")!=0;QueryPerformanceCounter(&t0);
 if(lotes){for(u32 i=0;i<n;){u32 k=n-i>NB?NB:n-i;if(!forward_batch(&m,toks+i,k,i+k==n)){puts("contexto lleno");return 5;}i+=k;}}
 else for(u32 i=0;i<n;i++)if(!forward(&m,toks[i],i+1==n)){puts("contexto lleno");return 5;}QueryPerformanceCounter(&t1);
 printf("prompt: %u tokens, %.2f t/s\n",n,n/((double)(t1.QuadPart-t0.QuadPart)/fr.QuadPart));
 printf("salida ids:");char o[256];static char text[65536];u32 tl=0;u32 g=0;for(;g<want;g++){u32 t=pick_greedy(&m);if(getenv("TOP")){float a=-1e30,b=-1e30,c3=-1e30;u32 ia=0,ib=0,ic=0;for(u32 q=0;q<m.v.count;q++){float l=m.logits[q];if(l>a){c3=b;ic=ib;b=a;ib=ia;a=l;ia=q;}else if(l>b){c3=b;ic=ib;b=l;ib=q;}else if(l>c3){c3=l;ic=q;}}char s1[64],s2[64],s3[64];s1[detoken(&m.v,ia,s1,60,1)]=0;s2[detoken(&m.v,ib,s2,60,1)]=0;s3[detoken(&m.v,ic,s3,60,1)]=0;fprintf(stderr,"%2u [%s]=%.3f [%s]=%.3f [%s]=%.3f\n",g,s1,a,s2,b,s3,c3);}printf(" %u",t);if(t==m.v.eos)break;u32 k=detoken(&m.v,t,o,256,1);memcpy(text+tl,o,k);tl+=k;if(!forward(&m,t,1))break;}
 QueryPerformanceCounter(&t2);text[tl]=0;printf("\ngeneracion: %u tokens, %.2f t/s\n--- TEXTO ---\n",g,g/((double)(t2.QuadPart-t1.QuadPart)/fr.QuadPart));DWORD w;SetConsoleOutputCP(65001);WriteFile(GetStdHandle(STD_OUTPUT_HANDLE),text,tl,&w,0);puts("");return 0;
}
