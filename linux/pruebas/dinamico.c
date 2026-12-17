/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Prueba de carga dinamica para LINUX.MOD (2026-12-04): programa pie con el cargador de musl
 * (/lib/ld-musl-x86_64.so.1), libc.so, libsaludo.so enlazada y libextra.so por dlopen.
 * Escribe "DINAMICO BIEN" o "DINAMICO MAL: ...". */
#include <dlfcn.h>
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern int saludo_cuenta, saludo_iniciada;
const char *saludo(int n);
int *saludo_mi_tls(void);
static int fallos;
#define MAL(...) do { printf("DINAMICO MAL: " __VA_ARGS__); printf("\n"); fallos++; } while (0)

static void *hilo(void *a) { (void)a; return (void *)(long)*saludo_mi_tls(); }
static void *espera(void *a) { while (*(volatile int *)a) sched_yield(); return 0; }

int main(void) {
	printf("dinamico: %s\n", saludo(2));
	if (!saludo_iniciada) MAL("no corrio el constructor de la biblioteca");
	if (saludo_cuenta != 2) MAL("cuenta %d", saludo_cuenta);
	*saludo_mi_tls() = 9;
	pthread_t h; void *r;
	if (pthread_create(&h, 0, hilo, 0) || pthread_join(h, &r)) MAL("hilo");
	else if ((long)r != 5) MAL("TLS de la biblioteca en el hilo: %ld", (long)r);
	if (*saludo_mi_tls() != 9) MAL("TLS de la biblioteca en el principal");
	char *p = malloc(1 << 20); if (!p) MAL("malloc"); else { memset(p, 7, 1 << 20); free(p); }
	if (strtod("2.5", 0) != 2.5) MAL("strtod");
	/* dlopen with another thread alive (musl then makes a barrier across the threads). */
	pthread_t otro; static volatile int sigue = 1;
	if (pthread_create(&otro, 0, espera, (void *)&sigue)) MAL("segundo hilo");
	void *x = dlopen("libextra.so", RTLD_NOW);
	if (!x) MAL("dlopen: %s", dlerror());
	else {
		int (*doble)(int) = (int (*)(int))dlsym(x, "doble");
		if (!doble) MAL("dlsym: %s", dlerror());
		else if (doble(21) != 42) MAL("doble(21)");
		else if (saludo_cuenta != 3) MAL("libextra no uso la misma libsaludo (%d)", saludo_cuenta);
		dlclose(x);
	}
	if (dlopen("no_existe.so", RTLD_NOW)) MAL("dlopen de una que no existe");
	sigue = 0; pthread_join(otro, 0);
	printf(fallos ? "DINAMICO MAL\n" : "DINAMICO BIEN\n");
	return fallos;
}
