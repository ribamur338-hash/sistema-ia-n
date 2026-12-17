/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI 0.43 e1000 API v1, supervisor SysV AMD64. */
#ifndef SYSAI_E1000_43_H
#define SYSAI_E1000_43_H
#include <stdint.h>
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;
#define SYSAI_E1000_ADDRESS 0x88000u
#define SYSAI_E1000_MAGIC 0x3343494e49415353ull
struct Info {u64 magic;u32 version,size,state,error,pins,bdf;u64 bar,pt;u32 saved_command,link;u8 mac[8];u64 tx,rx,tx_bytes,rx_bytes,drops,timeouts;u32 rx_head,tx_head;u64 handle[4],pa[4];u64 init_api,send_api,poll_api,stop_api,info_api;u32 last_len,sequence;u8 last[2048];};
typedef int (*SysaiNetInit)(void);
typedef int (*SysaiNetSend)(const u8 *,u64);
typedef int (*SysaiNetPoll)(void);
typedef int (*SysaiNetStop)(void);
typedef const volatile struct Info *(*SysaiNetInfo)(void);
_Static_assert(sizeof(struct Info)==2280,"e1000 API v1 size");
#endif
