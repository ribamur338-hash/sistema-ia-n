/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/memory77.h"
#include "../include/heap78.h"
#include "../include/shared79.h"
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
static u32 monitor_bp(u64 n,u64 total){return total?(u32)(n*10000/total):0;}
static u64 monitor_us(u64 ticks,u64 rate){return ticks/rate*1000000+(ticks%rate)*1000000/rate;}
static int64_t monitor_call(u32 op,u64 address);
static void monitor_init(void){u64 p=allocate();if(!p)return;zero((void *)p,4096);pin71(p);*(volatile u64 *)0x95a0=p;*(volatile u64 *)0x95a8=(u64)monitor_call;MON->start=lama_tsc();MON->previous=MON->start;MON->stats.version=1;MON->stats.cpus=1;}
static u64 monitor_owned(u32 id){
 if(!*(volatile u64 *)(0xc110ull+id*64))return 0;u64 pages=1;const volatile u64 *meta=(void *)(0xe400ull+id*64);for(u32 i=0;i<7;i++)if(meta[i])pages++;
 const volatile struct Memory77 *m=(void *)(MEMORY77_BASE+id*512);if(m->magic==MEMORY77_MAGIC)pages+=m->code_pages+m->data_pages+m->stack_pages-3;
 const volatile struct Heap78 *h=(void *)(HEAP78_DESC_BASE+id*512);if(h->magic==HEAP78_MAGIC)pages+=h->used;
 const volatile struct Shared79 *s=(void *)*(volatile u64 *)SHARED79_CONTROL;if(s)for(u32 i=0;i<SHARED79_OBJECTS;i++)if(s->object[i].handle&&s->object[i].owner==id&&s->object[i].owner_epoch==*(volatile u64 *)(0xc138ull+id*64))pages+=s->object[i].pages;
 return pages*4096;
}
static void monitor_sample(void){
 volatile struct MonitorState *n=MON;if(!n)return;if(!n->frequency){if(!lama_clock())return;n->frequency=LM->frequency;}u64 now=lama_tsc(),duration=now-n->previous;
 u64 idle=n->idle+(n->idle_start?now-n->idle_start:0),di=idle-n->previous_idle;if(di>duration)di=duration;
 volatile struct MonitorStats *s=&n->stats;u64 physical=0;u32 count=word(0x5004);for(u32 i=0;i<count&&i<128;i++){const volatile u64 *e=(void *)(0x5010ull+i*24);if(*(volatile u32 *)((u64)e+16)==1&&(*(volatile u32 *)((u64)e+20)&1))physical+=e[1];}
 s->total=physical;s->free=*(volatile u64 *)0x6120*4096;s->used=physical>=s->free?physical-s->free:0;u64 managed=*(volatile u64 *)0x6118*4096;s->unmanaged=physical>=managed?physical-managed:0;s->ram_bp=monitor_bp(s->used,s->total);
 s->time_us=monitor_us(now-n->start,n->frequency);s->interval_us=monitor_us(duration,n->frequency);
 u32 ready=duration>=n->frequency;s->ready=ready;s->cpu_bp=ready?monitor_bp(duration-di,duration):0xffffffffu;s->count=1;
 u64 owned=0,charged=0;for(u32 id=0;id<6;id++){
  u64 ticks=n->process[id];if(n->dispatch_start&&n->dispatch_id==id)ticks+=now-n->dispatch_start;
  u64 delta=ticks-n->previous_process[id];charged+=delta;if(ready)n->previous_process[id]=ticks;
  u64 bytes=monitor_owned(id);owned+=bytes;if(!bytes&&!delta)continue;volatile struct MonitorRow *row=&s->row[s->count++];zero((void *)row,sizeof(*row));row->id=id;row->state=bytes?*(volatile u32 *)(0xc100ull+id*64):4;row->epoch=*(volatile u64 *)(0xc138ull+id*64);row->ticks=ticks;row->bytes=bytes;row->cpu_bp=ready?monitor_bp(delta>duration?duration:delta,duration):0xffffffffu;
  const char *name=id==0?"Servicio acumulador":id==1?"Asistente IA":"Aplicacion CPL3";if(id>=2&&app76(id-2)&&app76(id-2)->name[0])name=(const char *)app76(id-2)->name;copy81(row->name,name,24);
 }
 volatile struct MonitorRow *k=&s->row[0];zero((void *)k,sizeof(*k));k->id=0xffffffffu;k->state=1;k->ticks=(now-n->start)-idle;for(u32 i=0;i<6;i++)if(k->ticks>=n->process[i])k->ticks-=n->process[i];k->bytes=s->used>=owned?s->used-owned:0;copy81(k->name,"Nucleo y reservas",24);u64 busy=duration-di;k->cpu_bp=ready?monitor_bp(busy>charged?busy-charged:0,duration):0xffffffffu;
 if(ready){n->previous=now;n->previous_idle=idle;s->sequence=++n->sequence;n->ext=((u64(*)(u64,u64))EXT_VA)(3,n->ext);}n->next=now+n->frequency;
}
static void monitor_service(void){
 volatile struct MonitorState *n=MON;if(!n)return;if(n->next&&lama_tsc()<n->next)return;monitor_sample();if(!n->owner)return;u32 id=n->owner-1;volatile struct Gfx75 *g=app76(id);if(!g||!g->active){n->owner=n->valid=0;return;}
 if(g->closing)return;
 if(!g->count&&!g->waiting){struct Message74 m={KEY74,id,0,0,0,0,0,0,0};remote75(&m);n->wake_count++;}
}
static int monitor_authorized(void){u64 id=*(volatile u64 *)0xe308;return MON&&MON->owner&&id==MON->owner+1&&monitor_window((u32)id-2)&&app76((u32)id-2)&&app76((u32)id-2)->active&&!app76((u32)id-2)->closing;}
/* Call 20 checks a 2048-byte user buffer and gets the page MONDAT.MOD keeps (ext, from hook op 3). */
static int64_t monitor_query(u64 address){if(!monitor_authorized()||!MON->ext)return -1;const u8 *s=(const u8 *)MON->ext;u8 *d=(void *)address;for(u32 i=0;i<2048;i++)d[i]=s[i];return 2048;}
static int64_t monitor_publish(u64 address){
 if(!monitor_authorized())return -1;volatile struct Gfx75 *g=app76(MON->owner-1);const u8 *s=(void *)address;volatile u8 *d=(void *)&MON->scratch;for(u32 i=0;i<sizeof(struct MonitorView);i++)d[i]=s[i];
 if(!g->waiting||MON->scratch.version!=1||MON->scratch.sequence!=g->delivered){MON->rejects++;return -22;}
 for(u32 r=0;r<16;r++){u32 i=0;for(;i<80&&MON->scratch.line[r][i];i++){u8 c=(u8)MON->scratch.line[r][i];if(c<32||(c>126&&(c<176||c>223))){MON->rejects++;return -22;}}if(i==80){MON->rejects++;return -22;}}
 for(u32 r=0;r<16;r++)for(u32 col=0;col<80;col++)if(MON->front.line[r][col]!=MON->scratch.line[r][col])MON->dirty[r][col/8]|=(u8)(1u<<(col%8));
 for(u32 i=0;i<sizeof(struct MonitorView);i++)((volatile u8 *)&MON->front)[i]=((volatile u8 *)&MON->scratch)[i];MON->valid=1;MON->publishes++;g->waiting=0;g->response=1;g->frame.actions=0;g->replies++;return 0;
}
/* Called directly on the protected syscall stack. The graphical service may
 * already be suspended on N45's stack; entering that gate here would overwrite it. */
static int64_t monitor_call(u32 op,u64 address){return op==28?monitor_query(address):op==29?monitor_publish(address):-38;}
static u32 monitor_pixel(u32 x,u32 y){
 u32 color=0x0b1828;if(y>=8&&x>=10){u32 row=(y-8)/23,col=(x-10)/8,dy=(y-8)%23;if(MON&&MON->valid&&row<16&&col<80&&dy<16){u8 c=(u8)MON->front.line[row][col];if(c&&byte(0xb000+(u32)c*16+dy)&(128>>((x-10)%8)))color=row==0?0x8de9ff:row==6?0x79bcdd:0xd6e8f0;}}return color;
}
static void monitor_damage(u32 id){
 if(!MON)return;u32 wx=W71->window[id].x+12,wy=W71->window[id].y+32;
 for(u32 row=0;row<16;row++)for(u32 col=0;col<80;col++)if(MON->dirty[row][col/8]&(1u<<(col%8))){
  for(u32 y=0;y<16;y++)for(u32 x=0;x<8;x++){u32 px=wx+col*8+x,py=wy+row*23+y;output71(px,py,composed71(px,py));}MON->dirty[row][col/8]&=(u8)~(1u<<(col%8));
 }
}
#pragma clang attribute pop
