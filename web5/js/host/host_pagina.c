/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Test of the page scripts (js/pagina.c) on the Lenovo: js_pagina.exe FILE.html prints the page as the
 * browser would get it back from the engine, then the counts. Same mini libc as in SYSTEM AI. */
#include <stddef.h>
#include <stdint.h>
#include "../pagina.h"
#define WINAPI __attribute__((stdcall))
__declspec(dllimport) void *WINAPI GetStdHandle(unsigned long);
__declspec(dllimport) int WINAPI WriteFile(void *,const void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) void WINAPI GetSystemTimeAsFileTime(uint64_t *);
__declspec(dllimport) void WINAPI ExitProcess(unsigned);
__declspec(dllimport) void *WINAPI CreateFileA(const char *,unsigned long,unsigned long,void *,unsigned long,unsigned long,void *);
__declspec(dllimport) int WINAPI ReadFile(void *,void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) char *WINAPI GetCommandLineA(void);
static void say(const void *s,size_t n){unsigned long w;WriteFile(GetStdHandle((unsigned long)-11),s,(unsigned long)n,&w,0);}
static void says(const char *s){size_t n=0;while(s[n])n++;say(s,n);}
static void sayn(unsigned long long v){char t[24];int n=0;do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)say(&t[--n],1);}
static long long now(void){uint64_t t;GetSystemTimeAsFileTime(&t);return (long long)(t/10000-11644473600000ull);}
static uint8_t heap[32u<<20];
static unsigned char html[8u<<20];
void entry(void){
 const char *c=GetCommandLineA();int q=0;while(*c&&(q||*c!=' ')){if(*c=='"')q=!q;c++;}while(*c==' ')c++;
 char name[260];int n=0;while(*c&&*c!=' '&&n<259)name[n++]=*c++;name[n]=0;
 void *h=CreateFileA(name,0x80000000ul,1,0,3,0,0);if(h==(void *)-1){says("Uso: js_pagina ARCHIVO.html\n");ExitProcess(1);}
 unsigned long got=0;ReadFile(h,html,sizeof(html)/2,&got,0);
 if(!js_page_init(heap,sizeof(heap),now)){says("No se pudo crear el motor\n");ExitProcess(1);}
 long long t0=now();unsigned len=js_page_core(html,(unsigned)got,sizeof(html),3000);long long ms=now()-t0;
 say(html,len);says("\n---\nscripts ");sayn(js_page_scripts());says(", con error ");sayn(js_page_errors());says(", sin ejecutar ");sayn(js_page_skipped());
 says(", ");sayn(got);says(" -> ");sayn(len);says(" bytes, ");sayn((unsigned long long)ms);says(" ms\n");
 ExitProcess(0);
}
