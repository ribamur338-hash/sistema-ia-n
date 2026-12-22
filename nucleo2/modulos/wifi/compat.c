/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: Linux's services for rtw88, done on Sistema IA Ñ (memory, time, log, works, firmware, USB, the parts of
 * mac80211 the driver calls). One task (wifi.c's) drives the chip; the clock only counts jiffies. */
#include "main.h"
#include "usb.h"
#include "wifi.h"
#include "../../include/kapi.h"
#include "../../include/usbvendor.h"

const struct Kapi *K;
struct UsbVendor *UV;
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
static u64 wcli(void) { u64 f; __asm__ volatile("pushfq; pop %0; cli" : "=r"(f) :: "memory"); return f; }
static void wsti(u64 f) { if (f & 0x200) __asm__ volatile("sti" ::: "memory"); }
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
unsigned long wifi_wait_completion(struct completion *c, unsigned long ms) {
	u64 end = wifi_ms() + ms;
	while (!c->done) { if (wifi_ms() >= end) return 0; wifi_pump(); wifi_sleep_ms(1); }
	return end > wifi_ms() ? end - wifi_ms() + 1 : 1;
}

/* ---- firmware: from the module pack (entry RTW8821C_FW), as Realtek gives it in linux-firmware ---- */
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

/* ---- Linux's USB over "usb.vendor" ---- */
static struct urb *rx_urbs;   /* submitted, waiting for data, in order */
static const u8 *rx_held; static u32 rx_held_len; static int rx_holding;
int usb_control_msg(struct usb_device *d, unsigned pipe, u8 request, u8 reqtype, u16 value, u16 index, void *data, u16 size, int timeout) {
	(void)d; (void)pipe; (void)timeout;
	if (!UV || !UV->presente) return -ENODEV;
	return UV->ctrl(reqtype, request, value, index, data, size) ? size : -EIO;
}
struct urb *usb_alloc_urb(int iso, gfp_t g) { (void)iso; (void)g; return wifi_malloc(sizeof(struct urb)); }
void usb_free_urb(struct urb *u) { if (u && !u->queued) wifi_free(u); }
void usb_kill_urb(struct urb *u) {
	for (struct urb **p = &rx_urbs; *p; p = &(*p)->next_rx) if (*p == u) { *p = u->next_rx; u->queued = 0; u->status = -ENOENT; return; }
}
int usb_reset_device(struct usb_device *d) { (void)d; return 0; }
/* The USB counters and the chip's state, for the log (2026-11-24: on the HP the chip took no H2C and its bulk OUT
 * transfers never ended): MCU firmware control, H2C boxes, CR (DMA and MAC on), power state, TX DMA. */
void wifi_dump(const char *why) {
	static const u32 regs[] = {0x0002, 0x0004, 0x0080, 0x0100, 0x01cc, 0x0210, 0x0284, 0x1130};
	char b[200]; u32 n = (u32)snprintf(b, sizeof b, "%s: usb tx %u rx %u errores %u/%u codigo %x libres %u;", why, (u32)UV->tx, (u32)UV->rx, (u32)UV->tx_errors, (u32)UV->rx_errors, UV->error, UV->tx_libres);
	for (u32 i = 0; i < sizeof regs / sizeof *regs && n < sizeof b - 16; i++) {
		u32 v = 0xdeadbeef; UV->ctrl(0xc0, 0x05, regs[i], 0, &v, 4);
		n += (u32)snprintf(b + n, sizeof b - n, " %x=%08x", regs[i], v);
	}
	wifi_log("%s\n", b);
}
int usb_submit_urb(struct urb *u, gfp_t g) {
	(void)g;
	if (!UV || !UV->presente) return -ENODEV;
	if (u->pipe & 0x80) {   /* bulk in: waits for data from the device (wifi_pump) */
		u->next_rx = NULL; u->queued = 1; struct urb **p = &rx_urbs; while (*p) p = &(*p)->next_rx; *p = u; return 0;
	}
	u32 ep = u->pipe & 15, pipe = 0;
	while (pipe < UV->nout && (UV->out_ep[pipe] & 15) != ep) pipe++;
	if (pipe == UV->nout) return -EINVAL;
	int ok = 0;
	for (u32 i = 0; i < 400 && !(ok = UV->enviar(pipe, u->transfer_buffer, u->transfer_buffer_length)); i++) wifi_sleep_ms(1);
	if (!ok) { static u32 dumps; wifi_log("USB: envio rechazado (%u bytes, tubo %u, libres %u)\n", u->transfer_buffer_length, pipe, UV->tx_libres); if (dumps < 3) { dumps++; wifi_dump("rechazo"); } return -EIO; }
	/* The transfer is queued in USB.MOD; it is given as done now, as rtw88's completion only frees and counts. */
	u->status = 0; u->actual_length = u->transfer_buffer_length;
	if (u->complete) u->complete(u);
	return 0;
}
/* Data the device sent, to the URBs rtw88 submitted; then its works (receive, C2H, timers). */
void wifi_pump(void) {
	if (UV && UV->presente) for (u32 n = 0; n < 16; n++) {
		if (!rx_holding) { if (!UV->recibir(&rx_held, &rx_held_len)) break; rx_holding = 1; }
		struct urb *u = rx_urbs; if (!u) break;
		rx_urbs = u->next_rx; u->queued = 0;
		u32 n2 = rx_held_len < u->transfer_buffer_length ? rx_held_len : u->transfer_buffer_length;
		memcpy(u->transfer_buffer, rx_held, n2); u->actual_length = n2; u->status = 0;
		rx_holding = 0; UV->devolver();
		if (u->complete) u->complete(u);
	}
	wifi_run_works();
}

/* ---- mac80211, for one interface and one station (wifi.c fills them) ---- */
struct ieee80211_hw *ieee80211_alloc_hw(size_t priv, const struct ieee80211_ops *ops) {
	(void)ops; u8 *p = wifi_malloc(sizeof(struct ieee80211_hw) + sizeof(struct wiphy) + 64 + priv); if (!p) return NULL;
	struct ieee80211_hw *hw = (struct ieee80211_hw *)p; hw->wiphy = (struct wiphy *)(p + sizeof *hw); hw->wiphy->priv = hw;
	hw->priv = (void *)(((u64)(hw->wiphy + 1) + 63) & ~63ull); hw->wiphy->rts_threshold = U32_MAX; return hw;
}
void ieee80211_free_hw(struct ieee80211_hw *hw) { wifi_free(hw); }
int ieee80211_register_hw(struct ieee80211_hw *hw) { (void)hw; return 0; }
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
