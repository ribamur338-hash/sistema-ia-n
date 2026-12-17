/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Bounded recursive DNS stub: IN/A, classic UDP <=512, one active transaction. */
#include "net44_internal.h"
#include "kernel_buffer.h"
#include "net45_stack.h"
static int active(void){return dns45()->n.state==D45_WAIT_ARP||dns45()->n.state==D45_WAIT_RESPONSE;}
static void fail(u32 error,u32 state){dns45()->n.error=error;dns45()->n.state=state;dns45()->n.result=0;dns45()->n.ttl=0;}
static int same(const volatile char *a,const volatile char *b){for(u32 i=0;i<254;i++){if(a[i]!=b[i])return 0;if(!a[i])return 1;}return 0;}
static u8 lower(u8 c){return c>='A'&&c<='Z'?c+32:c;}
static int readable(u64 p){if(p<0x1000||p>=0x200000)return 0;return kernel_buffer_page(p&~4095ull,0);}
static int normalize(const char *p,char *out){
 u32 len=0;for(;len<254;len++){if(!readable((u64)p+len))return 0;char c=p[len];if(!c)break;out[len]=lower(c);}
 if(!len||len>253)return 0;if(out[len-1]=='.')len--;if(!len)return 0;out[len]=0;
 u32 label=0;for(u32 i=0;i<len;i++){u8 c=out[i];if(c=='.'){if(!label||out[i-1]=='-')return 0;label=0;continue;}
  if(!((c>='a'&&c<='z')||(c>='0'&&c<='9')||c=='-')||(!label&&c=='-')||++label>63)return 0;
 }return label&&out[len-1]!='-';
}
/* A pointer must refer backward to a name within the message. Work/expansion bounded. */
static int decode(const volatile u8 *m,u32 len,u32 start,char *name,u32 *next){
 u32 pos=start,used=0,steps=0,jumped=0;
 while(steps++<128){
  if(pos>=len)return 0;u32 origin=pos;u8 b=m[pos++];
  if(!b){if(!jumped)*next=pos;name[used]=0;return 1;}
  if((b&0xc0)==0xc0){if(pos>=len)return 0;u32 target=((b&63)<<8)|m[pos++];if(target<12||target>=origin)return 0;if(!jumped)*next=pos;jumped=1;pos=target;continue;}
  if((b&0xc0)||b>63||b>len-pos||used+(used?1:0)+b>253)return 0;
  if(used)name[used++]='.';
  for(u32 i=0;i<b;i++){u8 c=m[pos++];if(c<33||c>126||c=='.')return 0;name[used++]=lower(c);}
 }return 0;
}
struct Record {char owner[254];u16 type,klass;u32 ttl,data,length,next;};
static int record(const volatile u8 *m,u32 len,u32 off,struct Record *r){
 if(!decode(m,len,off,r->owner,&off)||off>len||len-off<10)return 0;
 r->type=be16(m+off);r->klass=be16(m+off+2);r->ttl=be32(m+off+4);r->length=be16(m+off+8);r->data=off+10;
 if(r->length>len-r->data)return 0;r->next=r->data+r->length;
 if(r->klass==1&&r->type==1&&r->length!=4)return 0;
 if(r->type==5){char alias[254];u32 end;if(!decode(m,len,r->data,alias,&end)||end!=r->next||!alias[0])return 0;}
 return 1;
}
static void malformed(void){count45(D45_MALFORMED);}
void dns45_input(u32 src,u16 sport,u16 dport,const volatile u8 *m,u32 len){
 volatile struct Dns45Context *c=dns45();
 if(c->n.state!=D45_WAIT_RESPONSE){count45(D45_UDP_UNBOUND);return;}
 if(src!=c->n.server||sport!=53||dport!=c->n.source_port){count45(D45_UNMATCHED);return;}
 if(len<12||len>512){malformed();return;}if(be16(m)!=c->n.transaction_id){count45(D45_UNMATCHED);return;}
 u16 flags=be16(m+2);if(!(flags&0x8000)||(flags&0x7840)||be16(m+4)!=1){malformed();return;}
 char question[254];u32 off;
 if(!decode(m,len,12,question,&off)||off>len||len-off<4){malformed();return;}
 if(!same(question,c->n.name)||be16(m+off)!=1||be16(m+off+2)!=1){count45(D45_UNMATCHED);return;}
 off+=4;count45(D45_RESPONSE_RX);c->n.ticks=clock44();
 if(flags&0x0200){fail(D45_TRUNCATED,D45_FAILED);count45(D45_SERVER_ERRORS);return;}
 c->n.rcode=flags&15;if(c->n.rcode){fail(D45_RCODE,D45_FAILED);count45(D45_SERVER_ERRORS);return;}
 u32 answers=be16(m+6),total=answers+be16(m+8)+be16(m+10),first=off;
 if(total>32){malformed();return;}
 struct Record r;for(u32 i=0;i<total;i++){if(!record(m,len,off,&r)){malformed();return;}off=r.next;}
 if(off!=len){malformed();return;}
 char current[254],alias[254];copy44(current,c->n.name,254);u32 ttl=0xffffffff;
 for(u32 depth=0;depth<=8;depth++){
  u32 cursor=first,next_alias=0,alias_ttl=0,found=0,result=0,result_ttl=0;
  for(u32 i=0;i<answers;i++){
   if(!record(m,len,cursor,&r)){malformed();return;}cursor=r.next;
   if(r.klass!=1||!same(r.owner,current))continue;
   if(r.type==1&&!found){found=1;result=be32(m+r.data);result_ttl=r.ttl;}
   else if(r.type==5&&!next_alias){u32 end;if(!decode(m,len,r.data,alias,&end)){malformed();return;}next_alias=1;alias_ttl=r.ttl;}
  }
  if(found){c->n.result=result;c->n.ttl=result_ttl<ttl?result_ttl:ttl;c->n.error=0;c->n.state=D45_RESOLVED;c->n.last_rtt=c->n.ticks-c->sent_tick;count45(D45_SUCCEEDED);return;}
  if(!next_alias){fail(D45_NO_A,D45_FAILED);count45(D45_SERVER_ERRORS);return;}
  if(same(current,alias)){malformed();return;}
  copy44(current,alias,254);if(alias_ttl<ttl)ttl=alias_ttl;
 }
 fail(D45_LIMIT,D45_FAILED);count45(D45_SERVER_ERRORS);
}
static int transmit(void){
 volatile struct Dns45Context *c=dns45();u8 mac[6];if(!arp44_lookup(c->hop,mac))return 0;
 if(!udp45_send(c->n.server,mac,c->n.source_port,53,c->query,c->query_len)){count45(D45_TX_ERRORS);fail(D45_TX,D45_FAILED);return 0;}
 c->n.attempts++;c->sent_tick=c->n.ticks;c->deadline=c->n.ticks+200;c->n.state=D45_WAIT_RESPONSE;count45(D45_QUERY_TX);return 1;
}
void dns45_tick(void){
 volatile struct Dns45Context *c=dns45();c->n.ticks=clock44();
 if(c->ip_generation!=net44()->n.generation){
  c->ip_generation=net44()->n.generation;if(active())count45(D45_CANCELLED);
  c->n.state=D45_IDLE;c->n.error=D45_CANCEL;c->n.result=c->n.ttl=0;c->n.generation++;return;
 }
 if(!active())return;
 if(!net44()->n.configured){fail(D45_CONFIG,D45_FAILED);return;}
 if(!link44_ready()||!net44()->attached){fail(D45_DRIVER,D45_FAILED);return;}
 if(c->n.state==D45_WAIT_ARP){
  u8 mac[6];if(arp44_lookup(c->hop,mac)){transmit();return;}
  if(c->n.ticks<c->deadline)return;
  if(c->arp_attempts>=3){count45(D45_ARP_TIMEOUTS);fail(D45_ARP_TIMEOUT,D45_TIMED_OUT);return;}
  c->arp_attempts++;c->deadline=c->n.ticks+100;
  if(!arp44_request(c->hop)){count45(D45_TX_ERRORS);fail(D45_TX,D45_FAILED);}return;
 }
 if(c->n.ticks>=c->deadline){
  if(c->n.attempts>=2){count45(D45_TIMEOUTS);fail(D45_RESPONSE_TIMEOUT,D45_TIMED_OUT);return;}
  u8 mac[6];if(!arp44_lookup(c->hop,mac)){c->n.state=D45_WAIT_ARP;c->arp_attempts=1;c->deadline=c->n.ticks+100;if(!arp44_request(c->hop)){count45(D45_TX_ERRORS);fail(D45_TX,D45_FAILED);}}else transmit();
 }
}
static int server(u32 ip){
 volatile struct Dns45Context *c=dns45();
 if(ip&&(!ip44_unicast(ip)||ip==net44()->n.ip||(net44()->n.configured&&(ip==(net44()->n.ip&net44()->n.mask)||ip==(net44()->n.ip|~net44()->n.mask))))){c->n.error=D45_SERVER;return 0;}
 if(active())count45(D45_CANCELLED);c->n.server=ip;c->n.state=D45_IDLE;c->n.error=0;c->n.rcode=0;c->n.result=c->n.ttl=0;c->n.attempts=0;c->n.name[0]=0;c->n.generation++;return 1;
}
static int query(const char *name){
 volatile struct Dns45Context *c=dns45();dns45_tick();
 if(active()){count45(D45_BUSY);c->n.error=D45_PENDING;return 0;}
 char normalized[254];clear44(normalized,254);
 if(!normalize(name,normalized)){count45(D45_INVALID_NAME);fail(D45_NAME,D45_FAILED);return 0;}
 copy44(c->n.name,normalized,254);c->n.error=c->n.rcode=c->n.result=c->n.ttl=c->n.attempts=0;c->n.last_rtt=0;c->n.generation++;
 if(!net44()->n.configured){fail(D45_CONFIG,D45_FAILED);return 0;}
 if(!c->n.server){fail(D45_SERVER,D45_FAILED);return 0;}
 if(!link44_ready()||!net44()->attached){fail(D45_DRIVER,D45_FAILED);return 0;}
 c->hop=route44(c->n.server);if(!c->hop){fail(D45_ROUTE,D45_FAILED);return 0;}
 u32 low,high;__asm__ volatile("rdtsc":"=a"(low),"=d"(high));u32 mix=low^high^(++c->serial*40503u)^(u32)c->n.ticks;
 c->n.transaction_id=mix&65535;c->n.source_port=49152+((mix>>16)&16383);
 clear44(c->query,sizeof(c->query));put16(c->query,c->n.transaction_id);put16(c->query+2,0x0100);put16(c->query+4,1);
 u32 w=12,pos=0;while(normalized[pos]){u32 start=pos;while(normalized[pos]&&normalized[pos]!='.')pos++;u32 n=pos-start;c->query[w++]=n;copy44(c->query+w,normalized+start,n);w+=n;if(normalized[pos])pos++;}
 c->query[w++]=0;put16(c->query+w,1);put16(c->query+w+2,1);c->query_len=w+4;
 u8 mac[6];if(arp44_lookup(c->hop,mac))return transmit();
 c->n.state=D45_WAIT_ARP;c->arp_attempts=1;c->deadline=c->n.ticks+100;
 if(!arp44_request(c->hop)){count45(D45_TX_ERRORS);fail(D45_TX,D45_FAILED);return 0;}return 1;
}
static u64 lock(void){u64 f;__asm__ volatile("pushfq;popq %0;cli":"=r"(f)::"memory");return f;}
static void unlock(u64 f){__asm__ volatile("pushq %0;popfq"::"r"(f):"memory","cc");}
int dns45_server(u32 ip){return server(ip);}
static int api_server(u32 ip){u64 f=lock();int ok=server(ip);unlock(f);return ok;}
static int __attribute__((used,noinline)) api_query_impl(const char *p){u64 f=lock();int ok=query(p);unlock(f);return ok;}
__attribute__((naked)) static int api_query(const char *p __attribute__((unused))){__asm__(N45_GATE("api_query_impl"));}
static const volatile struct Dns45Info *api_info(void){return &dns45()->n;}
void dns45_init(void){volatile struct Dns45Context *c=dns45();if(c->n.magic==SYSAI_DNS45_MAGIC)return;clear44(c,sizeof(*c));c->n.magic=SYSAI_DNS45_MAGIC;c->n.version=1;c->n.size=512;c->n.tick_hz=100;c->ip_generation=net44()->n.generation;c->n.server_api=(u64)api_server;c->n.query_api=(u64)api_query;c->n.info_api=(u64)api_info;}
static void text(Output o,const char *s){while(*s)o(*s++);}
static void number(Output o,u64 n){char b[24];u32 k=0;do{b[k++]='0'+n%10;n/=10;}while(n);while(k)o(b[--k]);}
static void ip(Output o,u32 n){for(u32 i=0;i<4;i++){if(i)o('.');number(o,(n>>(24-i*8))&255);}}
void dns45_show(Output o){
 volatile struct Dns45Info *n=&dns45()->n;text(o,"DNS servidor=");ip(o,n->server);text(o," nombre=");for(u32 i=0;i<254&&n->name[i];i++)o(n->name[i]);text(o," estado=");
 switch(n->state){case D45_IDLE:text(o,"inactivo");break;case D45_WAIT_ARP:text(o,"resolviendo ARP");break;case D45_WAIT_RESPONSE:text(o,"esperando respuesta");break;case D45_RESOLVED:text(o,"resuelto IP=");ip(o,n->result);text(o," TTL=");number(o,n->ttl);break;case D45_TIMED_OUT:text(o,"tiempo agotado");break;default:text(o,"error");}
 text(o," codigo=");number(o,n->error);text(o," RCODE=");number(o,n->rcode);
 o('\n');text(o,"UDP RX/TX=");number(o,n->counter[D45_UDP_RX]);o('/');number(o,n->counter[D45_UDP_TX]);text(o," error longitud/checksum=");number(o,n->counter[D45_UDP_LENGTH]);o('/');number(o,n->counter[D45_UDP_CHECKSUM]);
 text(o," DNS consultas/respuestas=");number(o,n->counter[D45_QUERY_TX]);o('/');number(o,n->counter[D45_RESPONSE_RX]);text(o," invalida/no coincidente=");number(o,n->counter[D45_MALFORMED]);o('/');number(o,n->counter[D45_UNMATCHED]);text(o," timeout DNS/ARP=");number(o,n->counter[D45_TIMEOUTS]);o('/');number(o,n->counter[D45_ARP_TIMEOUTS]);o('\n');
}
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int parse_ip(const char *p,u32 *ip){u32 v=0;for(u32 i=0;i<4;i++){u32 x=0,n=0;while(*p>='0'&&*p<='9'){if(++n>3)return 0;x=x*10+*p++-'0';}if(!n||x>255)return 0;v=(v<<8)|x;if(i<3&&*p++!='.')return 0;}if(*p)return 0;*ip=v;return 1;}
void dns45_console(Output o,const char *line){
 if(eq(line,"dns")||eq(line,"dns server")){dns45_show(o);return;}
 if(eq(line,"dns cancel")){if(active())count45(D45_CANCELLED);fail(D45_CANCEL,D45_IDLE);dns45_show(o);return;}
 if(line[0]=='d'&&line[1]=='n'&&line[2]=='s'&&line[3]==' '){
  const char *p=line+4;const char *prefix="server ";u32 k=0;while(prefix[k]&&p[k]==prefix[k])k++;
  if(!prefix[k]){u32 n;if(parse_ip(p+k,&n))server(n);else dns45()->n.error=D45_SERVER;}
  else query(p);dns45_show(o);return;
 }
 text(o,"Uso: dns DOMINIO | dns | dns server IP | dns cancel\n");
}
