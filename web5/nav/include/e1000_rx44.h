/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Additive receive observer; the 0.43 Info layout and all old APIs are unchanged. */
#ifndef SYSAI_E1000_RX44_H
#define SYSAI_E1000_RX44_H
#include <stdint.h>
#define SYSAI_RX44_ADDRESS 0x88a00u
#define SYSAI_RX44_MAGIC 0x3434585249415353ull
typedef void (*SysaiRxObserver)(const volatile uint8_t *,uint32_t);
struct SysaiRx44 {
 uint64_t magic;uint32_t version,size;
 uint64_t bind_api,callback,delivered;
 uint32_t busy,reserved;uint64_t padding[2];
};
_Static_assert(sizeof(struct SysaiRx44)==64,"RX observer extension v1");
#endif
