/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What this processor has (2026-12-18, other PCs: the HP has all of it). An instruction it lacks stops the system. */
#ifndef NUCLEO2_CPU_H
#define NUCLEO2_CPU_H
static inline void cpu_id(u32 leaf, u32 r[4]) { __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(leaf), "c"(0)); }
static inline int cpu_rdrand(void) { static int v; if (!v) { u32 r[4]; cpu_id(1, r); v = r[2] >> 30 & 1 ? 1 : -1; } return v > 0; }
/* AVX2 and FMA, and switched on by the kernel (OSXSAVE). */
static inline int cpu_avx2(void) { u32 r[4]; cpu_id(0, r); if (r[0] < 7) return 0; cpu_id(1, r); if ((r[2] & (1u << 12 | 1u << 27 | 1u << 28)) != (1u << 12 | 1u << 27 | 1u << 28)) return 0; cpu_id(7, r); return r[1] >> 5 & 1; }
#endif
