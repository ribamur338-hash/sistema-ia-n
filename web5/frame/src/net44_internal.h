/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef NET44_INTERNAL_H
#define NET44_INTERNAL_H
#include "../include/net44.h"
#include "../include/dns45.h"
typedef uint64_t u64;typedef uint32_t u32;typedef uint16_t u16;typedef uint8_t u8;
typedef void (*Output)(unsigned);
#define N44_MTU 1500u
#define N44_CACHE_TTL 6000ull
#define N44_RETRY 100ull
#define N44_ECHO_WAIT 300ull
struct Arp44Entry {u32 ip;u8 mac[6];u16 pad;u64 expires;};
struct Ping44 {u64 deadline;u32 attempts;u16 ident,seq;u8 data[16];};
struct Reply44 {u64 deadline;u32 target,hop,len,attempts,active;u8 body[1480];};
struct Net44Context {struct Net44Info n;struct Arp44Entry arp[8];struct Ping44 ping;struct Reply44 reply;u32 victim;u16 ip_ident,ping_seq;u8 mac[6];u8 servicing,attached,http_initialized;};
_Static_assert(sizeof(struct Net44Context)<=3072,"net44 fixed protected page");
static inline volatile struct Net44Context *net44(void){return (void *)SYSAI_NET44_ADDRESS;}
static inline void count44(u32 c){net44()->n.counter[c]++;}
static inline u16 be16(const volatile u8 *p){return (u16)((p[0]<<8)|p[1]);}
static inline u32 be32(const volatile u8 *p){return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];}
static inline void put16(volatile u8 *p,u16 v){p[0]=v>>8;p[1]=v;}
static inline void put32(volatile u8 *p,u32 v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
void clear44(volatile void *,u32);
void copy44(volatile void *,const volatile void *,u32);
int equal44(const volatile u8 *,const volatile u8 *,u32);
int mac44_valid(const volatile u8 *);
int ip44_unicast(u32);
u16 checksum44(const volatile u8 *,u32);
int link44_ready(void);
void link44_mac(volatile u8 *);
int link44_send(const u8 *,u32);
int link44_poll(void);
int link44_bind(void (*)(const volatile u8 *,u32));
u64 clock44(void);
int tx44(const u8 *,u32);
u32 route44(u32);
int arp44_lookup(u32,volatile u8 *);
void arp44_input(const volatile u8 *,u32);
int arp44_request(u32);
void ipv4_44_input(const volatile u8 *,u32);
int ipv4_44_send(u32,const volatile u8 *,const volatile u8 *,u32);
void icmp44_input(u32,const volatile u8 *,u32);
int ping44_start(u32);
void icmp44_tick(void);

struct Dns45Context {struct Dns45Info n;u64 deadline,ip_generation,sent_tick;u32 hop,serial,arp_attempts;u16 query_len,pad;u8 query[272];};
_Static_assert(sizeof(struct Dns45Context)<=1024,"DNS45 protected tail of existing page");
static inline volatile struct Dns45Context *dns45(void){return (void *)SYSAI_DNS45_ADDRESS;}
static inline void count45(u32 i){dns45()->n.counter[i]++;}
int ipv4_45_send_parts(u32,const volatile u8 *,const volatile u8 *,u32,const volatile u8 *,u32,u8);
int ipv4_45_send(u32,const volatile u8 *,const volatile u8 *,u32,u8);
int udp45_send(u32,const volatile u8 *,u16,u16,const volatile u8 *,u32);
void udp45_input(u32,const volatile u8 *,u32);
void dns45_input(u32,u16,u16,const volatile u8 *,u32);
void dns45_init(void);
void dns45_tick(void);
void dns45_console(Output,const char *);
void dns45_show(Output);

void tcp46_init(void);
void tcp46_tick(void);
void tcp46_input(u32,const volatile u8 *,u32);
void tcp46_console(Output,const char *);
void tcp46_show(Output);
void tls49_bridge_init(void);
void http47_init(void);
void http47_tick(void);
void http47_console(Output,const char *);
void http47_show(Output);
#endif



void http58_boot63(Output);
