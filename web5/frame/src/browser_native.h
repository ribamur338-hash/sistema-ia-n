/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/http47.h"
#include "../include/http58.h"
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
static int64_t browser_call(u32 op,u64 address);
static void browser_init(void){u64 p=allocate();if(!p)return;zero((void *)p,4096);pin71(p);*(volatile u64 *)0x9598=p;BROW->call=(u64)browser_call;}
static int browser_prepare(u32 id){if(!BROW||BROW->owner||BROW->active)return 0;u64 a=allocate(),b=allocate();if(!a||!b){release(a);release(b);return 0;}zero((void *)a,4096);zero((void *)b,4096);pin71(a);pin71(b);BROW->front=a;BROW->scratch=b;BROW->owner=id+1;BROW->valid=0;BROW->dirty=2;BROW->last_tick=0;BROW->big=(u32)((u64(*)(u64,u64))EXT_VA)(1,id);return 1;}
static void browser_mute(unsigned c){(void)c;}
static void browser_cancel(void){
 volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;volatile struct Http58Control *c=http58();if(BROW->active&&h->generation==BROW->generation&&c->state==2&&!c->busy&&c->entry){c->busy=1;http60_refs()->refs++;((u64(*)(Output,u64,const char *))c->entry)(browser_mute,2,"http cancel");http60_refs()->refs--;if(http60_refs()->operation_ref){http60_refs()->operation_ref=0;http60_refs()->refs--;}c->busy=0;}BROW->active=0;
}
static void browser_drop(u32 id){if(!browser_window(id))return;browser_cancel();u64 a=BROW->front,b=BROW->scratch;BROW->owner=BROW->valid=BROW->pending=BROW->dirty=0;BROW->front=BROW->scratch=0;zero((void *)&BROW->request,sizeof(BROW->request));zero((void *)&BROW->response,sizeof(BROW->response));zero((void *)((u64)BROW+3584),512);for(u32 i=0;i<2;i++){u64 p=i?b:a;if(p){*(volatile u8 *)(0x10000+(p>>12))=2;release(p);}}}
static u32 browser_string(const volatile char *s,u32 cap){for(u32 i=0;i<cap;i++){u8 c=(u8)s[i];if(!c)return 1;if(c<32)return 0;}return 0;}
static int browser_blocked(const char *url){
 const char *s=prefix86(url,"https://")?url+8:prefix86(url,"http://")?url+7:0;if(!s)return 1;char host[128];u32 n=0;while(s[n]&&s[n]!='/'&&s[n]!=':'&&s[n]!='?'&&s[n]!='#'){u8 c=(u8)s[n];if(n==127||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='.'))return 1;host[n]=(char)(c>='A'&&c<='Z'?c+32:c);n++;}if(!n)return 1;host[n]=0;
 const char blocked[6][26]={"doubleclick.net","google-analytics.com","googlesyndication.com","adnxs.com","scorecardresearch.com","facebook.net"};
 for(u32 i=0;i<6;i++){u32 k=len81(blocked[i],128);if(n>=k&&equal85(host+n-k,blocked[i])&&(n==k||host[n-k-1]=='.'))return 1;}return 0;
}
static int browser_auth(void){u64 id=*(volatile u64 *)0xe308;return BROW&&BROW->owner&&id==BROW->owner+1&&app76((u32)id-2)&&app76((u32)id-2)->active&&!app76((u32)id-2)->closing;}
static int64_t browser_call(u32 op,u64 address){
 if(!browser_auth())return -1;
 if(op==22){const struct BrowserRequest *r=(void *)address;if(r->version!=1||r->operation>1||!r->token||r->reserved||!browser_string(r->url,192)||!browser_string(r->cookie,128))return -22;if(!r->operation&&browser_blocked(r->url)){BROW->denied++;return -13;}if(BROW->pending)return -11;for(u32 i=0;i<sizeof(*r);i++)((volatile u8 *)&BROW->request)[i]=((const u8 *)r)[i];BROW->pending=1;return 0;}
 if(op==23){volatile struct BrowserResponse *r=&BROW->response;r->version=1;r->width=S->width;r->height=S->height;if(BROW->big)r->flags|=BIG_READY_FLAG;if(MON&&MON->frequency)r->time_ms=monitor_us(lama_tsc()-MON->start,MON->frequency)/1000;for(u32 i=0;i<sizeof(*r);i++)((u8 *)address)[i]=((volatile u8 *)r)[i];return sizeof(*r);}
 if(op==24){volatile struct BrowserView *v=(void *)BROW->scratch;for(u32 i=0;i<sizeof(*v);i++)((volatile u8 *)v)[i]=((const u8 *)address)[i];volatile struct Gfx75 *g=app76(BROW->owner-1);
  if(!g->waiting||v->version!=1||v->sequence!=g->delivered||v->flags&~127u||!v->tabs||v->tabs>4||v->active>=v->tabs||!browser_string(v->url,192)||!browser_string(v->status,128))return -22;
  for(u32 i=0;i<4;i++)if(!browser_string(v->title[i],24))return -22;for(u32 i=0;i<28;i++)if(!browser_string(v->line[i],96)||v->style[i]>2||v->row_link[i]>24)return -22;
  volatile struct BrowserView *f=(void *)BROW->front;u32 dirty=BROW->valid?0:2,first=192,last=0;
  for(u32 i=8;i<sizeof(*v);i++)if(((volatile u8 *)v)[i]!=((volatile u8 *)f)[i]){if(i>=448)dirty|=2;else if(i>=320)dirty|=8;else if(i>=32&&i<224){dirty|=4;u32 k=i-32;if(k<first)first=k;if(k>last)last=k;}else if(i>=224||i<20)dirty|=1;}
  if(((f->flags^v->flags)&B_HOME)||(((f->flags^v->flags)&B_BAR)&&!(v->flags&B_HOME)))dirty|=2;if((f->flags^v->flags)&B_EDIT){dirty|=20;first=0;last=191;}
  if(first<192){if(!(BROW->dirty&4)){BROW->url_first=first;BROW->url_last=last;}else{if(first<BROW->url_first)BROW->url_first=first;if(last>BROW->url_last)BROW->url_last=last;}}
  for(u32 i=0;i<sizeof(*v);i++)((volatile u8 *)f)[i]=((volatile u8 *)v)[i];BROW->valid=1;BROW->dirty|=dirty;BROW->publishes++;g->waiting=0;g->response=1;g->frame.actions=0;g->replies++;return 0;
 }
 return -38;
}
static void browser_result(void){
 volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;volatile struct BrowserResponse *r=&BROW->response;r->version=1;r->token=BROW->token;r->state=h->state;r->error=h->error;r->status=h->status;r->flags=h->flags;r->width=S->width;r->height=S->height;
 r->header_bytes=h->header_length<=1024?h->header_length:0;r->body_bytes=h->body_length;if((h->flags&H47_SECURE)&&!(h->flags&H47_AUTHENTICATED)){r->header_bytes=r->body_bytes=0;}
 for(u32 i=0;i<r->header_bytes;i++)r->headers[i]=((volatile char *)h->header_address)[i];
}
static void browser_service(void){
 if(!BROW)return;volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;
 if(BROW->pending){browser_cancel();BROW->token=BROW->request.token;zero((void *)&BROW->response,sizeof(BROW->response));BROW->response.token=BROW->token;BROW->pending=0;
  if(BROW->request.operation){BROW->response.state=H47_FAILED;BROW->response.error=H47_CANCEL;}
  else if(h->state>=H47_DNS&&h->state<=H47_CLOSING){BROW->response.state=H47_FAILED;BROW->response.error=H47_BUSY;}
  else{BROW->fetches++;int ok=h->start_api&&((SysaiHttpGet)h->start_api)((const char *)BROW->request.url);BROW->generation=h->generation;BROW->active=ok;u32 n=len81((const char *)BROW->request.cookie,128);
   if(ok&&BROW->big){*(volatile u64 *)(SYSAI_HTTP47_ADDRESS+4064)=BIG_KVA+BIG_SINK;*(volatile u32 *)(SYSAI_HTTP47_ADDRESS+4072)=BIG_SINK_BYTES;}
   if(ok&&n){volatile u32 *len=(void *)(SYSAI_HTTP47_ADDRESS+368);volatile u8 *req=(void *)(SYSAI_HTTP47_ADDRESS+444);u32 at=*len;if(at>=4&&at+n+10<=384){at-=2;const char *prefix="Cookie: ";for(u32 i=0;i<8;i++)req[at++]=(u8)prefix[i];for(u32 i=0;i<n;i++)req[at++]=(u8)BROW->request.cookie[i];req[at++]='\r';req[at++]='\n';req[at++]='\r';req[at++]='\n';*len=at;}}
   browser_result();
  }
 }
 if(BROW->active){if(h->generation!=BROW->generation){BROW->active=0;BROW->response.state=H47_FAILED;BROW->response.error=H47_OWNER;}else{browser_result();if(h->state==H47_DONE||h->state==H47_FAILED||h->state==H47_UNCERTAIN)BROW->active=0;}}
 if(BROW->owner){u32 id=BROW->owner-1;volatile struct Gfx75 *g=app76(id);u64 tick=*(volatile u64 *)0xc500;if(g&&g->active&&!g->closing&&tick-BROW->last_tick>=2&&!g->count&&!g->waiting){struct Message74 m={KEY74,id,0,0,0,0,0,0,0};remote75(&m);BROW->last_tick=tick;}}
}
#pragma clang attribute pop


