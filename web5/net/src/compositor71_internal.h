/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/compositor71.h"
#include "../include/messages74.h"
#include "../include/gfx75.h"
#include "browser_state.h"
#include "monitor_state.h"
static void desktop81(u32 show);
static struct Reply74 send74(u32 type,u32 id,int32_t x,int32_t y,u32 buttons,u32 key,u32 phase,u32 captured);
static volatile u64 *tables71(void){return (void *)W71->pt[0];}
#define BACK71 ((volatile u32 *)BASE71)
static u32 window_color71(u32 id,u32 x,u32 y);
static int contains71(u32 id,u32 x,u32 y){volatile struct Window71 *w=&W71->window[id];return w->open&&x>=w->x&&y>=w->y&&x-w->x<width71(id)&&y-w->y<height71(id);}
static u32 any95(void){for(u32 i=0;i<WINDOWS95;i++)if(W71->window[i].open)return 1;return 0;}
static u32 top95(void){u32 id=0,best=0;for(u32 i=0;i<WINDOWS95;i++)if(W71->window[i].open&&W71->z95[i]>=best){id=i;best=W71->z95[i];}return id;}
static void raise95(u32 id){if(id>=WINDOWS95)return;W71->top=id;W71->z95[id]=++W71->clock95;}
static u32 hit95(u32 x,u32 y){u32 id=WINDOWS95,best=0;for(u32 i=0;i<WINDOWS95;i++)if(contains71(i,x,y)&&W71->z95[i]>=best){id=i;best=W71->z95[i];}return id;}
static u32 composed71(u32 x,u32 y){u32 id=hit95(x,y);if(id<WINDOWS95)return window_color71(id,x-W71->window[id].x,y-W71->window[id].y);return BACK71[(u64)y*S->width+x];}
static void output71(u32 x,u32 y,u32 color){if(home81()||lamas_active())return;if(!background69(x,y,color))store68(x,y,color);}
static int background71(u32 x,u32 y,u32 color){if(W71->magic!=MAGIC71||!W71->active)return 0;BACK71[(u64)y*S->width+x]=color;W71->updates++;output71(x,y,composed71(x,y));return 1;}
static void region71(u32 x,u32 y,u32 id){for(u32 j=0;j<height71(id);j++)for(u32 i=0;i<width71(id);i++)output71(x+i,y+j,composed71(x+i,y+j));}
static void all71(void){for(u32 i=0;i<WINDOWS95;i++)if(W71->window[i].open)region71(W71->window[i].x,W71->window[i].y,i);}
static void pin71(u64 p){*(volatile u8 *)(0x10000+(p>>12))=3;if(p<0x200000){*(volatile u64 *)(0x4000+(p>>12)*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");}}
static void dispose71(void){
 u64 pd=*(volatile u64 *)0xd020;
 for(u32 i=0;i<W71->pages;i++){u64 p=((volatile u64 *)tables71()[i/512])[i%512]&0x000ffffffffff000ull;*(volatile u8 *)(0x10000+(p>>12))=2;release(p);}
 for(u32 i=0;i<W71->pt_count;i++)((volatile u64 *)pd)[160+i]=0;
 for(u32 i=0;i<W71->pages;i++){u64 a=BASE71+(u64)i*4096;__asm__ volatile("invlpg (%0)"::"r"(a):"memory");}
 for(u32 i=0;i<W71->pt_count;i++){u64 p=tables71()[i];*(volatile u8 *)(0x10000+(p>>12))=2;release(p);tables71()[i]=0;}
 if(W71->pt[0]){*(volatile u8 *)(0x10000+(W71->pt[0]>>12))=2;release(W71->pt[0]);W71->pt[0]=0;}
 W71->pages=0;W71->pt_count=0;W71->active=0;
}
static int prepare71(void){
 if(W71->active)return 1;u64 pd=*(volatile u64 *)0xd020;
 if(((volatile u64 *)pd)[160]||((volatile u64 *)pd)[161]){W71->error=5;return 0;}
 u32 pages=(S->width*S->height*4+4095)/4096,tables=(pages+511)/512;
 if(tables>16){W71->error=2;return 0;}
 for(u32 i=0;i<tables;i++)if(((volatile u64 *)pd)[160+i]){W71->error=5;return 0;}
 W71->pt[0]=allocate();if(!W71->pt[0]){W71->error=2;return 0;}zero((void *)W71->pt[0],4096);pin71(W71->pt[0]);
 for(u32 i=0;i<tables;i++){u64 p=allocate();if(!p){W71->error=2;dispose71();return 0;}zero((void *)p,4096);tables71()[W71->pt_count++]=p;pin71(p);}
 u32 hint75=*(volatile u32 *)0x6150;if(hint75<768)*(volatile u32 *)0x6150=768;
 for(u32 i=0;i<pages;i++){
  u64 p=((u64(*)(void))*(volatile u64 *)0x6158)();if(!p){*(volatile u32 *)0x6150=hint75;W71->error=2;dispose71();return 0;}
  ((volatile u64 *)tables71()[i/512])[i%512]=p|0x8000000000000003ull;W71->pages++;pin71(p);
 }
 *(volatile u32 *)0x6150=hint75;
 for(u32 i=0;i<tables;i++)((volatile u64 *)pd)[160+i]=tables71()[i]|3;
 for(u32 i=0;i<pages;i++){u64 a=BASE71+(u64)i*4096;__asm__ volatile("invlpg (%0)"::"r"(a):"memory");}
 for(u32 y=0;y<S->height;y++)for(u32 x=0;x<S->width;x++){
  u32 c=load68(x,y);if(C69->visible&&x>=C69->x&&y>=C69->y&&shape69(x-C69->x,y-C69->y))c=SAVE69[(y-C69->y)*CURSOR69_WIDTH+x-C69->x];BACK71[(u64)y*S->width+x]=c;
 }
 W71->active=1;return 1;
}
static void focus74(u32 id){if(W71->focus74==id)return;W71->focus74=id;all71();}
static void apply74(u32 id,struct Reply74 r){
 if(!r.handled)return;if(r.actions&BLUR74)focus74(0);if(r.actions&FOCUS74)focus74(id+1);
 if(r.actions&CAPTURE74)W71->capture74=id+1;if(r.actions&RELEASE74)W71->capture74=0;
 if(r.actions&INVALIDATE74)region71(W71->window[id].x,W71->window[id].y,id);
}
static struct Reply74 mouse74(u32 id,u32 phase,u32 captured){volatile struct Window71 *w=&W71->window[id];return send74(MOUSE74,id,(int32_t)W71->pointer_x-(int32_t)w->x-(browser_window(id)?0:2),(int32_t)W71->pointer_y-(int32_t)w->y-(browser_window(id)?0:24),W71->buttons,0,phase,captured);}
static void cancel74(void){if(!W71->capture74)return;u32 id=W71->capture74-1;struct Reply74 r=mouse74(id,CANCEL74,1);W71->capture74=0;apply74(id,r);}
static u32 key73(u32 key){if(!W71->focus74)return 0;u32 id=W71->focus74-1;if(!W71->window[id].open||W71->top!=id){focus74(0);return 0;}struct Reply74 r=send74(KEY74,id,0,0,0,key,0,0);apply74(id,r);return r.handled;}
static void open71(void){
 if(!S->ready){W71->error=1;return;}u32 id=0;while(id<WINDOWS95&&W71->window[id].open)id++;if(id==WINDOWS95){W71->error=4;return;}
 W71->error=0;focus74(0);cancel74();if(!prepare71())return;
 if(!send74(CREATE74,id,0,0,0,0,0,0).handled){W71->error=6;if(!any95())dispose71();return;}
 volatile struct Window71 *w=&W71->window[id];w->x=(S->width-WIDTH71)/2+id*70;w->y=40+id*60;w->open=1;raise95(id);W71->drag=0;all71();
}
static void close71(void){
 u32 id=W71->top;volatile struct Window71 *w=&W71->window[id];if(!w->open)return;u32 return_lamas=monitor_window(id);
 focus74(0);cancel74();send74(CLOSE74,id,0,0,0,0,0,0);w->open=0;W71->drag=0;W71->closes++;W71->top=top95();region71(w->x,w->y,id);all71();
 if(!any95()){dispose71();if(return_lamas)desktop81(1);}
}
static void event71(u32 buttons){
 u32 pressed=(buttons&1)&&!(W71->buttons&1),released=!(buttons&1)&&(W71->buttons&1);W71->buttons=buttons;u32 x=W71->pointer_x,y=W71->pointer_y;
 if(BROW&&BROW->owner&&W71->window[BROW->owner-1].open){u32 id=BROW->owner-1;apply74(id,mouse74(id,pressed?DOWN74:released?UP74:MOVE74,0));return;}
 if(W71->capture74){u32 id=W71->capture74-1;if(!W71->window[id].open||W71->top!=id){cancel74();return;}apply74(id,mouse74(id,(buttons&1)?MOVE74:UP74,1));return;}
 if(!(buttons&1))W71->drag=0;
 if(pressed){
  u32 id=hit95(x,y);if(id==WINDOWS95){focus74(0);return;}
  raise95(id);all71();volatile struct Window71 *w=&W71->window[id];
  if(browser_window(id)){apply74(id,mouse74(id,DOWN74,0));return;}
  if(y-w->y<24){focus74(0);if(x-w->x>=width71(id)-24){close71();return;}W71->drag=id+1;W71->grab_x=x-w->x;W71->grab_y=y-w->y;}
  else if(x-w->x>=2&&x-w->x<width71(id)-2&&y-w->y<height71(id)-2){apply74(id,mouse74(id,DOWN74,0));return;}else focus74(0);
 }
 if(W71->drag){
  volatile struct Window71 *w=&W71->window[W71->drag-1];u32 nx=x<W71->grab_x?0:x-W71->grab_x,ny=y<W71->grab_y?0:y-W71->grab_y;
  if(nx>S->width-width71(W71->drag-1))nx=S->width-width71(W71->drag-1);if(ny>S->height-height71(W71->drag-1))ny=S->height-height71(W71->drag-1);
  if(nx!=w->x||ny!=w->y){u32 ox=w->x,oy=w->y;w->x=nx;w->y=ny;region71(ox,oy,W71->drag-1);region71(nx,ny,W71->drag-1);W71->moves++;}return;
 }
 if(!pressed){u32 id=W71->top;if(contains71(id,x,y)&&x-W71->window[id].x>=2&&x-W71->window[id].x<width71(id)-2&&y-W71->window[id].y>=24&&y-W71->window[id].y<height71(id)-2)apply74(id,mouse74(id,released?UP74:MOVE74,0));}
}
static void service71(void){
 if(home81()||lamas_active()){W71->count=0;W71->tail=W71->head;W71->buttons=*(volatile u32 *)0x6141c;return;}
 if(W71->magic!=MAGIC71||!C69->mouse_ready)return;
 if(W71->lost){focus74(0);cancel74();W71->count=0;W71->tail=W71->head;W71->pointer_x=C69->x;W71->pointer_y=C69->y;W71->buttons=*(volatile u32 *)0x6141c;W71->drag=0;W71->error=3;W71->lost=0;return;}
 while(W71->count){volatile struct Event71 *e=&W71->events[W71->tail];W71->pointer_x=axis69(W71->pointer_x,S->width-1,(u64)(int64_t)e->dx,0);W71->pointer_y=axis69(W71->pointer_y,S->height-1,(u64)(int64_t)e->dy,1);if(W71->count==1){W71->pointer_x=C69->x;W71->pointer_y=C69->y;}event71(e->buttons);if(home81()||lamas_active()){W71->count=0;W71->tail=W71->head;W71->buttons=*(volatile u32 *)0x6141c;return;}W71->tail=(W71->tail+1)%12;W71->count--;}
}


