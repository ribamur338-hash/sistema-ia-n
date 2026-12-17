/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* HOLA.MOD: the first nucleo2 module. Proves the link table: printing, memory, the clock, the boot info,
 * and two modules' worth of publish/find by name. Console word: hola [texto]. */
#include "../../include/kapi.h"
__attribute__((used)) const char mod_ayuda[] = "Prueba de la tabla de enlaces; con la palabra memoria prueba toda la RAM";

static const char *greeting = "Hola desde HOLA.MOD, cargado por la tabla de enlaces.\n";
static u64 counter = 5;          /* in .data: proves relocation-free data works */

/* "hola memoria": takes all the RAM in 256 MiB pieces, writes and reads back every piece's first and last
 * word, gives it all back and says how much and how high it reached. */
static u64 memory_test(const struct Kapi *k) {
	enum { PIECE = 65536 };              /* pages: 256 MiB */
	static u64 *got[512];
	u64 n = 0, high = 0, bad = 0;
	k->print("Pidiendo toda la memoria en trozos de 256 MiB...\n");
	while (n < 512) {
		u64 *p = k->alloc(PIECE);
		if (!p) break;
		u64 last = PIECE * 512 - 1;
		p[0] = (u64)p ^ 0x5A5A5A5A5A5A5A5Aull;
		p[last] = ~(u64)p;
		if (p[0] != ((u64)p ^ 0x5A5A5A5A5A5A5A5Aull) || p[last] != ~(u64)p) bad++;
		if ((u64)p + PIECE * 4096ull > high) high = (u64)p + PIECE * 4096ull;
		got[n++] = p;
	}
	k->print("Conseguidos ");
	k->print_dec(n * 256);
	k->print(" MiB; direccion mas alta ");
	k->print_hex(high);
	k->print(bad ? "; ERRORES de lectura\n" : "; todo se lee bien\n");
	while (n) k->free(got[--n], PIECE);
	return bad;
}

/* "hola tareas" (2026-11-21): the kernel's multitasking. A computes without ever yielding, B sleeps and wakes;
 * the first task must keep going meanwhile, and each one's floating point must stay its own. */
static const struct Kapi *KK;
static volatile u64 spin_a;
static volatile u32 done_a, done_b, wakes_b;
static volatile double fa, fmain;
static void task_a(void *arg) {
	(void)arg; u64 t = KK->ticks(); double x = 0;
	while (KK->ticks() - t < 2000) { spin_a++; x += 0.5; }
	fa = x - 0.5 * (double)spin_a;     /* 0 when nobody touched its registers */
	done_a = 1;
}
static void task_b(void *arg) {
	(void)arg;
	for (int i = 0; i < 5; i++) { KK->dormir(300); wakes_b++; KK->print("  B: despierto\n"); }
	done_b = 1;
}
static u64 tasks_test(const struct Kapi *k) {
	KK = k; spin_a = 0; done_a = done_b = wakes_b = 0;
	if (!KAPI_HAS(k, tarea_fin)) { k->print("El nucleo no tiene tareas.\n"); return 1; }
	int a = k->tarea(task_a, 0, 0), b = k->tarea(task_b, 0, 0);
	k->print("Tareas "); k->print_dec((u64)a); k->print(" y "); k->print_dec((u64)b); k->putc('\n');
	if (a < 0 || b < 0) return 2;
	u64 t = k->ticks(), turns = 0; double y = 0;
	while (!(done_a && done_b) && k->ticks() - t < 8000) {
		for (int i = 0; i < 100000; i++) y += 0.25;
		turns++;
		if (turns % 50 == 0) { k->print("  principal: sigue, A va por "); k->print_dec(spin_a); k->putc('\n'); }
		k->ceder();
	}
	fmain = y - 25000.0 * (double)turns;
	k->print(done_a && done_b ? "Tareas: terminadas las dos" : "Tareas: NO terminaron");
	k->print(", A conto "); k->print_dec(spin_a); k->print(", B desperto "); k->print_dec(wakes_b);
	k->print(fa == 0 && fmain == 0 ? " veces; coma flotante bien\n" : " veces; coma flotante MAL\n");
	return done_a && done_b && fa == 0 && fmain == 0 ? 0 : 3;
}

u64 mod_main(const struct Kapi *k, const char *args) {
	if (args[0] == 'm' && args[1] == 'e' && args[2] == 'm') return memory_test(k);
	if (args[0] == 't' && args[1] == 'a' && args[2] == 'r') return tasks_test(k);
	k->print(greeting);
	k->print("Argumentos: \"");
	k->print(args);
	k->print("\"\nTabla: version ");
	k->print_dec(k->version);
	k->print(", entradas ");
	k->print_dec(k->count);
	k->putc('\n');
	if (!KAPI_HAS(k, find)) { k->print("Tabla demasiado corta para este modulo.\n"); return 1; }
	const struct BootInfo *b = k->boot_info();
	k->print("Pantalla ");
	k->print_dec(b->width);
	k->putc('x');
	k->print_dec(b->height);
	k->print(", reloj ");
	k->print_dec(k->ticks());
	k->print(" ms\n");
	u64 *p = k->alloc(16);
	if (!p) { k->print("Sin memoria.\n"); return 2; }
	for (u64 i = 0; i < 16 * 512; i++) p[i] = i * 3;
	u64 sum = 0;
	for (u64 i = 0; i < 16 * 512; i++) sum += p[i];
	k->print("64 KiB pedidos en ");
	k->print_hex((u64)p);
	k->print(", suma ");
	k->print_dec(sum);
	k->putc('\n');
	k->free(p, 16);
	k->publish("hola.contador", (u64)&counter);
	u64 *c = (u64 *)k->find("hola.contador");
	k->print(c && *c == 5 ? "Servicio por nombre: bien\n" : "Servicio por nombre: MAL\n");
	k->publish("hola.contador", 0);
	k->print(k->find("hola.contador") ? "Borrar servicio: MAL\n" : "Borrar servicio: bien\n");
	return 0;
}
