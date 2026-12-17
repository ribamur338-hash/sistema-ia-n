/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Resident trust boundary. No HTTP decoder or download driver is linked here. */
#include "http47_internal.h"
#include "kernel_buffer.h"
#include "../include/http58.h"
#include "http58_expected.h"
#include "download62_internal.h"
#define S (http58())
#define R (http60_refs())
static int api_get58(const char *);
static const volatile struct Http47Info *api_info58(void){return &http47()->n;}
static void publish58(void){http47()->n.start_api=(u64)api_get58;http47()->n.info_api=(u64)api_info58;}
static void placeholder(void){
 clear44(http47(),sizeof(*http47()));http47()->n.magic=SYSAI_HTTP47_MAGIC;http47()->n.version=1;http47()->n.size=sizeof(http47()->n);
 http47()->n.header_address=(u64)http47()->headers;http47()->n.body_address=(u64)http47()->body;http47()->n.content_length=~0u;publish58();
}
void http47_init(void){
 if(S->magic==HTTP58_MAGIC)return;{volatile struct Tls50Api *t=(void *)TLS50_ADDRESS;t->active=0;t->busy=0;}clear44(S,sizeof(*S));clear44(R,sizeof(*R));clear44(A62,sizeof(*A62));clear44(R63,sizeof(*R63));A62->uncertain=1;S->magic=HTTP58_MAGIC;S->version=1;S->size=sizeof(*S);placeholder();
 S->tcp[0]=(u64)tcp46_claim;S->tcp[1]=(u64)tcp46_release;S->tcp[2]=(u64)tcp46_owned_connect;S->tcp[3]=(u64)tcp46_owned_send;S->tcp[4]=(u64)tcp46_owned_receive;S->tcp[5]=(u64)tcp46_owned_close;S->tcp[6]=(u64)tcp46_owned_abort;
}
static int active58(void){u32 state=http47()->n.state;const volatile struct Tls50Api *t=(void *)TLS50_ADDRESS;return (state>=H47_DNS&&state<=H47_CLOSING)||t->active||t->busy;}
/* One reference for each executing call, plus one across asynchronous work.
 * Admission is serialized by busy on the existing single-CPU protocol gate. */
static int ref60(void){
 if(S->state!=2||R->ref_error||R->refs==~0u){R->ref_error=1;return 0;}
 R->refs++;if(R->refs>R->refs_peak)R->refs_peak=R->refs;return 1;
}
static void unref60(void){if(!R->refs){R->ref_error=2;return;}R->refs--;}
static int operation60(void){
 u32 state=http47()->n.state;
 return (state>=H47_DNS&&state<=H47_CLOSING)||http47()->claimed||http47()->tls_owned||http47()->download.active;
}
static void sync60(void){
 if(operation60()){if(!R->operation_ref&&ref60())R->operation_ref=1;}
 else if(R->operation_ref){R->operation_ref=0;unref60();}
}
static volatile u64 *pte58(u64 p){return (void *)(0x4000+(p>>12)*8);}
static void mapping58(u64 p,u64 v){*pte58(p)=v;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");}
static int release58(void){
 if(R->refs||R->operation_ref||R->ref_error)return 0;
 while(S->owned){u32 i=S->owned-1;u64 p=HTTP58_BASE+(u64)i*4096;
  if(*(volatile u8 *)(0x10000+(p>>12))!=9)return 0;
  mapping58(p,p|0x8000000000000003ull);clear44((void *)p,4096);mapping58(p,S->original_pte[i]);
  *(volatile u8 *)(0x10000+(p>>12))=2;if(!((int(*)(u64))*(volatile u64 *)0x6160)(p))return 0;S->owned--;
 }
 S->bytes=S->pages=S->entry=S->client_get_api=0;return 1;
}
static int fail58(u32 e){S->entry=0;S->failures++;S->error=e;S->state=3;release58();placeholder();return 0;}
static u32 rd58(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
static int hash58(const void *p,u32 n,const u8 *expected){
 u64 api=*(volatile u64 *)0x88f20;u8 digest[32];return api&&((int(*)(const void *,u32,u8 *))api)(p,n,digest)&&equal44(digest,expected,32);
}
static u64 call58(Output out,u64 op,const char *line){
 if(S->busy||!ref60())return 0;
 S->busy=1;u64 ok=((u64(*)(Output,u64,const char *))S->entry)(out,op,line);
 sync60();unref60();S->busy=0;return ok;
}
static int load58(void){
 if(S->state==2)return 1;if(S->owned||R->refs||R->ref_error||S->busy||active58())return 0;S->busy=1;S->state=1;S->error=0;
 u64 read=*(volatile u64 *)0x88f28;
 if(!read){S->busy=0;return fail58(6);}
 u64 length=((u64(*)(const char *))read)("HTTPS58.MOD");const u8 *file=(void *)0x70000;
 if(length!=HTTP58_FILE_BYTES){S->busy=0;return fail58(1);}
 if(!hash58(file,(u32)length,http58_file_hash)){S->busy=0;return fail58(2);}
 if(!equal44(file,(const u8 *)"SYSAIH58",8)||rd58(file+8)!=1||rd58(file+12)!=length||rd58(file+16)!=HTTP58_CODE_BYTES||rd58(file+20)>=HTTP58_CODE_BYTES){S->busy=0;return fail58(3);}
 for(u32 i=24;i<64;i++)if(file[i]){S->busy=0;return fail58(3);}
 u32 pages=(HTTP58_CODE_BYTES+4095)/4096;if(!pages||pages>8){S->busy=0;return fail58(4);}
 for(u32 i=0;i<pages;i++){
  u64 p=HTTP58_BASE+(u64)i*4096,e=*pte58(p);
  if(*(volatile u8 *)(0x10000+(p>>12))!=1||(e&7)!=3||(e&0x000ffffffffff000ull)!=p){S->busy=0;return fail58(4);}S->original_pte[i]=e;
 }
 for(u32 i=0;i<pages;i++){
  u64 p=HTTP58_BASE+(u64)i*4096;
  if(!((int(*)(u64))*(volatile u64 *)0x6168)(p)){S->busy=0;return fail58(4);}
  *(volatile u8 *)(0x10000+(p>>12))=9;S->owned++;mapping58(p,p|0x8000000000000003ull);clear44((void *)p,4096);
 }
 copy44((void *)HTTP58_BASE,file+64,HTTP58_CODE_BYTES);
 if(!hash58((void *)HTTP58_BASE,HTTP58_CODE_BYTES,http58_code_hash)){S->busy=0;return fail58(2);}
 for(u32 i=0;i<pages;i++){u64 p=HTTP58_BASE+(u64)i*4096;mapping58(p,(S->original_pte[i]&~(0x8000000000000006ull))|1);}
 S->bytes=HTTP58_CODE_BYTES;S->pages=pages;S->entry=HTTP58_BASE+rd58(file+20);S->state=2;S->busy=0;
 if(!call58(0,0,0))return fail58(3);
 S->client_get_api=http47()->n.start_api;
 if(S->client_get_api<HTTP58_BASE||S->client_get_api>=HTTP58_BASE+HTTP58_CODE_BYTES)return fail58(3);
 publish58();S->loads++;return 1;
}
static int __attribute__((used,noinline)) api_get58_impl(const char *url){
 if(S->busy||active58())return 0;
 u64 p=(u64)url;int valid=p>=0x5000&&p<=0x200000-192;
 if(valid)for(u64 a=p&~4095ull;a<p+192;a+=4096){if(!kernel_buffer_page(a,0)){valid=0;break;}}
 char copy[192];u32 i=0;
 if(valid){for(;i<191&&url[i];i++)copy[i]=url[i];copy[i]=0;if(url[i])valid=0;}
 if(!valid){http47()->n.state=H47_FAILED;http47()->n.error=H47_URL;return 0;}
 if(!load58()){http47()->n.state=H47_FAILED;http47()->n.error=H47_MODULE;return 0;}
 if(!ref60())return 0;S->busy=1;int ok=((int(*)(const char *))S->client_get_api)(copy);sync60();unref60();S->busy=0;return ok;
}
__attribute__((naked)) static int api_get58(const char *url __attribute__((unused))){__asm__(N45_GATE("api_get58_impl"));}
/* Only resident callers may retire code, after the module frame has returned.
 * Keep HTTP data/results and resident API gates valid across automatic retirement. */
static void idle59(void){
 if(S->state!=2||R->refs||R->operation_ref||R->ref_error||S->busy||active58()||http47()->claimed||http47()->tls_owned||http47()->download.active)return;
 S->entry=S->client_get_api=0;publish58();
 if(release58()){S->state=0;S->error=0;}else{S->state=3;S->error=4;}
}
void http47_tick(void){if(S->state==2&&!S->busy){call58(0,1,0);idle59();}}
static int eq58(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void text58(Output o,const char *p){while(*p)o(*p++);}
static void num58(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}
static void status58(Output o){text58(o,"HTTPS module state=");num58(o,S->state);text58(o," error=");num58(o,S->error);text58(o," loads=");num58(o,S->loads);text58(o," pages=");num58(o,S->pages);text58(o," bytes=");num58(o,S->bytes);text58(o," refs=");num58(o,R->refs);text58(o," peak=");num58(o,R->refs_peak);text58(o," ref_error=");num58(o,R->ref_error);o('\n');}
void http47_console(Output o,const char *line){
 if(eq58(line,"http module")){status58(o);return;}
 if(eq58(line,"http unload")){
  if(R->refs||R->operation_ref||R->ref_error||S->busy||active58()){text58(o,"HTTPS module busy\n");return;}
  placeholder();if(!release58()){S->error=4;S->state=3;}else{S->state=0;S->error=0;}status58(o);return;
 }
 if(line[0]=='h'&&line[1]=='t'&&line[2]=='t'&&line[3]=='p'&&line[4]==' '&&line[5]=='h'&&line[6]=='t'&&line[7]=='t'&&line[8]=='p'){
  int ok=api_get58(line+5);(void)ok;if(S->state==2)call58(o,2,"http");else status58(o);return;
 }
 if(!load58()){status58(o);return;}call58(o,2,line);
}

void http58_boot63(Output o){
 if(load58())call58(o,4,0);else {const char *p="DOWNLOAD recovery unavailable; writes blocked\n";while(*p)o(*p++);}
 idle59();
}
