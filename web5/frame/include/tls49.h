/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_TLS49_H
#define SYSAI_TLS49_H
#include <stdint.h>
#define TLS49_INFO 0x88d00u
#define TLS49_MAGIC 0x3934534c54415953ull
#define TLS49_BRIDGE 0x88e40u
struct Tls49Info {
 uint64_t magic;uint32_t version,size,state,error;int32_t wolf_error,verify_result;uint32_t ip,port,authenticated,protocol;
 uint64_t ticks,deadline,attempts,successes,failures,rng_bytes,utc_reads,arena_pages,heap_used,heap_peak;
 uint64_t connect_api,info_api;char hostname[128];
};
_Static_assert(sizeof(struct Tls49Info)==272,"TLS status ABI");
struct Tls49Bridge {uint64_t magic;uint32_t version,size;uint64_t claim,release,connect,send,receive,close,abort;};
_Static_assert(sizeof(struct Tls49Bridge)==72,"TCP private bridge");
#endif
