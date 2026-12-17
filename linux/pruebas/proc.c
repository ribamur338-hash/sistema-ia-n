/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Etapa 4 de Java (2026-12-12): /proc, /sys, readlink, nucleos, limites y reservas grandes de mmap. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sched.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/sysinfo.h>
#include <limits.h>
static int mal;
static void ver(const char *q, int ok) { printf("%s: %s\n", q, ok ? "bien" : "MAL"); if (!ok) mal++; }
static int linea(const char *f, const char *empieza, char *out, int n) {
	FILE *p = fopen(f, "r"); if (!p) return 0; char l[512]; int ok = 0;
	while (fgets(l, sizeof l, p)) if (!strncmp(l, empieza, strlen(empieza))) { snprintf(out, n, "%s", l); ok = 1; break; }
	fclose(p); return ok;
}
int main(int argc, char **argv) {
	char b[PATH_MAX]; ssize_t n = readlink("/proc/self/exe", b, sizeof b - 1); if (n > 0) b[n] = 0; else b[0] = 0;
	printf("exe = %s\n", b); ver("readlink exe", n > 0 && strstr(b, "proc") != 0);
	char r[PATH_MAX]; ver("realpath", realpath("lib/../proc", r) && !strcmp(r, "/proc"));
	char l[512];
	ver("maps", linea("/proc/self/maps", "", l, sizeof l) && strchr(l, '-')); printf("  %s", l);
	FILE *p = fopen("/proc/self/stat", "r"); unsigned long long v = 0; int campos = 0;
	if (p) { char s[2048]; if (fgets(s, sizeof s, p)) { char *t = strrchr(s, ')') + 2; for (int i = 3; *t && i <= 28; i++) { if (i == 28) v = strtoull(t, 0, 10); t = strchr(t, ' '); if (!t) break; t++; campos = i; } } fclose(p); }
	ver("stat campo 28 (pila)", campos >= 28 && v > 0 && v > (unsigned long long)(size_t)&argc - 65536 && v < (unsigned long long)(size_t)&argc + 65536);
	ver("meminfo", linea("/proc/meminfo", "MemTotal:", l, sizeof l)); printf("  %s", l);
	ver("cpuinfo", linea("/proc/cpuinfo", "model name", l, sizeof l)); printf("  %s", l);
	ver("cpu online", linea("/sys/devices/system/cpu/online", "0", l, sizeof l));
	long c = sysconf(_SC_NPROCESSORS_ONLN), pg = sysconf(_SC_PHYS_PAGES); printf("  nucleos %ld, paginas %ld\n", c, pg);
	ver("sysconf", c == 1 && pg > 1000);
	cpu_set_t s; ver("sched_getaffinity", !sched_getaffinity(0, sizeof s, &s) && CPU_COUNT(&s) == 1);
	struct rlimit rl; ver("getrlimit pila", !getrlimit(RLIMIT_STACK, &rl) && rl.rlim_cur == 8u << 20);
	struct sysinfo si; ver("sysinfo", !sysinfo(&si) && si.totalram > 0);
	/* Como la JVM: reserva grande sin permisos, luego compromete un trozo con MAP_FIXED y lo usa. */
	size_t R = 256u << 20; char *a = mmap(0, R, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
	int ok = a != MAP_FAILED;
	if (ok) { char *q = mmap(a + (64u << 20), 1u << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0); ok = q == a + (64u << 20); if (ok) { memset(q, 7, 1u << 20); ok = q[12345] == 7; } ok = ok && !munmap(a, R); }
	ver("reserva de 256 MiB", ok);
	printf(mal ? "PROC MAL (%d)\n" : "PROC BIEN\n", mal);
	return mal;
}
