/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Explicitly paired, read-only diagnostics and <=512-byte data delivery to RAM.
 * PC cannot execute commands, load code or write a disk. Browser has priority.
 * HTTP is authenticated with HMAC-SHA-256/128, not encrypted.
 */
#include "../include/net44.h"
#include "../include/e1000_43.h"
#pragma clang attribute push (__attribute__((minsize)), apply_to=function)
#include "pc_auth.h"
struct PcLink {u32 magic,active,phase,error,waiting,profile,seq,attempts,received,file_bytes,files;u64 generation,last,nonce;u8 key[16],challenge[16],packet[48],digest[32],tag[32],file_hash[32],file[512],scratch[512];char base[48],url[192];};
_Static_assert(sizeof(struct PcLink)<4096,"one supervisor-only diagnostics page");
_Static_assert(sizeof(struct Frame68Info)<=384,"link pointers follow video state");
#ifndef PC
#define PC ((struct PcLink *)*(volatile u64 *)0x9588)
#endif
static int pc_unhex(const char *s,u8 *out,u32 n){for(u32 i=0;i<n*2;i++){u8 c=s[i];u32 v=c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:99;if(v>15)return 0;if(!(i&1))out[i/2]=(u8)(v<<4);else out[i/2]|=(u8)v;}return 1;}
static char *pc_hex(char *p,const void *data,u32 n){const u8 *b=data;const char *h="0123456789abcdef";for(u32 i=0;i<n;i++){*p++=h[b[i]>>4];*p++=h[b[i]&15];}*p=0;return p;}
static char *pc_decimal(char *p,u32 n){char a[10];u32 k=0;do{a[k++]=(char)('0'+n%10);n/=10;}while(n);while(k)*p++=a[--k];*p=0;return p;}
static void pc_prefix(struct PcSha *s,char kind){pc_hmac_begin(s,PC->key);pc_sha_add(s,&kind,1);pc_sha_add(s,&PC->nonce,8);if(kind!='H'&&kind!='C')pc_sha_add(s,PC->challenge,16);}
static void pc_finish(struct PcSha *s){pc_hmac_end(s,PC->key,PC->digest);}
static void pc_clear_key(void){zero(PC->key,16);}
static void pc_mute(unsigned c){(void)c;}
static void pc_cancel(void){
 volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;volatile struct Http58Control *c=http58();
 if(PC&&PC->waiting&&h->generation==PC->generation&&c->state==2&&!c->busy&&c->entry){c->busy=1;http60_refs()->refs++;((u64(*)(Output,u64,const char *))c->entry)(pc_mute,2,"http cancel");http60_refs()->refs--;if(http60_refs()->operation_ref){http60_refs()->operation_ref=0;http60_refs()->refs--;}c->busy=0;}if(PC)PC->waiting=0;
}
static void pc_snapshot(void){
 u32 *v=(void *)PC->packet;volatile struct Info *nic=(void *)SYSAI_E1000_ADDRESS;volatile u32 *p=(void *)0x88900;for(u32 i=0;i<12;i++)v[i]=0;v[0]=1;v[1]=PC->profile;
 if(!PC->profile){v[2]=MON&&MON->stats.ready?MON->stats.cpu_bp:~0u;v[3]=(u32)(*(volatile u64 *)0x6120/256);v[4]=MON?(u32)(MON->stats.total>>20):0;v[5]=S->width;v[6]=S->height;v[7]=S->bpp;v[8]=(u32)*(volatile u64 *)0xe350;v[9]=(u32)*(volatile u64 *)0xc500;v[10]=lamas_active();v[11]=PC->received;}
 else if(PC->profile==1){v[2]=p[1];v[3]=nic->state;v[4]=nic->error;v[5]=nic->link;v[6]=p[2];v[7]=p[7];v[8]=p[4];v[9]=p[6];v[10]=(u32)nic->tx;v[11]=(u32)nic->rx;}
 else if(PC->profile==2){v[2]=word(0x5004);v[3]=(u32)(*(volatile u64 *)0x6118/256);v[4]=(u32)(*(volatile u64 *)0x6120/256);v[5]=(u32)(*(volatile u64 *)0x6128/256);v[6]=W71->active;v[7]=MON?MON->owner:0;v[8]=BROW?BROW->owner:0;v[9]=LM->selected;v[10]=LM->animating;v[11]=LM->completed_us;}
 else{v[2]=PC->file_bytes;v[3]=PC->files;for(u32 i=0;i<32;i++)((u8 *)&v[4])[i]=PC->file_hash[i];}
}
static void pc_request(void){
 copy81(PC->url,PC->base,sizeof(PC->url));char *p=PC->url+len81(PC->url,48);struct PcSha h;
 if(PC->phase==1){*p++='h';*p++='/';p=pc_hex(p,&PC->nonce,8);*p++='/';pc_prefix(&h,'H');}
 else{*p++='d';*p++='/';p=pc_decimal(p,PC->seq);*p++='/';pc_snapshot();p=pc_hex(p,PC->packet,48);*p++='/';pc_prefix(&h,'D');pc_sha_add(&h,&PC->seq,4);pc_sha_add(&h,PC->packet,48);}
 pc_finish(&h);pc_hex(p,PC->digest,16);
}
static int pc_response(const char *body,u32 size){
 struct PcSha h;u8 hash[32];
 if(PC->phase==1){if(size!=69||body[0]!='C'||body[1]!='1'||body[2]!=' '||body[35]!=' '||body[68]!='\n'||!pc_unhex(body+3,PC->scratch,16)||!pc_unhex(body+36,PC->tag,16))return 0;
  pc_prefix(&h,'C');pc_sha_add(&h,PC->scratch,16);pc_finish(&h);if(!pc_equal(PC->digest,PC->tag,16))return 0;for(u32 i=0;i<16;i++)PC->challenge[i]=PC->scratch[i];PC->phase=2;return 1;}
 if(size<106||size>1152||body[0]!='A'||body[1]!='1'||body[2]!=' ')return 0;
 const char *p=body+3;u32 seq,profile,n;if(!number93(&p,&seq)||seq!=PC->seq||*p++!=' '||!number93(&p,&profile)||profile>3||*p++!=' '||!number93(&p,&n)||n>512||*p++!=' ')return 0;
 u32 chars=n?n*2:1;if((u64)(p-body)+chars+99!=size)return 0;
 if(n){if(!pc_unhex(p,PC->scratch,n))return 0;}else if(*p!='-')return 0;p+=chars;
 if(*p++!=' '||!pc_unhex(p,hash,32))return 0;p+=64;if(*p++!=' '||!pc_unhex(p,PC->tag,16)||p[32]!='\n')return 0;
 pc_prefix(&h,'A');pc_sha_add(&h,&seq,4);pc_sha_add(&h,&profile,4);pc_sha_add(&h,&n,4);pc_sha_add(&h,hash,32);pc_sha_add(&h,PC->scratch,n);pc_finish(&h);if(!pc_equal(PC->digest,PC->tag,16))return 0;
 pc_sha_init(&h);pc_sha_add(&h,PC->scratch,n);pc_sha_end(&h,PC->digest);if(!pc_equal(PC->digest,hash,32))return 0;
 if(n){if(PC->file_bytes!=n||!pc_equal(PC->file_hash,hash,32))PC->files++;PC->file_bytes=n;for(u32 i=0;i<n;i++)PC->file[i]=PC->scratch[i];for(u32 i=0;i<32;i++)PC->file_hash[i]=hash[i];}
 if(PC->seq==~0u)return 0;PC->seq++;PC->profile=profile;return 1;
}
static void pc_service(void){
 if(!PC||!PC->active)return;u64 tick=*(volatile u64 *)0xc500;volatile struct Http47Info *h=(void *)SYSAI_HTTP47_ADDRESS;
 if(BROW&&BROW->owner){pc_cancel();return;}
 if(PC->waiting){if(h->generation!=PC->generation){PC->active=0;PC->error=8;pc_clear_key();return;}
  if(h->state==H47_DONE){PC->waiting=0;if(h->status!=200||!pc_response((const char *)h->body_address,h->body_length)){PC->error=5;PC->active=0;pc_clear_key();return;}PC->received++;PC->attempts=PC->error=0;PC->url[0]=0;PC->last=tick;}
  else if(h->state==H47_FAILED||h->state==H47_UNCERTAIN){PC->waiting=0;PC->error=4;PC->last=tick;if(PC->attempts>=3){PC->active=0;pc_clear_key();}}else return;}
 if(!PC->active||tick-PC->last<100)return;PC->last=tick;
 if(h->state>=H47_DNS&&h->state<=H47_CLOSING)return;volatile struct Info *nic=(void *)SYSAI_E1000_ADDRESS;if(nic->state!=2||!nic->link)return;
 if(!PC->url[0])pc_request();if(h->start_api&&((SysaiHttpGet)h->start_api)(PC->url)){PC->generation=h->generation;PC->waiting=1;PC->attempts++;}
}
static u64 pc_command(Output out,const char *line){
 if(!PC){u64 p=allocate();if(!p){text(out,"PC sin memoria\n");return 0;}zero((void *)p,4096);pin71(p);*(volatile u64 *)0x9588=p;PC->magic=0x31435053;}
 const char *p=line+6;
 if(equal85(p," off")){pc_cancel();zero(PC,sizeof(*PC));PC->magic=0x31435053;}
 else if(*p){if(*p++!=' ')goto usage;u32 ip=0,part,port;for(u32 i=0;i<4;i++){if(!number93(&p,&part)||part>255)goto usage;ip=(ip<<8)|part;if(i<3&&*p++!='.')goto usage;}
  if(*p++!=' '||!number93(&p,&port)||!port||port>65535||*p++!=' '||len81(p,33)!=32)goto usage;
  if(!((ip>>24)==10||(ip>>20)==0xac1||(ip>>16)==0xc0a8||(ip>>16)==0xa9fe))goto usage;
  u8 key[16];if(!pc_unhex(p,key,16))goto usage;volatile struct Net44Info *net=(void *)SYSAI_NET44_ADDRESS;if(!net->configured){text(out,"PC configura ip antes\n");return 0;}
  volatile struct Info *nic=(void *)SYSAI_E1000_ADDRESS;if(!nic->init_api||!((SysaiNetInit)nic->init_api)()){text(out,"PC NIC error=");number(out,nic->error);text(out,"\n");return 0;}
  pc_cancel();zero(PC,sizeof(*PC));PC->magic=0x31435053;for(u32 i=0;i<16;i++)PC->key[i]=key[i];zero(key,16);PC->nonce=lama_tsc();PC->seq=1;PC->active=PC->phase=1;copy81(PC->base,"http://",48);char *q=PC->base+7;for(u32 i=0;i<4;i++){q=pc_decimal(q,(ip>>(24-i*8))&255);*q++=i==3?':':'.';}q=pc_decimal(q,port);*q++='/';*q=0;
 }
 text(out,"PC activo=");number(out,PC->active);text(out," fase=");number(out,PC->phase);text(out," error=");number(out,PC->error);text(out," recibidos=");number(out,PC->received);text(out," bytes-RAM=");number(out,PC->file_bytes);text(out,"\n");return PC->active;
usage:text(out,"net pc IP PUERTO CLAVE32 | net pc | net pc off\n");return 0;
}
#include "ahci.h"
__attribute__((used,noinline)) static u64 pc_entry_impl(Output out,const char *line){if(line[6]==' '&&line[7]=='a'&&line[8]=='h'&&line[9]=='c'&&line[10]=='i'&&(!line[11]||line[11]==' '))return ah_command(out,line);return pc_command(out,line);}
__attribute__((naked)) static u64 pc_entry(Output out __attribute__((unused)),const char *line __attribute__((unused))){__asm__(N45_GATE("pc_entry_impl"));}
#pragma clang attribute pop

