/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* First native TLS connection. TLS/X.509/crypto are exclusively wolfSSL 5.9.4. */
#include "tls_port/user_settings.h"
#include <wolfssl/ssl.h>
#include <wolfssl/wolfio.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include <wolfssl/wolfcrypt/error-crypt.h>
#include "../include/tls49.h"
#include "../include/tls50.h"
#include "../include/tcp46.h"
#include "../include/net44.h"
#include "../include/entropy481.h"
#include "../include/utc482.h"
#include "../include/trust52.h"
#include "tls_port/string.h"
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;typedef void (*Output)(unsigned);
static u64 arena_pte[128];
static u64 arena_owned[2];
static struct {WOLFSSL_CTX *ctx;WOLFSSL *ssl;u32 claimed,generation,entropy_error,utc_error,guard_set,initialized;u64 guard_pte;Output output;} job;
static volatile struct Tls49Info *n(void){return (void *)TLS49_INFO;}
static const volatile struct Tcp46Info *tcp(void){return (void *)SYSAI_TCP46_ADDRESS;}
static const volatile struct Tls49Bridge *bridge(void){return (void *)TLS49_BRIDGE;}
static volatile struct Entropy481Info *rng(void){return (void *)SYSAI_ENTROPY481_ADDRESS;}
static const volatile struct Utc482Info *utc(void){return (void *)SYSAI_UTC482_ADDRESS;}
static const volatile struct Net44Info *net(void){return (void *)SYSAI_NET44_ADDRESS;}
static u64 clock49(void){return *(volatile u64 *)0x8f020;}
static void service(void){((SysaiIpPoll)net()->poll_api)();((SysaiEntropyPoll)rng()->poll_api)();n()->ticks=clock49();}
static void wait49(void){service();__asm__ volatile("sti;hlt":::"memory");}
static volatile struct Tls50Api *s50(void){return (void *)TLS50_ADDRESS;}
static int expired(void){return clock49()>=n()->deadline;}
static int error49(u32 e){n()->error=e;n()->state=6;n()->authenticated=0;return 0;}
long tls_time(long *out){struct Utc482Time v;if(!((SysaiUtcRead)utc()->read_api)(&v)){job.utc_error=1;if(out)*out=-1;return -1;}n()->utc_reads++;if(out)*out=(long)v.unix_seconds;return (long)v.unix_seconds;}
unsigned int LowResTimer(void){return (unsigned int)(clock49()/100);}
unsigned int tls_lowres(void){return LowResTimer();}
int tls_seed(unsigned char *out,unsigned int size){
 u64 limit=clock49()+(s50()->active?0:200);unsigned int done=0;
 while(done<size){unsigned int z=size-done;if(z>256)z=256;
  if(((SysaiEntropyGet)rng()->get_api)(out+done,z)){done+=z;n()->rng_bytes+=z;continue;}
  if((rng()->state!=R481_READY&&rng()->state!=R481_WAIT)||clock49()>=limit||expired()){job.entropy_error=1;memset(out,0,size);return RNG_FAILURE_E;}wait49();
 }return 0;
}
static int owned(void){return job.claimed&&tcp()->generation==job.generation;}
static int io_send(WOLFSSL *ssl,char *buf,int size,void *opaque){(void)ssl;(void)opaque;service();if(expired()||!owned())return WOLFSSL_CBIO_ERR_GENERAL;
 if(tcp()->state!=T46_ESTABLISHED&&tcp()->state!=T46_CLOSE_WAIT)return WOLFSSL_CBIO_ERR_CONN_CLOSE;
 if(tcp()->tx_pending)return WOLFSSL_CBIO_ERR_WANT_WRITE;u32 z=size;if(z>512)z=512;if(z>tcp()->mss)z=tcp()->mss;if(z>tcp()->peer_window)z=tcp()->peer_window;if(!z)return WOLFSSL_CBIO_ERR_WANT_WRITE;
 int v=((int(*)(const u8 *,u32))bridge()->send)((const u8 *)buf,z);return v>0?v:WOLFSSL_CBIO_ERR_WANT_WRITE;
}
static int io_receive(WOLFSSL *ssl,char *buf,int size,void *opaque){(void)ssl;(void)opaque;service();if(expired()||!owned())return WOLFSSL_CBIO_ERR_GENERAL;
 int z=((int(*)(u8 *,u32))bridge()->receive)((u8 *)buf,(u32)size);if(z>0)return z;if(z<0)return WOLFSSL_CBIO_ERR_GENERAL;
 if(tcp()->state==T46_FAILED)return WOLFSSL_CBIO_ERR_CONN_RST;if(tcp()->state==T46_CLOSE_WAIT||tcp()->state==T46_CLOSED||tcp()->state==T46_TIME_WAIT)return WOLFSSL_CBIO_ERR_CONN_CLOSE;return WOLFSSL_CBIO_ERR_WANT_READ;
}
extern void tls_heap_init(void);
static int tls49_handshake(void){
 __asm__ volatile("sti":::"memory");tls_heap_init();n()->deadline=clock49()+2000;n()->ticks=clock49();
 if(!((SysaiEntropyInit)rng()->init_api)())return error49(3);
 u64 ready=clock49()+200;while(rng()->available<64){if((rng()->state!=R481_READY&&rng()->state!=R481_WAIT)||clock49()>=ready)return error49(3);wait49();}
 if(tls_time(0)<0)return error49(4);
 if(!((int(*)(void))bridge()->claim)())return error49(5);job.claimed=1;
 int connected=((int(*)(u32,u32))bridge()->connect)(n()->ip,n()->port);job.generation=(u32)tcp()->generation;if(!connected)return error49(6);n()->state=2;
 while(tcp()->state!=T46_ESTABLISHED){if(tcp()->state==T46_FAILED||expired())return error49(6);wait49();}
 if(wolfSSL_Init()!=WOLFSSL_SUCCESS)return error49(7);job.initialized=1;
 job.ctx=wolfSSL_CTX_new(wolfTLSv1_3_client_method());if(!job.ctx)return error49(7);
 if(wolfSSL_CTX_SetMinVersion(job.ctx,WOLFSSL_TLSV1_3)!=WOLFSSL_SUCCESS)return error49(7);
 wolfSSL_CTX_set_verify(job.ctx,WOLFSSL_VERIFY_PEER,0);
 if(wolfSSL_CTX_set_cipher_list(job.ctx,"TLS13-AES128-GCM-SHA256:ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256")!=WOLFSSL_SUCCESS)return error49(7);
 if(!trust52_apply(job.ctx))return error49(8);
 wolfSSL_CTX_SetIOSend(job.ctx,io_send);wolfSSL_CTX_SetIORecv(job.ctx,io_receive);
 job.ssl=wolfSSL_new(job.ctx);if(!job.ssl)return error49(7);
 if(wolfSSL_check_domain_name(job.ssl,(const char *)n()->hostname)!=WOLFSSL_SUCCESS)return error49(9);
 if(wolfSSL_UseSNI(job.ssl,WOLFSSL_SNI_HOST_NAME,(const char *)n()->hostname,(unsigned short)strlen((const char *)n()->hostname))!=WOLFSSL_SUCCESS)return error49(9);
 wolfSSL_set_using_nonblock(job.ssl,1);n()->state=3;
 int ret;
 for(;;){ret=wolfSSL_connect(job.ssl);if(ret==WOLFSSL_SUCCESS)break;int e=wolfSSL_get_error(job.ssl,ret);n()->wolf_error=e;
  if((e!=WOLFSSL_ERROR_WANT_READ&&e!=WOLFSSL_ERROR_WANT_WRITE)||expired()||job.utc_error||job.entropy_error){n()->verify_result=(int)wolfSSL_get_verify_result(job.ssl);return error49(expired()?10:11);}wait49();
 }
 n()->verify_result=(int)wolfSSL_get_verify_result(job.ssl);
 if(n()->verify_result||job.utc_error||job.entropy_error||tls_time(0)<0||(strcmp(wolfSSL_get_version(job.ssl),"TLSv1.2")&&strcmp(wolfSSL_get_version(job.ssl),"TLSv1.3")))return error49(11);
 n()->authenticated=1;n()->protocol=!strcmp(wolfSSL_get_version(job.ssl),"TLSv1.3")?0x0304:0x0303;n()->wolf_error=0;n()->state=4;
 /* Goal is authenticated establishment, then clean TLS close; no HTTP/application. */
 n()->deadline=clock49()+500;
 for(;;){ret=wolfSSL_shutdown(job.ssl);if(ret==WOLFSSL_SUCCESS)break;int e=wolfSSL_get_error(job.ssl,ret);
  if(ret!=WOLFSSL_SHUTDOWN_NOT_DONE&&e!=WOLFSSL_ERROR_WANT_READ&&e!=WOLFSSL_ERROR_WANT_WRITE){n()->wolf_error=e;return error49(12);}if(expired())return error49(10);wait49();
 }
 if(!((int(*)(void))bridge()->close)())return error49(12);
 while(tcp()->state!=T46_CLOSED&&tcp()->state!=T46_TIME_WAIT){if(tcp()->state==T46_FAILED||expired())return error49(12);wait49();}
 n()->state=5;n()->error=0;n()->successes++;return 1;
}
static int __attribute__((used,noinline)) tls49_worker(void){
 int ok=tls49_handshake();
 if(job.ssl){wolfSSL_free(job.ssl);job.ssl=0;}if(job.ctx){wolfSSL_CTX_free(job.ctx);job.ctx=0;}if(job.initialized){wolfSSL_Cleanup();job.initialized=0;}
 __asm__ volatile("cli":::"memory");return ok;
}
__attribute__((naked)) static int on_stack(void){__asm__("pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nmovq $0x200000,%rsp\nandq $-16,%rsp\ncall tls49_worker\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
static int arena(void){
 if(*(volatile u64 *)0x6100!=0x4d4d504941535953ull)return 0;
 for(u64 p=0x180000;p<0x200000;p+=4096){u64 e=*(volatile u64 *)(0x4000+(p>>12)*8);if(*(volatile u8 *)(0x10000+(p>>12))!=1||(e&7)!=3||(e&0x000ffffffffff000ull)!=p)return 0;arena_pte[(p-0x180000)/4096]=e;}
 memset(arena_owned,0,sizeof(arena_owned));
 for(u64 p=0x180000;p<0x200000;p+=4096){if(!((int(*)(u64))*(volatile u64 *)0x6168)(p))return 0;u64 i=(p-0x180000)/4096;arena_owned[i/64]|=1ull<<(i%64);n()->arena_pages++;}
 memset((void *)0x180000,0,0x80000);for(u64 i=0;i<128;i++){u64 p=0x180000+i*4096;*(volatile u64 *)(0x4000+(p>>12)*8)=arena_pte[i]|0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");}job.guard_pte=*(volatile u64 *)0x4f78; /* 0x4000+(0x1ef*8) */
 *(volatile u64 *)0x4f78=0;__asm__ volatile("invlpg (%0)"::"r"(0x1ef000ul):"memory");job.guard_set=1;return 1;
}
static int arena_release(void){
 if(job.guard_set){*(volatile u64 *)0x4f78=job.guard_pte;__asm__ volatile("invlpg (%0)"::"r"(0x1ef000ul):"memory");job.guard_set=0;}
 for(u64 i=0;i<128;i++)if(arena_owned[i/64]&(1ull<<(i%64))){u64 p=0x180000+i*4096;*(volatile u64 *)(0x4000+(p>>12)*8)=arena_pte[i];__asm__ volatile("invlpg (%0)"::"r"(p):"memory");memset((void *)p,0,4096);if(((int(*)(u64))*(volatile u64 *)0x6160)(p)){arena_owned[i/64]&=~(1ull<<(i%64));n()->arena_pages--;}}n()->heap_used=0;return !n()->arena_pages;
}
static int host_valid(const char *p){u64 a=(u64)p;if(a<0x1000||a>0x200000-128)return 0;for(u64 page=a&~4095ull;page<a+128;page+=4096){u64 e=*(volatile u64 *)(0x4000+(page>>12)*8);if(!(e&1)||(e&4)||(e&0x000ffffffffff000ull)!=page)return 0;}u32 label=0;
 for(u32 i=0;i<128;i++){char ch=p[i];if(!ch)return i&&label&&p[i-1]!='-';if(ch=='.'){if(!label||p[i-1]=='-')return 0;label=0;continue;}
  if(!((ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='-')||(!label&&ch=='-')||++label>63)return 0;
 }return 0;
}
static int __attribute__((used,noinline)) tls49_connect_impl(u32 ip,u32 port,const char *host){
 if(n()->arena_pages)return 0;if(!host_valid(host)||!port||port>65535)return error49(1);
 char host_copy[128];strncpy(host_copy,host,128);
 n()->state=1;n()->error=n()->authenticated=n()->protocol=0;n()->wolf_error=n()->verify_result=0;n()->rng_bytes=n()->utc_reads=n()->heap_peak=0;n()->ip=ip;n()->port=port;n()->attempts++;strncpy((char *)n()->hostname,host_copy,128);memset(&job,0,sizeof(job));
 if(bridge()->magic!=TLS49_MAGIC||bridge()->version!=1||!net()->configured)return error49(2);
 if(!arena()){arena_release();return error49(13);}int ok=on_stack();
 /* Cleanup executes on original caller stack with IF cleared. */
 
 if(job.claimed){if(!ok)((int(*)(u32))bridge()->abort)(job.generation);((void(*)(void))bridge()->release)();job.claimed=0;}
 if(!ok)n()->failures++;if(!arena_release())return error49(13);return ok;
}
__attribute__((naked)) static int tls49_connect(u32 ip __attribute__((unused)),u32 port __attribute__((unused)),const char *host __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nandq $-16,%rsp\ncall tls49_connect_impl\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
static const volatile struct Tls49Info *tls49_info(void){return n();}

/* The 0.49 diagnostic remains intact. HTTPS retains the same wolfSSL objects
   between bounded calls, switching to the reserved 64 KiB stack each time. */
static u32 phase50,close_started50,close_flush50;
static int peer_close50(void){WOLFSSL_ALERT_HISTORY h;memset(&h,0,sizeof(h));return wolfSSL_get_alert_history(job.ssl,&h)==WOLFSSL_SUCCESS&&h.last_rx.code==0&&h.last_rx.level==1;}
static void free50(void){
 if(job.ssl){wolfSSL_free(job.ssl);job.ssl=0;}
 if(job.ctx){wolfSSL_CTX_free(job.ctx);job.ctx=0;}
 if(job.initialized){wolfSSL_Cleanup();job.initialized=0;}
}
static int result50(int ret){
 int e=wolfSSL_get_error(job.ssl,ret);n()->wolf_error=e;
 if(job.utc_error||job.entropy_error||expired()){error49(expired()?10:11);return -1;}
 if(e==WOLFSSL_ERROR_WANT_READ||e==WOLFSSL_ERROR_WANT_WRITE)return 0;
 n()->verify_result=(int)wolfSSL_get_verify_result(job.ssl);error49(11);return -1;
}
static int __attribute__((used,noinline)) worker50(u64 op,u64 a,u64 b,u64 deadline){
 __asm__ volatile("sti":::"memory");n()->deadline=deadline;n()->ticks=clock49();
 if(op==T50_CANCEL){free50();return 1;}
 if(expired()||!owned()||tcp()->state==T46_FAILED){error49(10);return -1;}
 if(op==T50_STEP){
  if(phase50==0){tls_heap_init();if(!((SysaiEntropyInit)rng()->init_api)()){error49(3);return -1;}phase50=1;}
  if(phase50==1){
   ((SysaiEntropyPoll)rng()->poll_api)();
   if(rng()->state!=R481_READY&&rng()->state!=R481_WAIT){error49(3);return -1;}
   if(rng()->available<64)return 0;
   if(tcp()->state!=T46_ESTABLISHED)return 0;
   if(tls_time(0)<0){error49(4);return -1;}
   if(wolfSSL_Init()!=WOLFSSL_SUCCESS){error49(7);return -1;}job.initialized=1;
   job.ctx=wolfSSL_CTX_new(wolfTLSv1_3_client_method());if(!job.ctx){error49(7);return -1;}
   if(wolfSSL_CTX_SetMinVersion(job.ctx,WOLFSSL_TLSV1_3)!=WOLFSSL_SUCCESS){error49(7);return -1;}
   wolfSSL_CTX_set_verify(job.ctx,WOLFSSL_VERIFY_PEER,0);
   if(wolfSSL_CTX_set_cipher_list(job.ctx,"TLS13-AES128-GCM-SHA256:ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256")!=WOLFSSL_SUCCESS||!trust52_apply(job.ctx)){error49(8);return -1;}
   wolfSSL_CTX_SetIOSend(job.ctx,io_send);wolfSSL_CTX_SetIORecv(job.ctx,io_receive);
   job.ssl=wolfSSL_new(job.ctx);if(!job.ssl){error49(7);return -1;}
   int numeric=1;const char *h=(const char *)n()->hostname;for(u32 i=0;h[i];i++)if(h[i]!='.'&&(h[i]<'0'||h[i]>'9'))numeric=0;
   if((numeric?wolfSSL_check_ip_address(job.ssl,h):wolfSSL_check_domain_name(job.ssl,h))!=WOLFSSL_SUCCESS){error49(9);return -1;}
   if(!numeric&&wolfSSL_UseSNI(job.ssl,WOLFSSL_SNI_HOST_NAME,h,(unsigned short)strlen(h))!=WOLFSSL_SUCCESS){error49(9);return -1;}
   wolfSSL_set_using_nonblock(job.ssl,1);phase50=2;n()->state=3;
  }
  if(phase50==2){int ret=wolfSSL_connect(job.ssl);if(ret!=WOLFSSL_SUCCESS)return result50(ret);
   n()->verify_result=(int)wolfSSL_get_verify_result(job.ssl);
   if(n()->verify_result||job.utc_error||job.entropy_error||tls_time(0)<0||(strcmp(wolfSSL_get_version(job.ssl),"TLSv1.2")&&strcmp(wolfSSL_get_version(job.ssl),"TLSv1.3"))){error49(11);return -1;}
   n()->authenticated=1;n()->protocol=!strcmp(wolfSSL_get_version(job.ssl),"TLSv1.3")?0x304:0x303;n()->state=4;n()->wolf_error=0;phase50=3;
  }return 1;
 }
 if(phase50<3||!n()->authenticated)return -1;
 if(op==T50_WRITE){int ret=wolfSSL_write(job.ssl,(const void *)a,(int)b);if(ret>0)return ret;return result50(ret);}
 if(op==T50_READ){if(phase50>=4)return -2;if(close_flush50)return 0;int ret=wolfSSL_read(job.ssl,(void *)a,(int)b);if(ret>0)return ret;
  if(wolfSSL_get_error(job.ssl,ret)==WOLFSSL_ERROR_ZERO_RETURN&&peer_close50())return -2;
  return result50(ret);
 }
 if(op==T50_CLOSE){
  if(phase50==3){
   int both=(wolfSSL_get_shutdown(job.ssl)&3)==3;
   if(!(close_started50&&!close_flush50&&both&&peer_close50())){
    close_started50=1;int ret=wolfSSL_shutdown(job.ssl);
    if(ret!=WOLFSSL_SUCCESS){if(ret==WOLFSSL_SHUTDOWN_NOT_DONE){close_flush50=0;return 0;}int e=wolfSSL_get_error(job.ssl,ret);close_flush50=e==WOLFSSL_ERROR_WANT_WRITE;return result50(ret);}
    close_flush50=0;if(!peer_close50()){error49(12);return -1;}
   }
   if(!((int(*)(void))bridge()->close)()){error49(12);return -1;}phase50=4;
  }
  if(tcp()->state!=T46_CLOSED&&tcp()->state!=T46_TIME_WAIT)return 0;
  n()->state=5;n()->successes++;phase50=5;return 1;
 }return -1;
}
__attribute__((naked)) static int stack50(u64 op __attribute__((unused)),u64 a __attribute__((unused)),u64 b __attribute__((unused)),u64 d __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nmovq $0x200000,%rsp\nandq $-16,%rsp\ncall worker50\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
/* Validate supervisor identity-mapped buffers before entering wolfSSL. */
static int buffer50(u64 p,u64 size,int writable){
 if(!size||p<0x1000||size>16384||p>0x200000-size)return 0;
 for(u64 a=p&~4095ull;a<p+size;a+=4096){u64 e=*(volatile u64 *)(0x4000+(a>>12)*8);if(!(e&1)||(e&4)||(writable&&!(e&2))||(e&0x000ffffffffff000ull)!=a)return 0;}return 1;
}
static int __attribute__((used,noinline)) call50_impl(u64 op,u64 a,u64 b,u64 deadline){
 if(s50()->busy||op>T50_CANCEL)return -1;
 if((op==T50_WRITE||op==T50_READ)&&!buffer50(a,b,op==T50_READ))return -1;
 if(op==T50_OPEN){
  if(n()->arena_pages||s50()->active||!buffer50(a,sizeof(struct Tls50Config),0))return -1;
  const struct Tls50Config *c=(const void *)a;
  if(!host_valid(c->host)||!c->port||c->port>65535)return -1;
  char host[128];strncpy(host,c->host,128);u32 ip=c->ip,port=c->port;
  if(bridge()->magic!=TLS49_MAGIC||!net()->configured)return -1;
  memset(&job,0,sizeof(job));n()->state=1;n()->error=n()->authenticated=n()->protocol=0;n()->wolf_error=n()->verify_result=0;n()->rng_bytes=n()->utc_reads=n()->heap_peak=0;n()->attempts++;n()->ip=ip;n()->port=port;strncpy((char *)n()->hostname,host,128);
  if(!arena()){arena_release();error49(13);return -1;}
  if(!((int(*)(void))bridge()->claim)()){arena_release();error49(5);return -1;}job.claimed=1;
  int ok=((int(*)(u32,u32))bridge()->connect)(ip,port);job.generation=(u32)tcp()->generation;
  s50()->active=1;phase50=close_started50=close_flush50=0;
  if(!ok){error49(6);return -1;}n()->state=2;return 1;
 }
 if(!s50()->active)return op==T50_CANCEL?1:-1;
 s50()->busy=1;int ret=stack50(op,a,b,deadline);s50()->busy=0;
 if(op==T50_CANCEL){
  if(n()->state!=5){n()->failures++;error49(n()->error?n()->error:14);}
  if(job.claimed){if(n()->state!=5)((int(*)(u32))bridge()->abort)(job.generation);((void(*)(void))bridge()->release)();job.claimed=0;}
  s50()->active=0;if(!arena_release()){error49(13);return -1;}
 }return ret;
}
__attribute__((naked)) static int call50(u64 op __attribute__((unused)),u64 a __attribute__((unused)),u64 b __attribute__((unused)),u64 d __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nandq $-16,%rsp\ncall call50_impl\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
static Output roots_output;
static const char *roots_line;
static int __attribute__((used,noinline)) roots_worker(void){
 tls_heap_init();if(wolfSSL_Init()!=WOLFSSL_SUCCESS)return 0;__asm__ volatile("sti":::"memory");
 trust52_command(roots_output,roots_line);wolfSSL_Cleanup();__asm__ volatile("cli":::"memory");return 1;
}
__attribute__((naked)) static void roots_stack(void){__asm__("pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nmovq $0x200000,%rsp\nandq $-16,%rsp\ncall roots_worker\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
static void roots_command(Output o,const char *p){
 if(s50()->active||s50()->busy||n()->arena_pages){const char *m="ROOTS busy\n";while(*m)o(*m++);return;}
 memset(&job,0,sizeof(job));if(!arena()){arena_release();const char *m="ROOTS memory error\n";while(*m)o(*m++);return;}
 roots_output=o;roots_line=p;roots_stack();arena_release();roots_output=0;roots_line=0;
}
/* Trusted module verification uses the existing bounded crypto arena/stack. */
static int __attribute__((used,noinline)) hash_worker58(const void *p,u32 size,u8 *out){tls_heap_init();return wc_Sha256Hash(p,size,out)==0;}
__attribute__((naked)) static int hash_stack58(const void *p __attribute__((unused)),u32 size __attribute__((unused)),u8 *out __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbp\nmovq %rsp,%rbp\nmovq $0x200000,%rsp\nandq $-16,%rsp\ncall hash_worker58\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
static int hash_module58(const void *p,u32 size,u8 *out){
 if(s50()->active||s50()->busy||n()->arena_pages||!size||size>65536)return 0;
 u64 a=(u64)p;if(!((a==0x70000&&size<=65536)||(a==0x170000&&size<=32768)))return 0;
 memset(&job,0,sizeof(job));if(!arena()){arena_release();return 0;}
 int ok=hash_stack58(p,size,out);if(!arena_release())return 0;return ok;
}
static void prepare(void){*(volatile u64 *)0x88f20=(u64)hash_module58;trust52_prepare();s50()->magic=TLS50_MAGIC;s50()->version=1;s50()->size=sizeof(*s50());s50()->call_api=(u64)call50;if(n()->magic==TLS49_MAGIC)return;memset((void *)n(),0,sizeof(*n()));n()->magic=TLS49_MAGIC;n()->version=1;n()->size=sizeof(*n());n()->connect_api=(u64)tls49_connect;n()->info_api=(u64)tls49_info;}
static void text(Output o,const char *p){while(*p)o(*p++);}static void num(Output o,u64 v){char b[24];u32 z=0;do{b[z++]='0'+v%10;v/=10;}while(v);while(z)o(b[--z]);}
static void show(Output o){text(o,"TLS estado=");num(o,n()->state);text(o," error=");num(o,n()->error);text(o," wolf=");if(n()->wolf_error<0)o('-');num(o,n()->wolf_error<0?-(long)n()->wolf_error:n()->wolf_error);text(o," verificado=");num(o,n()->authenticated);text(o," TLS12=");num(o,n()->protocol==0x303);text(o," TLS13=");num(o,n()->protocol==0x304);text(o," RNG/UTC=");num(o,n()->rng_bytes);o('/');num(o,n()->utc_reads);text(o," heap_peak=");num(o,n()->heap_peak);o('\n');}
static int parse(const char **p,u32 max,u32 *out){u32 x=0,k=0;while(**p>='0'&&**p<='9'){u32 d=*(*p)++-'0';if(x>(max-d)/10)return 0;x=x*10+d;k++;}if(!k||x>max)return 0;*out=x;return 1;}
__attribute__((section(".text.entry"))) u64 tls49_run(Output o,u64 mode){prepare();if(mode==1&&o){const char *p=(void *)0x61080;if(!strcmp(p,"roots")||!strncmp(p,"roots ",6)){roots_command(o,p);return (u64)n();}if(!strcmp(p,"tls")){show(o);return (u64)n();}if(strncmp(p,"tls ",4)){text(o,"tls IP PUERTO NOMBRE | tls\n");return (u64)n();}p+=4;u32 ip=0,part,port;for(u32 i=0;i<4;i++){if(!parse(&p,255,&part))goto bad;ip=(ip<<8)|part;if(i<3&&*p++!='.')goto bad;}if(*p++!=' '||!parse(&p,65535,&port)||*p++!=' '||!host_valid(p))goto bad;
 ((int(*)(u32,u32,const char *))n()->connect_api)(ip,port,p);show(o);return (u64)n();bad:text(o,"Uso: tls A.B.C.D PUERTO NOMBRE\n");}
 return (u64)n();
}
