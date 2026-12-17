/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Additive extension in the reserved tail of hardware39 v1. */
#ifndef SYSAI_HARDWARE40_H
#define SYSAI_HARDWARE40_H
#include "hardware39.h"
#define SYSAI_HW_CPU_VALID 16u
#define SYSAI_CPU40_EXTENSION_OFFSET 312u
#define SYSAI_CPU40_WARMING 0u
#define SYSAI_CPU40_VALID 1u
#define SYSAI_CPU40_UNAVAILABLE 2u
#define SYSAI_CPU40_NO_PERCENT UINT32_MAX

typedef struct SysaiCpu40 {
    char magic[8];                 /* SYSAIC40 */
    uint16_t version, size;        /* 1, 160 */
    uint32_t status, percent, window_ticks;
    uint64_t sequence, window_end_tick;
    uint64_t busy_ticks, idle_ticks;
    uint64_t busy_pit_clocks, idle_pit_clocks, window_pit_clocks;
    uint32_t pit_hz, pit_divisor;
    uint64_t age_ticks;
    uint32_t logical_cpus;
    uint8_t reserved100[60];
} SysaiCpu40;
_Static_assert(sizeof(SysaiCpu40)==160,"CPU extension size");
_Static_assert(offsetof(SysaiCpu40,sequence)==24,"CPU sequence offset");
_Static_assert(offsetof(SysaiCpu40,age_ticks)==88,"CPU age offset");
_Static_assert(SYSAI_CPU40_EXTENSION_OFFSET+sizeof(SysaiCpu40)<=sizeof(SysaiHardware39),"extension fits existing ABI");
/* Query through query_entry first. Check magic, version, status and CPU_VALID.
 * Percent is an estimate from periodic samples; durations use PIT input clocks.
 * Previous windows are immutable until the next window closes.
 */
static inline const SysaiCpu40 *sysai_cpu40(const SysaiHardware39 *hw) {
    return (const SysaiCpu40 *)((const uint8_t *)hw+SYSAI_CPU40_EXTENSION_OFFSET);
}
#endif
