/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* REMOTO.MOD: the HP used from the Lenovo (user, 2026-11-28: "una herramienta para que yo use el HP en remoto",
 * from another room). The HP calls the viewer (nucleo2/remoto/visor.py on the Lenovo, port 5901), as the service
 * does, since RED.MOD only calls out; it sends what changed on its screen and takes the viewer's keys and mouse
 * as if they came from USB.MOD: keys as PS/2 set-1 bytes to the kernel (key_scan) and to the "teclas.scan" and
 * "teclas" rings, the mouse into "raton". It stays in memory with a task of its own; the screen goes on working
 * here as always.
 * Screen: tiles of 32x32; a tile is sent when its pixels changed, in RGB565, as one colour, runs or raw.
 * Messages HP -> viewer: "SAIR" w16 h16 once; 'T' x16 y16 w8 h8 enc8 len16 data; 'F' after each pass.
 * Viewer -> HP: 'K' code8 (a set-1 byte, E0 as its own byte); 'M' x16 y16 buttons8 wheel8; 'R' all again.
 * Console: remoto [IP] | remoto parar. Nothing in the kernel. */
#include "../../include/kapi.h"
#include "../../include/red.h"
#include "../../include/raton.h"
#include "../../include/teclas.h"
__attribute__((used)) const char mod_ayuda[] = "remoto [IP] | remoto parar  Pantalla remota: el HP manejado desde el visor del Lenovo (puerto 5901)";
typedef unsigned short u16;
void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

#define REMOTO_MAGIC 0x4f4d4552u /* "REMO" */
#define PORT 5901u
#define TS 32u
#define OBUF 65536u
struct Remoto { u32 magic, estado, parar, puerto; char equipo[20]; u64 enviados, teclas, frames; int (*empezar)(void); };
static struct Remoto RM;
static const struct Kapi *K;
static struct Red *R;
static volatile u32 *FB; static u32 W, H, STRIDE, TX, TY;
static u32 *hashes; static u8 *obuf; static u32 olen; static int sock = -1;
static volatile struct Teclas *S, *T; static volatile struct Raton *M;
static u8 inb[512]; static u32 ilen; static u32 force;

static u64 lock(void) { u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory"); return f; }
static void unlock(u64 f) { __asm__ volatile("pushq %0;popfq" :: "r"(f) : "memory", "cc"); }
static void put16(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); }
static u32 get16(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8; }

/* ---- Keys and mouse from the viewer ---- */
static u32 e0;
static void key(u8 code) {
	if (!S) S = (volatile struct Teclas *)K->find("teclas.scan");
	if (!T) T = (volatile struct Teclas *)K->find("teclas");
	u64 f = lock();
	K->key_scan(code);
	if (S) { S->ring[S->head & 63] = code; S->head = (S->head + 1) & 63; }
	if (code == 0xe0) { e0 = 1; unlock(f); return; }
	if (T && !(code & 0x80)) {   /* F1-F12 and the arrows, as USB.MOD's tspecial */
		u8 t = 0;
		if (!e0 && code >= 0x3b && code <= 0x44) t = (u8)(TK_F1 + code - 0x3b);
		else if (!e0 && code == 0x57) t = TK_F11; else if (!e0 && code == 0x58) t = TK_F12;
		else if (e0 && code == 0x4d) t = TK_RIGHT; else if (e0 && code == 0x4b) t = TK_LEFT;
		else if (e0 && code == 0x50) t = TK_DOWN; else if (e0 && code == 0x48) t = TK_UP;
		if (t) { T->ring[T->head & 63] = t; T->head++; }
	}
	e0 = 0; unlock(f);
	RM.teclas++;
}
static void mouse(int x, int y, u32 b, int wheel) {
	if (!M) M = (volatile struct Raton *)K->find("raton");
	if (!M) return;
	if (x < 0) x = 0; if (y < 0) y = 0; if ((u32)x >= W) x = (int)W - 1; if ((u32)y >= H) y = (int)H - 1;
	u64 f = lock(); M->x = x; M->y = y; M->buttons = b & 7; M->pad += (u32)wheel; M->ready = 1; M->packets++; unlock(f);
}
/* What the viewer asks for (2026-11-28, user: "despacio, con imagen imperfecta, y demasiado grande"): the screen
 * whole or at half size (each point the mean of 2x2), and 16-bit colour or full 24-bit. */
static u32 DIV = 1, DEEP = 1, OW, OH, resized;
static void set_mode(u32 d, u32 q) { DIV = d == 2 ? 2 : 1; DEEP = q ? 1 : 0; OW = W / DIV; OH = H / DIV; TX = (OW + TS - 1) / TS; TY = (OH + TS - 1) / TS; force = 1; resized = 1; }
/* Whatever came from the viewer; 0 when the link closed. */
static int input(void) {
	for (;;) {
		int n = R->recibir(sock, inb + ilen, sizeof inb - ilen);
		if (n < 0) return 0;
		if (!n) break;
		ilen += (u32)n;
		u32 at = 0;
		for (;;) {
			if (at >= ilen) break;
			u8 t = inb[at];
			if (t == 'K') { if (ilen - at < 2) break; key(inb[at + 1]); at += 2; }
			else if (t == 'M') { if (ilen - at < 7) break; mouse((int)get16(inb + at + 1), (int)get16(inb + at + 3), inb[at + 5], (int)(signed char)inb[at + 6]); at += 7; }
			else if (t == 'R') { force = 1; at++; }
			else if (t == 'S') { if (ilen - at < 3) break; set_mode(inb[at + 1], inb[at + 2]); at += 3; }
			else at++;   /* unknown: skipped */
		}
		for (u32 i = at; i < ilen; i++) inb[i - at] = inb[i];
		ilen -= at;
	}
	return 1;
}
/* ---- Sending ---- */
static int flush(void) {
	u32 sent = 0;
	while (sent < olen) {
		int n = R->enviar(sock, obuf + sent, olen - sent);
		if (n < 0) return 0;
		sent += (u32)n;
		if (!n) { if (!input() || RM.parar) return 0; K->dormir(2); }
	}
	RM.enviados += olen; olen = 0; return 1;
}
static int room(u32 n) { return olen + n <= OBUF || flush(); }
static u16 px565(u32 c) { return (u16)(((c >> 8) & 0xf800) | ((c >> 5) & 0x07e0) | ((c >> 3) & 0x001f)); }
/* One tile of the picture sent (OW x OH): enc 0 raw 565, 1 one 565 colour, 2 runs of 565 (count-1, colour),
 * 3 raw 24-bit (R G B), 4 runs of 24-bit (count-1, R G B), 5 one 24-bit colour. */
static int tile(u32 tx, u32 ty) {
	static u32 c[TS * TS]; static u8 rle[TS * TS * 4];
	u32 x0 = tx * TS, y0 = ty * TS, w = OW - x0 < TS ? OW - x0 : TS, h = OH - y0 < TS ? OH - y0 : TS, n = 0, hsh = 2166136261u;
	for (u32 y = 0; y < h; y++) {
		const volatile u32 *row = FB + (u64)((y0 + y) * DIV) * STRIDE + x0 * DIV;
		if (DIV == 1) for (u32 x = 0; x < w; x++) { u32 v = row[x] & 0xffffff; hsh = (hsh ^ v) * 16777619u; c[n++] = v; }
		else { const volatile u32 *next = row + STRIDE;
			for (u32 x = 0; x < w; x++) { u32 a = row[2 * x], b = row[2 * x + 1], d = next[2 * x], e = next[2 * x + 1];
				u32 r = (((a >> 16) & 255) + ((b >> 16) & 255) + ((d >> 16) & 255) + ((e >> 16) & 255) + 2) >> 2;
				u32 g = (((a >> 8) & 255) + ((b >> 8) & 255) + ((d >> 8) & 255) + ((e >> 8) & 255) + 2) >> 2;
				u32 bl = ((a & 255) + (b & 255) + (d & 255) + (e & 255) + 2) >> 2, v = r << 16 | g << 8 | bl;
				hsh = (hsh ^ v) * 16777619u; c[n++] = v; } }
	}
	if (!DEEP) for (u32 i = 0; i < n; i++) c[i] = px565(c[i]);
	u32 *old = &hashes[ty * TX + tx];
	if (!force && *old == hsh) return 1;
	*old = hsh;
	/* Runs only while they save room; a tile whose runs did not end is sent raw (2026-11-28: a cut run list was
	 * sent as complete and the viewer's picture slid out of place on Inicio). */
	u32 ps = DEEP ? 3 : 2, rl = 0, i = 0;
	while (i < n && rl + 1 + ps <= n * ps) { u32 j = i + 1; while (j < n && c[j] == c[i] && j - i < 256) j++;
		rle[rl] = (u8)(j - i - 1); rle[rl + 1] = (u8)c[i]; rle[rl + 2] = (u8)(c[i] >> 8); if (DEEP) { rle[rl + 1] = (u8)(c[i] >> 16); rle[rl + 2] = (u8)(c[i] >> 8); rle[rl + 3] = (u8)c[i]; }
		rl += 1 + ps; i = j; }
	u32 kind = i < n ? 0 : rl == 1 + ps ? 1 : rl < n * ps ? 2 : 0, enc = kind + (DEEP ? (kind == 0 ? 3 : kind == 1 ? 5 : 4) - kind : 0);
	u32 len = kind == 1 ? ps : kind == 2 ? rl : n * ps;
	if (!room(10 + len)) return 0;
	u8 *o = obuf + olen; o[0] = 'T'; put16(o + 1, x0); put16(o + 3, y0); o[5] = (u8)w; o[6] = (u8)h; o[7] = (u8)enc; put16(o + 8, len); o += 10;
	if (kind == 2) memcpy(o, rle, rl);
	else { u32 m = kind == 1 ? 1 : n; for (u32 k = 0; k < m; k++) { if (DEEP) { o[k * 3] = (u8)(c[k] >> 16); o[k * 3 + 1] = (u8)(c[k] >> 8); o[k * 3 + 2] = (u8)c[k]; } else put16(o + k * 2, c[k]); } }
	olen += 10 + len;
	return 1;
}
static int frame(void) {
	for (u32 ty = 0; ty < TY; ty++) {
		/* A new size: the viewer is told ('Z' w16 h16) and the pass starts again at that size. */
		if (resized) { resized = 0; if (!room(5)) return 0; u8 *o = obuf + olen; o[0] = 'Z'; put16(o + 1, OW); put16(o + 3, OH); olen += 5; ty = 0; }
		for (u32 tx = 0; tx < TX; tx++) if (!tile(tx, ty)) return 0;
		if (!input() || RM.parar) return 0;
		if (resized) ty = (u32)-1;   /* asked for during this row: from the top */
	}
	force = 0;
	if (!room(1)) return 0;
	obuf[olen++] = 'F';
	if (!flush()) return 0;
	RM.frames++;
	return 1;
}
static void remote_task(void *arg) {
	(void)arg;
	while (!RM.parar) {
		RM.estado = 1;
		sock = R->conectar(RM.equipo, RM.puerto);
		if (sock < 0) { for (u32 i = 0; i < 50 && !RM.parar; i++) K->dormir(100); continue; }
		RM.estado = 2; olen = 0; ilen = 0; e0 = 0; set_mode(1, 1);
		u8 *o = obuf; o[0] = 'S'; o[1] = 'A'; o[2] = 'I'; o[3] = 'R'; put16(o + 4, W); put16(o + 6, H); olen = 8;
		if (flush()) while (!RM.parar && frame()) { for (u32 i = 0; i < 8 && !RM.parar; i++) { if (!input()) break; K->dormir(15); } }
		R->cerrar(sock); sock = -1;
		for (u32 i = 0; i < 20 && !RM.parar; i++) K->dormir(100);
	}
	RM.estado = 0;
}
static int start(void) { RM.parar = 0; RM.estado = 1; if (K->tarea(remote_task, 0, 32) < 0) { RM.estado = 0; return 0; } return 1; }
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
u64 mod_main(const struct Kapi *k, const char *args) {
	const char *a = args ? args : ""; while (*a == ' ') a++;
	word(&a, "lama");
	struct Remoto *r = (struct Remoto *)k->find("remoto");
	if (r && r->magic == REMOTO_MAGIC) {
		if (word(&a, "parar")) { r->parar = 1; k->print("Remoto: se para\n"); return 0; }
		if (!r->estado) { if (r->empezar()) k->print("Remoto: en marcha otra vez\n"); else k->print("Remoto: no hay sitio para otra tarea\n"); }
		k->print(r->estado == 2 ? "Remoto: conectado con el visor de " : "Remoto: llamando al visor de ");
		k->print(r->equipo); k->print(" (puerto 5901). remoto parar lo apaga\n");
		return 0;
	}
	if (word(&a, "parar")) { k->print("Remoto: no estaba en marcha\n"); return 0; }
	K = k;
	if (!KAPI_HAS(k, tarea_fin)) { k->print("REMOTO necesita el nucleo con tareas\n"); return 1; }
	const struct BootInfo *b = k->boot_info();
	if (!b->framebuffer || b->bpp != 32) { k->print("REMOTO: sin pantalla grafica de 32 bits\n"); return 1; }
	FB = (volatile u32 *)b->framebuffer; W = b->width; H = b->height; STRIDE = b->pitch / 4; TX = (W + TS - 1) / TS; TY = (H + TS - 1) / TS;
	R = (struct Red *)k->find("red"); if (!R) { k->run("red", ""); R = (struct Red *)k->find("red"); }
	if (!R || R->magic != RED_MAGIC) { k->print("REMOTO: la red no esta lista\n"); return 1; }
	hashes = k->alloc(((u64)TX * TY * 4 + 4095) / 4096); obuf = k->alloc(OBUF / 4096 + 1);
	if (!hashes || !obuf) { k->print("REMOTO: sin memoria\n"); return 1; }
	const char *ip = *a ? a : "192.168.1.41"; u32 n = 0; while (ip[n] && ip[n] != ' ' && n < 19) { RM.equipo[n] = ip[n]; n++; } RM.equipo[n] = 0;
	RM.puerto = PORT; { const char *p = ip + n; while (*p == ' ') p++; u32 v = 0; while (*p >= '0' && *p <= '9') v = v * 10 + (u32)(*p++ - '0'); if (v && v < 65536) RM.puerto = v; }
	RM.magic = REMOTO_MAGIC; RM.empezar = start;
	if (!start()) { k->print("REMOTO: no hay sitio para otra tarea\n"); return 1; }
	k->publish("remoto", (u64)&RM); k->keep();
	k->print("Remoto: llamando al visor de "); k->print(RM.equipo); k->print(" (puerto 5901). remoto parar lo apaga\n");
	return 0;
}
