/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Bounded asynchronous HTTP/1.x GET client; no heap, sockets or host OS. */
#include "http47_internal.h"
#include "kernel_buffer.h"
static const volatile struct Tls50Api *tls50(void){return (void *)TLS50_ADDRESS;}
static int h50(u64 op,u64 a,u64 b){
 volatile struct Http47 *c=http47();u64 root=*(volatile u64 *)0x9598;if(!root||root<0x100000||root>0x200000-4096||!kernel_buffer_page(root,1))return -1;u64 bounce=root+3584;u32 size=op==T50_OPEN?sizeof(struct Tls50Config):op==T50_WRITE||op==T50_READ?(u32)b:0;if(size>512)return -1;
 if(op==T50_OPEN||op==T50_WRITE)copy44((void *)bounce,(void *)a,size);int result=((SysaiTls50Call)tls50()->call_api)(op,size?bounce:a,b,c->n.deadline);if(op==T50_READ&&result>0&&(u32)result<=size)copy44((void *)a,(void *)bounce,(u32)result);return result;
}
static void h50_release(void){volatile struct Http47 *c=http47();if(c->tls_owned){h50(T50_CANCEL,0,0);c->tls_owned=0;}}
static int h47_active(void){u32 s=http47()->n.state;return s>=H47_DNS&&s<=H47_CLOSING;}
void http47_error(u32 e){
 volatile struct Http47 *c=http47();if(c->n.state==H47_FAILED)return;
 h50_release();download57_abort();c->n.error=e;c->n.state=H47_FAILED;c->n.failed++;if(c->n.body_length)c->n.flags|=H47_PARTIAL;
 if(c->claimed){if(c->tcp_owned)http47_abort(c->n.tcp_generation);http47_release();c->claimed=0;}
}
static void h47_done(void){volatile struct Http47 *c=http47();h50_release();int committed=download57_commit();if(committed<0){http47_error(H47_COMMIT_UNKNOWN);c->n.state=H47_UNCERTAIN;return;}if(!committed){http47_error(H47_STORAGE);return;}c->n.state=H47_DONE;c->n.error=0;c->n.flags|=H47_COMPLETE;c->n.completed++;if(c->claimed)http47_release();c->claimed=0;}
/* The page buffer is full: the rest of the body would be discarded, so stop downloading it. */
static int h47_full(void){volatile struct Http47 *c=http47();if(c->n.state!=H47_BODY||c->download.mode||c->n.body_length<(c->sink?c->sink_cap:SYSAI_HTTP47_BODY))return 0;c->n.flags|=H47_PARTIAL;return 1;}
static int h47_hex(char x){return (x>='0'&&x<='9')||(x>='a'&&x<='f')||(x>='A'&&x<='F');}
static int h47_url(void){
 volatile struct Http47 *c=http47();const volatile char *p=c->n.url;u32 start=7;
 if(p[0]=='h'&&p[1]=='t'&&p[2]=='t'&&p[3]=='p'&&p[4]=='s'&&p[5]==':'&&p[6]=='/'&&p[7]=='/'){c->secure=1;start=8;c->n.flags|=H47_SECURE;}
 else {const char *scheme="http://";for(u32 i=0;i<7;i++)if(p[i]!=scheme[i])return H47_SCHEME;}
 u32 end=start;while(p[end]&&p[end]!='/'&&p[end]!='?'&&p[end]!='#')end++;
 u32 host_end=start;while(host_end<end&&p[host_end]!=':')host_end++;
 if(host_end==start||host_end-start>127)return H47_URL;
 c->host_offset=start;c->host_length=host_end-start;c->n.port=c->secure?443:80;
 if(host_end<end){u32 v=0,k=host_end+1;if(k==end)return H47_URL;for(;k<end;k++){if(p[k]<'0'||p[k]>'9'||v>6553)return H47_URL;v=v*10+p[k]-'0';}if(!v||v>65535)return H47_URL;c->n.port=v;c->explicit_port=1;}
 u32 numeric=1,label=0;for(u32 k=start;k<host_end;k++){
  char x=p[k];if(x!='.'&&(x<'0'||x>'9'))numeric=0;
  if(x=='.'){if(!label||p[k-1]=='-')return H47_URL;label=0;}
  else {if(!((x>='a'&&x<='z')||(x>='A'&&x<='Z')||(x>='0'&&x<='9')||x=='-')||(!label&&x=='-')||++label>63)return H47_URL;}
 }if(!label||p[host_end-1]=='-')return H47_URL;
 if(numeric){u32 k=start,ip=0;for(u32 j=0;j<4;j++){u32 n=0,v=0;while(k<host_end&&p[k]>='0'&&p[k]<='9'){if(++n>3)return H47_URL;v=v*10+p[k++]-'0';}if(!n||v>255)return H47_URL;ip=(ip<<8)|v;if(j<3&&(k>=host_end||p[k++]!='.'))return H47_URL;}if(k!=host_end||!ip44_unicast(ip))return H47_URL;c->n.server_ip=ip;}
 c->path_offset=end;u32 k=end;while(p[k]&&p[k]!='#'){if(p[k]=='%'){if(!p[k+1]||!p[k+2]||!h47_hex(p[k+1])||!h47_hex(p[k+2]))return H47_URL;k+=3;}else k++;}c->path_length=k-end;
 u32 w=0;const char *get="GET ";while(*get)c->request[w++]=*get++;
 if(!c->path_length||p[end]=='?')c->request[w++]='/';
 for(k=0;k<c->path_length;k++)c->request[w++]=p[end+k];
 const char *mid=" HTTP/1.1\r\nHost: ";while(*mid)c->request[w++]=*mid++;
 for(k=start;k<end;k++)c->request[w++]=p[k];
 const char *tail="\r\nConnection: close\r\nAccept-Encoding: identity\r\nUser-Agent: Mozilla/5.0 (compatible; SYSTEMAI/0.5)\r\n\r\n";
 while(*tail){if(w>=sizeof(c->request))return H47_LIMIT;c->request[w++]=*tail++;}c->request_length=w;return 0;
}
static int h47_connect(void){volatile struct Http47 *c=http47();int ok;
 if(c->secure){
  if(tls50()->magic!=TLS50_MAGIC||tls50()->version!=1||tls50()->active){http47_error(H47_TLS_ERROR);return 0;}
  struct Tls50Config config;config.ip=c->n.server_ip;config.port=c->n.port;copy44(config.host,c->n.url+c->host_offset,c->host_length);config.host[c->host_length]=0;
  c->tls_owned=1;ok=h50(T50_OPEN,(u64)&config,0)>0;
 }else ok=http47_connect(c->n.server_ip,c->n.port);c->n.tcp_generation=(u32)http47_tcp()->generation;c->tcp_owned=!c->secure;if(!ok){http47_error(c->secure?H47_TLS_ERROR:H47_TCP_ERROR);return 0;}c->n.state=H47_CONNECT;c->n.deadline=c->n.ticks+1000;return 1;}
static int h47_readable(u64 p){
 if(p<0x5000||p>0x200000-192)return 0;
 for(u64 a=p&~4095ull;a<p+192;a+=4096){if(!kernel_buffer_page(a,0))return 0;}return 1;
}
static int __attribute__((used,noinline)) h47_get_impl(const char *url){
 volatile struct Http47 *c=http47();if(c->n.magic!=SYSAI_HTTP47_MAGIC||h47_active())return 0;
 char temp[192];u32 n=0;u64 addr=(u64)url;
 if(!h47_readable(addr)){c->n.state=H47_IDLE;http47_error(H47_URL);return 0;}
 while(n<191&&url[n]){if((u8)url[n]<=32||(u8)url[n]>=127)break;temp[n]=url[n];n++;}
 int valid=n&&n<192&&!url[n];if(n==191&&url[n])valid=0;temp[n]=0;
 /* Preserve public API addresses and lifetime counters across requests. */
 clear44((volatile u8 *)c+sizeof(c->n),sizeof(*c)-sizeof(c->n));clear44(c->n.url,sizeof(c->n.url));copy44(c->n.url,temp,n);
 c->n.state=H47_IDLE;c->n.error=c->n.status=c->n.flags=c->n.body_length=c->n.header_length=c->n.server_ip=c->n.tcp_generation=0;c->n.content_length=0xffffffffu;c->n.wire_rx=0;c->n.generation++;c->n.requests++;c->n.ticks=clock44();
 if(!valid){http47_error(H47_URL);return 0;}u32 err=h47_url();if(err){http47_error(err);return 0;}
 if(!net44()->n.configured){http47_error(H47_CONFIG);return 0;}
 if(!c->secure){if(!http47_claim()){http47_error(H47_BUSY);return 0;}c->claimed=1;}c->ip_generation=net44()->n.generation;c->total_deadline=c->n.ticks+3000;c->n.deadline=c->n.ticks+1000;
 if(c->n.server_ip)return h47_connect();
 char host[128];copy44(host,c->n.url+c->host_offset,c->host_length);host[c->host_length]=0;
 if(!((SysaiDnsQuery)(u64)dns45()->n.query_api)(host)){http47_error(H47_DNS_ERROR);return 0;}c->dns_generation=dns45()->n.generation;c->n.state=H47_DNS;return 1;
}
__attribute__((naked)) static int h47_get(const char *p __attribute__((unused))){__asm__(N45_GATE("h47_get_impl"));}
static const volatile struct Http47Info *h47_info(void){return &http47()->n;}
void http47_init(void){volatile struct Http47 *c=http47();if(c->n.magic==SYSAI_HTTP47_MAGIC){c->n.start_api=(u64)h47_get;c->n.info_api=(u64)h47_info;return;}clear44(c,sizeof(*c));c->n.magic=SYSAI_HTTP47_MAGIC;c->n.version=1;c->n.size=sizeof(c->n);c->n.start_api=(u64)h47_get;c->n.info_api=(u64)h47_info;c->n.header_address=(u64)c->headers;c->n.body_address=(u64)c->body;c->n.content_length=0xffffffffu;}

static void h50_tick(void){
 volatile struct Http47 *c=http47();
 if(c->n.state==H47_CONNECT){int v=h50(T50_STEP,0,0);if(v<0){http47_error(H47_TLS_ERROR);return;}if(!v)return;c->n.flags|=H47_AUTHENTICATED;c->n.state=H47_SEND;c->n.deadline=c->n.ticks+300;}
 if(c->n.state==H47_SEND){int v=h50(T50_WRITE,(u64)c->request+c->request_sent,c->request_length-c->request_sent);if(v<0){http47_error(H47_TLS_ERROR);return;}if(!v)return;c->request_sent+=v;c->n.deadline=c->n.ticks+300;if(c->request_sent<c->request_length)return;c->n.state=H47_HEADERS;}
 if(!c->tls_eof){u8 *data=(u8 *)(*(volatile u64 *)0x9598+3584);for(u32 i=0;i<16;i++){int v=h50(T50_READ,(u64)data,512);if(v==-2){c->tls_eof=1;if(!http47_eof())return;break;}if(v<0){if(c->n.status>=200&&c->n.body_length){c->tls_eof=1;c->framed=1;c->n.flags|=H47_PARTIAL;break;}http47_error(H47_TLS_ERROR);return;}if(!v)break;http47_feed(data,v);if(c->n.state==H47_FAILED)return;if(h47_full()){h47_done();return;}if(c->n.state!=H47_CLOSING)c->n.deadline=c->n.ticks+300;}}
 if(c->framed){if(c->n.state!=H47_CLOSING){c->n.state=H47_CLOSING;c->n.deadline=c->n.ticks+500;}int v=h50(T50_CLOSE,0,0);if(v!=0)h47_done();}
}
void http47_tick(void){
 volatile struct Http47 *c=http47();if(c->n.magic!=SYSAI_HTTP47_MAGIC)return;if(c->secure&&tls50()->busy)return;c->n.ticks=clock44();if(!h47_active())return;
 if(c->ip_generation!=net44()->n.generation){http47_error(H47_CANCEL);return;}
 if(c->n.ticks>=c->n.deadline||c->n.ticks>=c->total_deadline){http47_error(H47_TIMEOUT);return;}
 if(c->n.state==H47_DNS){if(c->dns_generation!=dns45()->n.generation){http47_error(H47_DNS_ERROR);return;}if(dns45()->n.state==D45_RESOLVED){c->n.server_ip=dns45()->n.result;h47_connect();}else if(dns45()->n.state==D45_FAILED||dns45()->n.state==D45_TIMED_OUT)http47_error(H47_DNS_ERROR);return;}
 if(c->secure){h50_tick();return;}
 const volatile struct Tcp46Info *t=http47_tcp();if((u32)t->generation!=c->n.tcp_generation){http47_error(H47_OWNER);return;}if(t->state==T46_FAILED){http47_error(H47_TCP_ERROR);return;}
 if(c->n.state==H47_CONNECT){if(t->state!=T46_ESTABLISHED&&t->state!=T46_CLOSE_WAIT)return;c->n.state=H47_SEND;c->n.deadline=c->n.ticks+300;}
 if(!c->stop_send&&c->request_sent<c->request_length&&t->state==T46_ESTABLISHED&&!t->tx_pending){
  u32 n=c->request_length-c->request_sent;if(n>512)n=512;if(n>t->mss)n=t->mss;if(n>t->peer_window)n=t->peer_window;
  if(n){int accepted=http47_send((const u8 *)c->request+c->request_sent,n);if(accepted>0){c->request_sent+=accepted;c->n.deadline=c->n.ticks+300;}}
 }
 if(c->n.state==H47_SEND&&c->request_sent==c->request_length)c->n.state=H47_HEADERS;
 u8 data[128];for(u32 i=0;i<64&&t->rx_available;i++){
  int n=http47_receive(data,sizeof(data));if(n<0){http47_error(H47_OWNER);return;}if(!n)break;
  if(c->n.state==H47_SEND)c->n.state=H47_HEADERS;http47_feed(data,n);if(c->n.state==H47_FAILED)return;if(h47_full()){http47_abort(c->n.tcp_generation);h47_done();return;}if(c->n.state!=H47_CLOSING)c->n.deadline=c->n.ticks+300;
 }
 if(t->rx_available)return;
 if(t->state==T46_CLOSE_WAIT||t->state==T46_CLOSED||t->state==T46_TIME_WAIT){if(!http47_eof())return;}
 if(c->framed){if(c->n.state!=H47_CLOSING){c->n.state=H47_CLOSING;c->n.deadline=c->n.ticks+500;if(!http47_close()){http47_error(H47_TCP_ERROR);return;}}if(t->state==T46_CLOSED||t->state==T46_TIME_WAIT)h47_done();}
}
static void h47_text(Output o,const char *p){while(*p)o(*p++);}
static void h47_number(Output o,u64 n){char b[24];u32 k=0;do{b[k++]='0'+n%10;n/=10;}while(n);while(k)o(b[--k]);}
static void h47_view(Output o,const volatile u8 *p,u32 n){for(u32 i=0;i<n;i++){u8 ch=p[i];if(ch=='\r')continue;o(ch=='\n'||(ch>=32&&ch<127)?ch:'.');}o('\n');}
static int h47_eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
void http47_show(Output o){volatile struct Http47Info *n=&http47()->n;h47_text(o,(n->flags&H47_SECURE)?"HTTPS estado=":"HTTP estado=");h47_number(o,n->state);h47_text(o,n->state==H47_DONE?" completo":n->state==H47_UNCERTAIN?" publicacion incierta; original recuperable":n->state==H47_FAILED?" error":h47_active()?" pendiente":" inactivo");h47_text(o," codigo=");h47_number(o,n->error);h47_text(o," TLS_verificado=");h47_number(o,!!(n->flags&H47_AUTHENTICATED));h47_text(o," status=");h47_number(o,n->status);h47_text(o," cabeceras/contenido=");h47_number(o,n->header_length);o('/');h47_number(o,n->body_length);h47_text(o," consultas/ok/error=");h47_number(o,n->requests);o('/');h47_number(o,n->completed);o('/');h47_number(o,n->failed);o('\n');}
void http47_console(Output o,const char *line){
 volatile struct Http47 *c=http47();if(h47_eq(line,"http recover")){download63_recover(o);return;}if(c->n.magic!=SYSAI_HTTP47_MAGIC){h47_text(o,"HTTP no disponible: pagina usada por fixture de prueba; reinicie imagen normal\n");return;}if(h47_eq(line,"http file")){download57_show(o);return;}
 if(h47_eq(line,"http cancel")){if(h47_active())http47_error(H47_CANCEL);http47_show(o);return;}
 if(h47_eq(line,"http headers")){http47_show(o);h47_view(o,c->headers,c->n.header_length);return;}
 if(h47_eq(line,"http body")){http47_show(o);if(c->download.mode){h47_text(o,"DOWNLOAD streamed bytes=");h47_number(o,c->n.body_length);h47_text(o," sector_buffer_peak=");h47_number(o,c->download.highwater);h47_text(o," writes=");h47_number(o,c->download.writes);o('\n');}else h47_view(o,c->body,c->n.body_length);return;}
 if(h47_eq(line,"http")){http47_show(o);if(c->n.state==H47_DONE||c->n.state==H47_FAILED){h47_view(o,c->headers,c->n.header_length);if(c->download.mode){h47_text(o,"DOWNLOAD streamed bytes=");h47_number(o,c->n.body_length);h47_text(o," sector_buffer_peak=");h47_number(o,c->download.highwater);h47_text(o," writes=");h47_number(o,c->download.writes);o('\n');}else h47_view(o,c->body,c->n.body_length);}return;}
 if(line[0]=='h'&&line[1]=='t'&&line[2]=='t'&&line[3]=='p'&&line[4]==' '&&line[5]=='s'&&line[6]=='a'&&line[7]=='v'&&line[8]=='e'&&line[9]==' '){
  if(h47_active()){h47_text(o,"HTTP ocupado\n");return;}
  char name[13];u32 k=0;const char *p=line+10;
  while(p[k]&&p[k]!=' '&&k<12){name[k]=p[k];k++;}name[k]=0;
  if(p[k]!=' '||!download57_name(name)){h47_text(o,"Uso: http save ARCHIVO.BIN https://HOST/RUTA\n");return;}p+=k+1;
  const char *scheme="https://";for(k=0;scheme[k];k++)if(p[k]!=scheme[k]){h47_text(o,"DOWNLOAD requiere HTTPS\n");return;}
  if(h47_get_impl(p)){if(!download57_open(name))http47_error(H47_STORAGE);else c->total_deadline=c->n.ticks+30000;}
  http47_show(o);return;
 }
 if(line[0]=='h'&&line[1]=='t'&&line[2]=='t'&&line[3]=='p'&&line[4]==' '){if(h47_active()){h47_text(o,"HTTP ocupado; consulte http o use http cancel\n");return;}h47_get_impl(line+5);http47_show(o);return;}
 h47_text(o,"Uso: http URL | http save N.BIN https://HOST/RUTA | http file | http cancel\n");
}
