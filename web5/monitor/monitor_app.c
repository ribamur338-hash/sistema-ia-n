/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* MONITOR.APP: the CPU and RAM window, at CPL3. Once a second the kernel wakes it; it reads the
 * page MONDAT.BIN filled (call 20, 2048 bytes) and publishes 16 lines of text (call 21), which
 * the kernel draws. Bars use the screen font's block characters. It reads and draws, nothing else. */
#include <stdint.h>
#include "uso.h"
#include "../frame/include/ipc75.h"
typedef uint8_t u8;typedef uint32_t u32;typedef uint64_t u64;
struct View {u32 version,sequence;char line[16][80];};
_Static_assert(sizeof(struct View)==1288,"call 21 frame");
struct Data {struct Event75 e;u32 at_row,at_col,pad[4];struct Uso u;u8 rest[2048-sizeof(struct Uso)];struct View v;};
#define D ((struct Data *)0x80020000ull)
#define at_row (D->at_row)
#define at_col (D->at_col)
#define FULL 219
#define EMPTY 176
static int64_t ipc(u64 n,u64 p,u64 size){int64_t r;__asm__ volatile("int $0x81":"=a"(r):"a"(n),"D"(p),"S"(size):"memory","cc");return r;}
/* ---- Writing into the 16x80 grid (79 characters and the end mark per line) ---- */
static void go(u32 r,u32 c){at_row=r;at_col=c;}
static void ch(u32 c){if(at_col<79){D->v.line[at_row][at_col++]=(char)c;}}
static void str(const char *s){while(*s)ch((u8)*s++);}
static void pad(u32 col){while(at_col<col&&at_col<79)ch(' ');}
static void num(u64 v){char b[24];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)ch((u8)b[--n]);}
static void num1(u64 v10){num(v10/10);ch(',');num(v10%10);}
/* Right-aligned field of width w ending at column end. */
static void right(u32 end,void (*f)(u64),u64 v){u32 save_r=at_row,start=at_col;f(v);u32 len=at_col-start;char tmp[24];for(u32 i=0;i<len&&i<24;i++)tmp[i]=D->v.line[save_r][start+i];at_col=start;u32 from=end>len?end-len:0;pad(from);for(u32 i=0;i<len&&i<24;i++)ch((u8)tmp[i]);}
static void pct(u64 b){if(b>=1000)num((b+50)/100);else num1((b+5)/10);ch('%');}
static void bytes(u64 b){
 if(b>=1ull<<30)num1(b*10>>30),str(" GiB");else if(b>=1ull<<20)num(b>>20),str(" MiB");else if(b>=1024)num(b>>10),str(" KiB");else if(b)num(b),str(" B");else str("-");
}
static void when(u64 ms){u64 s=ms/1000;if(s>=3600){num(s/3600);ch('h');u64 m=s/60%60;if(m<10)ch('0');num(m);ch('m');}else if(s>=60){num(s/60);ch('m');u64 t=s%60;if(t<10)ch('0');num(t);ch('s');}else{num1(ms/100);ch('s');}}
static void bar(u64 b,u32 w){u32 fill=(u32)((b*w+5000)/10000);if(fill>w)fill=w;for(u32 i=0;i<w;i++)ch(i<fill?FULL:EMPTY);}
static void clear(void){for(u32 r=0;r<16;r++)for(u32 c=0;c<80;c++)D->v.line[r][c]=0;}
/* ---- The page ---- */
static void draw(int ok){
 clear();struct Uso *u=&D->u;
 go(0,0);str("USO DE CPU Y RAM");if(ok){pad(50);str("encendido hace ");when(u->time_us/1000);}
 if(!ok||u->version!=USO_VERSION){go(2,1);str("Sin datos del sistema: falta MONDAT.BIN en el paquete de modulos.");return;}
 go(1,0);str("CPU total ");right(15,pct,u->cpu_bp);ch(' ');bar(u->cpu_bp,30);str("  ");num(u->cores);str(u->cores==1?" nucleo en uso":" nucleos en uso");
 if(u->cores<u->cores_present){str(" de ");num(u->cores_present);}
 /* Cores two per line (four per line with more than four). */
 u32 per=u->cores>4?4:2,w=per==2?20:8;
 for(u32 i=0;i<u->cores&&i<8;i++){go(2+i/per,1+(i%per)*(per==2?38:19));str("N");num(i);ch(' ');right(at_col+5,pct,u->core_bp[i]);ch(' ');bar(u->core_bp[i],w);
  if(per==2&&u->core_ai_bp[i]){str(" IA ");pct(u->core_ai_bp[i]);}}
 if(u->cores==1){go(3,1);str("Los otros nucleos se activan al usar la IA (orden ia).");}
 u64 used=u->ram_used,total=u->ram_total?u->ram_total:1;
 go(4,0);str("RAM ");bytes(used);str(" de ");bytes(u->ram_total);pad(26);bar(used*10000/total,30);ch(' ');pct(used*10000/total);
 go(5,1);str("Libre ");bytes(u->ram_free);if(u->ram_ai_free){str("   Libre para la IA ");bytes(u->ram_ai_free);}if(u->ram_outside){str("   Otra RAM sin usar ");bytes(u->ram_outside);}
 go(6,0);str("PROGRAMA / SERVICIO");pad(36);str("CPU");pad(44);str("RAM");pad(58);str("TIEMPO DE CPU");
 for(u32 i=0;i<u->rows&&i<8;i++){struct UsoRow *r=&u->row[i];go(7+i,0);for(u32 k=0;k<31&&r->name[k];k++)ch((u8)r->name[k]);
  if(r->kind==USO_MODULES){pad(36);str("-");}else right(39,pct,r->cpu_bp);
  right(52,bytes,r->bytes);
  if(r->kind==USO_AI&&r->reserved){str(" de ");bytes(r->reserved);}
  if(r->kind!=USO_MODULES){pad(66);when(r->cpu_ms);}}
 go(15,0);str("CPU en % de toda la maquina. Las ordenes de consola cuentan en el nucleo.");
}
__attribute__((section(".text.entry"),noreturn)) void monitor_run(void){
 for(;;){
  if(ipc(6,(u64)&D->e,40)!=40){ipc(8,0,0);continue;}
  if(D->e.message.type==CLOSE74){__asm__ volatile("int $0x80");for(;;)ipc(8,0,0);}
  int ok=ipc(20,(u64)&D->u,2048)==2048;draw(ok);
  D->v.version=1;D->v.sequence=D->e.sequence;ipc(21,(u64)&D->v,sizeof(struct View));
  ipc(8,0,0);
 }
}
