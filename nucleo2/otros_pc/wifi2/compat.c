/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI2.MOD: Linux's services for rtw89, done on Sistema IA Ñ (memory below 4 GiB, time, log, works, firmware, PCI,
 * NAPI and the parts of mac80211 the driver calls). From WIFI.MOD's compat.c. One task (wifi2.c's) drives the chip;
 * its interrupts are looked at from that task and from every wait: none is asked of the processor. */
#include "core.h"
#include "pci.h"
#include "acpi.h"
#include "phy.h"
#include "reg.h"
#include "wifi.h"
#include "../../include/kapi.h"

const struct Kapi *K;
struct net_device wifi_netdev; struct napi_struct *wifi_napi;
int wifi_probing;
volatile unsigned long jiffies;
struct workqueue_struct wifi_wq;

/* ---- memory: size classes from 32 bytes to 128 KiB carved from 1 MiB pieces; bigger ones straight from pages.
 * Always zeroed (kzalloc and kmalloc alike). 32 bytes in front: size class, pages. ---- */
struct WHdr { u32 magic, cls; u64 pages, raw, pad; };
#define WMAGIC 0x434f4c57u
#define WNCLS 13
static void *wfree_list[WNCLS]; static u8 *wpiece; static u64 wpiece_left;
void *memset(void *d, int c, size_t n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
void *memmove(void *d, const void *s, size_t n) { u8 *p = d; const u8 *q = s; if (p < q) while (n--) *p++ = *q++; else { p += n; q += n; while (n--) *--p = *--q; } return d; }
int memcmp(const void *a, const void *b, size_t n) { const u8 *p = a, *q = b; for (; n; n--, p++, q++) if (*p != *q) return *p - *q; return 0; }
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (u8)*a - (u8)*b; }
int strncmp(const char *a, const char *b, size_t n) { for (; n; n--, a++, b++) { if (*a != *b) return (u8)*a - (u8)*b; if (!*a) break; } return 0; }
static u64 wcli(void) { u64 f; __asm__ volatile("pushfq; pop %0; cli" : "=r"(f) :: "memory"); return f; }
static void wsti(u64 f) { if (f & 0x200) __asm__ volatile("sti" ::: "memory"); }
/* The chip addresses 32 bits: one piece below 4 GiB for everything, taken before the big programs fill that memory. */
#define ARENA_PAGES 8192u
int wifi_memory(void) {
	if (wpiece) return 1;
	wpiece = K->alloc(ARENA_PAGES); if (!wpiece) return 0;
	if ((u64)wpiece + ARENA_PAGES * 4096ull > 1ull << 32) { K->free(wpiece, ARENA_PAGES); wpiece = 0; return 0; }
	wpiece_left = ARENA_PAGES * 4096ull; return 1;
}
void *wifi_malloc(size_t n) {
	u64 need = n + sizeof(struct WHdr), f = wcli(); u8 *raw = 0; u32 cls = 0xff; u64 pages = 0;
	if (need <= (32ull << (WNCLS - 1))) {
		cls = 0; while ((32ull << cls) < need) cls++;
		raw = wfree_list[cls];
		if (raw) wfree_list[cls] = *(void **)raw;
		else { u64 sz = 32ull << cls; if (wpiece_left < sz) { wpiece = K->alloc(256); wpiece_left = wpiece ? 1u << 20 : 0; } if (wpiece) { raw = wpiece; wpiece += sz; wpiece_left -= sz; } }
	} else { pages = (need + 4095) / 4096; raw = K->alloc(pages); }
	wsti(f);
	if (!raw) { wifi_log("sin memoria (%u bytes)\n", (u32)n); return NULL; }
	memset(raw, 0, cls == 0xff ? pages * 4096 : 32ull << cls);
	struct WHdr *h = (struct WHdr *)raw; h->magic = WMAGIC; h->cls = cls; h->pages = pages; h->raw = (u64)raw;
	return raw + sizeof(struct WHdr);
}
void wifi_free(const void *p) {
	if (!p) return;
	struct WHdr *h = (struct WHdr *)((u8 *)p - sizeof(struct WHdr));
	if (h->magic != WMAGIC) return;
	h->magic = 0; u64 f = wcli();
	if (h->cls == 0xff) K->free((void *)h->raw, h->pages);
	else { u32 cls = h->cls; *(void **)h = wfree_list[cls]; wfree_list[cls] = h; }   /* cls first: the link is written over it (2026-12-22: every frame was lost, 10 GB in the laptop) */
	wsti(f);
}

void *wifi_realloc(void *p, size_t n) {
	if (!p) return wifi_malloc(n);
	struct WHdr *h = (struct WHdr *)((u8 *)p - sizeof(struct WHdr)); size_t old = (h->cls == 0xff ? h->pages * 4096 : 32ull << h->cls) - sizeof *h;
	if (n <= old) return p;
	void *q = wifi_malloc(n); if (q) { memcpy(q, p, old); wifi_free(p); } return q;
}
/* ---- DMA: the address is the bus address (the memory is mapped as it is); above 4 GiB it is refused ---- */
dma_addr_t wifi_dma(void *p, size_t n) { __asm__ volatile("" ::: "memory"); if ((u64)p + n > 1ull << 32) { wifi_log("DMA por encima de 4 GiB\n"); return 0; } return (dma_addr_t)(u64)p; }
void *dma_alloc_coherent(struct device *d, size_t n, dma_addr_t *a, gfp_t g) {
	(void)d; (void)g; u64 pages = (n + 4095) / 4096; void *p = K->alloc(pages); if (!p) return NULL;
	if (!(*a = wifi_dma(p, n))) { K->free(p, pages); return NULL; } return p;
}
void dma_free_coherent(struct device *d, size_t n, void *p, dma_addr_t a) { (void)d; (void)a; if (p) K->free(p, (n + 4095) / 4096); }
void sort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *), void (*swp)(void *, void *, int)) {
	(void)swp; u8 *b = base;
	for (size_t i = 1; i < n; i++) for (size_t j = i; j && cmp(b + (j - 1) * size, b + j * size) > 0; j--) for (size_t k = 0; k < size; k++) { u8 t = b[(j - 1) * size + k]; b[(j - 1) * size + k] = b[j * size + k]; b[j * size + k] = t; }
}

/* ---- text ---- */
static int wfmt(char *b, size_t n, const char *f, va_list ap) {
	size_t o = 0;
#define PUT(c) do { if (o + 1 < n) b[o] = (c); o++; } while (0)
	for (; *f; f++) {
		if (*f != '%') { PUT(*f); continue; }
		f++; int left = 0, zero = 0, width = 0, lng = 0;
		for (;; f++) { if (*f == '-') left = 1; else if (*f == '0') zero = 1; else if (*f == '+' || *f == ' ' || *f == '#') {} else break; }
		if (*f == '*') { width = va_arg(ap, int); f++; } else while (*f >= '0' && *f <= '9') width = width * 10 + *f++ - '0';
		if (*f == '.') { f++; if (*f == '*') { (void)va_arg(ap, int); f++; } else while (*f >= '0' && *f <= '9') f++; }
		while (*f == 'l' || *f == 'z' || *f == 'h' || *f == 'j' || *f == 't') { if (*f == 'l' || *f == 'z' || *f == 'j' || *f == 't') lng++; f++; }
		char tmp[40]; const char *s = tmp; int len = 0;
		switch (*f) {
		case 'd': case 'i': { long long v = lng ? va_arg(ap, long long) : va_arg(ap, int); unsigned long long u = v < 0 ? -(unsigned long long)v : (unsigned long long)v;
			char r[24]; int k = 0; do { r[k++] = (char)('0' + u % 10); u /= 10; } while (u); if (v < 0) tmp[len++] = '-'; while (k) tmp[len++] = r[--k]; break; }
		case 'u': case 'x': case 'X': { unsigned long long u = lng ? va_arg(ap, unsigned long long) : va_arg(ap, unsigned); unsigned base = *f == 'u' ? 10 : 16;
			const char *dg = *f == 'X' ? "0123456789ABCDEF" : "0123456789abcdef"; char r[24]; int k = 0; do { r[k++] = dg[u % base]; u /= base; } while (u); while (k) tmp[len++] = r[--k]; break; }
		case 'c': tmp[len++] = (char)va_arg(ap, int); break;
		case 's': s = va_arg(ap, const char *); if (!s) s = "(null)"; len = (int)strlen(s); break;
		case 'p': { const u8 *m = va_arg(ap, const u8 *);
			if (f[1] == 'M') { f++; static const char hx[] = "0123456789abcdef"; for (int i = 0; i < 6; i++) { if (i) tmp[len++] = ':'; tmp[len++] = hx[m[i] >> 4]; tmp[len++] = hx[m[i] & 15]; } }
			else { if (f[1] == 'x' || f[1] == 'S' || f[1] == 'e' || f[1] == 'h') f++; unsigned long long u = (u64)m; char r[24]; int k = 0; do { r[k++] = "0123456789abcdef"[u % 16]; u /= 16; } while (u); tmp[len++] = '0'; tmp[len++] = 'x'; while (k) tmp[len++] = r[--k]; }
			break; }
		case '%': tmp[len++] = '%'; break;
		default: tmp[len++] = '%'; tmp[len++] = *f; if (!*f) f--; break;
		}
		int pad = width > len ? width - len : 0;
		if (!left) while (pad--) PUT(zero ? '0' : ' ');
		for (int i = 0; i < len; i++) PUT(s[i]);
		if (left) while (pad-- > 0) PUT(' ');
	}
	if (n) b[o < n ? o : n - 1] = 0;
#undef PUT
	return (int)o;
}
int vsnprintf(char *b, size_t n, const char *f, va_list ap) { return wfmt(b, n, f, ap); }
int snprintf(char *b, size_t n, const char *f, ...) { va_list ap; va_start(ap, f); int r = wfmt(b, n, f, ap); va_end(ap); return r; }
int scnprintf(char *b, size_t n, const char *f, ...) { va_list ap; va_start(ap, f); int r = wfmt(b, n, f, ap); va_end(ap); return n ? (r < (int)n ? r : (int)n - 1) : 0; }

/* ---- the log: a ring of 256 KiB in memory (saved by "wifi registro") and the debug console (QEMU's e9) ---- */
#define LOG_SIZE (256u * 1024)
char *wifi_log_buf; volatile u32 wifi_log_len, wifi_log_wrapped;
void wifi_log_text(const char *s) {
	u64 t = K ? K->ticks() : 0; char pre[24]; int n = snprintf(pre, sizeof pre, "[%u.%03u] ", (u32)(t / 1000), (u32)(t % 1000));
	for (int pass = 0; pass < 2; pass++) for (const char *p = pass ? s : pre; *p; p++) {
		__asm__ volatile("outb %0,$0xe9" :: "a"(*p));
		if (wifi_log_buf) { wifi_log_buf[wifi_log_len++] = *p; if (wifi_log_len == LOG_SIZE) { wifi_log_len = 0; wifi_log_wrapped = 1; } }
	}
	(void)n;
}
void wifi_log(const char *fmt, ...) {
	char b[512]; va_list ap; va_start(ap, fmt); wfmt(b, sizeof b, fmt, ap); va_end(ap);
	size_t n = strlen(b); if (!n || b[n - 1] != '\n') { if (n < sizeof b - 1) { b[n] = '\n'; b[n + 1] = 0; } }
	wifi_log_text(b);
}
void wifi_warn(const char *file, int line) { wifi_log("AVISO en %s:%d\n", file, line); }
void wifi_log_init(void) { if (!wifi_log_buf) wifi_log_buf = K->alloc(LOG_SIZE / 4096); }

/* ---- time ---- */
static u64 tsc_per_us;
static u64 rdtsc(void) { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return ((u64)hi << 32) | lo; }
u64 wifi_us(void) { return tsc_per_us ? rdtsc() / tsc_per_us : 0; }
u32 get_random_u32(void) { static u32 x; x = x * 1664525u + (u32)rdtsc() + 1013904223u; return x ^ x >> 15; }
u64 wifi_ms(void) { u64 t = K->ticks(); jiffies = t; return t; }
void wifi_time_init(void) {
	u64 f; __asm__ volatile("pushfq; pop %0; sti" : "=r"(f) :: "memory");
	u64 t0 = K->ticks(); while (K->ticks() == t0) __asm__ volatile("pause");
	u64 c0 = rdtsc(), t1 = K->ticks(); while (K->ticks() - t1 < 50) __asm__ volatile("pause");
	tsc_per_us = (rdtsc() - c0) / 50000; if (!tsc_per_us) tsc_per_us = 1000;
	if (!(f & 0x200)) __asm__ volatile("cli" ::: "memory");
}
void wifi_udelay(u32 us) { u64 end = rdtsc() + (u64)us * tsc_per_us; while (rdtsc() < end) __asm__ volatile("pause"); }
void wifi_sleep_ms(u32 ms) { if (KAPI_HAS(K, dormir) && K->tarea_actual()) K->dormir(ms); else wifi_udelay(ms * 1000); wifi_ms(); }

/* ---- works: run by wifi_run_works from the task's loop (and while waiting) ---- */
#define WORKS 64
static struct work_struct *W[WORKS]; static struct delayed_work *DW[WORKS];
void wifi_queue_work(struct work_struct *w) {
	if (w->pending) return;
	w->pending = 1;
	for (u32 i = 0; i < WORKS; i++) if (W[i] == w) return;
	for (u32 i = 0; i < WORKS; i++) if (!W[i]) { W[i] = w; return; }
	wifi_log("cola de trabajos llena\n");
}
void wifi_queue_delayed(struct delayed_work *w, unsigned long ms) {
	w->due = wifi_ms() + ms; w->work.pending = 2;
	for (u32 i = 0; i < WORKS; i++) if (DW[i] == w) return;
	for (u32 i = 0; i < WORKS; i++) if (!DW[i]) { DW[i] = w; return; }
	wifi_log("cola de trabajos diferidos llena\n");
}
void ieee80211_queue_work(struct ieee80211_hw *hw, struct work_struct *w) { (void)hw; wifi_queue_work(w); }
void ieee80211_queue_delayed_work(struct ieee80211_hw *hw, struct delayed_work *w, unsigned long delay) { (void)hw; wifi_queue_delayed(w, delay); }
static int works_depth;
void wifi_run_works(void) {
	if (works_depth > 3) return;
	works_depth++;
	u64 now = wifi_ms();
	for (u32 i = 0; i < WORKS; i++) if (DW[i] && DW[i]->work.pending == 2 && now >= DW[i]->due) { struct delayed_work *d = DW[i]; DW[i] = 0; d->work.pending = 0; d->work.func(&d->work); }
	for (u32 i = 0; i < WORKS; i++) if (W[i] && W[i]->pending == 1) { struct work_struct *w = W[i]; W[i] = 0; w->pending = 0; w->func(w); }
	works_depth--;
}
/* The "wiphy" works, only from the task's loop: in Linux a wait keeps their lock too. */
static struct wiphy_work *WW[WORKS]; static struct wiphy_delayed_work *WD[WORKS];
void wiphy_work_queue(struct wiphy *w, struct wiphy_work *k) {
	(void)w; k->pending = 1; u32 free = WORKS;
	for (u32 i = 0; i < WORKS; i++) { if (WW[i] == k) return; if (!WW[i] && free == WORKS) free = i; }
	if (free < WORKS) WW[free] = k; else wifi_log("cola wiphy llena\n");
}
void wiphy_delayed_work_queue(struct wiphy *w, struct wiphy_delayed_work *k, unsigned long ms) {
	(void)w; k->due = wifi_ms() + ms; k->work.pending = 1; u32 free = WORKS;
	for (u32 i = 0; i < WORKS; i++) { if (WD[i] == k) return; if (!WD[i] && free == WORKS) free = i; }
	if (free < WORKS) WD[free] = k; else wifi_log("cola wiphy diferida llena\n");
}
void wiphy_work_flush(struct wiphy *w, struct wiphy_work *k) { if (k && k->pending) { k->pending = 0; k->func(w, k); } }
void wiphy_delayed_work_flush(struct wiphy *w, struct wiphy_delayed_work *k) { wiphy_work_flush(w, &k->work); }
static void wiphy_works(void) {
	struct wiphy *w = wifi_hw ? wifi_hw->wiphy : NULL; if (!w) return;
	for (u32 i = 0; i < WORKS; i++) if (WW[i]) { struct wiphy_work *k = WW[i]; WW[i] = NULL; if (k->pending) { k->pending = 0; k->func(w, k); } }
	for (u32 i = 0; i < WORKS; i++) if (WD[i]) {
		struct wiphy_delayed_work *k = WD[i];
		if (!k->work.pending) WD[i] = NULL;
		else if (wifi_ms() >= k->due) { WD[i] = NULL; k->work.pending = 0; k->work.func(w, &k->work); }
	}
}
/* The chip's interrupt, looked at: Linux's handler, its thread, and NAPI until the rings are empty. */
static irq_handler_t irq_top, irq_thread; static void *irq_dev;
int wifi_irq(irq_handler_t top, irq_handler_t thread, void *dev) { irq_top = top; irq_thread = thread; irq_dev = dev; return 0; }
void wifi_poll(void) {
	static int in; if (in || !irq_top) return;
	in = 1;
	struct napi_struct *n = wifi_napi;
	if (!n || !n->scheduled) { if (irq_top(0, irq_dev) == IRQ_WAKE_THREAD) irq_thread(0, irq_dev); }
	for (u32 i = 0; i < 8 && n && n->enabled && n->scheduled; i++) n->poll(n, NAPI_POLL_WEIGHT);
	in = 0;
}
unsigned long wifi_wait_completion(struct completion *c, unsigned long ms) {
	u64 end = wifi_ms() + ms;
	while (!c->done) { if (wifi_probing) wifi_run_works(); wifi_poll(); if (c->done) break; if (wifi_ms() >= end) return 0; if (wifi_probing) wifi_sleep_ms(1); else wifi_udelay(20); }
	return end > wifi_ms() ? end - wifi_ms() + 1 : 1;
}

/* ---- firmware: from the module pack (entry RTW8852BT_FW), as Realtek gives it in linux-firmware ---- */
static const u8 *pack_entry(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info();
	if (!b->pack || !b->pack_bytes) return 0;
	const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	for (u32 i = 0; i < count; i++) {
		const char *n = (const char *)(p + 64 + i * 20); u32 k = 0;
		while (name[k] && n[k] == name[k]) k++;
		if (!name[k] && (k == 12 || !n[k])) { *bytes = *(const u32 *)(p + 64 + i * 20 + 16); return p + *(const u32 *)(p + 64 + i * 20 + 12); }
	}
	return 0;
}
static int fw_entry(const char *name, char *out) {
	const char *s = name; for (const char *p = name; *p; p++) if (*p == '/') s = p + 1;
	u32 k = 0; for (; s[k] && s[k] != '.' && k < 12; k++) out[k] = (char)(s[k] >= 'a' && s[k] <= 'z' ? s[k] - 32 : s[k]);
	out[k] = 0; return k;
}
int request_firmware(const struct firmware **fw, const char *name, struct device *dev) {
	(void)dev; char e[16]; fw_entry(name, e); u32 n = 0; const u8 *d = pack_entry(e, &n);
	*fw = NULL;
	if (!d || !n) { wifi_log("firmware %s (%s) no esta en el paquete\n", name, e); return -ENOENT; }
	struct firmware *f = wifi_malloc(sizeof *f); if (!f) return -ENOMEM;
	f->data = d; f->size = n; *fw = f;
	wifi_log("firmware %s: %u bytes\n", e, n);
	return 0;
}
void release_firmware(const struct firmware *fw) { wifi_free(fw); }
int request_firmware_nowait(void *mod, bool uevent, const char *name, struct device *dev, gfp_t gfp, void *ctx, void (*cont)(const struct firmware *fw, void *ctx)) {
	(void)mod; (void)uevent; (void)gfp; const struct firmware *f = NULL; request_firmware(&f, name, dev); cont(f, ctx); return 0;
}

/* ---- socket buffers ---- */
struct sk_buff *alloc_skb(u32 size, gfp_t g) {
	(void)g; struct sk_buff *s = wifi_malloc(sizeof *s + size + 64); if (!s) return NULL;
	s->head = s->data = (u8 *)(s + 1); s->size = size + 64; s->len = 0; return s;
}
void kfree_skb(struct sk_buff *s) { wifi_free(s); }
struct sk_buff *skb_copy(const struct sk_buff *s, gfp_t g) {
	struct sk_buff *c = alloc_skb(s->size, g); if (!c) return NULL;
	memcpy(c->head, s->head, s->size); c->data = c->head + (s->data - s->head); c->len = s->len;
	c->queue_mapping = s->queue_mapping; c->priority = s->priority; memcpy(c->cb, s->cb, sizeof c->cb); return c;
}

int pskb_expand_head(struct sk_buff *s, int head, int tail, gfp_t g) { (void)s; (void)g; return head || tail ? -ENOMEM : 0; }

/* ---- PCI: the first 256 bytes of configuration by ports; beyond them rtw89 has its own way (DBI) ---- */
static u32 cfg_addr(struct pci_dev *d, int at) { return 0x80000000u | d->bdf << 8 | (at & 0xfc); }
static u32 cfg_read(struct pci_dev *d, int at) { u32 v; u64 f = wcli(); __asm__ volatile("outl %0,%w1" :: "a"(cfg_addr(d, at)), "d"(0xcf8)); __asm__ volatile("inl %w1,%0" : "=a"(v) : "d"(0xcfc)); wsti(f); return v; }
int pci_read_config_dword(struct pci_dev *d, int at, u32 *v) { if (at < 0 || at > 0xfc) { *v = ~0u; return -EINVAL; } *v = cfg_read(d, at); return 0; }
int pci_read_config_word(struct pci_dev *d, int at, u16 *v) { u32 x; int r = pci_read_config_dword(d, at, &x); *v = (u16)(x >> (at & 2) * 8); return r; }
int pci_read_config_byte(struct pci_dev *d, int at, u8 *v) { u32 x; int r = pci_read_config_dword(d, at, &x); *v = (u8)(x >> (at & 3) * 8); return r; }
int pci_write_config_word(struct pci_dev *d, int at, u16 v) {
	if (at < 0 || at > 0xfe) return -EINVAL; u64 f = wcli();
	__asm__ volatile("outl %0,%w1" :: "a"(cfg_addr(d, at)), "d"(0xcf8)); __asm__ volatile("outw %w0,%w1" :: "a"(v), "d"(0xcfc + (at & 2))); wsti(f); return 0;
}
int pci_write_config_byte(struct pci_dev *d, int at, u8 v) {
	if (at < 0 || at > 0xff) return -EINVAL; u64 f = wcli();
	__asm__ volatile("outl %0,%w1" :: "a"(cfg_addr(d, at)), "d"(0xcf8)); __asm__ volatile("outb %b0,%w1" :: "a"(v), "d"(0xcfc + (at & 3))); wsti(f); return 0;
}
static int pci_cap(struct pci_dev *d, u8 id) {
	u8 at; if (!(cfg_read(d, 4) >> 20 & 1)) return 0; pci_read_config_byte(d, 0x34, &at);
	for (int i = 0; i < 48 && at >= 0x40; i++) { u32 c = cfg_read(d, at & 0xfc); if ((c & 255) == id) return at & 0xfc; at = (u8)(c >> 8); }
	return 0;
}
int pcie_capability_read_word(struct pci_dev *d, int at, u16 *v) { int c = pci_cap(d, 0x10); *v = 0; return c ? pci_read_config_word(d, c + at, v) : -EINVAL; }
int pcie_capability_clear_and_set_word(struct pci_dev *d, int at, u16 clr, u16 set) { u16 v; int c = pci_cap(d, 0x10); if (!c) return -EINVAL; pci_read_config_word(d, c + at, &v); return pci_write_config_word(d, c + at, (u16)((v & ~clr) | set)); }
int pci_enable_device(struct pci_dev *d) {
	int pm = pci_cap(d, 1); u16 v;
	if (pm) { pci_read_config_word(d, pm + 4, &v); if (v & 3) { pci_write_config_word(d, pm + 4, (u16)(v & ~3)); wifi_udelay(20000); } }
	pci_read_config_word(d, 4, &v); return pci_write_config_word(d, 4, (u16)(v | 0x0402));   /* memory; no INTx */
}
void pci_set_master(struct pci_dev *d) { u16 v; pci_read_config_word(d, 4, &v); pci_write_config_word(d, 4, (u16)(v | 4)); }
unsigned long pci_resource_len(struct pci_dev *d, int bar) { (void)d; (void)bar; return 1u << 20; }
void *pci_iomap(struct pci_dev *d, int bar, unsigned long n) {
	u32 lo = cfg_read(d, 0x10 + bar * 4); u64 a = lo & ~15u; if (lo & 1) return NULL;
	if ((lo & 6) == 4) a |= (u64)cfg_read(d, 0x14 + bar * 4) << 32;
	wifi_log("PCI: BAR%d en %x%08x\n", bar, (u32)(a >> 32), (u32)a);
	return a ? (void *)K->mapear(a, n) : NULL;
}
static int pci_vendor(u32 bdf, u32 *id) { struct pci_dev t = {.bdf = bdf}; *id = cfg_read(&t, 0); return *id != ~0u && (*id & 0xffff) != 0xffff; }
/* The first device the driver knows (rtw8852bte.c's table). */
int wifi_find(struct pci_dev *d, const struct pci_device_id **found) {
	for (u32 bus = 0; bus < 256; bus++) for (u32 dev = 0; dev < 32; dev++) for (u32 fn = 0; fn < 8; fn++) {
		u32 bdf = bus << 8 | dev << 3 | fn, id; if (!pci_vendor(bdf, &id)) { if (!fn) break; continue; }
		for (const struct pci_device_id *t = wifi_driver->id_table; t->vendor; t++) if (id == (t->vendor | t->device << 16)) {
			memset(d, 0, sizeof *d); d->bdf = bdf; d->vendor = (u16)id; d->device = (u16)(id >> 16);
			u32 ss = cfg_read(d, 0x2c); d->subsystem_vendor = (u16)ss; d->subsystem_device = (u16)(ss >> 16); *found = t; return 1;
		}
		if (!fn) { struct pci_dev t = {.bdf = bdf}; if (!(cfg_read(&t, 0x0c) & 0x800000)) break; }
	}
	return 0;
}
/* The machine's own tables (ACPI) are not read: the driver keeps its defaults. */
int rtw89_acpi_evaluate_dsm(struct rtw89_dev *r, enum rtw89_acpi_dsm_func f, struct rtw89_acpi_dsm_result *x) { (void)r; (void)f; (void)x; return -ENOENT; }
int rtw89_acpi_evaluate_rtag(struct rtw89_dev *r, struct rtw89_acpi_rtag_result *x) { (void)r; (void)x; return -ENOENT; }
int rtw89_acpi_evaluate_sar(struct rtw89_dev *r, struct rtw89_sar_cfg_acpi *x) { (void)r; (void)x; return -ENOENT; }
int rtw89_acpi_evaluate_dynamic_sar_indicator(struct rtw89_dev *r, struct rtw89_sar_cfg_acpi *x, bool *c) { (void)r; (void)x; *c = false; return -ENOENT; }
enum rtw89_acpi_sar_subband rtw89_acpi_sar_get_subband(struct rtw89_dev *r, u32 f) { (void)r; (void)f; return 0; }
enum rtw89_band rtw89_acpi_sar_subband_to_band(struct rtw89_dev *r, enum rtw89_acpi_sar_subband b) { (void)r; (void)b; return 0; }
int rtw89_phy_bb_wrap_dtp_en(struct rtw89_dev *r, enum rtw89_phy_idx p, bool en) { (void)r; (void)p; (void)en; return -EOPNOTSUPP; }   /* 802.11be chips only */
void rtw89_phy_bb_wrap_dtp_set_pwr_ctrl(struct rtw89_dev *r, u8 id, bool en, s8 dbm) { (void)r; (void)id; (void)en; (void)dbm; }
void wifi_rfkill(int blocked) { static int was = -1; if (blocked != was) { was = blocked; wifi_log("interruptor de radio: %s\n", blocked ? "APAGADA" : "encendida"); } }
/* The chip's state, for the log. */
void wifi_dump(const char *why) {
	struct rtw89_dev *r = wifi_hw ? wifi_hw->priv : NULL; if (!r) return;
	wifi_log("%s: SYS %08x WCPU %08x BOOT %08x HALT %08x estado %x\n", why, rtw89_read32(r, R_AX_SYS_STATUS1), rtw89_read32(r, R_AX_WCPU_FW_CTRL), rtw89_read32(r, R_AX_BOOT_DBG), rtw89_read32(r, R_AX_HALT_C2H), (u32)r->flags[0]);
}
void wifi_pump(void) { wifi_poll(); wifi_rx_drain(); wifi_run_works(); wiphy_works(); }

/* ---- mac80211, for one interface and one station (wifi.c fills them) ---- */
struct ieee80211_hw *ieee80211_alloc_hw(size_t priv, const struct ieee80211_ops *ops) {
	(void)ops; u8 *p = wifi_malloc(sizeof(struct ieee80211_hw) + sizeof(struct wiphy) + 64 + priv); if (!p) return NULL;
	struct ieee80211_hw *hw = (struct ieee80211_hw *)p; hw->wiphy = (struct wiphy *)(p + sizeof *hw); hw->wiphy->priv = hw;
	hw->priv = (void *)(((u64)(hw->wiphy + 1) + 63) & ~63ull); hw->wiphy->rts_threshold = U32_MAX; return hw;
}
void ieee80211_free_hw(struct ieee80211_hw *hw) { wifi_free(hw); }
/* What Linux's rules for Spain say of the channels: 52 to 144 share with radar, so there only listening before joining. */
int ieee80211_register_hw(struct ieee80211_hw *hw) {
	struct ieee80211_supported_band *b = hw->wiphy->bands[NL80211_BAND_5GHZ];
	for (int i = 0; b && i < b->n_channels; i++) { int c = b->channels[i].hw_value; if (c >= 52 && c <= 144) b->channels[i].flags |= IEEE80211_CHAN_RADAR | IEEE80211_CHAN_NO_IR; if (c > 144) b->channels[i].flags |= IEEE80211_CHAN_NO_IR; }
	return 0;
}
void ieee80211_unregister_hw(struct ieee80211_hw *hw) { (void)hw; }
int regulatory_hint(struct wiphy *w, const char *a) { (void)w; (void)a; return 0; }
void ieee80211_iterate_active_interfaces_atomic(struct ieee80211_hw *hw, u32 flags, void (*it)(void *, u8 *, struct ieee80211_vif *), void *data) {
	(void)hw; (void)flags; if (wifi_vif_up) it(data, wifi_vif->addr, wifi_vif);
}
void ieee80211_iterate_stations_atomic(struct ieee80211_hw *hw, void (*it)(void *, struct ieee80211_sta *), void *data) { (void)hw; if (wifi_sta_up) it(data, wifi_sta); }
struct ieee80211_sta *ieee80211_find_sta(struct ieee80211_vif *vif, const u8 *addr) { (void)vif; return wifi_sta_up && ether_addr_equal(wifi_sta->addr, addr) ? wifi_sta : NULL; }
struct ieee80211_sta *ieee80211_find_sta_by_ifaddr(struct ieee80211_hw *hw, const u8 *addr, const u8 *l) { (void)hw; (void)l; return ieee80211_find_sta(NULL, addr); }
void ieee80211_tx_status_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb) { (void)hw; wifi_tx_status(skb); }
void ieee80211_free_txskb(struct ieee80211_hw *hw, struct sk_buff *skb) { (void)hw; kfree_skb(skb); }
void ieee80211_purge_tx_queue(struct ieee80211_hw *hw, struct sk_buff_head *q) { (void)hw; skb_queue_purge(q); }
void ieee80211_rx_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb) { (void)hw; wifi_rx(skb); }
void ieee80211_stop_queues(struct ieee80211_hw *hw) { (void)hw; }
void ieee80211_wake_queues(struct ieee80211_hw *hw) { (void)hw; }
void ieee80211_connection_loss(struct ieee80211_vif *vif) { (void)vif; wifi_log("el chip avisa: conexion perdida\n"); wifi_lost = 1; }
void ieee80211_cqm_rssi_notify(struct ieee80211_vif *vif, enum nl80211_cqm_rssi_threshold_event ev, s32 level, gfp_t g) { (void)vif; (void)ev; (void)level; (void)g; }
void ieee80211_scan_completed(struct ieee80211_hw *hw, struct cfg80211_scan_info *info) { (void)hw; (void)info; }
void ieee80211_restart_hw(struct ieee80211_hw *hw) { (void)hw; wifi_log("el controlador pide reiniciar el chip\n"); wifi_lost = 2; }
struct sk_buff *ieee80211_beacon_get_tim(struct ieee80211_hw *hw, struct ieee80211_vif *vif, u16 *off, u16 *len, unsigned link) { (void)hw; (void)vif; (void)off; (void)len; (void)link; return NULL; }
struct sk_buff *ieee80211_proberesp_get(struct ieee80211_hw *hw, struct ieee80211_vif *vif) { (void)hw; (void)vif; return NULL; }
static struct sk_buff *mgmt_frame(u16 fc, const u8 *a1, const u8 *a2, const u8 *a3, u32 room) {
	struct sk_buff *s = alloc_skb(24 + room + 64, 0); if (!s) return NULL;
	skb_reserve(s, 64); struct ieee80211_hdr_3addr *h = skb_put_zero(s, 24);
	h->frame_control = fc; memcpy(h->addr1, a1, 6); memcpy(h->addr2, a2, 6); memcpy(h->addr3, a3, 6); return s;
}
struct sk_buff *ieee80211_pspoll_get(struct ieee80211_hw *hw, struct ieee80211_vif *vif) {
	(void)hw; struct sk_buff *s = alloc_skb(16, 0); if (!s) return NULL; u8 *p = skb_put_zero(s, 16);
	p[0] = 0xa4; p[1] = 0x10; p[2] = (u8)vif->cfg.aid; p[3] = (u8)((vif->cfg.aid >> 8) | 0xc0); memcpy(p + 4, wifi_bssid, 6); memcpy(p + 10, vif->addr, 6); return s;
}
struct sk_buff *ieee80211_nullfunc_get(struct ieee80211_hw *hw, struct ieee80211_vif *vif, int link, bool qos) {
	(void)hw; (void)link; struct sk_buff *s = mgmt_frame(IEEE80211_FTYPE_DATA | (qos ? IEEE80211_STYPE_QOS_NULLFUNC : IEEE80211_STYPE_NULLFUNC) | IEEE80211_FCTL_TODS, wifi_bssid, vif->addr, wifi_bssid, 2);
	if (s && qos) skb_put_zero(s, 2);
	return s;
}
struct sk_buff *ieee80211_probereq_get(struct ieee80211_hw *hw, const u8 *src, const u8 *ssid, size_t ssid_len, size_t tailroom) {
	(void)hw; static const u8 bc[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
	struct sk_buff *s = mgmt_frame(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_REQ, bc, src, bc, (u32)(2 + ssid_len + tailroom)); if (!s) return NULL;
	u8 *p = skb_put(s, 2 + (u32)ssid_len); p[0] = 0; p[1] = (u8)ssid_len; if (ssid_len) memcpy(p + 2, ssid, ssid_len); return s;
}
struct sk_buff *ieee80211_tx_dequeue(struct ieee80211_hw *hw, struct ieee80211_txq *txq) { (void)hw; (void)txq; return NULL; }
void ieee80211_txq_get_depth(struct ieee80211_txq *txq, unsigned long *f, unsigned long *b) { (void)txq; if (f) *f = 0; if (b) *b = 0; }
int ieee80211_start_tx_ba_session(struct ieee80211_sta *sta, u16 tid, u16 timeout) { (void)sta; (void)tid; (void)timeout; return -EINVAL; }
void ieee80211_stop_tx_ba_cb_irqsafe(struct ieee80211_vif *vif, const u8 *ra, u16 tid) { (void)vif; (void)ra; (void)tid; }
void ieee80211_request_smps(struct ieee80211_vif *vif, unsigned link, enum ieee80211_smps_mode m) { (void)vif; (void)link; (void)m; }
void ieee80211_iter_keys(struct ieee80211_hw *hw, struct ieee80211_vif *vif, void (*it)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_sta *, struct ieee80211_key_conf *, void *), void *data) { (void)hw; (void)vif; (void)it; (void)data; }
int ieee80211_channel_to_frequency(int ch, enum nl80211_band band) {
	if (band == NL80211_BAND_2GHZ) return ch == 14 ? 2484 : 2407 + ch * 5;
	if (band == NL80211_BAND_5GHZ) return 5000 + ch * 5;
	return 0;
}
int ieee80211_frequency_to_channel(int f) { if (f == 2484) return 14; if (f < 2484) return (f - 2407) / 5; return (f - 5000) / 5; }
int cfg80211_get_ies_channel_number(const u8 *ie, size_t len, enum nl80211_band band) {
	(void)band; int ht = -1;
	for (size_t i = 0; i + 2 <= len && i + 2 + ie[i + 1] <= len; i += 2 + ie[i + 1]) {
		if (ie[i] == 3 && ie[i + 1] == 1) return ie[i + 2];
		if (ie[i] == 61 && ie[i + 1] >= 1) ht = ie[i + 2];
	}
	return ht;
}
u32 cfg80211_calculate_bitrate(struct rate_info *r) { return r->legacy; }
void eth_random_addr(u8 *a) { u64 t = rdtsc(); for (int i = 0; i < 6; i++) a[i] = (u8)(t >> (i * 8)); a[0] = (a[0] & 0xfe) | 2; }
