/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef MONITOR_H
#define MONITOR_H
#include <stdint.h>
struct MonitorRow {uint32_t id,state;uint64_t epoch,ticks,bytes;uint32_t cpu_bp,pad;char name[24];};
struct MonitorStats {uint32_t version,count;uint64_t sequence,time_us,interval_us,total,used,free;uint32_t cpu_bp,ram_bp,ready,cpus;uint64_t unmanaged;struct MonitorRow row[7];};
struct MonitorView {uint32_t version,sequence;char line[16][80];};
_Static_assert(sizeof(struct MonitorStats)==528,"read-only snapshot ABI");
_Static_assert(sizeof(struct MonitorView)==1288,"bounded text frame ABI");
#endif
