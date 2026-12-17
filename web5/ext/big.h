/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Shared 128 MiB region: stage2 leaves the module pack at its start; the browser module and
 * the kernel hooks share the rest. Offsets are relative to BIG_KVA (supervisor) / BIG_UVA (CPL3). */
#ifndef SYSAI_BIG_H
#define SYSAI_BIG_H
#define BIG_PA 0x10000000ull
#define BIG_BYTES 0x8000000ull
/* Kernel PD slots already taken: 128 video, 160 compositor, 176 lamas, 224 xHCI registers. */
#include "n2base.h"
#ifdef N2_BASE
#define BIG_KVA N2_BASE
#define BIG_UVA N2_BASE
#else
#define BIG_KVA 0x60000000ull
#define BIG_UVA 0x90000000ull
#endif
#define BIG_KPDE 256u
#define BIG_UPDE 128u
#define BIG_PDES 64u
/* The first 2 MiB (pack, module state, directory) are never mapped for CPL3. */
#define BIG_KERNEL_ONLY_PDES 1u
#define BIG_MOD_KVA 0x68000000ull
#define BIG_MOD_KPDE 320u
#define BIG_PACK 0ull
#define BIG_FONT 0x200000ull
#define BIG_SURFACE 0x210000ull
#define BIG_SINK 0x1000000ull
#define BIG_SINK_BYTES 0x800000u
#define BIG_ARENA 0x1800000ull
#define BIG_MAGIC 0x314b504941535953ull /* "SYSAIPK1" */
#define B_SURFACE 64u
#define BIG_READY_FLAG 0x80000000u
/* Kernel slot that used to hold the browser package: small stub, same size. */
#define EXT_VA 0x2f74b7ull
/* Pack: 64-byte header (magic, bytes, FNV of the rest, count), entries at 64, data after. */
struct PackHeader {unsigned long long magic;unsigned bytes,fnv,count,reserved[11];};
struct PackEntry {char name[12];unsigned offset,bytes;};
#endif
