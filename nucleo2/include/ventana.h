/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* nucleo2: what a full-screen program (calculator, draughts, chess, editor...) needs, asked through the link
 * table and the service registry. Programs are started from the lamas (k->run) and return when they close.
 *  - the screen: P (32-bit xRGB, from the boot info);
 *  - raw keys: PS/2 set-1 bytes from USB.MOD's "teclas.scan" (press and release, so programs can follow
 *    Shift, Ctrl and AltGr themselves), each program with its own read position;
 *  - the mouse: "raton" (screen position and buttons);
 *  - the clock: the kernel's milliseconds;
 *  - work slots: a block published as "estado.huecos" that outlives each run, so a program put away comes
 *    back as it was (multitasking, stage 1). */
#ifndef NUCLEO2_VENTANA_H
#define NUCLEO2_VENTANA_H
#pragma clang diagnostic ignored "-Wunused-function"
#include "kapi.h"
#include "raton.h"
#include "teclas.h"
#include "minimo.h"
typedef signed char int8_t; typedef short int16_t; typedef int int32_t; typedef long long int64_t;
typedef unsigned char uint8_t; typedef unsigned short uint16_t; typedef unsigned int uint32_t; typedef unsigned long long uint64_t;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static const struct Kapi *K;
struct Pantalla { volatile u32 *fb; u32 width, height, stride; };   /* stride in pixels */
static struct Pantalla P;
static volatile struct Raton *raton;
static struct Raton raton_ninguno;
static volatile struct Teclas *crudas;
static struct Teclas crudas_ninguna;
static u32 crudas_pos;

static u64 reloj_ms(void) { return K->ticks(); }
#ifndef VENTANA_TEXT   /* a program that shows messages itself (the editor's status bar) defines its own */
static void text(const char *s) { K->print(s); }
#endif
static void zero(void *p, u64 n) { u8 *d = p; while (n--) *d++ = 0; }
static void move(void *p, const void *q, u64 n) { u8 *d = p; const u8 *s = q; while (n--) *d++ = *s++; }
static int same(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }

static void px_set(u32 x, u32 y, u32 rgb) { if (x < P.width && y < P.height) P.fb[(u64)y * P.stride + x] = rgb; }
static u32 px_get(u32 x, u32 y) { return x < P.width && y < P.height ? P.fb[(u64)y * P.stride + x] & 0xffffff : 0; }
/* Next raw key byte, or -1. Starting a program drops what was typed before it. */
static int tecla_cruda(void) {
	if (crudas_pos == (crudas->head & 63)) return -1;
	u8 c = crudas->ring[crudas_pos]; crudas_pos = (crudas_pos + 1) & 63; return c;
}
static void teclas_vaciar(void) { crudas_pos = crudas->head & 63; }

/* Work slots. */
#define HUECO_BYTES 0x8000u
#define HUECO_CABEZA 64u
enum {HUECO_CALC, HUECO_DAMAS, HUECO_AJEDREZ, HUECO_ARCHIVOS, HUECO_EDITOR, HUECOS};
#define HUECO_MAGIC 0x4f434548u /* "HECO" */
struct HuecoCabeza {unsigned magic, bytes, sum, order; char name[16]; char line[24];};
static u8 *huecos;
static volatile struct HuecoCabeza *hueco_cabeza(unsigned i) { return (volatile struct HuecoCabeza *)(huecos + (u64)i * HUECO_BYTES); }
static unsigned char *hueco_datos(unsigned i) { return huecos + (u64)i * HUECO_BYTES + HUECO_CABEZA; }
static unsigned hueco_suma(const unsigned char *p, unsigned n) { unsigned h = 2166136261u; for (unsigned i = 0; i < n; i++) h = (h ^ p[i]) * 16777619u; return h; }
static int hueco_leer(unsigned i, void *to, unsigned n) {
	if (!huecos || i >= HUECOS) return 0;
	volatile struct HuecoCabeza *h = hueco_cabeza(i);
	if (h->magic != HUECO_MAGIC || h->bytes != n || n > HUECO_BYTES - HUECO_CABEZA) return 0;
	const unsigned char *d = hueco_datos(i);
	if (hueco_suma(d, n) != h->sum) return 0;
	unsigned char *o = to; for (unsigned k = 0; k < n; k++) o[k] = d[k];
	return 1;
}
static void hueco_guardar(unsigned i, const char *name, const char *line, const void *from, unsigned n) {
	if (!huecos || i >= HUECOS || n > HUECO_BYTES - HUECO_CABEZA) return;
	volatile struct HuecoCabeza *h = hueco_cabeza(i); h->magic = 0;
	unsigned char *d = hueco_datos(i); const unsigned char *s = from; for (unsigned k = 0; k < n; k++) d[k] = s[k];
	unsigned k = 0; for (; k < 15 && name[k]; k++) h->name[k] = name[k]; h->name[k] = 0;
	k = 0; for (; k < 23 && line[k]; k++) h->line[k] = line[k]; h->line[k] = 0;
	unsigned top = 0; for (unsigned j = 0; j < HUECOS; j++) if (hueco_cabeza(j)->magic == HUECO_MAGIC && hueco_cabeza(j)->order > top) top = hueco_cabeza(j)->order;
	h->order = top + 1; h->bytes = n; h->sum = hueco_suma(d, n); h->magic = HUECO_MAGIC;
}
static void hueco_quitar(unsigned i) { if (huecos && i < HUECOS) hueco_cabeza(i)->magic = 0; }

/* Minimising (include/minimo.h): whether the "-" makes sense here (a program opened from the console has nowhere to
 * go), and doing it. The caller hides its pointer before and shows it after. */
static int ventana_puede(void) { const struct Minimo *m = (const struct Minimo *)K->find("ventana.min"); return m && m->magic == MINIMO_MAGIC && m->puede(); }
static void ventana_minimizar(void) { const struct Minimo *m = (const struct Minimo *)K->find("ventana.min"); if (m && m->magic == MINIMO_MAGIC) m->minimizar(); teclas_vaciar(); }

/* Everything above, once at the start. 0 = cannot run (said on the console). */
static int ventana_abrir(const struct Kapi *k) {
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("Este programa necesita una tabla de enlaces mas nueva.\n"); return 0; }
	const struct BootInfo *b = k->boot_info();
	if (!b->framebuffer || b->bpp != 32 || b->pitch % 4) { k->print("Sin pantalla grafica de 32 bits.\n"); return 0; }
	P.fb = (volatile u32 *)b->framebuffer; P.width = b->width; P.height = b->height; P.stride = b->pitch / 4;
	raton = (volatile struct Raton *)k->find("raton");
	if (!raton) raton = &raton_ninguno;
	crudas = (volatile struct Teclas *)k->find("teclas.scan");
	if (!crudas) crudas = &crudas_ninguna;
	teclas_vaciar();
	huecos = (u8 *)k->find("estado.huecos");
	if (!huecos) { huecos = k->alloc(HUECOS * HUECO_BYTES / 4096); if (huecos) k->publish("estado.huecos", (u64)huecos); }
	return 1;
}
#endif
