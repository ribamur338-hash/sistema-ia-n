/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Where the browser's JavaScript engine lives (user's decision, 2026-11-11: only inside the browser,
 * isolated; kept in the system area of the HP's disk, C:). Shared by JSCARGA.BIN (the loader, CPL0),
 * the engine (JS.BIN, CPL3) and the browser (NAV.BIN, CPL3). Offsets are from the start of the shared
 * region (ext/big.h): BIG_KVA for the kernel, BIG_UVA for the browser.
 *   0x5400000  32 MiB  the engine's memory (its arena): taken from the browser's pictures, which now end here
 *   0x7400000   1 MiB  the engine's own variables (.data/.bss), copied fresh at every opening
 *   0x7500000   4 KiB  JsInfo: written by the loader, read by the browser before calling the engine
 *   0x7600000   2 MiB  the engine's code: read and execute for the browser, never write
 *   (the engine's stack ends at 0x7600000, under the code)
 * On the disk: up to 2 MiB from LBA 0xA000 (byte 0x1400000), in the system area after the module pack;
 * only DISCO.MOD writes there, with "disco aplicar SI" and the signature checked. */
#ifndef SYSAI_JSMAPA_H
#define SYSAI_JSMAPA_H
#define JS_HEAP_OFF 0x5400000ull
#define JS_HEAP_BYTES 0x2000000ull
/* Inside the engine's memory (2026-11-12): 9 MiB for QuickJS, 2 MiB for NAV's layout job and the external
 * style sheets it fetched, 15 MiB for the layout (js/maqueta.c), 2 MiB for TLS (js/red/) and the last
 * 4 MiB for the browser's connections (web/web.h: WEB_OFF). */
#define JS_QJS_BYTES 0x900000ull
#define MQ_CSS_OFF (JS_HEAP_OFF+0x900000ull)
#define MQ_CSS_BYTES 0x200000ull
#define MQ_ARENA_OFF (JS_HEAP_OFF+0xB00000ull)
#define MQ_ARENA_BYTES 0xF00000ull
#define TLS_HEAP_OFF (JS_HEAP_OFF+0x1A00000ull)
#define TLS_HEAP_BYTES 0x200000ull
#define JS_WEB_OFF (JS_HEAP_OFF+0x1C00000ull)
_Static_assert(MQ_ARENA_OFF+MQ_ARENA_BYTES==TLS_HEAP_OFF&&TLS_HEAP_OFF+TLS_HEAP_BYTES==JS_WEB_OFF&&JS_WEB_OFF+0x400000ull==JS_HEAP_OFF+JS_HEAP_BYTES,"heap parts");
#define JS_DATA_OFF 0x7400000ull
#define JS_DATA_MAX 0x100000ull
#define JS_INFO_OFF 0x7500000ull
#define JS_STACK_TOP_OFF 0x7600000ull
#define JS_CODE_OFF 0x7600000ull
#define JS_CODE_MAX 0x200000ull
#define JS_CODE_PDE 59u
#include "../ext/n2base.h"
#ifdef N2_BASE
#define JS_UVA(off) (N2_BASE+(off))
#define JS_KVA(off) (N2_BASE+(off))
#else
#define JS_UVA(off) (0x90000000ull+(off))
#define JS_KVA(off) (0x60000000ull+(off))
#endif
_Static_assert((JS_CODE_OFF>>21)==JS_CODE_PDE&&(JS_CODE_OFF&0x1fffff)==0,"the code is one whole 2 MiB page");
_Static_assert(JS_HEAP_OFF+JS_HEAP_BYTES<=JS_DATA_OFF&&JS_DATA_OFF+JS_DATA_MAX<=JS_INFO_OFF,"no overlap");
/* NAV.BIN's own page in the shared region, after JsInfo: it outlives each opening of the browser (until a
 * power cut), so the history stays while the system is on. The engine's stack ends far above it. */
#define JS_NAV_OFF (JS_INFO_OFF+0x1000ull)
#define NAV_MAGIC 0x3256414eu /* "NAV2" */
#define NAV_HISTORY 64u
/* The X of the last tab: NAV asks to be closed (NAV_CLOSE); MONDAT.BIN presses F1, the kernel's own way out,
 * which clears its browser slot (a browser that exits by itself leaves it taken and cannot open again), then
 * waits for Inicio (NAV_LAMAS) and presses F4 for the lamas. */
#define NAV_CLOSE 0x45534f4cu /* "LOSE" */
#define NAV_LAMAS 0x53414d41u /* "AMAS" */
/* The "-" of the bar: NAV asks to be hidden, alive (NAV_MIN); MONDAT.BIN puts Inicio up (the kernel stops drawing
 * the browser and its keys go to the system) and presses F4. Internet > Navegar brings the same browser back:
 * the kernel's browser_open shows the one already running instead of starting another. */
#define NAV_MIN 0x4e494d4du /* "MMIN" */
struct NavHistory {char url[192],title[24];};
/* minimized: the browser is hidden and alive. parked/owner: while another program runs, MONDAT.BIN keeps the
 * kernel's browser owner aside (the kernel gives every key to a browser with an owner) and puts it back when the
 * lamas or Inicio return, so that Internet > Navegar finds it. */
/* The bar under the browser (user, 2026-11-12): MONDAT.BIN copies the programs put away (disco/estado.h) into prog,
 * with their slot in slot; a click there sets run to slot+1 and asks NAV_MIN, and "Inicio" asks NAV_HOME. */
#define NAV_HOME 0x454d4f48u /* "HOME" */
#define NAV_PROGS 5u
struct NavShared {unsigned magic,go_lamas,count,next,minimized,parked,owner,pad;struct NavHistory h[NAV_HISTORY];char prog[NAV_PROGS][16];unsigned slot[NAV_PROGS],progs,run,sig,on_home;};
/* on_home: NAV shows the kernel's home picture, under which it cannot paint: MONDAT.BIN paints that bar instead. */
_Static_assert(JS_NAV_OFF+sizeof(struct NavShared)<JS_STACK_TOP_OFF-0x80000ull,"well below the engine's stack");
/* On the disk. */
#define JS_LBA 0xA000ull
#define JS_DISK_MAX (JS_CODE_MAX+JS_DATA_MAX)
#define JS_MAGIC 0x314e49474e45534aull /* "JSENGIN1" */
/* The 64 bytes in front of the image on the disk; the signature (HMAC) only travels with the install. */
struct JsHead {unsigned long long magic;unsigned code_bytes,data_bytes,bss_bytes,fnv,reserved[10];};
_Static_assert(sizeof(struct JsHead)==64,"disk header");
/* Filled by JSCARGA.BIN at every opening of the browser; ready is set last. */
#define JS_READY 0x5944414552534aull /* "JSREADY" */
struct JsInfo {unsigned long long ready,unix_ms,tsc0,tsc_hz;unsigned fnv,loads,reads,error;};
enum {JSE_NONE,JSE_DISK,JSE_HEAD,JSE_SIZE,JSE_READ,JSE_FNV,JSE_MAP};
/* The engine's entries: jumps at the start of its code. */
#define JS_ENTRY_PAGE 0u
/* u32 js_page(u8 *html,u32 len,u32 cap): runs the page's scripts; returns the new length of html. */
typedef unsigned (*JsPage)(unsigned char *html,unsigned len,unsigned cap);
#endif
