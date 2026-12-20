/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PROCESOS.MOD: the process manager (user, 2026-11-28: "el administrador de procesos para ver que procesos
 * estan usando la cpu y la ram, y poder detenerlos"). A process here is a module in memory: the ones running
 * now (the interface, the lamas, this window...) and the resident ones (network, AI, voice...). The kernel
 * (k->procesos, include/procesos.h) times each one's code and counts its pages; this window shows, each second,
 * its CPU share, its memory (image, pages asked for, its tasks' stacks) and its tasks. Detener (or Supr) ends
 * its tasks and removes its timers (k->parar), after asking; Reanudar gives them back (k->reanudar); the interface, the lamas, the USB keyboard and
 * mouse and this window cannot be stopped. Console: procesos; lamas: Herramientas > Procesos. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/procesos.h"
#include "../../include/disco.h"
#include "cpu.h"
__attribute__((used)) const char mod_ayuda[] = "procesos  Administrador de procesos: CPU, memoria y detener (lamas: Herramientas > Procesos)";
typedef int32_t s32;typedef int64_t s64;typedef uint16_t u16;
#define PTR_W 12u
#define PTR_H 18u
#define PANEL 0x0e1729u
#define NM 32u
static const struct ProcInfo *PI;
static u32 S,ox,oy,rw,rh,rows;static u32 *saved,*cv;
static u32 *dst_,tx_,ty_,tw_,th_;
static u32 px_,py_,under_on,buttons,hover;static u32 under[PTR_W*PTR_H];
/* One row: a module place, or the kernel (NM) and idle (NM+1). */
struct Row {u32 place;char name[16];u32 state,tasks,paused;u64 tenths;u64 kib;};
static struct Row rowv[NM+2];static u32 nrows,sel,asking;
static u64 prev_cyc[NM+2],prev_tsc;static char prev_name[NM][16];
static char note[120];
enum {H_NONE,H_CLOSE,H_STOP,H_ROW0=100,H_MIN=9};
static u64 tsc(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (u64)hi<<32|lo;}
/* ---- Text ---- */
static void put_s(char *o,u32 *k,u32 max,const char *t){t=idioma_tr(K,t);while(*t&&*k<max-1){if(*t>=1&&*t<=8&&*k+2>=max)break;o[(*k)++]=*t++;}o[*k]=0;}   /* each piece translated (include/idioma.h) */
static void put_u(char *o,u32 *k,u32 max,u64 v){char d[24];u32 n=0;do d[n++]=(char)('0'+v%10);while(v/=10);while(n&&*k<max-1)o[(*k)++]=d[--n];o[*k]=0;}
static void put_tenths(char *o,u32 *k,u32 max,u64 v){put_u(o,k,max,v/10);put_s(o,k,max,",");put_u(o,k,max,v%10);}
static void pad(char *o,u32 *k,u32 max,u32 to){while(*k<to&&*k<max-1)o[(*k)++]=' ';o[*k]=0;}
static void padl(char *o,u32 *k,u32 max,u32 to,const char *t){u32 n=0;while(t[n])n++;while(*k+n<to&&*k<max-1)o[(*k)++]=' ';put_s(o,k,max,t);}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* A drawn text's width in 8-pixel cells, translated (include/idioma.h). */
static u32 tlen(const char *t){return idioma_ancho16(K,idioma_tr(K,t))/8;}
static void set_note(const char *a,const char *b,const char *c){u32 k=0;put_s(note,&k,sizeof note,a);if(b)put_s(note,&k,sizeof note,b);if(c)put_s(note,&k,sizeof note,c);}
/* ---- Pixels (as PUERTOS.MOD) ---- */
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
static u32 isqrt(u64 v){u64 r=0,bit=1ull<<40;while(bit>v)bit>>=2;while(bit){if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}return (u32)r;}
static void clip(u32 x,u32 y,u32 w,u32 h){dst_=cv;tx_=x;ty_=y;tw_=w;th_=h;}
static void put_px(s32 x,s32 y,u32 rgb,u32 a){
 if(x<(s32)tx_||y<(s32)ty_||x>=(s32)(tx_+tw_)||y>=(s32)(ty_+th_)||!a)return;
 u32 *d=dst_+(u64)(u32)y*rw+(u32)x;*d=a>=255?rgb:mix(*d,rgb,a);
}
static s32 rr_dist(s32 px,s32 py,s32 x,s32 y,s32 w,s32 h,s32 r){
 s32 cx=x*16+w*8,cy=y*16+h*8,dx=px*16+8-cx,dy=py*16+8-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
 dx-=w*8-r*16;dy-=h*8-r*16;
 if(dx>0&&dy>0)return (s32)isqrt((u64)((s64)dx*dx+(s64)dy*dy))-r*16;
 return (dx>dy?dx:dy)-r*16;
}
static void rr_fill(s32 x,s32 y,s32 w,s32 h,s32 r,u32 c0,u32 c1,u32 alpha){
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8)continue;u32 a=d<=-8?alpha:alpha*(u32)(8-d)/16;put_px(i,j,col,a);}}
}
static void rr_ring(s32 x,s32 y,s32 w,s32 h,s32 r,s32 thick,u32 c0,u32 c1,u32 alpha){
 s32 inner=thick*16;
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){if(j>=y+r+thick&&j<y+h-r-thick&&i>=x+thick+1&&i<x+w-thick-1)continue;s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8||d<=-inner-8)continue;
   u32 a=alpha;if(d>-8)a=a*(u32)(8-d)/16;else if(d<-inner+8)a=a*(u32)(d+inner+8)/16;put_px(i,j,col,a);}}
}
static void fill(s32 x,s32 y,s32 w,s32 h,u32 c){for(s32 j=0;j<h;j++)for(s32 i=0;i<w;i++)put_px(x+i,y+j,c,255);}
static void line(s32 x0,s32 y0,s32 x1,s32 y1,s32 rad,u32 rgb){
 s32 lo_x=(x0<x1?x0:x1)-rad-1,hi_x=(x0>x1?x0:x1)+rad+1,lo_y=(y0<y1?y0:y1)-rad-1,hi_y=(y0>y1?y0:y1)+rad+1;
 s64 ax=x0*16,ay=y0*16,dx=(x1-x0)*16,dy=(y1-y0)*16,len=dx*dx+dy*dy;
 for(s32 y=lo_y;y<=hi_y;y++)for(s32 x=lo_x;x<=hi_x;x++){s64 rx=x*16+8-ax,ry=y*16+8-ay;
  if(len){s64 t=rx*dx+ry*dy;if(t<0)t=0;else if(t>len)t=len;rx-=dx*t/len;ry-=dy*t/len;}
  s32 d=(s32)isqrt((u64)(rx*rx+ry*ry))-rad*16;if(d>=8)continue;put_px(x,y,rgb,d<=-8?255:(u32)(8-d)*255/16);}
}
static void font_text(s32 x,s32 y,const char *t,u32 rgb,u32 k){
 t=idioma_tr(K,t);
 while(*t){u16 rows[16];u32 w=idioma_letra16(K,&t,rows);
  for(u32 r=0;r<16;r++){u32 bits=rows[r];if(!bits)continue;
   for(u32 b=0;b<w;b++)if(bits&(0x8000u>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)put_px(x+(s32)(b*k+e),y+(s32)(r*k+a),rgb,255);}
  x+=(s32)(w*k);}
}
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){if(!under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))px_set(px_+i,py_+j,under[j*PTR_W+i]);under_on=0;}
static void pointer_show(void){if(under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){under[j*PTR_W+i]=px_get(px_+i,py_+j);px_set(px_+i,py_+j,k==1?0:0xffffff);}}under_on=1;}
static void blit(u32 x,u32 y,u32 w,u32 h){
 pointer_hide();
 for(u32 j=y;j<y+h&&j<rh;j++){volatile u32 *d=P.fb+(u64)(oy+j)*P.stride+ox;const u32 *q=cv+(u64)j*rw;for(u32 i=x;i<x+w&&i<rw;i++)d[i]=q[i];}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
/* ---- Layout ---- */
static u32 row_h(void){return 22*S;}
static u32 list_y(void){return 110*S;}
static u32 foot_y(void){return rh-52*S;}
static u32 close_x(void){return rw-38*S;}
static u32 stop_x(void){return rw-24*S-150*S;}
/* ---- The numbers ---- */
static int protected_name(const char *n){
 static const char *const P_[]={"INTERFAZ.MOD","LAMAS.MOD","USB.MOD","PROCESOS.MOD","UTIL.MOD"};
 for(u32 i=0;i<5;i++){const char *a=P_[i];u32 k=0;while(a[k]&&a[k]==n[k])k++;if(!a[k]&&!n[k])return 1;}
 return 0;
}
static int live(u8 s){return s==1||s==2||s==5;}
static u64 total_tasks_pages(u32 place){u64 p=0;for(u32 t=1;t<16;t++)if(PI->task_owner[t]==place+1&&live(PI->task_state[t]))p+=PI->task_pages[t]+1;return p;}
static u32 tasks_of(u32 place){u32 n=0;for(u32 t=1;t<16;t++)if(PI->task_owner[t]==place+1&&live(PI->task_state[t]))n++;return n;}
static u32 paused_of(u32 place){u32 n=0;for(u32 t=1;t<16;t++)if(PI->task_owner[t]==place+1&&PI->task_state[t]==5)n++;return n;}
static void measure(void){
 u64 now=tsc(),d=now-prev_tsc;if(!d)d=1;
 u32 keep=sel<nrows?rowv[sel].place:NM+2;
 nrows=0;
 for(u32 i=0;i<NM;i++){const struct ProcMod *m=&PI->mods[i];u8 st=m->state;
  int same_name=1;for(u32 k=0;k<16;k++)if(prev_name[i][k]!=m->name[k]){same_name=0;break;}
  u64 c=m->cycles;
  if(!st){prev_cyc[i]=0;prev_name[i][0]=0;continue;}
  if(!same_name){prev_cyc[i]=c;for(u32 k=0;k<16;k++)prev_name[i][k]=m->name[k];}
  struct Row *r=&rowv[nrows++];r->place=i;for(u32 k=0;k<16;k++)r->name[k]=m->name[k];r->name[15]=0;if(!r->name[0]){u32 q=0;put_s(r->name,&q,16,"(sin nombre)");}
  r->state=st;r->tasks=tasks_of(i);r->paused=paused_of(i);
  r->tenths=prev_tsc?(c-prev_cyc[i])*1000/d:0;prev_cyc[i]=c;
  long long pg=m->pages;if(pg<0)pg=0;r->kib=((u64)m->image_pages+(u64)pg+total_tasks_pages(i))*4;
 }
 u64 kc=*PI->kernel,ic=*PI->idle;
 struct Row *r=&rowv[nrows++];r->place=NM;{u32 q=0;put_s(r->name,&q,16,"N\xa3""cleo");}r->state=9;r->tasks=0;r->paused=0;r->tenths=prev_tsc?(kc-prev_cyc[NM])*1000/d:0;prev_cyc[NM]=kc;r->kib=0;
 r=&rowv[nrows++];r->place=NM+1;{u32 q=0;put_s(r->name,&q,16,"Sin uso");}r->state=10;r->tasks=0;r->paused=0;r->tenths=prev_tsc?(ic-prev_cyc[NM+1])*1000/d:0;prev_cyc[NM+1]=ic;r->kib=0;
 prev_tsc=now;
 /* The busiest first; the kernel and idle at the end. */
 for(u32 i=1;i+2<nrows;i++){struct Row t=rowv[i];u32 j=i;while(j&&rowv[j-1].tenths<t.tenths){rowv[j]=rowv[j-1];j--;}rowv[j]=t;}
 sel=0;for(u32 i=0;i<nrows;i++)if(rowv[i].place==keep)sel=i;
 if(sel>=nrows)sel=0;
}
/* ---- Painting ---- */
static void paint_summary(void){
 clip(0,0,rw,rh);u32 y=56*S;fill(24*(s32)S,(s32)y,(s32)(rw-48*S),20*(s32)S,PANEL);
 u64 idle=0;for(u32 i=0;i<nrows;i++)if(rowv[i].place==NM+1)idle=rowv[i].tenths;
 u64 used=idle>1000?0:1000-idle,tot=*PI->pages_total,fr=*PI->pages_free;
 char t[160];u32 k=0;put_s(t,&k,sizeof t,"CPU en uso: ");put_tenths(t,&k,sizeof t,used);put_s(t,&k,sizeof t," %      RAM: ");
 put_u(t,&k,sizeof t,(tot-fr)*4/1024);put_s(t,&k,sizeof t," MiB usados de ");put_u(t,&k,sizeof t,tot*4/1024);put_s(t,&k,sizeof t," MiB (");put_u(t,&k,sizeof t,fr*4/1024);put_s(t,&k,sizeof t," libres)");
 font_text(24*(s32)S,(s32)y,t,0xb9deef,S);
 blit(24*S,y,rw-48*S,20*S);
}
static const char *state_name(u32 s){return s==1?"en marcha":s==2?"residente":s==3?"detenido":s==9?"sistema":s==10?"reposo":"";}
static void paint_rows(void){
 clip(0,0,rw,rh);u32 y0=list_y(),h=rows*row_h();fill(24*(s32)S,(s32)y0,(s32)(rw-48*S),(s32)h,PANEL);
 for(u32 i=0;i<rows&&i<nrows;i++){struct Row *r=&rowv[i];u32 y=y0+i*row_h();
  if(i==sel)rr_fill(20*(s32)S,(s32)y,(s32)(rw-40*S),(s32)row_h(),6*(s32)S,0x1e3a6e,0x18305c,255);
  char t[160],n[24];u32 k=0;
  put_s(t,&k,sizeof t,r->name);pad(t,&k,sizeof t,15);put_s(t,&k,sizeof t,r->paused&&r->state!=3?"en pausa":state_name(r->state));pad(t,&k,sizeof t,27);
  u32 q=0;put_tenths(n,&q,sizeof n,r->tenths);put_s(n,&q,sizeof n," %");padl(t,&k,sizeof t,36,n);
  if(r->place<NM){q=0;put_tenths(n,&q,sizeof n,r->kib*10/1024);put_s(n,&q,sizeof n," MiB");padl(t,&k,sizeof t,50,n);
   q=0;put_u(n,&q,sizeof n,r->tasks);padl(t,&k,sizeof t,58,n);}
  u32 c=r->state==3||r->paused?0x6b7a94:r->tenths>=500?0xfca5a5:r->tenths>=100?0xfde68a:0xe7f0ff;
  font_text(28*(s32)S,(s32)y+3*(s32)S,t,c,S);
  /* A bar for the CPU share. */
  s32 bx=(s32)(28*S+62*8*S),bw=(s32)(rw-24*S)-bx-8*(s32)S;
  if(bw>40*(s32)S){fill(bx,(s32)y+7*(s32)S,bw,8*(s32)S,0x1b2740);s32 f=(s32)((u64)bw*(r->tenths>1000?1000:r->tenths)/1000);if(f)fill(bx,(s32)y+7*(s32)S,f,8*(s32)S,r->tenths>=500?0xef4444:r->tenths>=100?0xf59e0b:0x22c55e);}
 }
 blit(20*S,y0,rw-40*S,h);
}
static int can_resume(void){if(sel>=nrows)return 0;struct Row *r=&rowv[sel];return r->place<NM&&(r->state==3||r->paused);}
static int can_stop(void){if(sel>=nrows)return 0;struct Row *r=&rowv[sel];return r->place<NM&&!can_resume()&&!protected_name(r->name);}
static void paint_foot(void){
 clip(0,0,rw,rh);u32 y=foot_y();fill(24*(s32)S,(s32)y,(s32)(rw-48*S),34*(s32)S,PANEL);
 font_text(24*(s32)S,(s32)y+9*(s32)S,note,asking?0xfde68a:0x8ea6cc,S);
 s32 bx=(s32)stop_x(),bw=150*(s32)S,bh=34*(s32)S;int ok=can_stop(),res=!asking&&can_resume();
 u32 a=asking?0xf0524b:res?(hover==H_STOP?0x4ade80:0x22c55e):!ok?0x475569:hover==H_STOP?0xf87171:0xdc2626,b=asking?0xc42b1c:res?(hover==H_STOP?0x22c55e:0x15803d):!ok?0x334155:hover==H_STOP?0xdc2626:0xb91c1c;
 rr_fill(bx,(s32)y,bw,bh,bh/2,a,b,235);
 const char *t=asking?"\xa8S\xa1 o no?":res?"Reanudar":"Detener";font_text(bx+(bw-(s32)tlen(t)*8*(s32)S)/2,(s32)y+9*(s32)S,t,0xffffff,S);
 blit(24*S,y,rw-48*S,34*S);
}
/* 2026-12-18: "-", to minimise (include/minimo.h). */
static u32 min_x(void){return close_x()-30*S;}
static void paint_min(void){
 if(!ventana_puede())return;
 clip(0,0,rw,rh);s32 x=(s32)min_x(),y=16*(s32)S,d=24*(s32)S;int on=hover==H_MIN;u32 col=on?0xffffff:0xc8d6ee;
 fill(x,y,d,d,PANEL);rr_fill(x,y,d,d,d/2,0xffffff,0xffffff,on?90:20);fill(x+d*3/10,y+d/2-(s32)S,d-2*(d*3/10),2*(s32)S,col);
 blit((u32)x,(u32)y,(u32)d,(u32)d);
}
static void paint_close(void){
 clip(0,0,rw,rh);s32 x=(s32)close_x(),y=16*(s32)S,d=24*(s32)S;fill(x,y,d,d,PANEL);
 int on=hover==H_CLOSE;if(on)rr_fill(x,y,d,d,d/2,0xf0524b,0xc42b1c,255);else rr_fill(x,y,d,d,d/2,0xffffff,0xffffff,20);
 s32 a=d*3/10,b=d-a;u32 col=on?0xffffff:0xc8d6ee;line(x+a,y+a,x+b-1,y+b-1,(s32)S,col);line(x+b-1,y+a,x+a,y+b-1,(s32)S,col);
 blit((u32)x,(u32)y,(u32)d,(u32)d);
 paint_min();
}
static void default_note(void){set_note("Flechas o clic eligen; Supr o el bot\xa2n lo detiene o lo reanuda. Esc cierra.",0,0);}
static void paint_all(void){
 for(u32 j=0;j<rh;j++)for(u32 i=0;i<rw;i++)cv[(u64)j*rw+i]=mix(saved[(u64)j*rw+i],0,150);
 clip(0,0,rw,rh);
 rr_fill(0,0,(s32)rw,(s32)rh,20*(s32)S,PANEL,PANEL,250);
 rr_ring(0,0,(s32)rw,(s32)rh,20*(s32)S,(s32)S,0x67e8f9,0xa78bfa,210);
 font_text(24*(s32)S,16*(s32)S,"Administrador de procesos",0xe7f0ff,2*S);
 font_text(28*(s32)S,(s32)list_y()-22*(s32)S,"Proceso        Estado          CPU      Memoria  Tareas",0x8ea6cc,S);
 blit(0,0,rw,rh);
 paint_close();paint_summary();paint_rows();paint_foot();
}
/* ---- Stopping ---- */
static void ask(void){
 if(can_resume()){char name[16];for(u32 k=0;k<16;k++)name[k]=rowv[sel].name[k];
  int n=K->reanudar(rowv[sel].place);
  if(n<0)set_note(name," ya no estaba en memoria.",0);
  else{char t[40];u32 k=0;put_s(t,&k,sizeof t," reanudado (");put_u(t,&k,sizeof t,(u64)n);put_s(t,&k,sizeof t," cosas en marcha).");set_note(name,t,0);}
  measure();paint_rows();paint_foot();return;}
 if(!can_stop()){struct Row *r=&rowv[sel];
  if(0)set_note(r->name,0,0);
  else if(sel<nrows&&r->place<NM)set_note(r->name," no se puede detener: sin \x82l no se maneja el sistema.",0);
  else set_note("El n\xa3""cleo y el reposo no se detienen.",0,0);
  paint_foot();return;}
 asking=1;set_note("\xa8""Detener ",rowv[sel].name,"? Se paran sus tareas y temporizadores. S/N");paint_foot();
}
static void answer(int yes){
 asking=0;
 if(yes&&can_stop()){char name[16];for(u32 k=0;k<16;k++)name[k]=rowv[sel].name[k];
  int n=K->parar(rowv[sel].place);
  if(n<0)set_note(name," ya no estaba en memoria.",0);
  else if(!n)set_note(name," no ten\xa1""a tareas ni temporizadores en marcha.",0);
  else{char t[60];u32 k=0;put_s(t,&k,sizeof t," detenido (");put_u(t,&k,sizeof t,(u64)n);put_s(t,&k,sizeof t," cosas en pausa; Reanudar las devuelve).");set_note(name,t,0);}
  measure();paint_rows();
 }else default_note();
 paint_foot();
}
/* ---- Input ---- */
static u32 hit(u32 fx,u32 fy){
 if(fx<ox||fy<oy)return H_NONE;u32 x=fx-ox,y=fy-oy,d=24*S;
 if(x>=close_x()&&x<close_x()+d&&y>=16*S&&y<16*S+d)return H_CLOSE;
 if(x>=min_x()&&x<min_x()+d&&y>=16*S&&y<16*S+d&&ventana_puede())return H_MIN;
 if(x>=stop_x()&&x<stop_x()+150*S&&y>=foot_y()&&y<foot_y()+34*S)return H_STOP;
 if(y>=list_y()&&y<list_y()+rows*row_h()&&x>=20*S&&x<rw-20*S){u32 r=(y-list_y())/row_h();if(r<nrows)return H_ROW0+r;}
 return H_NONE;
}
static void choose(u32 r){if(r<nrows&&r!=sel){sel=r;if(asking){asking=0;default_note();}paint_rows();paint_foot();}}
static u32 keys(void){
 int r;
 while((r=tecla_cruda())>=0){u8 k=(u8)r;if(k>=0x80||k==0xe0)continue;
  if(asking){if(k==0x1f||k==0x1c)answer(1);else if(k==0x31||k==0x01)answer(0);continue;}
  if(k==0x01)return 1;
  if(k==0x3b){K->publish("lamas.f1",1);return 1;}
  if(k==0x48&&sel)choose(sel-1);
  else if(k==0x50&&sel+1<nrows)choose(sel+1);
  else if(k==0x53)ask();}
 return 0;
}
static int mouse(void){
 u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=px_||ny!=py_){pointer_hide();px_=nx;py_=ny;pointer_show();
  u32 h=hit(px_,py_);if(h>=H_ROW0)h=H_NONE;if(h!=hover){u32 was=hover;hover=h;if(was==H_CLOSE||h==H_CLOSE||was==H_MIN||h==H_MIN)paint_close();if(was==H_STOP||h==H_STOP)paint_foot();}}
 u32 b=raton->buttons,pressed=b&~buttons&1;buttons=b;if(!pressed)return 0;
 u32 h=hit(px_,py_);
 if(h==H_CLOSE)return 1;if(h==H_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h==H_STOP){if(asking)answer(1);else ask();}
 else if(h>=H_ROW0)choose(h-H_ROW0);
 return 0;
}
u64 mod_main(const struct Kapi *k,const char *args){
 while(*args==' ')args++;
 if(args[0]=='c'&&args[1]=='p'&&args[2]=='u')return cpu_info(k);   /* 2026-12-13: speed, turbo, power, heat (only reads) */
 if(!ventana_abrir(k))return 1;
 if(!KAPI_HAS(k,reanudar)){k->print("PROCESOS necesita el n\xa3""cleo nuevo (procesos y parar).\n");return 1;}
 PI=(const struct ProcInfo *)k->procesos();
 if(!PI||PI->version<1){k->print("PROCESOS: el n\xa3""cleo no da los datos.\n");return 1;}
 S=P.height>=1440?2:1;
 rw=P.width*80/100;if(rw>1100*S)rw=1100*S;if(rw<700*S)rw=P.width;rh=P.height*85/100;ox=(P.width-rw)/2;oy=(P.height-rh)/2;
 rows=(foot_y()-8*S-list_y())/row_h();
 u64 rp=((u64)rw*rh*4+4095)/4096;
 saved=k->alloc(rp);cv=k->alloc(rp);
 if(!saved||!cv){k->print("PROCESOS: sin memoria\n");if(saved)k->free(saved,rp);if(cv)k->free(cv,rp);return 1;}
 for(u32 j=0;j<rh;j++)for(u32 i=0;i<rw;i++)saved[(u64)j*rw+i]=P.fb[(u64)(oy+j)*P.stride+ox+i]&0xffffff;
 zero(prev_cyc,sizeof prev_cyc);zero(prev_name,sizeof prev_name);prev_tsc=0;sel=0;nrows=0;asking=0;hover=H_NONE;
 px_=(u32)raton->x;py_=(u32)raton->y;buttons=raton->buttons;under_on=0;
 teclas_vaciar();
 measure();k->dormir(300);measure();default_note();paint_all();pointer_show();
 u64 last=k->ticks();
 for(;;){
  if(keys())break;
  if(mouse())break;
  if(k->ticks()-last>=1000){last=k->ticks();measure();paint_summary();paint_rows();if(!asking)paint_foot();}
  __asm__ volatile("hlt");
 }
 pointer_hide();
 for(u32 j=0;j<rh;j++){volatile u32 *d=P.fb+(u64)(oy+j)*P.stride+ox;for(u32 i=0;i<rw;i++)d[i]=saved[(u64)j*rw+i];}
 teclas_vaciar();
 k->free(saved,rp);k->free(cv,rp);
 return 0;
}
