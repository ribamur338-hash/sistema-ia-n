/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The runner on the Lenovo: runs a .bas with no screen; what it prints goes to stdout, INPUT reads the lines
 * of a second file. Files the program opens are in the current folder. Usage: correr prog.bas [entrada.txt] */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>
#include "../qb.h"
static void *a_alloc(uint64_t n) { return calloc(1, n ? n : 1); }
static void a_free(void *p, uint64_t n) { (void)n; free(p); }
static uint64_t a_ms(void) { return GetTickCount64(); }
static int a_key(void) { return -1; }
static int a_load(const char *name, uint8_t **d, uint64_t *n) {
	FILE *f = fopen(name, "rb"); if (!f) return 0;
	fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
	*d = calloc(1, len + 1); fread(*d, 1, len, f); fclose(f); *n = (uint64_t)len; return 1;
}
static int a_save(const char *name, const uint8_t *d, uint64_t n) { FILE *f = fopen(name, "wb"); if (!f) return 0; fwrite(d, 1, n, f); fclose(f); return 1; }
static int a_kill(const char *name) { return remove(name) == 0; }
static int a_rename(const char *a, const char *b) { return rename(a, b) == 0; }
static int a_files(const char *pat, void (*one)(void *, const char *, uint64_t), void *ctx) {
	WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(pat, &fd); if (h == INVALID_HANDLE_VALUE) return 0;
	do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) one(ctx, fd.cFileName, fd.nFileSizeLow); while (FindNextFileA(h, &fd));
	FindClose(h); return 1;
}
static void a_clock(int *y, int *mo, int *d, int *h, int *mi, int *s) { time_t t = time(0); struct tm *m = localtime(&t); *y = m->tm_year + 1900; *mo = m->tm_mon + 1; *d = m->tm_mday; *h = m->tm_hour; *mi = m->tm_min; *s = m->tm_sec; }
static void a_out(const char *s, int n) { fwrite(s, 1, n, stdout); }
static uint64_t deadline;
static int a_stop(void) { return GetTickCount64() > deadline; }
static uint32_t *shot; static int sw, sh;
static void a_present(const uint32_t *rgb, int w, int h) { free(shot); shot = malloc((size_t)w * h * 4); memcpy(shot, rgb, (size_t)w * h * 4); sw = w; sh = h; }
static void save_bmp(const char *name) {
	FILE *f = fopen(name, "wb"); if (!f || !shot) return;
	uint32_t size = 54 + sw * sh * 4; uint8_t hd[54] = {'B', 'M'};
	memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40; memcpy(hd + 18, &sw, 4); int nh = -sh; memcpy(hd + 22, &nh, 4); hd[26] = 1; hd[28] = 32;
	fwrite(hd, 1, 54, f); fwrite(shot, 4, (size_t)sw * sh, f); fclose(f);
}
static uint8_t font16[4096];
int main(int argc, char **argv) {
	if (argc < 2) { fprintf(stderr, "uso: correr prog.bas [entrada]\n"); return 2; }
	uint8_t *src; uint64_t n;
	if (!a_load(argv[1], &src, &n)) { fprintf(stderr, "no encuentro %s\n", argv[1]); return 2; }
	uint8_t *in = 0; uint64_t inn = 0;
	if (argc > 2 && !a_load(argv[2], &in, &inn)) { fprintf(stderr, "no encuentro %s\n", argv[2]); return 2; }
	struct QbHost h = {0};
	h.alloc = a_alloc; h.free = a_free; h.ms = a_ms; h.key = a_key; h.load = a_load; h.save = a_save; h.kill = a_kill;
	h.rename = a_rename; h.files = a_files; h.clock = a_clock; h.out = a_out; h.stop = a_stop;
	h.input = in ? (const char *)in : "";
	const char *bmp = getenv("QB_BMP");
	if (bmp) { FILE *ff = fopen("fuente16.bin", "rb"); if (ff) { fread(font16, 1, 4096, ff); fclose(ff); } h.present = a_present; h.font16 = font16; }
	deadline = GetTickCount64() + 10000;
	int r = qb_run(&h, (const char *)src, (uint32_t)n);
	fflush(stdout);
	if (bmp) save_bmp(bmp);
	if (r) printf("\n[%s]\n", qb_message);
	return r ? 1 : 0;
}
