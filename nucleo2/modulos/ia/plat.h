/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* IA.MOD on nucleo2: what the old kernel gave the AI (web5/ia), through the link table and the services.
 * The engine (motor.h) and the AI's own logic are the old ones; only these doors changed:
 *  - memory: one block asked of the kernel once (the arena), above the old fixed address;
 *  - the console: K->putc, only for orders typed at the console (never over a window or Inicio);
 *  - keys: the raw PS/2 set-1 bytes of "teclas.scan", as the old ring at 0x61100; the mouse: "raton";
 *  - the screen: the boot info's 32-bit framebuffer; the 8x16 font at 0xB000, as before;
 *  - the disk: DISCO.MOD ("disco") through a buffer below 4 GiB (its DMA does not reach higher);
 *  - the network: the browser's engine (pack entry MOTOR, js/red: HTTP, TLS, redirects), loaded here as
 *    NAV.MOD loads it, over the "red" service;
 *  - the clock: the kernel's milliseconds, read as the old 100 Hz count.
 * While the engine computes, interrupts stay off (the kernel does not keep the vector registers' upper
 * halves); LET_IN opens them for a moment, which is also when the clock, the USB and the network move. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/kapi.h"
#include "../../include/cpu.h"
#include "../../include/raton.h"
#include "../../include/teclas.h"
#include "../../include/disco.h"
#include "../../include/red.h"
#include "../../include/tarjeta.h"
#include "../../include/ia.h"
typedef signed char int8_t; typedef short int16_t; typedef int int32_t; typedef long long int64_t;

static const struct Kapi *K;
/* ---- The arena: the AI's state, the cores' stacks and its heap (layout of the old IA_VA) ---- */
static u64 ia_arena;
#define IA_VA ia_arena
#define IA_SMP_VA (IA_VA+0x100000ull)
#define IA_STATUS_VA (IA_VA+0x101000ull)
#define IA_STACK_TOP (IA_VA+0x200000ull)
#define IA_HEAP (IA_VA+0x200000ull)
#define IA_MAGIC 0x31414941534953ull /* "SISAIA1" */
#define IA_STATUS_MAGIC 0x3154415453414941ull /* "AIASTAT1" */
struct IaHead {u64 magic,arena_bytes;};
struct IaStatus {u64 magic,tsc_hz,arena_bytes,used_bytes,file_bytes,busy[16];u32 threads,loaded;char model[48];};
#define IA_CONFIG "ia.cfg"
#define IA_DEFAULT_MODEL "qwen3-4b.gguf"
/* ---- Disk buffer: below 4 GiB, where DISCO.MOD's transfers reach ---- */
static u8 *ia_buf;
#define BUF ia_buf
#define BUF_BYTES 0x400000u
/* ---- Console ---- */
static int put_allowed(void);
static void put(u32 c){if(put_allowed())K->putc((int)c);}
static void text(const char *s){while(*s)put((u8)*s++);}
static void num(u64 v){char b[24];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)put((u8)b[--n]);}
static void size(u64 bytes){if(bytes>=1ull<<30){num(bytes>>30);text(" GiB");}else if(bytes>=1ull<<20){num(bytes>>20);text(" MiB");}else{num(bytes);text(" B");}}
static void zero(void *p,u64 n){u8 *d=p;__asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(0):"memory");}
static void move(void *p,const void *q,u64 n){u8 *d=p;const u8 *s=q;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");}
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int word(const char **p,const char *w){const char *s=*p;while(*w)if(*s++!=*w++)return 0;if(*s&&*s!=' ')return 0;while(*s==' ')s++;*p=s;return 1;}
/* ---- PCI configuration space ---- */
static u32 cfg(u32 bdf,u32 off){__asm__ volatile("outl %0,%1"::"a"(0x80000000u|(bdf<<8)|off),"d"((u16)0xcf8));u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"((u16)0xcfc));return v;}
/* ---- The clock: the old count went 100 times a second ---- */
#define CLOCK (K->ticks()/10)
/* Interrupt handlers may use vector registers: nothing of ours lives in them across this. */
/* Closed again only if they were closed (2026-11-21: the practice in its own task runs with them open, and the
 * kernel's task switch keeps every register). */
#define LET_IN(...) do{u64 let_f_;__asm__ volatile("pushfq\npopq %0":"=r"(let_f_));__asm__ volatile("sti":::"memory");__VA_ARGS__;if(!(let_f_&0x200))__asm__ volatile("cli":::"memory","xmm0","xmm1","xmm2","xmm3","xmm4","xmm5","xmm6","xmm7","xmm8","xmm9","xmm10","xmm11","xmm12","xmm13","xmm14","xmm15");}while(0)
/* ---- Keys: raw set-1 bytes, the AI's own read position ---- */
static volatile struct Teclas *SCAN;
static u32 scan_tail;
static int scan_next(void){if(!SCAN||scan_tail==(SCAN->head&63))return -1;u8 c=SCAN->ring[scan_tail];scan_tail=(scan_tail+1)&63;return c;}
static void scan_drop(void){if(SCAN)scan_tail=SCAN->head&63;}
/* What the console's own queue got meanwhile (the same presses) goes, so nothing typed here reaches it. */
static void keys_forget(void){scan_drop();while(K->trykey()>=0){}}
/* ---- Mouse ---- */
static volatile struct Raton *MOUSE;
/* ---- The screen, as the old frame described it (32-bit xRGB) ---- */
struct Vid {u32 width,height,pitch,bpp,rp,gp,bp,rs,gs,bs;u64 virt;};
static struct Vid VV;
#define V (&VV)
/* ---- The data disk, through DISCO.MOD ---- */
struct Disk {u64 sectors;};
static struct Disco *DS;
static struct Disco *disco(void){
 struct Disco *d=(struct Disco *)K->find("disco");
 if(!d){LET_IN(K->run("disco",""));d=(struct Disco *)K->find("disco");}
 return d&&d->magic==DISCO_MAGIC?d:0;
}
static int disk_open(struct Disk *d){DS=disco();if(!DS||!DS->abrir())return 0;d->sectors=DS->sectors;return 1;}
static void disk_close(struct Disk *d){(void)d;if(DS)DS->cerrar();}
static int super_ok(struct Disk *d){(void)d;return 1;}
static int dir_load(struct Disk *d){(void)d;return 1;}
#define DIR (DS->dir)
static u32 dir_find(const char *n){for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used&&same(DIR[i].name,n))return i;return MAX_FILES;}
/* Reads only: writes are whole files (file_put). data is BUF or below 4 GiB. */
static int blk(struct Disk *d,void *data,u64 lba,u32 count,u32 write){(void)d;if(write)return 0;return DS->leer(lba,data,count);}
/* A whole file: a new copy, then its directory entry (DISCO.MOD), from BUF. */
static int file_put(struct Disk *d,const char *name,const u8 *data,u64 bytes){(void)d;if(bytes>BUF_BYTES)return 0;if(data!=BUF)move(BUF,data,bytes);return DS->escribir(name,BUF,bytes);}
/* ---- Code page 437 (the screen font and the keyboard) from UTF-8 ---- */
static u32 to437(const char *t,u32 n,char *o,u32 cap){
 static const char from[]="\xe1\xe9\xed\xf3\xfa\xf1\xd1\xfc\xdc\xe7\xc7\xc9\xbf\xa1\xaa\xba\xe0\xe8\xe2\xea\xf4";
 static const char to[]="\xa0\x82\xa1\xa2\xa3\xa4\xa5\x81\x9a\x87\x80\x90\xa8\xad\xa6\xa7\x85\x8a\x83\x88\x93";
 static const char plain[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
 u32 k=0;for(u32 i=0;i<n&&t[i]&&k+1<cap;){u8 c=(u8)t[i];u32 cp=c,len=1;
  if(c>=0xc0&&c<0xe0&&i+1<n){cp=((c&31u)<<6)|((u8)t[i+1]&63u);len=2;}else if(c>=0xe0&&c<0xf0){cp='?';len=3;}else if(c>=0xf0){cp='?';len=4;}
  i+=len;char ch='?';if(cp<0x80)ch=(char)cp;else{for(u32 j=0;from[j];j++)if((u8)from[j]==cp){ch=to[j];break;}if(ch=='?'&&cp>=0xc0&&cp<=0xff)ch=plain[cp-0xc0];}
  o[k++]=ch;}
 o[k]=0;return k;
}
