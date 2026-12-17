/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Nonblocking authenticated TLS stream. Supervisor-only, single owner. */
#ifndef SYSAI_TLS50_H
#define SYSAI_TLS50_H
#include <stdint.h>
#define TLS50_ADDRESS 0x88f00u
#define TLS50_MAGIC 0x3035534c54415953ull
enum {T50_OPEN,T50_STEP,T50_WRITE,T50_READ,T50_CLOSE,T50_CANCEL};
/* OPEN: config pointer; other calls: buffer, length, absolute PIT deadline.
   STEP/CLOSE: 1 complete, 0 pending, -1 failed. READ: -2 clean close_notify.
   WRITE/READ: positive bytes, 0 retry unchanged buffer, -1 fatal.
   CANCEL releases and wipes all resources. Never returns unauthenticated data. */
struct Tls50Config {uint32_t ip,port;char host[128];};
struct Tls50Api {uint64_t magic;uint32_t version,size,active,busy;uint64_t call_api;};
typedef int (*SysaiTls50Call)(uint64_t,uint64_t,uint64_t,uint64_t);
_Static_assert(sizeof(struct Tls50Api)==32,"TLS stream ABI v1");
#endif
