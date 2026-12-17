/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Included after pixel format/load/store helpers. All entry points hold IF=0. */
#include "../include/cursor69.h"
#define C69 ((volatile struct Cursor69Info *)SYSAI_CURSOR69_ADDRESS)
#define SAVE69 ((volatile u32 *)SYSAI_CURSOR69_SAVED)
_Static_assert(sizeof(struct Cursor69Info)<=256,"cursor state before saved pixels");
_Static_assert(SYSAI_CURSOR69_SAVED+CURSOR69_WIDTH*CURSOR69_HEIGHT*4<=0xa000,"within reserved metadata page");
static u32 shape69(u32 x,u32 y){
 if(x>=CURSOR69_WIDTH||y>=CURSOR69_HEIGHT)return 0;
 if(y<16){u32 edge=y*3/4;if(x<=edge)return x==0||x==edge||y==15?1:2;}
 if(y>=13&&y<=22){u32 edge=(y-13)/2+5;if(x>=edge&&x<edge+4)return x==edge||x==edge+3||y==22?1:2;}
 return 0;
}
static void hide69(void){
 if(!S->ready||!C69->visible)return;
 for(u32 y=0;y<CURSOR69_HEIGHT&&y<S->height-C69->y;y++)for(u32 x=0;x<CURSOR69_WIDTH&&x<S->width-C69->x;x++)if(shape69(x,y))store68(C69->x+x,C69->y+y,SAVE69[y*CURSOR69_WIDTH+x]);
 C69->visible=0;C69->restores++;
}
static void show69(void){
 if(!S->ready||!C69->enabled||C69->visible)return;u32 black=pack(0x000000),white=pack(0xffffff);
 for(u32 y=0;y<CURSOR69_HEIGHT&&y<S->height-C69->y;y++)for(u32 x=0;x<CURSOR69_WIDTH&&x<S->width-C69->x;x++){u32 shape=shape69(x,y);if(shape){SAVE69[y*CURSOR69_WIDTH+x]=load68(C69->x+x,C69->y+y);store68(C69->x+x,C69->y+y,shape==1?black:white);}}
 C69->visible=1;C69->draws++;
}
/* A logical background write under an opaque cursor pixel updates its saved
 * packed bytes, leaving the visible overlay intact. Transparent pixels pass. */
static int background69(u32 x,u32 y,u32 color){
 if(C69->magic!=SYSAI_CURSOR69_MAGIC||!C69->visible||x<C69->x||y<C69->y)return 0;
 u32 dx=x-C69->x,dy=y-C69->y;if(!shape69(dx,dy))return 0;
 SAVE69[dy*CURSOR69_WIDTH+dx]=color;C69->background_updates++;return 1;
}
static u32 axis69(u32 value,u32 limit,u64 delta,int reverse){
 if(reverse)delta=0-delta;
 if(!(delta>>63))return delta>(u64)(limit-value)?limit:value+(u32)delta;
 u64 magnitude=0-delta;return magnitude>value?0:value-(u32)magnitude;
}
static void service69(void){
 if(C69->magic!=SYSAI_CURSOR69_MAGIC||!S->ready)return;
 C69->mouse_ready=*(volatile u64 *)0x61400==0x36364553554f4dull&&*(volatile u32 *)0x61408==1&&*(volatile u32 *)0x6140c==1;
 if(!C69->mouse_ready)return;
 /* Stable under IRQ exclusion; offsets are the existing PS/2 cumulative ABI. */
 u64 x=*(volatile u64 *)0x61448,y=*(volatile u64 *)0x61450;
 u32 nx=axis69(C69->x,S->width-1,x-C69->last_x,0),ny=axis69(C69->y,S->height-1,y-C69->last_y,1);
 C69->last_x=x;C69->last_y=y;C69->packets=*(volatile u64 *)0x61440;
 if(nx!=C69->x||ny!=C69->y){hide69();C69->x=nx;C69->y=ny;C69->moves++;show69();}
}
static void init69(void){
 if(C69->magic==SYSAI_CURSOR69_MAGIC)return;
 zero((void *)C69,256);zero((void *)SAVE69,CURSOR69_WIDTH*CURSOR69_HEIGHT*4);
 C69->magic=SYSAI_CURSOR69_MAGIC;C69->version=1;C69->sprite_width=CURSOR69_WIDTH;C69->sprite_height=CURSOR69_HEIGHT;C69->saved=SYSAI_CURSOR69_SAVED;
 *(volatile u64 *)(0x4000+9*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(0x9000ull):"memory");
 if(!S->ready){C69->error=1;return;}
 C69->screen_width=S->width;C69->screen_height=S->height;C69->x=S->width/2;C69->y=S->height/2;C69->enabled=1;show69();
}
