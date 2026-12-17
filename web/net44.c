/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Protocol service and console, independent of kernel implementation. */
#include "net44_internal.h"
#include "net45_stack.h"
void clear44(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
void copy44(volatile void *d,const volatile void *s,u32 n){volatile u8 *a=d;const volatile u8 *b=s;while(n--)*a++=*b++;}
int equal44(const volatile u8 *a,const volatile u8 *b,u32 n){while(n--)if(*a++!=*b++)return 0;return 1;}
int mac44_valid(const volatile u8 *p){u8 any=0;for(u32 i=0;i<6;i++)any|=p[i];return any&&!(p[0]&1);}
int tx44(const u8 *p,u32 n){if(!link44_send(p,n)){count44(N44_TX_ERRORS);net44()->n.error=N44_TX;return 0;}return 1;}
static void __attribute__((used,noinline)) receive_impl(const volatile u8 *f,u32 len){
 volatile struct Net44Context *c=net44();if(!c->n.configured||!link44_ready()){count44(N44_IGNORED);return;}
 c->n.ticks=clock44();link44_mac(c->mac);if(len<14){count44(N44_LENGTH_ERRORS);return;}
 if(!mac44_valid(f+6)){count44(N44_PROTOCOL_DROPS);return;}
 int own=equal44(f,c->mac,6),broadcast=1;for(u32 i=0;i<6;i++)if(f[i]!=255)broadcast=0;
 u16 type=be16(f+12);if(type==0x0806&&(own||broadcast))arp44_input(f,len);
 else if(type==0x0800&&own)ipv4_44_input(f,len);else count44(N44_IGNORED);
}
__attribute__((naked)) static void receive(const volatile u8 *p __attribute__((unused)),u32 n __attribute__((unused))){__asm__(N45_GATE("receive_impl"));}
static int configure(u32 ip,u32 mask,u32 gateway){
 volatile struct Net44Context *c=net44();
 if(ip||mask||gateway){
  u32 inverse=~mask;
  if(!ip44_unicast(ip)||!mask||inverse<3||(inverse&(inverse+1))||ip==(ip&mask)||ip==(ip|inverse)||
    (gateway&&(!ip44_unicast(gateway)||gateway==ip||(gateway&mask)!=(ip&mask)||gateway==(ip&mask)||gateway==(ip|inverse)))){
   count44(N44_CONFIG_ERRORS);c->n.error=N44_CONFIG;return 0;
  }
 }
 clear44(c->arp,sizeof(c->arp));clear44(&c->ping,sizeof(c->ping));clear44(&c->reply,sizeof(c->reply));
 c->n.ip=ip;c->n.mask=mask;c->n.gateway=gateway;c->n.configured=ip!=0;c->n.error=0;c->n.generation++;
 c->n.ping_state=N44_IDLE;c->n.ping_target=c->n.ping_next_hop=0;c->n.last_rtt=c->n.ping_sent_tick=0;return 1;
}
/* Network setup once the TSC rate exists (the I217 path needs it): NIC, then fixed IPv4 and DNS; no DHCP yet. */
int dns45_server(u32 ip);
static void auto44(void){u64 m=*(volatile u64 *)0x95a0;if(net44()->n.configured||m<0x100000||m>=0x200000||*(volatile u64 *)(m+152)<1000000)return;((u64(*)(Output,u64,u64,u64))0x21d424ull)(0,1,0,0);configure(0xc0a801c8u,0xffffff00u,0xc0a80101u);dns45_server(0x503a3dfeu);}
static int service(void){
 volatile struct Net44Context *c=net44();if(c->servicing)return 0;c->servicing=1;c->n.ticks=clock44();auto44();
 if(!c->attached){c->attached=link44_bind(receive);if(!c->attached)c->n.error=N44_BIND;}
 int done=0;if(c->attached&&link44_ready()){
  u8 mac[6];link44_mac(mac);
  if(!equal44(mac,c->mac,6)){copy44(c->mac,mac,6);clear44(c->arp,sizeof(c->arp));}
  done=link44_poll();if(c->n.configured)icmp44_tick();
 }else {c->reply.active=0;if(c->n.ping_state==N44_WAIT_ARP||c->n.ping_state==N44_WAIT_ECHO){c->n.ping_state=N44_FAILED;c->n.error=N44_DRIVER;}}
 dns45_tick();tcp46_tick();http47_tick();c->servicing=0;return done;
}
static u64 lock(void){u64 f;__asm__ volatile("pushfq;popq %0;cli":"=r"(f)::"memory");return f;}
static void unlock(u64 f){__asm__ volatile("pushq %0;popfq"::"r"(f):"memory","cc");}
static int __attribute__((used,noinline)) api_config_impl(u32 ip,u32 mask,u32 gw){u64 f=lock();int ok=configure(ip,mask,gw);unlock(f);return ok;}
static int __attribute__((used,noinline)) api_ping_impl(u32 ip){u64 f=lock();service();int ok=ping44_start(ip);unlock(f);return ok;}
static int __attribute__((used,noinline)) api_poll_impl(void){u64 f=lock();int n=service();unlock(f);return n;}
__attribute__((naked)) static int api_config(u32 ip __attribute__((unused)),u32 mask __attribute__((unused)),u32 gw __attribute__((unused))){__asm__(N45_GATE("api_config_impl"));}
__attribute__((naked)) static int api_ping(u32 ip __attribute__((unused))){__asm__(N45_GATE("api_ping_impl"));}
__attribute__((naked)) static int api_poll(void){__asm__(N45_GATE("api_poll_impl"));}
static const volatile struct Net44Info *api_info(void){return &net44()->n;}
static void init(void){
 tls49_bridge_init();
 volatile struct Net44Context *c=net44();if(c->n.magic==SYSAI_NET44_MAGIC){dns45_init();tcp46_init();if(!c->http_initialized){http47_init();c->http_initialized=1;}return;}
 clear44(c,sizeof(*c));c->n.magic=SYSAI_NET44_MAGIC;c->n.version=1;c->n.size=sizeof(c->n);c->n.tick_hz=100;
 c->n.configure_api=(u64)api_config;c->n.ping_api=(u64)api_ping;c->n.poll_api=(u64)api_poll;c->n.info_api=(u64)api_info;
 c->attached=link44_bind(receive);if(!c->attached)c->n.error=N44_BIND;dns45_init();tcp46_init();if(!c->http_initialized){http47_init();c->http_initialized=1;}
}
static void text(Output o,const char *p){while(*p)o(*p++);}
static void number(Output o,u64 v){char b[24];u32 n=0;do{b[n++]='0'+v%10;v/=10;}while(v);while(n)o(b[--n]);}
static void address(Output o,u32 ip){for(u32 i=0;i<4;i++){if(i)o('.');number(o,(ip>>(24-i*8))&255);}}
static const char *state_name(u32 n){switch(n){case N44_IDLE:return "inactivo";case N44_WAIT_ARP:return "resolviendo ARP";case N44_WAIT_ECHO:return "esperando Echo";case N44_REPLY:return "respuesta recibida";case N44_TIMEOUT:return "tiempo agotado";default:return "error";}}
static void ping_show(Output out){volatile struct Net44Info *n=&net44()->n;text(out,"PING ");address(out,n->ping_target);text(out,": ");text(out,state_name(n->ping_state));if(n->ping_state==N44_REPLY){text(out," RTT=");number(out,n->last_rtt*10);text(out," ms (resolucion 10 ms)");}text(out," error=");number(out,n->error);out('\n');}
static void show(Output out){
 volatile struct Net44Info *n=&net44()->n;text(out,"IPv4 API v1 ");text(out,n->configured?"configurada IP=":"sin configurar IP=");address(out,n->ip);text(out," mascara=");address(out,n->mask);text(out," gateway=");address(out,n->gateway);out('\n');
 text(out,"ARP RX/TX=");number(out,n->counter[N44_ARP_RX]);out('/');number(out,n->counter[N44_ARP_TX]);text(out," IPv4 RX/TX=");number(out,n->counter[N44_IP_RX]);out('/');number(out,n->counter[N44_IP_TX]);out('\n');
 text(out,"ICMP request RX/TX=");number(out,n->counter[N44_ECHO_REQUEST_RX]);out('/');number(out,n->counter[N44_ECHO_REQUEST_TX]);text(out," reply RX/TX=");number(out,n->counter[N44_ECHO_REPLY_RX]);out('/');number(out,n->counter[N44_ECHO_REPLY_TX]);out('\n');
 text(out,"Errores len/ip/icmp/frag/arp/tx=");for(u32 i=0;i<6;i++){const u32 k[6]={N44_LENGTH_ERRORS,N44_IP_CHECKSUM,N44_ICMP_CHECKSUM,N44_FRAGMENT_DROPS,N44_ARP_ERRORS,N44_TX_ERRORS};if(i)out('/');number(out,n->counter[k[i]]);}out('\n');
 text(out,"Timeout ARP/Echo=");number(out,n->counter[N44_ARP_TIMEOUTS]);out('/');number(out,n->counter[N44_PING_TIMEOUTS]);text(out," sin ruta=");number(out,n->counter[N44_NO_ROUTE]);text(out," config invalida=");number(out,n->counter[N44_CONFIG_ERRORS]);text(out," ignorados=");number(out,n->counter[N44_IGNORED]);text(out," protocolo=");number(out,n->counter[N44_PROTOCOL_DROPS]);text(out," busy=");number(out,n->counter[N44_BUSY]);out('\n');ping_show(out);
}
static int eq(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int parse_ip(const char **p,u32 *value){
 const char *s=*p;u32 ip=0;for(u32 i=0;i<4;i++){u32 v=0,digits=0;while(*s>='0'&&*s<='9'){if(++digits>3)return 0;v=v*10+*s++-'0';}if(!digits||v>255)return 0;ip=(ip<<8)|v;if(i<3){if(*s++!='.')return 0;}}
 *p=s;*value=ip;return 1;
}
static void console(Output out){
 const char *line=(void *)0x61080;
 if(eq(line,"ip")||eq(line,"ping")){show(out);return;}
 if(eq(line,"ip off")){configure(0,0,0);show(out);return;}
 if(line[0]=='i'&&line[1]=='p'&&line[2]==' '){
  const char *p=line+3;u32 ip,mask,gw;
  if(parse_ip(&p,&ip)&&*p++==' '&&parse_ip(&p,&mask)&&*p++==' '&&parse_ip(&p,&gw)&&!*p){configure(ip,mask,gw);show(out);return;}
  count44(N44_CONFIG_ERRORS);net44()->n.error=N44_ARGUMENT;text(out,"Uso: ip IP MASCARA GATEWAY | ip off\n");return;
 }
 if(line[0]=='p'&&line[1]=='i'&&line[2]=='n'&&line[3]=='g'&&line[4]==' '){
  const char *p=line+5;u32 dst;if(parse_ip(&p,&dst)&&!*p){ping44_start(dst);ping_show(out);return;}
 }
 net44()->n.error=N44_ARGUMENT;text(out,"Uso: ping A.B.C.D | ping (consultar resultado)\n");
}
__attribute__((used,noinline)) static u64 net44_run_impl(Output out,u64 mode){
 init();if(mode==7&&out){http58_boot63(out);return (u64)0x8d000;}if(mode==0)return (u64)&net44()->n;service();if(mode==6&&out){http47_console(out,(const char *)0x61080);return (u64)0x8d000;}if(mode==5&&out){tcp46_console(out,(const char *)0x61080);return (u64)0x8c000;}if(mode==4&&out){dns45_console(out,(const char *)0x61080);return (u64)&dns45()->n;}if(mode==2&&out)console(out);else if(mode==3&&out){show(out);dns45_show(out);tcp46_show(out);}return (u64)&net44()->n;
}

__attribute__((naked,section(".text.entry"))) u64 net44_run(Output out __attribute__((unused)),u64 mode __attribute__((unused))){__asm__(N45_GATE("net44_run_impl"));}

int kernel_buffer_page(u64 page,int writable){u64 expected=page;if(page>=0x10000&&page<0x9f000)expected=(u64)*(volatile u32 *)0x6288+page-0x10000;u64 e=*(volatile u64 *)(0x4000+(page>>12)*8);return (e&1)&&!(e&4)&&(!writable||(e&2))&&(e&0x000ffffffffff000ull)==expected;}
