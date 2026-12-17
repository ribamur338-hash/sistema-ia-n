/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The page MONDAT.BIN fills once a second and call 20 copies to the monitor window (first 2048
 * bytes; the second half of the page is MONDAT's own memory between samples).
 * CPU figures are basis points (10000 = 100 %). Row CPU is a share of the whole machine;
 * core_bp is each core on its own. */
#ifndef SYSAI_USO_H
#define SYSAI_USO_H
#include <stdint.h>
#define USO_VERSION 2u
#define USO_ROWS 12u
#define USO_CORES 16u
enum {USO_KERNEL=1,USO_AI,USO_MODULES,USO_PROCESS};
struct UsoRow {char name[32];uint64_t bytes,reserved,cpu_ms;uint32_t cpu_bp,kind;};
struct Uso {
 uint32_t version,rows;uint64_t sequence,time_us;
 uint64_t ram_total,ram_used,ram_free,ram_ai_free,ram_outside;
 uint32_t cores,cores_present,cpu_bp,ready;
 uint32_t core_bp[USO_CORES],core_ai_bp[USO_CORES];
 struct UsoRow row[USO_ROWS];
};
_Static_assert(sizeof(struct UsoRow)==64,"row");
_Static_assert(sizeof(struct Uso)<=2048,"call 20 copies 2048 bytes");
#endif
