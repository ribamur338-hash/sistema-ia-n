/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef HTTP47_INTERNAL_H
#define HTTP47_INTERNAL_H
#include "net44_internal.h"
#include "net45_stack.h"
#include "../include/http47.h"
#include "../include/tcp46.h"
#include "../include/tls50.h"
struct Download57 {
 u32 mode,active,sectors,bank_sectors,bank,used,crc,writes,error;
 u64 generation;u32 published,highwater;char name[13];
};
struct Http47 {
 struct Http47Info n;
 u64 total_deadline,ip_generation,dns_generation;
 u32 tcp_owned,claimed,request_length,request_sent,host_offset,host_length,path_offset,path_length;
 u32 secure,tls_owned,tls_eof;
 u32 chunk_phase,chunk_remaining,line_length,line_cr,chunk_count,field_count,interim_count,framed,stop_send,explicit_port;
 u8 request[384],headers[SYSAI_HTTP47_HEADERS],body[SYSAI_HTTP47_BODY];
 struct Download57 download;
 u32 seen;uint16_t h_line;u8 h_skip,pad[81];
 u64 sink;u32 sink_cap;
};
_Static_assert(__builtin_offsetof(struct Http47,sink)==4064,"browser sink ABI");
_Static_assert(__builtin_offsetof(struct Http47,download)==3904,"stream ABI offset");
_Static_assert(sizeof(struct Download57)==72,"stream ABI size");
_Static_assert(sizeof(struct Http47)<=4096,"HTTP47 owns a protected page");
static inline volatile struct Http47 *http47(void){return (void *)SYSAI_HTTP47_ADDRESS;}
int download57_name(const char *);
int download57_open(const char *);
u32 download57_limit(void);
int download57_byte(u8);
int download57_commit(void);
void download57_abort(void);
void download57_show(Output);
void download63_recover(Output);
void download64_identify(Output);
void http47_error(u32);
void http47_feed(const u8 *,u32);
int http47_eof(void);
int http47_claim(void);
void http47_release(void);
int http47_connect(u32,u32);
int http47_send(const u8 *,u32);
int http47_receive(u8 *,u32);
int http47_close(void);
void http47_abort(u32);
const volatile struct Tcp46Info *http47_tcp(void);
/* Private ownership adapter. The public TCP46 ABI stays unchanged. */
int tcp46_claim(u32);
void tcp46_release(u32);
int tcp46_owned_connect(u32,u32,u32);
int tcp46_owned_send(u32,const u8 *,u32);
int tcp46_owned_receive(u32,u8 *,u32);
int tcp46_owned_close(u32);
int tcp46_owned_abort(u32,u32);
#endif
