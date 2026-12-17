/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* UDP/DNS observer v1. Separate from unchanged Net44Info. */
#ifndef SYSAI_DNS45_H
#define SYSAI_DNS45_H
#include <stdint.h>
#define SYSAI_DNS45_ADDRESS 0x89c00u
#define SYSAI_DNS45_MAGIC 0x3534534e44415953ull
enum Dns45Counter {D45_UDP_TX,D45_UDP_RX,D45_UDP_LENGTH,D45_UDP_CHECKSUM,D45_UDP_ZERO_CHECKSUM,D45_UDP_UNBOUND,D45_QUERY_TX,D45_RESPONSE_RX,D45_MALFORMED,D45_UNMATCHED,D45_TIMEOUTS,D45_ARP_TIMEOUTS,D45_SERVER_ERRORS,D45_CANCELLED,D45_BUSY,D45_INVALID_NAME,D45_TX_ERRORS,D45_SUCCEEDED,D45_COUNTERS};
enum Dns45State {D45_IDLE,D45_WAIT_ARP,D45_WAIT_RESPONSE,D45_RESOLVED,D45_FAILED,D45_TIMED_OUT};
enum Dns45Error {D45_OK,D45_NAME,D45_SERVER,D45_CONFIG,D45_DRIVER,D45_ROUTE,D45_PENDING,D45_TX,D45_ARP_TIMEOUT,D45_RESPONSE_TIMEOUT,D45_BAD_PACKET,D45_RCODE,D45_TRUNCATED,D45_NO_A,D45_CANCEL,D45_LIMIT};
struct Dns45Info {
 uint64_t magic;
 uint32_t version,size,server,state,error,rcode,result,ttl,attempts,source_port,transaction_id,tick_hz;
 uint64_t ticks,last_rtt,generation,counter[D45_COUNTERS];
 uint64_t server_api,query_api,info_api,reserved;
 char name[254];uint8_t padding[2];
};
_Static_assert(sizeof(struct Dns45Info)==512,"DNS45 API v1 size");
typedef int (*SysaiDnsServer)(uint32_t);
typedef int (*SysaiDnsQuery)(const char *);
typedef const volatile struct Dns45Info *(*SysaiDnsInfo)(void);
#endif
