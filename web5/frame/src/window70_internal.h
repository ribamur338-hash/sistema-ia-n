/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* One native window, layered beneath cursor69. No framebuffer address arithmetic. */
#include "../include/window70.h"
static volatile u32 *saved70(u32 x,u32 y){u32 n=y*WIN70_W+x;return (volatile u32 *)(W70->storage[n/1024]+(n%1024)*4);}
static int contains70(u32 x,u32 y){return W70->magic==WIN70_MAGIC&&W70->open&&x>=W70->x&&y>=W70->y&&x-W70->x<WIN70_W&&y-W70->y<WIN70_H;}
static int background70(u32 x,u32 y,u32 color){if(W70->painting||!contains70(x,y))return 0;*saved70(x-W70->x,y-W70->y)=color;W70->background_updates++;return 1;}
static u32 read_background70(u32 x,u32 y){
 if(C69->visible&&x>=C69->x&&y>=C69->y&&shape69(x-C69->x,y-C69->y))return SAVE69[(y-C69->y)*CURSOR69_WIDTH+x-C69->x];
 return load68(x,y);
}
static void capture70(void){for(u32 y=0;y<WIN70_H;y++)for(u32 x=0;x<WIN70_W;x++)*saved70(x,y)=read_background70(W70->x+x,W70->y+y);}
static void restore70(void);
static void paint70(void);
static void close70(void){
 if(!W70->open)return;restore70();W70->open=0;W70->dragging=0;W70->closes++;
 for(u32 i=0;i<W70->pages;i++){release(W70->storage[i]);W70->storage[i]=0;}W70->pages=0;
}
static void open70(void){
 if(!S->ready){W70->error=1;return;}if(W70->open)return;
 W70->error=0;W70->pages=0;
 for(u32 i=0;i<WIN70_PAGES;i++){
  u64 p=allocate();if(!p){for(u32 j=0;j<W70->pages;j++){release(W70->storage[j]);W70->storage[j]=0;}W70->pages=0;W70->error=2;return;}
  W70->storage[W70->pages++]=p;
  *(volatile u64 *)(0x4000+(p>>12)*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");
 }
 W70->x=(S->width-WIN70_W)/2;W70->y=40;W70->width=WIN70_W;W70->height=WIN70_H;
 W70->buttons=*(volatile u32 *)0x6141c;W70->dragging=0;capture70();W70->open=1;paint70();
}
static void event70(u32 buttons){
 u32 pressed=(buttons&1)&&!(W70->buttons&1);W70->buttons=buttons;
 if(!W70->open)return;
 u32 x=W70->pointer_x,y=W70->pointer_y;
 if(!(buttons&1)){W70->dragging=0;return;}
 if(pressed&&contains70(x,y)&&y-W70->y<24){
  if(x-W70->x>=WIN70_W-24){close70();return;}
  W70->dragging=1;W70->grab_x=x-W70->x;W70->grab_y=y-W70->y;
 }
 if(W70->dragging){
  u32 nx=x<W70->grab_x?0:x-W70->grab_x,ny=y<W70->grab_y?0:y-W70->grab_y;
  if(nx>S->width-WIN70_W)nx=S->width-WIN70_W;if(ny>S->height-WIN70_H)ny=S->height-WIN70_H;
  if(nx!=W70->x||ny!=W70->y){restore70();W70->x=nx;W70->y=ny;capture70();paint70();W70->moves++;}
 }
}
static void service70(void){
 if(W70->magic!=WIN70_MAGIC||!C69->mouse_ready)return;
 /* A lost transition cancels capture rather than inventing a click. */
 if(W70->lost){W70->count=0;W70->tail=W70->head;W70->pointer_x=C69->x;W70->pointer_y=C69->y;W70->buttons=*(volatile u32 *)0x6141c;W70->dragging=0;W70->error=3;W70->lost=0;return;}
 while(W70->count){
  volatile struct Window70Event *e=&W70->events[W70->tail];
  W70->pointer_x=axis69(W70->pointer_x,S->width-1,(u64)(int64_t)e->dx,0);
  W70->pointer_y=axis69(W70->pointer_y,S->height-1,(u64)(int64_t)e->dy,1);
  if(W70->count==1){W70->pointer_x=C69->x;W70->pointer_y=C69->y;}
  event70(e->buttons);W70->tail=(W70->tail+1)%12;W70->count--;
 }
}
