/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Shared by the IA module's two halves: the entry (no SIMD, runs before AVX is on) and the engine. */
#ifndef SYSAI_IA_H
#define SYSAI_IA_H
/* The arena: every whole usable GiB above the 1 GiB the kernel manages, mapped back to back
 * with 1 GiB pages at PML4 slot 1, supervisor only, no execute. The model stays here between
 * commands until the machine restarts. */
#define IA_VA 0x8000000000ull
#define IA_PML4_SLOT 1u
#define IA_STACK_TOP (IA_VA+0x200000ull)
#define IA_HEAP (IA_VA+0x200000ull)
#define IA_MAGIC 0x31414941534953ull /* "SISAIA1" */
/* Control block of the other cores (smp.h); its first word is the magic the entry clears at boot. */
#define IA_SMP_VA (IA_VA+0x100000ull)
/* Kept in PDPT entry 511, never present: tells our table from anything else in that slot. */
#define IA_PDPT_MARK 0x4941414e45524fe0ull
/* The page of that table, in the free page between the disk buffer and the directory of the shared
 * region. Not from the kernel's allocator: the pages at 1-2 MiB are few, and on the HP one page less
 * sends the browser onto the fixed pages of the HTTPS module (error 19). */
#define IA_PDPT_OFFSET 0x17f000ull
struct IaHead {unsigned long long magic,arena_bytes;};
/* What the monitor (MONDAT.BIN) may know about the AI, kept in the shared region so it can be
 * read without the arena: BIG+0xEF000, the last page of the pack area, which every boot reloads
 * from disk (so a warm restart cannot leave old figures). busy[i]: TSC ticks core i spent on AI work. */
#define IA_STATUS_VA 0x600ef000ull
#define IA_STATUS_MAGIC 0x3154415453414941ull /* "AIASTAT1" */
struct IaStatus {unsigned long long magic,tsc_hz,arena_bytes,used_bytes,file_bytes,busy[16];unsigned threads,loaded;char model[48];};
/* In the same page, past the status: the kernel hook's "loaded once at boot" mark (ext.c), and the
 * quiet flag: set while IA.MOD runs inside the frame service (Inicio, boot), where it must not call
 * the frame through its gate: no console text, keyboard and drawing only through direct pointers. */
#define IA_AUTO_VA (IA_STATUS_VA+0xF00ull)
#define IA_QUIET_VA (IA_STATUS_VA+0xF08ull)
/* Set while the Asistente window is open: no console text draws over it; the frame gate stays usable. */
#define IA_SILENT_VA (IA_STATUS_VA+0xF0Cull)
/* A question typed in the Inicio box, left by MONDAT.BIN for the Asistente window. */
#define IA_QUESTION_VA (IA_STATUS_VA+0xE00ull)
#define IA_QUESTION_BYTES 129u
/* The picture of Inicio: at the end of the shared region, far above what the browser normally uses.
 * The state says how it was taken: clean (empty box, nothing written), or at the moment of asking. */
#define IA_PICTURE_VA 0x67800000ull
#define IA_PICTURE_BYTES 0x800000u
#define IA_PICTURE_STATE_VA (IA_STATUS_VA+0xE90ull)
enum {PICTURE_NONE,PICTURE_CLEAN,PICTURE_DIRTY};
/* What stopped the 10-minute count on Inicio (monitor/lama_link.h, idle_watch), for "ia reposo":
 * the longest count reached and, for each cause, how many times it put the count back to zero. */
#define IA_IDLE_VA (IA_STATUS_VA+0xC00ull)
enum {IDLE_NOT_HOME,IDLE_TEXT,IDLE_LAMAS,IDLE_AI_WINDOW,IDLE_KEYS,IDLE_MOUSE,IDLE_BUTTONS,IDLE_REQUESTS,IDLE_CAUSES};
struct IaIdle {unsigned count,longest,started,cause[IDLE_CAUSES];};
/* A console order left by a window that has just closed (the explorer opening the editor, the editor
 * going back to the explorer): MONDAT.BIN types it at the console on its next second, as it does for
 * the lamas. A module cannot type it itself: the console clears its line after every order. */
#define RUN_LINE_VA (IA_STATUS_VA+0xD00ull)
#define RUN_LINE_MAGIC 0x4e55524cu /* "LRUN" */
#define RUN_LINE_BYTES 120u
struct RunLine {unsigned magic;char line[RUN_LINE_BYTES];};
#define IA_CONFIG "ia.cfg"
#define IA_DEFAULT_MODEL "qwen3-8b.gguf"
#endif
