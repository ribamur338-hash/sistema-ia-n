/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Test of the JavaScript engine on the Lenovo (Windows), with the same mini libc as in SYSTEM AI: no C
 * library at all, only Windows to print and to read the clock. js_host.exe FILE.js runs a file;
 * without arguments, the built-in tests. */
#include <stddef.h>
#include <stdint.h>
#include "../motor.h"
#define WINAPI __attribute__((stdcall))
__declspec(dllimport) void *WINAPI GetStdHandle(unsigned long);
__declspec(dllimport) int WINAPI WriteFile(void *,const void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) void WINAPI GetSystemTimeAsFileTime(uint64_t *);
__declspec(dllimport) void WINAPI ExitProcess(unsigned);
__declspec(dllimport) void *WINAPI CreateFileA(const char *,unsigned long,unsigned long,void *,unsigned long,unsigned long,void *);
__declspec(dllimport) int WINAPI ReadFile(void *,void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) char *WINAPI GetCommandLineA(void);
static void say(const char *s,size_t n){unsigned long w;WriteFile(GetStdHandle((unsigned long)-11),s,(unsigned long)n,&w,0);}
static void says(const char *s){size_t n=0;while(s[n])n++;say(s,n);}
static long long now(void){uint64_t t;GetSystemTimeAsFileTime(&t);return (long long)(t/10000-11644473600000ull);}
static uint8_t arena[64u<<20];
static char out[1<<16],src[1<<20];
static const char *TESTS[]={
 "console.log('hola desde JavaScript', 1+2, 2**10, 0.1+0.2)",
 "console.log([3,1,2].sort().join(','), JSON.stringify({a:[1,{b:'x'}]}))",
 "class P{constructor(n){this.n=n} get doble(){return this.n*2}} console.log(new P(21).doble)",
 "const f=(...a)=>a.map(x=>x*x); console.log(f(1,2,3), `plantilla ${'ok'}`)",
 "console.log(Math.sin(Math.PI/2), Math.sqrt(2), Math.pow(2,0.5), Math.exp(1), Math.log(10), Math.atan2(1,1)*4)",
 "console.log((1234.5678).toFixed(2), (255).toString(16), parseFloat('3.25e2'), Number.MAX_SAFE_INTEGER)",
 "console.log('a-b-c'.split('-'), /(\\d+)-(\\d+)/.exec('tel 12-34')[2], 'ñandú'.toUpperCase())",
 "let d=new Date(Date.UTC(2026,10,11,12,0,0)); console.log(d.toISOString(), d.getHours(), d.getTimezoneOffset())",
 "async function g(){return 7} g().then(v=>console.log('promesa', v))",
 "console.log(10n**20n, [...new Set([1,1,2])], new Map([[1,'u']]).get(1))",
 "let s=0; for(let i=0;i<1e6;i++) s+=i; console.log('bucle', s)",
 "noExiste()",
 "for(;;){}",
};
void entry(void){
 if(!js_motor_init(arena,sizeof(arena),now)){says("No se pudo crear el motor\n");ExitProcess(1);}
 /* An argument: the file to run. */
 const char *c=GetCommandLineA();int q=0;while(*c&&(q||*c!=' ')){if(*c=='"')q=!q;c++;}while(*c==' ')c++;
 if(*c){char name[260];int n=0;while(*c&&*c!=' '&&n<259)name[n++]=*c++;name[n]=0;
  void *h=CreateFileA(name,0x80000000ul,1,0,3,0,0);unsigned long got=0;if(h==(void *)-1){says("No existe el archivo\n");ExitProcess(1);}
  ReadFile(h,src,sizeof(src)-1,&got,0);src[got]=0;long long t0=now();int ok=js_motor_run(src,got,out,sizeof(out),5000);
  says(out);says(ok?"[bien":"[error");char m[64];int k=0;long long ms=now()-t0;char t[24];int tn=0;do{t[tn++]=(char)('0'+ms%10);ms/=10;}while(ms);m[k++]=' ';while(tn)m[k++]=t[--tn];m[k++]=' ';m[k++]='m';m[k++]='s';m[k++]=']';m[k++]='\n';say(m,(size_t)k);ExitProcess(ok?0:1);}
 int fails=0;
 for(unsigned i=0;i<sizeof(TESTS)/sizeof(TESTS[0]);i++){
  const char *t=TESTS[i];size_t n=0;while(t[n])n++;says("> ");says(t);says("\n");
  int ok=js_motor_run(t,n,out,sizeof(out),2000);says(out);if(!ok)fails++;
 }
 char m[48];int k=0;const char *a="Pruebas con error (2 esperadas): ";while(*a)m[k++]=*a++;m[k++]=(char)('0'+fails);m[k++]='\n';say(m,(size_t)k);
 ExitProcess(0);
}
