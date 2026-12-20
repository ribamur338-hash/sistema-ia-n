/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What FFmpeg and musl's C need from the system, inside a module (2026-11-21): memory from the kernel's pages, the
 * clock, errno without threads' registers, and no Linux calls (there is no Linux here). Anything else of musl that
 * would call Linux is replaced here; build.py's check lists any that is left. */
#include "../../include/kapi.h"
typedef unsigned long size_t;
extern const struct Kapi *K;

/* ---- Memory: size classes from 32 bytes to 256 KiB carved from 4 MiB pieces; bigger ones straight from pages.
 * Every block has 48 bytes in front: what it is, how big, where it really starts. ---- */
struct Hdr { u32 magic, cls; u64 size, raw, pages, pad[2]; };
#define HMAGIC 0x4b4c4f42u
#define NCLS 14            /* 32 .. 256 KiB */
#define PIECE (4u << 20)
static void *free_list[NCLS]; static u8 *piece; static u64 piece_left;
static void *raw_small(u32 c) {
	void *p = free_list[c];
	if (p) { free_list[c] = *(void **)p; return p; }
	u64 sz = 32ull << c;
	if (piece_left < sz) { piece = K->alloc(PIECE / 4096); if (!piece) return 0; piece_left = PIECE; }
	p = piece; piece += sz; piece_left -= sz; return p;
}
static void *alloc_aligned(size_t align, size_t n) {
	if (align < 16) align = 16;
	u64 need = n + align + sizeof(struct Hdr);
	u64 f; __asm__ volatile("pushfq\npopq %0\ncli" : "=r"(f) :: "memory");
	u8 *raw; u32 cls = 0xff; u64 pages = 0;
	if (need <= (32ull << (NCLS - 1))) { cls = 0; while ((32ull << cls) < need) cls++; raw = raw_small(cls); }
	else { pages = (need + 4095) / 4096; raw = K->alloc(pages); }
	if (f & 0x200) __asm__ volatile("sti" ::: "memory");
	if (!raw) return 0;
	u64 p = ((u64)raw + sizeof(struct Hdr) + align - 1) & ~(u64)(align - 1);
	struct Hdr *h = (struct Hdr *)(p - sizeof(struct Hdr));
	h->magic = HMAGIC; h->cls = cls; h->size = n; h->raw = (u64)raw; h->pages = pages;
	return (void *)p;
}
void free(void *p) {
	if (!p) return;
	struct Hdr *h = (struct Hdr *)((u8 *)p - sizeof(struct Hdr));
	if (h->magic != HMAGIC) return;
	h->magic = 0;
	u64 f; __asm__ volatile("pushfq\npopq %0\ncli" : "=r"(f) :: "memory");
	if (h->cls == 0xff) K->free((void *)h->raw, h->pages);
	else { void *r = (void *)h->raw; *(void **)r = free_list[h->cls]; free_list[h->cls] = r; }
	if (f & 0x200) __asm__ volatile("sti" ::: "memory");
}
void *malloc(size_t n) { return alloc_aligned(16, n); }
void *calloc(size_t a, size_t b) { size_t n = a * b; if (b && n / b != a) return 0; u8 *p = alloc_aligned(16, n); if (p) for (size_t i = 0; i < n; i++) p[i] = 0; return p; }
void *realloc(void *p, size_t n) {
	if (!p) return malloc(n);
	struct Hdr *h = (struct Hdr *)((u8 *)p - sizeof(struct Hdr));
	if (n <= h->size) { h->size = n; return p; }
	u8 *q = malloc(n); if (!q) return 0;
	for (u64 i = 0; i < h->size; i++) q[i] = ((u8 *)p)[i];
	free(p); return q;
}
int posix_memalign(void **out, size_t align, size_t n) { void *p = alloc_aligned(align, n); if (!p) return 12; *out = p; return 0; }
void *aligned_alloc(size_t align, size_t n) { return alloc_aligned(align, n); }
void *memalign(size_t align, size_t n) { return alloc_aligned(align, n); }

/* ---- errno, without the thread pointer ---- */
static int err_no;
int *__errno_location(void) { return &err_no; }
int *___errno_location(void) { return &err_no; }

/* ---- The clock ---- */
struct timespec_ { long tv_sec, tv_nsec; };
struct timeval_ { long tv_sec, tv_usec; };
int clock_gettime(int clk, struct timespec_ *t) { (void)clk; u64 ms = K->ticks(); t->tv_sec = (long)(ms / 1000); t->tv_nsec = (long)(ms % 1000) * 1000000; return 0; }
int gettimeofday(struct timeval_ *t, void *z) { (void)z; u64 ms = K->ticks(); t->tv_sec = (long)(ms / 1000); t->tv_usec = (long)(ms % 1000) * 1000; return 0; }
long time(long *t) { long s = (long)(K->ticks() / 1000); if (t) *t = s; return s; }
int usleep(unsigned us) { K->dormir(us / 1000 ? us / 1000 : 1); return 0; }
int nanosleep(const struct timespec_ *t, struct timespec_ *r) { (void)r; K->dormir((u64)t->tv_sec * 1000 + (u64)t->tv_nsec / 1000000); return 0; }
int sched_yield(void) { K->ceder(); return 0; }

/* ---- What musl would ask Linux for ---- */
long sysconf(int name) { return name == 30 ? 4096 : name == 84 || name == 83 ? 1 : -1; }   /* page size; processors */
char *getenv(const char *n) { (void)n; return 0; }
char *strerror(int e) { (void)e; return (char *)"error"; }
int strerror_r(int e, char *b, size_t n) { (void)e; const char *s = "error"; size_t i = 0; while (s[i] && i + 1 < n) { b[i] = s[i]; i++; } if (n) b[i] = 0; return 0; }
int __xpg_strerror_r(int e, char *b, size_t n) { return strerror_r(e, b, n); }
void abort(void) { K->print("VIDEO: FFmpeg ha abortado\n"); if (KAPI_HAS(K, tarea_fin) && K->tarea_actual()) K->tarea_fin(); for (;;) __asm__ volatile("hlt"); }
int raise(int s) { (void)s; abort(); return 0; }
int isatty(int fd) { (void)fd; return 0; }
long write(int fd, const void *b, size_t n) { (void)fd; (void)b; return (long)n; }
int open(const char *p, int f, ...) { (void)p; (void)f; err_no = 2; return -1; }
int close(int fd) { (void)fd; return 0; }
long read(int fd, void *b, size_t n) { (void)fd; (void)b; (void)n; return -1; }

/* ---- musl's own insides that would call Linux (found by looking for "syscall" in VIDEO.MOD) ---- */
void __lock(volatile int *l) { (void)l; }
void __unlock(volatile int *l) { (void)l; }
int __lockfile(void *f) { (void)f; return 0; }
void __unlockfile(void *f) { (void)f; }
void *__libc_malloc(size_t n) { return malloc(n); }
void *__libc_malloc_impl(size_t n) { return malloc(n); }
void *__libc_calloc(size_t a, size_t b) { return calloc(a, b); }
void *__libc_realloc(void *p, size_t n) { return realloc(p, n); }
void __libc_free(void *p) { free(p); }
void *__simple_malloc(size_t n) { return malloc(n); }
void *mmap(void *a, size_t n, int p, int f, int fd, long o) { (void)a; (void)n; (void)p; (void)f; (void)fd; (void)o; err_no = 12; return (void *)-1; }
int munmap(void *a, size_t n) { (void)a; (void)n; return 0; }
const char *__map_file(const char *p, size_t *n) { (void)p; (void)n; return 0; }
int __clock_gettime(int clk, struct timespec_ *t) { return clock_gettime(clk, t); }
long __syscall_cp(long n, long a, long b, long c, long d, long e, long f) { (void)n; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; return -38; }
long lseek(int fd, long o, int w) { (void)fd; (void)o; (void)w; err_no = 29; return -1; }
int fcntl(int fd, int c, ...) { (void)fd; (void)c; err_no = 9; return -1; }
int fstatat(int fd, const char *p, void *st, int fl) { (void)fd; (void)p; (void)st; (void)fl; err_no = 2; return -1; }
void *fdopen(int fd, const char *m) { (void)fd; (void)m; err_no = 9; return 0; }
long __stdio_read(void *f, unsigned char *b, size_t n) { (void)f; (void)b; (void)n; return 0; }
long __stdio_write(void *f, const unsigned char *b, size_t n) { (void)f; (void)b; return (long)n; }
int __stdio_close(void *f) { (void)f; return 0; }
long __lseek(int fd, long o, int w) { return lseek(fd, o, w); }
int __munmap(void *a, size_t n) { return munmap(a, n); }
void *__mmap(void *a, size_t n, int p, int f, int fd, long o) { return mmap(a, n, p, f, fd, o); }
