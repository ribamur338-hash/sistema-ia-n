/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Prueba de hilos para LINUX.MOD (2026-12-04): 4 hilos con pthreads de musl.
 * Comprueba: crear y esperar hilos, TLS propio de cada hilo, cerrojo con espera (futex), variable de condicion,
 * barrera, dormir, y que el resultado del reparto es el esperado. Escribe "HILOS BIEN" o "HILOS MAL: ...". */
#include <pthread.h>
#include <sched.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <sys/syscall.h>

#define N 4
static __thread long mio = -1;            /* TLS: cada hilo el suyo */
static pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c = PTHREAD_COND_INITIALIZER;
static pthread_barrier_t bar;
static long total, contador, listos;
static long parte[N], tids[N], tls_bien[N];
static int fallos;

static void *trabajo(void *a) {
	long k = (long)a;
	mio = k * 100;
	tids[k] = syscall(SYS_gettid);
	/* Suma de su trozo de 1..4000000. */
	long s = 0; for (long i = k * 1000000 + 1; i <= (k + 1) * 1000000; i++) s += i;
	parte[k] = s;
	/* Contador compartido: cede el turno con el cerrojo cogido para que los otros esperen de verdad. */
	for (int i = 0; i < 1000; i++) { pthread_mutex_lock(&m); long v = contador; if (i % 50 == 0) sched_yield(); contador = v + 1; pthread_mutex_unlock(&m); }
	struct timespec t = {0, 20 * 1000000}; nanosleep(&t, 0);
	pthread_barrier_wait(&bar);
	tls_bien[k] = mio == k * 100;
	pthread_mutex_lock(&m); total += s; listos++; pthread_cond_signal(&c); pthread_mutex_unlock(&m);
	return (void *)(k + 1);
}

int main(void) {
	pthread_t h[N];
	mio = 7;
	pthread_barrier_init(&bar, 0, N);
	printf("hilos: empiezo, hilo principal %ld\n", (long)syscall(SYS_gettid));
	for (long k = 0; k < N; k++) if (pthread_create(&h[k], 0, trabajo, (void *)k)) { printf("HILOS MAL: no se crea el hilo %ld\n", k); return 1; }
	pthread_mutex_lock(&m); while (listos < N) pthread_cond_wait(&c, &m); pthread_mutex_unlock(&m);
	for (long k = 0; k < N; k++) { void *r; pthread_join(h[k], &r); if ((long)r != k + 1) { printf("HILOS MAL: el hilo %ld devolvio %ld\n", k, (long)r); fallos++; } }
	long esperado = 4000000L * 4000001L / 2;
	if (total != esperado) { printf("HILOS MAL: suma %ld, tenia que dar %ld\n", total, esperado); fallos++; }
	if (contador != N * 1000) { printf("HILOS MAL: contador %ld, tenia que dar %d\n", contador, N * 1000); fallos++; }
	for (int k = 0; k < N; k++) { if (!tls_bien[k]) { printf("HILOS MAL: TLS del hilo %d\n", k); fallos++; } for (int j = 0; j < k; j++) if (tids[j] == tids[k]) { printf("HILOS MAL: tid repetido\n"); fallos++; } }
	if (mio != 7) { printf("HILOS MAL: TLS del principal\n"); fallos++; }
	/* Una segunda tanda: los huecos de los hilos acabados se reutilizan. */
	for (int r = 0; r < 20; r++) { pthread_t x; listos = 0; total = 0; contador = 0; pthread_barrier_destroy(&bar); pthread_barrier_init(&bar, 0, 1);
		if (pthread_create(&x, 0, trabajo, (void *)0) || pthread_join(x, 0)) { printf("HILOS MAL: tanda %d\n", r); fallos++; break; } }
	printf("tids %ld %ld %ld %ld, suma %ld, contador final bien\n", tids[0], tids[1], tids[2], tids[3], esperado);
	printf(fallos ? "HILOS MAL\n" : "HILOS BIEN\n");
	return fallos;
}
