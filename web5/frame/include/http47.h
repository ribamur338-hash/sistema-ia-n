/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Bounded native HTTP/1.1 GET client, supervisor ABI v1. */
#ifndef SYSAI_HTTP47_H
#define SYSAI_HTTP47_H
#include <stdint.h>
#define SYSAI_HTTP47_ADDRESS 0x8d000u
#define SYSAI_HTTP47_MAGIC 0x3734505448415953ull
#define SYSAI_HTTP47_HEADERS 1024u
#define SYSAI_HTTP47_BODY 2048u
enum Http47State {H47_IDLE,H47_DNS,H47_CONNECT,H47_SEND,H47_HEADERS,H47_BODY,H47_CLOSING,H47_DONE,H47_FAILED,H47_UNCERTAIN};
enum Http47Error {H47_OK,H47_URL,H47_SCHEME,H47_CONFIG,H47_BUSY,H47_DNS_ERROR,H47_TCP_ERROR,H47_TIMEOUT,H47_STATUS,H47_HEADER_ERROR,H47_FRAMING,H47_LIMIT,H47_TRUNCATED,H47_ENCODING,H47_EXTRA,H47_CANCEL,H47_OWNER,H47_TLS_ERROR,H47_STORAGE,H47_MODULE,H47_COMMIT_UNKNOWN};
enum Http47Flag {H47_HAS_LENGTH=1,H47_CHUNKED=2,H47_UNTIL_EOF=4,H47_COMPLETE=8,H47_INTERIM=16,H47_TRAILERS=32,H47_PARTIAL=64,H47_SECURE=128,H47_AUTHENTICATED=256,H47_STREAMED=512};
struct Http47Info {
 uint64_t magic;uint32_t version,size,state,error,status,flags,body_length,header_length,content_length,server_ip,port,tcp_generation;
 uint64_t ticks,deadline,generation,wire_rx,requests,completed,failed;
 uint64_t start_api,info_api,header_address,body_address;
 char url[192];
};
_Static_assert(sizeof(struct Http47Info)==336,"HTTP47 ABI v1");
typedef int (*SysaiHttpGet)(const char *);
typedef const volatile struct Http47Info *(*SysaiHttpInfo)(void);
#endif
