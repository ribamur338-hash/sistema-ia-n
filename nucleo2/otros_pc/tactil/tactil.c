/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* TACTIL.MOD (2026-12-22): the laptop's touchpad, ELAN07B9 (04F3:3276), HID over I2C behind the AMD controller
 * AMDI0010 at FEDC5000. Only in the image for other PCs, and only if the firmware's tables name that touchpad.
 * It moves the same "raton" as USB.MOD: both can be used at once.
 *   one finger moves; a tap is a click; tap and touch again moving drags; two fingers scroll, two-finger tap or
 *   pressing with two fingers is the right button; the pad's own button is the left one.
 *   tactil        says how it is        tactil auto   run by USB.MOD, without a word
 * The pad pulls GPIO pin 8 low while it has a report: the bus is only used then. */
#include "../../include/kapi.h"
#include "../../include/raton.h"
__attribute__((used)) const char mod_ayuda[] = "tactil  Estado del panel t\240ctil del port\240til";
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
typedef unsigned short u16;
static const struct Kapi *K;
static volatile struct Raton *M;
static u64 IC, AO, GP; static int SW, SH;
static struct { u32 magic, state, err, reports, errors, last_err; u8 last[31]; } T;
#define R(o) (*(volatile u32 *)(IC + (o)))
#define ADDR 0x15
#define PEND() (!(*(volatile u32 *)(GP + 8 * 4) & 0x10000))
static u32 rd32(u64 p) { u32 v; memcpy(&v, (void *)p, 4); return v; }
static int is(u64 p, const char *t, u32 n) { for (u32 i = 0; i < n; i++) if (*(volatile u8 *)(p + i) != (u8)t[i]) return 0; return 1; }
/* Does the firmware's DSDT name this touchpad? */
static int named(void) {
	u64 r = 0; for (u64 a = 0x80000; a < 0xA0000 && !r; a += 16) if (is(a, "RSD PTR ", 8)) r = a;
	for (u64 a = 0xE0000; a < 0x100000 && !r; a += 16) if (is(a, "RSD PTR ", 8)) r = a;
	if (!r) return 0;
	u64 t = rd32(r + 16), d = 0; if (!t || !is(t, "RSDT", 4)) return 0;
	u32 n = rd32(t + 4); if (n > 65536) return 0;
	for (u32 i = 36; i + 4 <= n; i += 4) { u64 x = rd32(t + i); if (x && is(x, "FACP", 4)) { d = rd32(x + 40); break; } }
	if (!d || !is(d, "DSDT", 4)) return 0;
	n = rd32(d + 4); if (n < 40 || n > 0x1000000) return 0;
	for (u64 a = d + 36; a + 8 <= d + n; a++) if (*(u8 *)a == 'E' && is(a, "ELAN07B9", 8)) return 1;
	return 0;
}
static int off(void) { R(0x6c) = 0; u64 t = K->ticks(); while (R(0x9c) & 1) if (K->ticks() - t > 50) return -1; return 0; }
/* Writes nw bytes, then reads nr: 0, or the reason it failed. */
static u32 xfer(const u8 *w, u32 nw, u8 *r, u32 nr) {
	if (off()) return 0xE0000001;
	R(0) = 0x65; R(4) = ADDR; R(0x30) = 0; (void)R(0x40); R(0x6c) = 1;
	u32 sent = 0, asked = 0, got = 0; u64 t = K->ticks();
	while (sent < nw || got < nr || !(R(0x70) & 4) || (R(0x70) & 0x20)) {
		if (R(0x34) & 0x40) { u32 a = R(0x80); (void)R(0x54); off(); return a ? a : 0xE0000002; }
		if (K->ticks() - t > 100) { off(); return 0xE0000003; }
		if (sent < nw) { if (R(0x70) & 2) { R(0x10) = w[sent] | (sent + 1 == nw && !nr ? 0x200u : 0); sent++; } }
		else if (asked < nr && asked - got < 8 && (R(0x70) & 2)) { R(0x10) = 0x100u | (!asked && nw ? 0x400u : 0) | (asked + 1 == nr ? 0x200u : 0); asked++; }
		while (R(0x70) & 8) { u8 b = (u8)R(0x10); if (got < nr) r[got] = b; got++; }
	}
	off(); return 0;
}
static int setup(void) {
	u8 h[30], b[31]; u32 e;
	if (R(0xfc) != 0x44570140) {   /* the controller asleep: on, as Linux and coreboot do */
		volatile u8 *a = (volatile u8 *)(AO + 0xE50); a[0] = (u8)((a[0] & ~3) | 8);
		u64 t = K->ticks(); while ((a[1] & 7) != 7 && K->ticks() - t < 100) K->ceder();
	}
	if (R(0xfc) != 0x44570140) { T.err = 1; return 0; }
	off(); if (R(0x1c) < 40 || R(0x20) < 40) { R(0x1c) = 0x87; R(0x20) = 0xf0; R(0x7c) = 0x48; }   /* what the firmware left here */
	static const u8 desc[] = {1, 0}, power[] = {5, 0, 0, 8}, reset[] = {5, 0, 0, 1},
		mode[] = {5, 0, 0x33, 3, 6, 0, 5, 0, 3, 3, 0}, sw[] = {5, 0, 0x35, 3, 6, 0, 5, 0, 5, 3, 0};
	e = xfer(desc, 2, h, 30); if (e) { T.last_err = e; T.err = 2; return 0; }
	if (h[0] != 30 || h[4] != 0xA7 || h[5] != 2 || h[8] != 3 || h[10] != 31 || h[16] != 5 || h[18] != 6 || h[20] != 0xf3 || h[21] != 4) { T.err = 3; return 0; }
	if ((e = xfer(power, 4, 0, 0))) { T.last_err = e; T.err = 4; return 0; }
	K->dormir(60);
	if ((e = xfer(reset, 4, 0, 0))) { T.last_err = e; T.err = 5; return 0; }
	u64 t = K->ticks(); while (!PEND() && K->ticks() - t < 1000) K->dormir(5);
	if (PEND()) xfer(0, 0, b, 31);
	K->dormir(20);
	if ((e = xfer(mode, 11, 0, 0)) || (e = xfer(sw, 11, 0, 0))) { T.last_err = e; T.err = 6; return 0; }
	T.err = 0; return 1;
}
/* ---- fingers to mouse ---- */
static int abs_(int v) { return v < 0 ? -v : v; }
static struct { int n, max, id, x, y, moved, sy, fx, fy, held, hold; u64 begin, tap_end, release; } G;
static void put(int dx, int dy, int wheel, u32 set, u32 clear) {
	int x = M->x + dx, y = M->y + dy; if (x < 0) x = 0; if (y < 0) y = 0; if (x >= SW) x = SW - 1; if (y >= SH) y = SH - 1;
	M->x = x; M->y = y; M->buttons = (M->buttons & ~clear) | set; M->pad += (u32)wheel; M->ready = 1; M->packets++;
}
static void report(const u8 *b) {
	u64 now = K->ticks(); const u8 *p = b + 3; int press = p[0] & 1, n = 0, pick = -1, sum = 0;
	static struct { int id, x, y; } f[5];
	for (int i = 0; i < 5; i++) { const u8 *q = p + 3 + 5 * i; if ((q[0] & 3) != 3) continue;   /* a finger, not a palm */
		f[n].id = q[0] >> 4; f[n].x = q[1] | q[2] << 8; f[n].y = q[3] | q[4] << 8; if (f[n].id == G.id) pick = n; sum += f[n].y; n++; }
	if (press && !G.held) { G.held = n >= 2 ? 2 : 1; put(0, 0, 0, (u32)G.held, 0); G.moved = 9999; }
	if (!press && G.held) { put(0, 0, 0, 0, (u32)G.held); G.held = 0; }
	if (n && !G.n) { G.begin = now; G.max = 0; G.moved = G.held ? 9999 : 0; G.hold = now - G.tap_end < 250 ? 1 : 0; }   /* 1: it may be a drag */
	if (n > G.max) G.max = n;
	if (n != G.n || pick < 0) {                       /* a finger more or less: nothing moves, new references */
		if (n) { G.id = f[0].id; G.x = f[0].x; G.y = f[0].y; G.sy = sum / n; }
	} else if (n) {
		int dx = f[pick].x - G.x, dy = f[pick].y - G.y; G.x = f[pick].x; G.y = f[pick].y; G.moved += abs_(dx) + abs_(dy);
		if (n == 1 || G.held) {
			if (G.hold == 1 && G.moved > 40) { G.hold = 2; G.release = 0; put(0, 0, 0, 1, 0); }
			if (G.moved > 25) { int s = abs_(dx) + abs_(dy), k = 110 + (s > 90 ? 90 : s) * 3;   /* 0,43 to 1,48 points per unit, by speed */
				G.fx += dx * k; G.fy += dy * k; int mx = G.fx / 256, my = G.fy / 256; G.fx -= mx * 256; G.fy -= my * 256; if (mx || my) put(mx, my, 0, 0, 0); }
		} else if (n == 2) { int a = sum / n - G.sy, c = a / 110; if (c) { G.sy += c * 110; put(0, 0, c, 0, 0); } }
	}
	if (!n && G.n) {
		if (G.hold == 2) put(0, 0, 0, 0, 1);
		else if (G.moved < 60 && now - G.begin < 250 && G.max <= 2) { u32 k = G.max == 2 ? 2 : 1; put(0, 0, 0, k, 0); G.release = now + 50; if (k == 1) G.tap_end = now; }
		G.hold = 0; G.id = -1;
	}
	G.n = n;
}
static void task(void *a) {
	(void)a;
	while (!(M = (volatile struct Raton *)K->find("raton"))) K->dormir(100);
	for (;;) {
		for (int i = 0; !setup(); i++) { T.state = 2; if (i == 5) return; K->dormir(1000); }
		T.state = 3; u32 bad = 0; memset(&G, 0, sizeof G); G.id = -1;
		while (bad < 20) {
			u32 k = 0; while (PEND() && k++ < 4) {
				u8 b[31]; u32 e = xfer(0, 0, b, 31);
				if (e) { T.errors++; T.last_err = e; bad++; break; }
				bad = 0; if (b[0] == 31 && !b[1] && b[2] == 0x54) { T.reports++; memcpy(T.last, b, 31); report(b); }
			}
			if (G.release && K->ticks() >= G.release) { G.release = 0; if (!G.held) put(0, 0, 0, 0, 3); }
			if (!M->ready) M->ready = 1;   /* the USB mouse was taken away */
			K->dormir(G.n || G.release ? 5 : 10);
		}
		T.state = 1; K->dormir(500);
	}
}
u64 mod_main(const struct Kapi *k, const char *args) {
	K = k; int quiet = args && args[0] == 'a' && args[1] == 'u';
	u8 *t = (void *)k->find("tactil");
	if (t) { if (quiet) return 0; memcpy(&T, t, sizeof T); }
	else {
		if (!KAPI_HAS(k, mapear) || !named()) { if (!quiet) k->print("Este PC no tiene el panel t\240ctil ELAN07B9.\n"); return 1; }
		const struct BootInfo *b = k->boot_info(); SW = (int)b->width; SH = (int)b->height;
		IC = k->mapear(0xFEDC5000, 4096); AO = k->mapear(0xFED81000, 4096); GP = AO + 0x500;
		if (!IC || !AO) { if (!quiet) k->print("Panel t\240ctil: no se llega a sus registros\n"); return 1; }
		T.magic = 0x54434154; T.state = 1;
		if (k->tarea(task, 0, 16) < 0) { if (!quiet) k->print("Panel t\240ctil: no hay sitio para otra tarea\n"); return 1; }
		k->publish("tactil", (u64)&T); k->keep(); if (quiet) return 0;
	}
	k->print(T.state == 3 ? "Panel t\240ctil: funcionando. Informes " : T.state == 2 ? "Panel t\240ctil: no arranca. Informes " : "Panel t\240ctil: arrancando. Informes ");
	k->print_dec(T.reports); k->print(", fallos "); k->print_dec(T.errors); k->print(", paso "); k->print_dec(T.err); k->print(", motivo "); k->print_hex(T.last_err); k->print("\n");
	for (u32 i = 0; i < 13; i++) { k->print_dec(T.last[i]); k->print(" "); } k->print("\n");
	return 0;
}
