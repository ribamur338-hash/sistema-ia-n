/* TLS for the browser's own connections (tls.h): wolfSSL over WEB.MOD's sockets, non-blocking.
 * Certificates are checked against the roots Windows trusts (red/raices.bin, scripts/raices_navegador.ps1),
 * with the host name (SNI and the certificate's names) and the date. Memory: its own 2 MiB, fresh at each
 * opening of the browser like the rest of JS.BIN's variables. Entropy: RDRAND, or no TLS at all. */
#include <stdint.h>
#include <string.h>
#include "user_settings.h"
#include <wolfssl/ssl.h>
#include <wolfssl/wolfcrypt/error-crypt.h>
#include "../jsmapa.h"
#include "red.h"
#include "tls.h"
typedef uint8_t u8;typedef uint32_t u32;typedef uint64_t u64;
/* ---- What wolfSSL needs from the C library ---- */
char *strncpy(char *d,const char *s,size_t n){size_t i=0;for(;i<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;return d;}
char *strncat(char *d,const char *s,size_t n){size_t x=strlen(d),i=0;while(i<n&&s[i]){d[x+i]=s[i];i++;}d[x+i]=0;return d;}
static int lowc(int c){return c>='A'&&c<='Z'?c+32:c;}
int strcasecmp(const char *a,const char *b){while(*a&&lowc(*a)==lowc(*b)){a++;b++;}return lowc((u8)*a)-lowc((u8)*b);}
int strncasecmp(const char *a,const char *b,size_t n){for(size_t i=0;i<n;i++){int d=lowc((u8)a[i])-lowc((u8)b[i]);if(d||!a[i])return d;}return 0;}
/* ---- Memory: first fit over TLS_HEAP_OFF ---- */
#define HBASE ((uintptr_t)JS_UVA(TLS_HEAP_OFF))
#define HEND (HBASE+TLS_HEAP_BYTES)
#define HMAGIC 0x50414548u
struct Blk {size_t size;u32 free,magic;};
static int heap_ok;
static size_t heap_used,heap_peak;
static void heap_init(void){struct Blk *b=(void *)HBASE;b->size=HEND-HBASE-sizeof(*b);b->free=1;b->magic=HMAGIC;heap_ok=1;heap_used=heap_peak=0;}
void *red_malloc(size_t z){
 if(!heap_ok)heap_init();if(z>HEND-HBASE-64)return 0;if(!z)z=1;z=(z+15)&~(size_t)15;
 for(struct Blk *b=(void *)HBASE;(uintptr_t)b+16<HEND;b=(void *)((uintptr_t)b+16+b->size)){
  if(b->magic!=HMAGIC||b->size>HEND-(uintptr_t)b-16)return 0;
  if(!b->free||b->size<z)continue;
  if(b->size>=z+48){struct Blk *n=(void *)((uintptr_t)b+16+z);n->size=b->size-z-16;n->free=1;n->magic=HMAGIC;b->size=z;}
  b->free=0;heap_used+=b->size;if(heap_used>heap_peak)heap_peak=heap_used;return b+1;
 }
 return 0;
}
void red_free(void *p){
 if(!p||(uintptr_t)p<HBASE+16||(uintptr_t)p>=HEND)return;struct Blk *b=(struct Blk *)p-1;if(b->magic!=HMAGIC||b->free)return;
 memset(p,0,b->size);heap_used-=b->size;b->free=1;
 for(b=(void *)HBASE;(uintptr_t)b+16<HEND;){uintptr_t nx=(uintptr_t)b+16+b->size;if(nx+16>=HEND)break;struct Blk *q=(void *)nx;if(q->magic!=HMAGIC)break;if(b->free&&q->free){b->size+=16+q->size;q->magic=0;}else b=q;}
}
void *red_realloc(void *p,size_t z){if(!p)return red_malloc(z);if(!z){red_free(p);return 0;}struct Blk *b=(struct Blk *)p-1;if(b->size>=z)return p;void *o=red_malloc(z);if(o){memcpy(o,p,b->size);red_free(p);}return o;}
/* ---- Entropy and time ---- */
static int rdrand(u64 *v){for(int i=0;i<32;i++){unsigned char ok;__asm__ volatile("rdrand %0; setc %1":"=r"(*v),"=qm"(ok)::"cc");if(ok)return 1;}return 0;}
static int has_rdrand(void){u32 a,b,c,d;__asm__ volatile("cpuid":"=a"(a),"=b"(b),"=c"(c),"=d"(d):"a"(1),"c"(0));return (c>>30)&1;}
int red_seed(unsigned char *out,unsigned int n){
 if(!has_rdrand())return -1;
 for(unsigned i=0;i<n;i+=8){u64 v;if(!rdrand(&v))return -1;for(unsigned k=0;k<8&&i+k<n;k++)out[i+k]=(u8)(v>>(8*k));}return 0;
}
static u64 unix_now(void){volatile struct WebBox *b=(volatile struct WebBox *)JS_UVA(WEB_OFF);u64 t=b->magic==WEB_MAGIC?b->unix_time:0;if(t>1600000000ull)return t;return red_ms()/1000;}
time_t red_time(time_t *t){time_t v=(time_t)unix_now();if(t)*t=v;return v;}
unsigned int red_lowres(void){return (unsigned)unix_now();}
struct tm *red_gmtime(const time_t *t,struct tm *r){return gmtime_r(t,r);}
/* ---- Roots, built in ---- */
extern const u8 red_roots[],red_roots_end[];
__asm__(".section .rodata.red_roots,\"a\"\n.p2align 4\n.global red_roots\nred_roots:\n.incbin \"red/raices.bin\"\n.global red_roots_end\nred_roots_end:\n.text\n");
/* ---- Sessions ---- */
static WOLFSSL_CTX *ctx;
static WOLFSSL *ses[WEB_CONNS];
static int ctx_tried;
static u32 roots_loaded;
int tls_last_error;
static int cb_recv(WOLFSSL *s,char *buf,int sz,void *c){(void)s;u32 i=(u32)(uintptr_t)c-1;if(i>=WEB_CONNS)return WOLFSSL_CBIO_ERR_GENERAL;u32 n=s_read(i,(u8 *)buf,(u32)sz);if(n)return (int)n;return s_ended(i)?WOLFSSL_CBIO_ERR_CONN_CLOSE:WOLFSSL_CBIO_ERR_WANT_READ;}
static int cb_send(WOLFSSL *s,char *buf,int sz,void *c){(void)s;u32 i=(u32)(uintptr_t)c-1;if(i>=WEB_CONNS)return WOLFSSL_CBIO_ERR_GENERAL;u32 n=s_write(i,(const u8 *)buf,(u32)sz);if(n)return (int)n;return s_ended(i)?WOLFSSL_CBIO_ERR_CONN_CLOSE:WOLFSSL_CBIO_ERR_WANT_WRITE;}
static int ctx_make(void){
 if(ctx)return 1;if(ctx_tried)return 0;ctx_tried=1;
 if(!has_rdrand()||wolfSSL_Init()!=WOLFSSL_SUCCESS)return 0;
 ctx=wolfSSL_CTX_new(wolfSSLv23_client_method());if(!ctx)return 0;
 wolfSSL_CTX_SetMinVersion(ctx,WOLFSSL_TLSV1_2);
 wolfSSL_CTX_set_verify(ctx,WOLFSSL_VERIFY_PEER,0);
 wolfSSL_CTX_SetIORecv(ctx,cb_recv);wolfSSL_CTX_SetIOSend(ctx,cb_send);
 for(const u8 *p=red_roots;red_roots_end-p>2;){u32 n=(u32)p[0]|(u32)p[1]<<8;p+=2;if(n>(u32)(red_roots_end-p))break;
  if(wolfSSL_CTX_load_verify_buffer(ctx,p,(long)n,WOLFSSL_FILETYPE_ASN1)==WOLFSSL_SUCCESS)roots_loaded++;p+=n;}
 if(!roots_loaded){wolfSSL_CTX_free(ctx);ctx=0;return 0;}
 return 1;
}
int tls_ready(void){return ctx||!ctx_tried;}
int tls_begin(u32 i,const char *host){
 if(i>=WEB_CONNS||!ctx_make())return 0;
 if(ses[i]){wolfSSL_free(ses[i]);ses[i]=0;}
 WOLFSSL *s=wolfSSL_new(ctx);if(!s)return 0;
 u32 n=(u32)strlen(host);
 /* SNI with a name; the certificate must carry it (or the address, for a numeric host). */
 int numeric=1;for(u32 k=0;k<n;k++)if(!((host[k]>='0'&&host[k]<='9')||host[k]=='.'))numeric=0;
 if(!numeric)wolfSSL_UseSNI(s,WOLFSSL_SNI_HOST_NAME,host,(unsigned short)n);
 wolfSSL_UseSupportedCurve(s,WOLFSSL_ECC_X25519);wolfSSL_UseSupportedCurve(s,WOLFSSL_ECC_SECP256R1);wolfSSL_UseSupportedCurve(s,WOLFSSL_ECC_SECP384R1);
 if(wolfSSL_check_domain_name(s,host)!=WOLFSSL_SUCCESS){wolfSSL_free(s);return 0;}
 wolfSSL_SetIOReadCtx(s,(void *)(uintptr_t)(i+1));wolfSSL_SetIOWriteCtx(s,(void *)(uintptr_t)(i+1));
 ses[i]=s;return 1;
}
int tls_handshake(u32 i){
 WOLFSSL *s=i<WEB_CONNS?ses[i]:0;if(!s)return -1;
 int r=wolfSSL_connect(s);if(r==WOLFSSL_SUCCESS)return 1;
 int e=wolfSSL_get_error(s,r);if(e==WOLFSSL_ERROR_WANT_READ||e==WOLFSSL_ERROR_WANT_WRITE)return 0;
 tls_last_error=e;return -1;
}
int tls_write(u32 i,const u8 *p,u32 n){
 WOLFSSL *s=i<WEB_CONNS?ses[i]:0;if(!s)return -1;if(n>16384)n=16384;
 int r=wolfSSL_write(s,p,(int)n);if(r>0)return r;
 int e=wolfSSL_get_error(s,r);if(e==WOLFSSL_ERROR_WANT_READ||e==WOLFSSL_ERROR_WANT_WRITE)return 0;
 tls_last_error=e;return -1;
}
int tls_read(u32 i,u8 *p,u32 n){
 WOLFSSL *s=i<WEB_CONNS?ses[i]:0;if(!s)return -1;
 int r=wolfSSL_read(s,p,(int)n);if(r>0)return r;
 int e=wolfSSL_get_error(s,r);
 if(e==WOLFSSL_ERROR_WANT_READ||e==WOLFSSL_ERROR_WANT_WRITE)return s_ended(i)?-1:0;
 if(e!=WOLFSSL_ERROR_ZERO_RETURN)tls_last_error=e;return -1;
}
void tls_end(u32 i){if(i<WEB_CONNS&&ses[i]){wolfSSL_free(ses[i]);ses[i]=0;}}
/* USER_TICKS: wolfSSL's coarse clock, in seconds. */
word32 LowResTimer(void){return (word32)unix_now();}
unsigned tls_roots(void){return roots_loaded;}
