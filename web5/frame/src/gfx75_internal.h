/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Two demand-loaded applications; only supervisor copies enter the compositor. */
static volatile struct Gfx75 *app76(u32 id){u64 base=*(volatile u64 *)0x95e0;return base&&id<WINDOWS95?(volatile struct Gfx75 *)(base+id*1024):0;}
#include "controls93_internal.h"
static u8 in75(u16 p){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(p));return v;}
static void out75(u16 p,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static void run75(void){u8 pic=in75(0x21),aux=in75(0xa1);((u64(*)(u64))*(volatile u64 *)0xc548)(1);out75(0xa1,aux);out75(0x21,pic);}
static int remote_kind75(u32 id){volatile struct Gfx75 *g=app76(id);return g&&g->active&&!g->closing&&g->slot==id;}
static u64 blocked80(u32 id){return *(volatile u64 *)(0xc100ull+(id+2)*64)==3;}
static struct Reply74 remote75(const struct Message74 *m){
 struct Reply74 r={1,0,0xf0f4ff};volatile struct Gfx75 *g=app76(m->window);if(!g||!g->active)return r;
 if(m->type==DRAW74){if(browser_window(m->window)){r.rgb=0x061323;return r;}if(monitor_window(m->window)){r.rgb=monitor_pixel((u32)m->x,(u32)m->y);return r;}if(g->valid){for(u32 i=0;i<g->frame.count;i++){volatile struct Rect75 *q=&g->frame.rect[i];if(m->x>=q->x&&m->y>=q->y&&(u32)m->x-q->x<q->w&&(u32)m->y-q->y<q->h)r.rgb=q->rgb;}
  if(g->controls.magic==GUI93_MAGIC&&g->controls.version==2)for(u32 i=0;i<g->controls.count;i++){
   volatile struct Control93 *q=&items96(g)[i];if(m->x>=q->x&&m->y>=q->y&&(u32)m->x-q->x<q->w&&(u32)m->y-q->y<q->h){
    r.rgb=(q->flags&ENABLED93)?(q->role==TOGGLE93&&q->value?0x227755:0x334a66):0x555555;
    if(m->x==q->x||m->y==q->y||(u32)m->x-q->x==q->w-1||(u32)m->y-q->y==q->h-1)r.rgb=0x88ccee;
    char label[13];for(u32 j=0;j<13;j++)label[j]=q->label[j];r.rgb=font_pixel74(m->x,m->y,q->x+3,q->y+3,label,0xffffff,r.rgb);
   }
  }
  char t[20];for(u32 i=0;i<20;i++)t[i]=g->frame.text[i];r.rgb=font_pixel74(m->x,m->y,g->frame.text_x,g->frame.text_y,t,0x142638,r.rgb);}return r;}
 if(monitor_window(m->window)&&m->type!=CREATE74&&m->type!=CLOSE74&&!(m->type==KEY74&&m->key==0))return r;
 if(blocked80(m->window)){if(m->type==CLOSE74)g->closing=2;else {g->dropped++;if(m->type==KEY74&&m->key==27)r.actions=BLUR74;}return r;}
 if(g->count==8||g->sequence==0xffffffff){g->dropped++;g->closing=2;g->error=8;return r;}
 u32 h=g->head;g->queue[h].sequence=++g->sequence;g->queue[h].message=*m;g->head=(h+1)&7;g->count++;g->requests++;
 if(m->type==CLOSE74)g->closing=1;return r;
}
static u32 validate75(volatile struct Gfx75 *g){
 if(!g||g->slot>=WINDOWS95||g!=app76(g->slot)||!g->active||g->closing==2)return 0;
 volatile struct Frame75 *f=&g->scratch;u32 ok=g->waiting&&f->version==1&&f->sequence==g->delivered&&f->count<=2&&!(f->actions&~31u)&&(f->actions&3)!=3&&(f->actions&12)!=12;
 for(u32 i=0;i<f->count&&i<2;i++){volatile struct Rect75 *q=&f->rect[i];if(!q->w||!q->h||(u32)q->x+q->w>196||(u32)q->y+q->h>94||q->rgb>0xffffff)ok=0;}
 u32 n=0;for(;n<20&&f->text[n];n++)if((u8)f->text[n]<32||(u8)f->text[n]>126)ok=0;
 if(n==20||(u32)f->text_x+n*8>196||(u32)f->text_y+16>94)ok=0;
 if(!ok){g->rejected++;return 0;}g->frame=*f;snapshot93(g);g->valid=1;g->waiting=0;g->last_reply=f->sequence;g->response=1;g->replies++;return 1;
}
static void detach76(u32 id){
 volatile struct Gfx75 *g=app76(id);if(!g)return;
 drop96(g);g->active=0;g->valid=0;g->context=0;g->generation=0;g->head=g->tail=g->count=g->waiting=g->response=g->delivered=g->sequence=g->closing=0;
 zero((void *)&g->controls,sizeof(g->controls));zero((void *)&g->frame,sizeof(g->frame));zero((void *)g->queue,sizeof(g->queue));zero((void *)&g->scratch,sizeof(g->scratch));
 if(W71->binding74[id]==2){if(W71->capture74==id+1)W71->capture74=0;if(W71->focus74==id+1)W71->focus74=0;W71->window[id].open=0;W71->binding74[id]=0;W71->drag=0;if(W71->top==id)W71->top=top95();region71(W71->window[id].x,W71->window[id].y,id);all71();if(!any95())dispose71();}
 browser_drop(id);if(monitor_window(id)){MON->owner=0;MON->valid=0;}
 u32 live=0;for(u32 i=0;i<WINDOWS95;i++)if(app76(i)&&app76(i)->active)live++;if(!live){u64 p=*(volatile u64 *)0x95e0;*(volatile u64 *)0x95e0=0;*(volatile u8 *)(0x10000+(p>>12))=2;release(p);}
}
static void stop76(u32 id){volatile struct Gfx75 *g=app76(id);if(!g||!g->active)return;g->closing=2;if(!((u64(*)(u64))*(volatile u64 *)0xc550)(id+2)){g->error=15;return;}detach76(id);}
static void stop75(void){for(u32 i=0;i<WINDOWS95;i++)stop76(i);}
static void service75(void){
 for(u32 budget=0;budget<8;budget++){
  u32 work=0;for(u32 id=0;id<WINDOWS95;id++){volatile struct Gfx75 *g=app76(id);if(g&&g->active){if(g->closing==2)stop76(id);else if((!blocked80(id)&&(g->count||g->waiting))||g->response)work=1;}}
  if(!work)return;run75();
  for(u32 id=0;id<WINDOWS95;id++){volatile struct Gfx75 *g=app76(id);if(!g||!g->active)continue;
   if(g->response){g->response=0;if(W71->window[id].open&&W71->binding74[id]==2){if(browser_window(id)){browser_damage();}else if(monitor_window(id)){monitor_damage(id);}else{struct Reply74 r={1,g->frame.actions,0};if(W71->top!=id)r.actions&=~(FOCUS74|CAPTURE74);if(W71->capture74!=id+1)r.actions&=~RELEASE74;if(W71->focus74!=id+1)r.actions&=~BLUR74;apply74(id,r);region71(W71->window[id].x,W71->window[id].y,id);}}}
   if(!*(volatile u64 *)(0xc110ull+(id+2)*64)){
    u64 count=*(volatile u64 *)0xe350;if(count>g->faults_base){volatile u64 *record=(void *)(0xe600+(count>16?15:count-1)*64);if(record[0]==id+2){g->vector=record[1];g->fault_error=record[2];g->cr2=record[4];g->error=9;}}
    detach76(id);
   }
  }
 }
}
static void start76(const char *name,u32 parameter){
 *(volatile u32 *)0x9594=0;if(parameter==100&&(!MON||MON->owner||S->width<700||S->height<430)){*(volatile u32 *)0x9594=30;return;}if(!S->ready){*(volatile u32 *)0x9594=1;return;}
 u32 id=WINDOWS95;for(u32 i=0;i<WINDOWS95;i++)if(!W71->window[i].open&&(!app76(i)||!app76(i)->active)){id=i;break;}
 if(id==WINDOWS95){*(volatile u32 *)0x9594=4;return;}
 if(!app76(0)){u64 p=allocate();if(!p){*(volatile u32 *)0x9594=2;return;}pin71(p);*(volatile u64 *)0x95e0=p;zero((void *)p,4096);}
 volatile struct Gfx75 *g=app76(id);zero((void *)g,1024);g->slot=id;
 u32 err=((u32(*)(u64,const char *))*(volatile u64 *)0x95f0)(id+2,name);if(err){g->error=20+err;*(volatile u32 *)0x9594=20+err;return;}
 g->magic=0x3637434941535953ull;g->context=*(volatile u64 *)(0xc110ull+(id+2)*64);g->generation=*(volatile u64 *)(0xc138ull+(id+2)*64);g->faults_base=*(volatile u64 *)0xe350;
 *(volatile u32 *)g->context=parameter;if(parameter==6)*(volatile u64 *)(g->context+8)=S->physical;
 for(u32 i=0;i<12&&name[i];i++)g->name[i]=name[i];g->active=1;if(parameter==101&&!browser_prepare(id)){g->error=31;stop76(id);return;}if(parameter==100){MON->owner=id+1;MON->valid=0;MON->next=0;MON->previous=lama_tsc();MON->previous_idle=MON->idle;for(u32 i=0;i<6;i++)MON->previous_process[i]=MON->process[i];}
 if(!prepare71()||!send74(CREATE74,id,0,0,0,0,0,0).handled){g->error=13;stop76(id);return;}
 focus74(0);cancel74();volatile struct Window71 *w=&W71->window[id];w->x=browser_window(id)?0:(S->width-width71(id))/2+id*70;w->y=browser_window(id)?0:40+id*60;w->open=1;raise95(id);if(!browser_window(id))all71();
}
static void start75(u32 mode){start76("DEMO.BIN",mode);}

