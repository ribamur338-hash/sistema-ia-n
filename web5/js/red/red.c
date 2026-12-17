/* The browser's HTTP over WEB.MOD's sockets (red.h says how NAV uses it). Runs in NAV's time, on JS.BIN's
 * stack: every call does what is ready and returns. Everything a server sends is data: headers are
 * parsed with bounds, the body is copied into the sink, nothing runs.
 * HTTP/1.1 with keep-alive (one request at a time per socket), chunked bodies, gzip and deflate,
 * redirects followed here (up to 8, never from https down to http), cookies kept here (cookies.c).
 * HTTPS goes through tls.c (wolfSSL) when it is built in; otherwise NET_NO sends NAV back to the kernel. */
#include <stdint.h>
#include <string.h>
#include "../jsmapa.h"
#include "../../ext/big.h"
#include "red.h"
#include "url.h"
#include "cookies.h"
#include "tls.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
#define WB ((volatile struct WebBox *)JS_UVA(WEB_OFF))
#define RXR(i) ((const volatile u8 *)JS_UVA(WEB_RX_OFF+(u64)(i)*WEB_RX_BYTES))
#define TXR(i) ((volatile u8 *)JS_UVA(WEB_TX_OFF+(u64)(i)*WEB_TX_BYTES))
#define SINKP ((u8 *)(BIG_UVA+BIG_SINK))
#define INFO ((const volatile struct JsInfo *)JS_UVA(JS_INFO_OFF))
/* Identity bodies: the whole sink. Compressed ones arrive in its upper half and open into the lower. */
#define PLAIN_CAP BIG_SINK_BYTES
#define PACKED_CAP (BIG_SINK_BYTES/2)
#define HEAD_MAX 16384u
#define TIME_ALL 60000u
#define TIME_IDLE 25000u
#define KEEP_IDLE 50000u
extern int tls_last_error;unsigned tls_roots(void);
int js_inflate(const u8 *in,u32 n,u8 *out,u32 cap,u32 *used);
static u64 tsc(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (u64)hi<<32|lo;}
u64 red_ms(void){const volatile struct JsInfo *i=INFO;u64 hz=i->tsc_hz?i->tsc_hz:3000000000ull;return i->unix_ms+(tsc()-i->tsc0)/(hz/1000);}
#ifdef NUCLEO2_MOTOR
/* ---- Sockets on nucleo2: the "red" service (RED.MOD), whose address NAV.MOD leaves at N2_RED_SLOT_OFF.
 * conectar waits until the connection is open (or fails); what arrives is gathered in a buffer per socket. */
#include "../../../nucleo2/include/red.h"
#define N2RED (*(struct Red *volatile *)JS_UVA(N2_RED_SLOT_OFF))
struct N2Sock {int id1;u32 state,fin,error,head,tail;u8 buf[32768];};
static struct N2Sock N2S[WEB_CONNS];
/* As the old WebSock, for the lines that read fin and error. */
static struct N2Sock *SK(u32 i){return &N2S[i];}
static void s_order(u32 i,u32 cmd){struct N2Sock *s=&N2S[i];if((cmd==WC_CLOSE||cmd==WC_ABORT)&&s->id1){N2RED->cerrar(s->id1-1);s->id1=0;}s->state=WS_IDLE;}
static void s_open(u32 i,const char *host,u32 port){struct N2Sock *s=&N2S[i];if(s->id1)N2RED->cerrar(s->id1-1);s->head=s->tail=s->fin=0;int id=N2RED->conectar(host,port);s->id1=id>=0?(u32)id+1:0;s->state=id>=0?WS_OPEN:WS_FAIL;}
static int s_settled(u32 i){(void)i;return 1;}
static u32 s_state(u32 i){return N2S[i].state;}
static void s_fill(u32 i){
 struct N2Sock *s=&N2S[i];if(!s->id1||s->fin)return;
 if(s->head==s->tail)s->head=s->tail=0;else if(s->tail==sizeof s->buf&&s->head){u32 n=s->tail-s->head;memmove(s->buf,s->buf+s->head,n);s->head=0;s->tail=n;}
 u32 room=(u32)sizeof s->buf-s->tail;if(!room)return;
 int r=N2RED->recibir(s->id1-1,s->buf+s->tail,room);if(r>0)s->tail+=(u32)r;else if(r<0)s->fin=1;
}
u32 s_write(u32 i,const u8 *p,u32 n){struct N2Sock *s=&N2S[i];if(s->state!=WS_OPEN||!s->id1)return 0;int r=N2RED->enviar(s->id1-1,p,n);if(r<0){s->state=WS_CLOSED;return 0;}return (u32)r;}
static u32 s_avail(u32 i){s_fill(i);return N2S[i].tail-N2S[i].head;}
u32 s_read(u32 i,u8 *p,u32 n){u32 a=s_avail(i);if(n>a)n=a;memcpy(p,N2S[i].buf+N2S[i].head,n);N2S[i].head+=n;return n;}
int s_ended(u32 i){struct N2Sock *s=&N2S[i];if(s->state!=WS_OPEN)return 1;s_fill(i);return s->fin&&s->head==s->tail;}
static u32 ipv4(const char *h){(void)h;return 0;}
#else
/* ---- Sockets (web/web.h) ---- */
static volatile struct WebSock *SK(u32 i){return &WB->s[i];}
static void s_order(u32 i,u32 cmd){volatile struct WebSock *s=SK(i);s->cmd=cmd;__asm__ volatile("":::"memory");s->req=s->req+1;}
static u32 ipv4(const char *h){u32 v=0;for(u32 p=0;p<4;p++){u32 x=0,d=0;while(*h>='0'&&*h<='9'){x=x*10+(u32)(*h++-'0');if(++d>3||x>255)return 0;}if(!d)return 0;v=v<<8|x;if(p<3){if(*h++!='.')return 0;}}return *h?0:v;}
static void s_open(u32 i,const char *host,u32 port){volatile struct WebSock *s=SK(i);u32 n=0;while(host[n]&&n<255){s->host[n]=host[n];n++;}s->host[n]=0;s->ip=ipv4(host);s->port=port;s->tx_tail=0;s->rx_cons=0;s_order(i,WC_OPEN);}
static int s_settled(u32 i){volatile struct WebSock *s=SK(i);return s->done==s->req;}
static u32 s_state(u32 i){return s_settled(i)?SK(i)->state:WS_DNS;}
u32 s_write(u32 i,const u8 *p,u32 n){
 volatile struct WebSock *s=SK(i);if(!s_settled(i)||s->state!=WS_OPEN)return 0;
 u64 t=s->tx_tail,used=t-s->tx_acked;if(used>WEB_TX_BYTES)return 0;u64 room=WEB_TX_BYTES-used;if(n>room)n=(u32)room;
 volatile u8 *r=TXR(i);for(u32 k=0;k<n;k++)r[(t+k)&(WEB_TX_BYTES-1)]=p[k];__asm__ volatile("":::"memory");s->tx_tail=t+n;return n;
}
static u32 s_avail(u32 i){volatile struct WebSock *s=SK(i);if(!s_settled(i))return 0;u64 h=s->rx_head,c=s->rx_cons;return h>c&&h-c<=WEB_RX_BYTES?(u32)(h-c):0;}
u32 s_read(u32 i,u8 *p,u32 n){
 u32 a=s_avail(i);if(n>a)n=a;volatile struct WebSock *s=SK(i);const volatile u8 *r=RXR(i);u64 c=s->rx_cons;
 for(u32 k=0;k<n;k++)p[k]=r[(c+k)&(WEB_RX_BYTES-1)];__asm__ volatile("":::"memory");s->rx_cons=c+n;return n;
}
/* Nothing more will come on this socket. */
int s_ended(u32 i){volatile struct WebSock *s=SK(i);if(!s_settled(i))return 0;u32 st=s->state;return (st!=WS_OPEN&&st!=WS_CLOSING&&st!=WS_DNS&&st!=WS_ARP&&st!=WS_SYN)||(s->fin&&!s_avail(i));}
#endif
/* ---- Connections kept for the next request ---- */
struct Conn {u32 used,keep,tls,port;char host[256];u64 since;};
static struct Conn CN[WEB_CONNS];
static int started;
static void conn_drop(u32 i){if(CN[i].tls)tls_end(i);u32 st=s_state(i);s_order(i,st==WS_OPEN||st==WS_CLOSING?WC_CLOSE:WC_ABORT);CN[i].used=CN[i].keep=CN[i].tls=0;CN[i].host[0]=0;}
/* ---- The request ---- */
enum {P_IDLE,P_CONNECT,P_TLS,P_SEND,P_HEAD,P_BODY,P_DONE,P_FAIL};
enum {E_NONE,E_GZIP,E_DEFLATE};
enum {C_SIZE,C_EXT,C_DATA,C_DATA_END,C_TRAILER,C_END};
static struct {
 u32 phase,sock,https,port,redirects,token,error;u64 t0,last;
 char url[URL_MAX],host[256],target[URL_MAX],location[URL_MAX];
 u8 out[HEAD_MAX];u32 out_n,out_at;
 u32 post,pbytes,pat,plong;const u8 *pbody;char phead[1536];
 u8 head[HEAD_MAX];u32 head_n;
 u32 status,chunked,enc,close_after,no_body,redirect,has_len,truncated,reused,secure;u64 clen,got;
 u32 cst,cline;u64 csize;
 u8 *dst;u64 cap,n;
 u8 buf[16384];
} R;
static const char *const NO_TEXT="";
static int pre(const char *s,const char *p){while(*p)if(*s++!=*p++)return 0;return 1;}
static int ipre(const char *s,const char *p){while(*p){char a=*s++,b=*p++;if(a>='A'&&a<='Z')a+=32;if(a!=b)return 0;}return 1;}
static u32 slen(const char *s){u32 n=0;while(s[n])n++;return n;}
static u32 add(u8 *o,u32 at,const char *s){while(*s&&at<HEAD_MAX-1)o[at++]=(u8)*s++;return at;}
/* Splits R.url into host, port and target; https or not. */
static int parse_url(void){
 const char *u=R.url;u32 b;
 if(pre(u,"https://")){R.https=1;b=8;}else if(pre(u,"http://")){R.https=0;b=7;}else return 0;
 u32 e=b;while(u[e]&&u[e]!='/'&&u[e]!='?'&&u[e]!='#')e++;
 u32 hs=b;for(u32 k=b;k<e;k++)if(u[k]=='@')hs=k+1;
 u32 he=hs;while(he<e&&u[he]!=':')he++;if(he==hs||he-hs>253)return 0;
 for(u32 k=hs;k<he;k++){char c=u[k];if(c>='A'&&c<='Z')c+=32;if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-'||c=='.'))return 0;R.host[k-hs]=c;}R.host[he-hs]=0;
 R.port=R.https?443:80;if(he<e){u32 v=0;for(u32 k=he+1;k<e;k++){if(u[k]<'0'||u[k]>'9'||v>6553)return 0;v=v*10+(u32)(u[k]-'0');}if(!v||v>65535)return 0;R.port=v;}
 u32 t=0;if(u[e]!='/')R.target[t++]='/';for(u32 k=e;u[k]&&u[k]!='#'&&t<URL_MAX-1;k++){char c=u[k];if((u8)c<=32||(u8)c>=127){if(t+3>=URL_MAX-1)return 0;static const char H[]="0123456789ABCDEF";R.target[t++]='%';R.target[t++]=H[(u8)c>>4];R.target[t++]=H[c&15];}else R.target[t++]=c;}
 R.target[t]=0;return 1;
}
static void build_request(void){
 u32 o=0;o=add(R.out,o,R.post?"POST ":"GET ");o=add(R.out,o,R.target);o=add(R.out,o," HTTP/1.1\r\nHost: ");o=add(R.out,o,R.host);
 if(R.port!=(R.https?443u:80u)){char p[8];u32 v=R.port,k=0;char d[6];do{d[k++]=(char)('0'+v%10);v/=10;}while(v);u32 j=0;p[j++]=':';while(k)p[j++]=d[--k];p[j]=0;o=add(R.out,o,p);}
 if(R.post){
  char d[12];u32 v=R.pbytes,k=0;char t[12];do{t[k++]=(char)('0'+v%10);v/=10;}while(v);u32 q=0;while(k)d[q++]=t[--k];d[q]=0;
  o=add(R.out,o,"\r\nUser-Agent: SYSTEMAI/1.0\r\nAccept: application/json\r\nAccept-Encoding: gzip, deflate\r\nConnection: keep-alive\r\nContent-Type: application/json\r\nContent-Length: ");
  o=add(R.out,o,d);o=add(R.out,o,"\r\n");o=add(R.out,o,R.phead);o=add(R.out,o,"\r\n");R.out_n=o;R.out_at=0;R.pat=0;return;
 }
 o=add(R.out,o,"\r\nUser-Agent: Mozilla/5.0 (compatible; SYSTEMAI/0.6)\r\nAccept: text/html,application/xhtml+xml,text/css,image/*;q=0.9,*/*;q=0.8\r\nAccept-Language: es-ES,es;q=0.9,en;q=0.6\r\nAccept-Encoding: gzip, deflate\r\nConnection: keep-alive\r\n");
 static char cookie[8192];if(jar_header(R.host,R.target,R.https,cookie,sizeof(cookie))&&o+slen(cookie)+16<HEAD_MAX){o=add(R.out,o,"Cookie: ");o=add(R.out,o,cookie);o=add(R.out,o,"\r\n");}
 o=add(R.out,o,"\r\n");R.out_n=o;R.out_at=0;
}
static void fail(u32 e){R.phase=P_FAIL;R.error=e;if(R.sock<WEB_CONNS)conn_drop(R.sock);R.sock=~0u;}
/* A socket for host:port: one kept open for it, or a free one, or the oldest kept one. */
#ifdef NUCLEO2_MOTOR
static int n2_retried;
#endif
static void begin(void){
 R.phase=P_CONNECT;R.head_n=0;R.status=0;R.chunked=R.enc=R.close_after=R.no_body=R.redirect=R.has_len=R.truncated=R.reused=0;R.clen=R.got=R.n=0;R.cst=C_SIZE;R.cline=0;R.csize=0;R.last=red_ms();
 u32 pick=~0u;
 for(u32 i=0;i<WEB_CONNS;i++)if(CN[i].keep&&CN[i].port==R.port&&CN[i].tls==R.https&&!strcmp(CN[i].host,R.host)){
  if(s_state(i)==WS_OPEN&&!s_ended(i)&&!s_avail(i)&&R.last-CN[i].since<KEEP_IDLE){pick=i;break;}conn_drop(i);}
 if(pick!=~0u){R.sock=pick;CN[pick].keep=0;CN[pick].used=1;R.reused=1;build_request();R.phase=P_SEND;return;}
 for(u32 i=0;i<WEB_CONNS&&pick==~0u;i++)if(!CN[i].used&&!CN[i].keep)pick=i;
 if(pick==~0u){u64 old=~0ull;for(u32 i=0;i<WEB_CONNS;i++)if(CN[i].keep&&CN[i].since<old){old=CN[i].since;pick=i;}if(pick!=~0u)conn_drop(pick);}
 if(pick==~0u){fail(4);return;}
 R.sock=pick;struct Conn *c=&CN[pick];c->used=1;c->keep=0;c->tls=0;c->port=R.port;memcpy(c->host,R.host,slen(R.host)+1);
 s_open(pick,R.host,R.port);
}
/* ---- Transport: plain or TLS ---- */
static int tr_write(const u8 *p,u32 n){return R.https?tls_write(R.sock,p,n):(int)s_write(R.sock,p,n);}
/* >0 bytes, 0 nothing yet, -1 the other side closed (or failed). */
static int tr_read(u8 *p,u32 n){
 if(R.https)return tls_read(R.sock,p,n);
 u32 k=s_read(R.sock,p,n);if(k)return (int)k;return s_ended(R.sock)?-1:0;
}
/* ---- Response ---- */
static void emit(const u8 *p,u32 n){
 if(R.redirect||!R.dst)return;
 if(R.n+n>R.cap){n=R.cap>R.n?(u32)(R.cap-R.n):0;R.truncated=1;}
 memcpy(R.dst+R.n,p,n);R.n+=n;
}
static void body_done(void){R.phase=P_DONE;}
static void body_in(const u8 *p,u32 n){
 if(!R.chunked){
  if(R.has_len&&R.got+n>R.clen)n=(u32)(R.clen-R.got);
  emit(p,n);R.got+=n;if(R.has_len&&R.got>=R.clen)body_done();return;
 }
 for(u32 i=0;i<n&&R.phase==P_BODY;){
  u8 c=p[i];
  if(R.cst==C_SIZE){i++;u32 v=c>='0'&&c<='9'?(u32)(c-'0'):(c|32)>='a'&&(c|32)<='f'?(u32)((c|32)-'a'+10):99;
   if(v<16){if(R.csize>>56){fail(10);return;}R.csize=R.csize<<4|v;R.cline++;}
   else if(c=='\n'){if(!R.cline){fail(10);return;}R.cst=R.csize?C_DATA:C_TRAILER;R.cline=0;}
   else if(c==';'||c==' '||c=='\t')R.cst=C_EXT;else if(c!='\r'){fail(10);return;}}
  else if(R.cst==C_EXT){i++;if(c=='\n'){if(!R.cline){fail(10);return;}R.cst=R.csize?C_DATA:C_TRAILER;R.cline=0;}}
  else if(R.cst==C_DATA){u64 k=n-i;if(k>R.csize)k=R.csize;emit(p+i,(u32)k);R.got+=k;R.csize-=k;i+=(u32)k;if(!R.csize)R.cst=C_DATA_END;}
  else if(R.cst==C_DATA_END){i++;if(c=='\n'){R.cst=C_SIZE;R.csize=0;R.cline=0;}else if(c!='\r'){fail(10);return;}}
  else if(R.cst==C_TRAILER){i++;if(c=='\n'){if(!R.cline){R.cst=C_END;body_done();return;}R.cline=0;}else if(c!='\r')R.cline++;}
  else break;
 }
}
static int hname(const u8 *line,u32 len,const char *name,u32 *val){u32 k=slen(name);if(len<=k||line[k]!=':')return 0;for(u32 i=0;i<k;i++){u8 a=line[i];if(a>='A'&&a<='Z')a+=32;if(a!=(u8)name[i])return 0;}k++;while(k<len&&(line[k]==' '||line[k]=='\t'))k++;*val=k;return 1;}
static int has_token(const u8 *p,u32 n,const char *t){u32 k=slen(t);for(u32 i=0;i+k<=n;i++){u32 j=0;while(j<k){u8 a=p[i+j];if(a>='A'&&a<='Z')a+=32;if(a!=(u8)t[j])break;j++;}if(j==k)return 1;}return 0;}
/* The whole header block is in R.head[0..end). */
static void headers_done(u32 end){
 const u8 *h=R.head;u32 i=0;
 if(end<12||!(pre((const char *)h,"HTTP/1.")))
  {fail(9);return;}
 u32 st=0;for(u32 k=9;k<12;k++){if(h[k]<'0'||h[k]>'9'){fail(9);return;}st=st*10+(u32)(h[k]-'0');}R.status=st;
 while(i<end&&h[i]!='\n')i++;i++;
 if(h[7]=='0')R.close_after=1;
 static char cookie[4096];
 while(i<end){
  u32 s=i;while(i<end&&h[i]!='\n')i++;u32 e=i;i++;while(e>s&&(h[e-1]=='\r'||h[e-1]==' '))e--;if(e==s)continue;
  const u8 *l=h+s;u32 n=e-s,v;
  if(hname(l,n,"content-length",&v)){u64 x=0;u32 d=0;for(u32 k=v;k<n&&l[k]>='0'&&l[k]<='9';k++,d++){x=x*10+(u64)(l[k]-'0');if(x>(1ull<<40)){fail(11);return;}}if(d){R.clen=x;R.has_len=1;}}
  else if(hname(l,n,"transfer-encoding",&v)){if(has_token(l+v,n-v,"chunked"))R.chunked=1;}
  else if(hname(l,n,"content-encoding",&v)){if(has_token(l+v,n-v,"gzip"))R.enc=E_GZIP;else if(has_token(l+v,n-v,"deflate"))R.enc=E_DEFLATE;else if(!has_token(l+v,n-v,"identity")){R.enc=99;}}
  else if(hname(l,n,"connection",&v)){if(has_token(l+v,n-v,"close"))R.close_after=1;}
  else if(hname(l,n,"location",&v)){u32 k=n-v;if(k<URL_MAX){memcpy(R.location,l+v,k);R.location[k]=0;}}
  else if(hname(l,n,"set-cookie",&v)){u32 k=n-v;if(k<sizeof(cookie)){memcpy(cookie,l+v,k);cookie[k]=0;jar_set(R.host,R.target,R.https,cookie,red_ms()/1000);}}
 }
 if(R.chunked)R.has_len=0;
 R.no_body=st==204||st==304||(st>=100&&st<200);
 R.redirect=!R.post&&(st==301||st==302||st==303||st==307||st==308)&&R.location[0];
 if(R.enc==E_GZIP||R.enc==E_DEFLATE){R.dst=SINKP+PACKED_CAP;R.cap=PACKED_CAP;}else{R.dst=SINKP;R.cap=PLAIN_CAP;}
 R.n=0;R.got=0;
 R.phase=P_BODY;
 if(R.no_body||(R.has_len&&!R.clen))body_done();
}
static u32 unpack(void){
 const u8 *p=SINKP+PACKED_CAP;u32 n=(u32)R.n,used=0;
 if(R.enc==E_GZIP){
  if(n<18||p[0]!=0x1f||p[1]!=0x8b||p[2]!=8)return 0;u32 f=p[3],k=10;
  if(f&4){if(k+2>n)return 0;k+=2u+(p[k]|(u32)p[k+1]<<8);}
  if(f&8){while(k<n&&p[k])k++;k++;}
  if(f&16){while(k<n&&p[k])k++;k++;}
  if(f&2)k+=2;if(k>=n)return 0;
  if(!js_inflate(p+k,n-k,SINKP,PACKED_CAP,&used))return R.truncated=1,used;return used;
 }
 /* "deflate" is meant with the zlib wrapper, but some servers send it bare. */
 if(n>2&&(p[0]&15)==8&&((u32)p[0]<<8|p[1])%31==0&&js_inflate(p+2,n-2,SINKP,PACKED_CAP,&used))return used;
 used=0;if(js_inflate(p,n,SINKP,PACKED_CAP,&used))return used;R.truncated=1;return used;
}
/* The address of a <meta http-equiv="refresh"> that waits 5 seconds or less; 0 if there is none. */
static int lc_is(const u8 *p,const u8 *e,const char *w){while(*w){if(p>=e)return 0;u8 c=*p++;if(c>='A'&&c<='Z')c+=32;if(c!=(u8)*w++)return 0;}return 1;}
static int meta_refresh(const u8 *b,u32 n,char *out){
 const u8 *e=b+n;
 for(const u8 *p=b;p+5<e;p++){
  if(*p!='<'||!lc_is(p+1,e,"meta"))continue;
  const u8 *t=p+5,*te=t;while(te<e&&*te!='>')te++;
  int refresh=0;const u8 *cv=0,*ce=0;
  for(const u8 *a=t;a<te;){
   while(a<te&&(*a==' '||*a=='\t'||*a=='\n'||*a=='\r'||*a=='/'))a++;const u8 *an=a;while(a<te&&*a!='='&&*a!=' '&&*a!='>'&&*a!='/')a++;const u8 *ane=a;
   const u8 *vs=a,*ve=a;if(a<te&&*a=='='){a++;u8 q=a<te&&(*a=='"'||*a=='\'')?*a++:0;vs=a;while(a<te&&(q?*a!=q:*a!=' '))a++;ve=a;if(q&&a<te)a++;}
   if(ane-an==10&&lc_is(an,ane,"http-equiv")&&ve-vs==7&&lc_is(vs,ve,"refresh"))refresh=1;
   if(ane-an==7&&lc_is(an,ane,"content")){cv=vs;ce=ve;}
   if(a==an)a++;}
  if(!refresh||!cv)continue;
  u32 wait=0;const u8 *c=cv;while(c<ce&&*c==' ')c++;while(c<ce&&*c>='0'&&*c<='9')wait=wait*10+(u32)(*c++-'0');if(wait>5)return 0;
  while(c<ce&&*c!=';'&&*c!=',')c++;if(c<ce)c++;while(c<ce&&*c==' ')c++;
  if(lc_is(c,ce,"url")){c+=3;while(c<ce&&*c==' ')c++;if(c<ce&&*c=='=')c++;while(c<ce&&*c==' ')c++;}
  if(c<ce&&(*c=='\''||*c=='"')){u8 q=*c++;const u8 *z=c;while(z<ce&&*z!=q)z++;ce=z;}
  u32 k=(u32)(ce-c);if(!k||k>=URL_MAX)return 0;
  /* Entities in the address: only &amp; matters here. */
  u32 o=0;for(u32 i=0;i<k;i++){if(c[i]=='&'&&i+4<k&&lc_is(c+i,ce,"&amp;")){out[o++]='&';i+=4;}else out[o++]=(char)c[i];}out[o]=0;return 1;
 }
 return 0;
}
/* Finished: keep the socket if the server allows it and every byte was read. */
static void finish(void){
 u32 i=R.sock;
 int clean=!R.close_after&&(R.has_len||R.chunked||R.no_body)&&s_state(i)==WS_OPEN&&!SK(i)->fin&&!R.truncated;
 if(clean){CN[i].keep=1;CN[i].used=0;CN[i].since=red_ms();CN[i].tls=R.https;}else conn_drop(i);
 R.sock=~0u;
}
static void step(void){
 u64 now=red_ms();
 if(R.phase==P_IDLE||R.phase==P_DONE||R.phase==P_FAIL)return;
 /* A POST to an AI may think for minutes before its first byte. */
 if(now-R.t0>(R.post?TIME_ALL*10:TIME_ALL)||now-R.last>(R.post?TIME_IDLE*12:TIME_IDLE)){fail(7);return;}
 if(R.phase==P_CONNECT){u32 st=s_state(R.sock);
  if(st==WS_OPEN){R.last=now;if(R.https){if(!tls_begin(R.sock,R.host)){fail(17);return;}CN[R.sock].tls=1;R.phase=P_TLS;}else{build_request();R.phase=P_SEND;}}
  else if(st==WS_FAIL||st==WS_IDLE||st==WS_CLOSED){u32 e=SK(R.sock)->error;fail(e==WE_DNS||e==WE_NAME?5:6);return;}
  if(R.phase==P_CONNECT)return;}
#ifdef NUCLEO2_MOTOR
 /* nucleo2: the first HTTPS connection of a session, the one that prepares TLS (its roots), failed its handshake
  * in the tests; a failed handshake is tried once more on a new connection (the old AI's rule, 2026-11-09). */
 if(R.phase==P_TLS){int r=tls_handshake(R.sock);if(r<0){if(!n2_retried){n2_retried=1;conn_drop(R.sock);R.sock=~0u;begin();return;}fail(17);return;}
#else
 if(R.phase==P_TLS){int r=tls_handshake(R.sock);if(r<0){fail(17);return;}
#endif
if(!r)return;R.secure=1;R.last=now;build_request();R.phase=P_SEND;}
 if(R.phase==P_SEND){
  while(R.out_at<R.out_n){int k=tr_write(R.out+R.out_at,R.out_n-R.out_at);if(k<0){fail(R.https?17:6);return;}if(!k)break;R.out_at+=(u32)k;R.last=now;}
  if(R.out_at<R.out_n){if(s_ended(R.sock)){if(R.reused){R.reused=0;conn_drop(R.sock);begin();return;}fail(6);}return;}
  while(R.post&&R.pat<R.pbytes){u32 m=R.pbytes-R.pat;if(m>16384)m=16384;int k=tr_write(R.pbody+R.pat,m);if(k<0){fail(R.https?17:6);return;}if(!k)break;R.pat+=(u32)k;R.last=now;}
  if(R.post&&R.pat<R.pbytes){if(s_ended(R.sock)){if(R.reused){R.reused=0;conn_drop(R.sock);begin();return;}fail(6);}return;}
  R.phase=P_HEAD;
 }
 for(u32 rounds=0;rounds<64&&(R.phase==P_HEAD||R.phase==P_BODY);rounds++){
  int k=tr_read(R.buf,sizeof(R.buf));
  if(k<0){
   /* A kept socket the server had already closed: once more on a new one. */
   if(R.phase==P_HEAD&&R.reused&&!R.head_n){R.reused=0;conn_drop(R.sock);begin();return;}
   if(R.phase==P_BODY&&!R.has_len&&!R.chunked){R.close_after=1;body_done();break;}
   if(R.phase==P_BODY){R.truncated=1;R.close_after=1;body_done();break;}
   fail(R.https?17:6);return;}
  if(!k)break;R.last=now;u32 at=0;
  while(R.phase==P_HEAD&&at<(u32)k){
   if(R.head_n>=HEAD_MAX){fail(11);return;}R.head[R.head_n++]=R.buf[at++];
   u32 m=R.head_n;if(m>=4&&R.head[m-1]=='\n'&&R.head[m-2]=='\r'&&R.head[m-3]=='\n'&&R.head[m-4]=='\r'){
    /* 1xx answers come before the real one. */
    if(m>12&&R.head[9]=='1'&&R.head[10]>='0'&&R.head[10]<='9'){R.head_n=0;continue;}
    headers_done(m);}
  }
  if(R.phase==P_BODY&&at<(u32)k)body_in(R.buf+at,(u32)k-at);
  if(R.phase==P_BODY&&R.truncated&&!R.redirect){R.close_after=1;body_done();}
 }
 if(R.phase!=P_DONE)return;
 /* Redirect: the same socket if it stays open, a new one otherwise. */
 if(R.redirect){
  static char next[URL_MAX];u32 wass=R.https;
  if(++R.redirects>8||!url_join(R.url,R.location,next)||(wass&&pre(next,"http://"))){finish();R.redirect=0;R.phase=P_FAIL;R.error=wass&&pre(next,"http://")?17:2;return;}
  finish();memcpy(R.url,next,slen(next)+1);R.location[0]=0;
  if(!parse_url()){fail(1);return;}
  if(R.https&&!tls_ready()){fail(17);return;}
  R.t0=now;begin();return;
 }
 if(R.enc==E_GZIP||R.enc==E_DEFLATE){u32 n=unpack();R.n=n;}
 else if(R.enc==99){R.n=0;}
 /* <meta http-equiv="refresh" content="N;url=..."> with a short wait is a redirect for a browser without
  * scripts (as DuckDuckGo's result links): followed here like a 30x. */
 if(!R.post&&R.status==200&&R.enc!=99&&R.redirects<8){
  static char next[URL_MAX],ref[URL_MAX];
  if(meta_refresh(SINKP,R.n<65536?(u32)R.n:65536,ref)&&url_join(R.url,ref,next)&&!(R.https&&pre(next,"http://"))&&strcmp(next,R.url)){
   R.redirects++;finish();memcpy(R.url,next,slen(next)+1);if(!parse_url()){fail(1);return;}
   if(R.https&&!tls_ready()){fail(17);return;}R.t0=now;begin();return;}
 }
 finish();
}
static void report(struct NetJob *j){
 static const u8 MAP[]={0,2,2,3,4,5,7,8};
 j->state=R.phase<8?MAP[R.phase]:8;j->error=R.error;j->status=R.status;
 j->flags=0;if(R.secure)j->flags|=128|256;if(R.phase==P_DONE){j->flags|=8;if(R.truncated)j->flags|=64;}
 j->body_bytes=R.phase==P_DONE?(u32)R.n:0;j->redirects=R.redirects;j->sock=R.sock;
 if(R.phase==P_DONE&&R.enc==99){j->state=8;j->error=13;}
 u32 h=R.head_n<sizeof(j->headers)-1?R.head_n:0;
 if(!h&&R.head_n){/* Long headers: the ones NAV reads first. */u32 o=0;const u8 *p=R.head;u32 i=0;
  while(i<R.head_n){u32 s=i;while(i<R.head_n&&p[i]!='\n')i++;u32 e=i<R.head_n?i+1:i;i=e;u32 v;
   if((hname(p+s,e-s,"content-length",&v)||hname(p+s,e-s,"content-type",&v)||hname(p+s,e-s,"location",&v)||s==0)&&o+(e-s)<sizeof(j->headers)-1){memcpy(j->headers+o,p+s,e-s);o+=e-s;}}
  h=o;}
 else memcpy(j->headers,R.head,h);
 j->headers[h]=0;j->header_bytes=h;
 url_short(R.url,j->final);j->received=(u64)(int64_t)tls_last_error;j->sent=tls_roots();
}
static void stop_all(void){if(R.sock<WEB_CONNS)conn_drop(R.sock);R.sock=~0u;R.phase=P_IDLE;}
#ifdef NUCLEO2_MOTOR
static int box_ok(void){struct Red *r=N2RED;return r&&r->magic==RED_MAGIC;}
#else
static int box_ok(void){volatile struct WebBox *b=WB;return b->magic==WEB_MAGIC&&b->version==1&&b->conns==WEB_CONNS&&(b->installed&3)==3;}
#endif

/* The page's own cookies for its scripts (document.cookie, 2026-11-13: "el navegador ha de aceptar cookies").
 * The scripts run as soon as the page arrives, so R still holds the page's host and path. */
int red_page_cookie(char *out,u32 cap){out[0]=0;if(!R.host[0])return 0;return jar_header(R.host,R.target,R.https,out,cap);}
void red_page_set_cookie(const char *line){if(R.host[0]&&line&&line[0])jar_set(R.host,R.target,R.https,line,red_ms()/1000);}
u32 red_page_url(char *out,u32 cap){u32 k=0;const char *p=R.https?"https://":"http://";if(!R.host[0]||cap<16){out[0]=0;return 0;}
 while(*p&&k+1<cap)out[k++]=*p++;for(u32 i=0;R.host[i]&&k+1<cap;i++)out[k++]=R.host[i];for(u32 i=0;R.target[i]&&k+1<cap;i++)out[k++]=R.target[i];out[k]=0;return k;}
__attribute__((used,noinline)) u32 red_impl(struct NetJob *j){
 if(!box_ok())return NET_NO;
 if(!started){started=1;R.sock=~0u;for(u32 i=0;i<WEB_CONNS;i++){CN[i].used=CN[i].keep=0;if(s_settled(i)&&s_state(i)!=WS_IDLE)s_order(i,WC_ABORT);}}
 if(j->op==NET_STOP){stop_all();R.error=15;R.phase=P_FAIL;report(j);return NET_OK;}
#ifdef NUCLEO2_MOTOR
 /* nucleo2: the AI and the browser share the 4 connections of the "red" service; whoever is done gives back the
  * ones it kept open for later (2026-11-14: after the AI studied, the browser had none left for a search). */
 if(j->op==4){stop_all();for(u32 i=0;i<WEB_CONNS;i++)if(CN[i].used||CN[i].keep||s_state(i)!=WS_IDLE)conn_drop(i);R.error=15;R.phase=P_FAIL;report(j);return NET_OK;}
#endif
 if(j->op==NET_START||j->op==NET_POST){
  R.post=0;
  if(j->op==NET_POST){if(!j->post_body||!j->post_bytes){j->state=8;j->error=1;return NET_BAD;}
   R.post=1;R.pbody=(const u8 *)j->post_body;R.pbytes=j->post_bytes;R.plong=j->post_long;
   u32 k=0;while(k<sizeof(R.phead)-1&&j->post_head[k]){R.phead[k]=j->post_head[k];k++;}R.phead[k]=0;}
#ifdef NUCLEO2_MOTOR
  n2_retried=0;
#endif
  char in[193];memcpy(in,j->url,192);in[192]=0;
  if(!url_expand(in,R.url)){j->state=8;j->error=1;return NET_BAD;}
  if(pre(R.url,"https://")&&!tls_ready())return NET_NO;
  stop_all();R.token=j->token;R.redirects=0;R.error=0;R.secure=0;R.location[0]=0;
  if(!parse_url()){j->state=8;j->error=1;return NET_BAD;}
  R.t0=red_ms();begin();step();report(j);return NET_OK;
 }
 if(j->op==NET_STEP){step();report(j);return NET_OK;}
 (void)NO_TEXT;(void)ipre;return NET_NO;
}
