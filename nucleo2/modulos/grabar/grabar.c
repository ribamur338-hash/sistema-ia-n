/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* GRABAR.MOD: screen recording for development (user, 2026-11-10 and 2026-11-27: "para pasarte vídeos a ti sobre el
 * funcionamiento del HP con Sistema IA Ñ, verlo no es lo mismo"). Herramientas > Grabar pantalla opens its window
 * (ui.c); the console has "grabar [SEGUNDOS [FOTOS/S]] | grabar parar | grabar".
 * While it records, its own task keeps only the 64x64 squares of the screen that changed since the last picture
 * (cheap: the HP stays quick). All its memory is taken when it starts (2026-11-27: on the HP the recording
 * stopped when the AI started; the AI took the processor, now fixed in IA.MOD, and most of the memory). When it
 * ends, each picture becomes a JPEG (stb_image_write, jpeg.c) and goes straight to the disk, a piece at a time,
 * as an MJPEG AVI (VLC, Windows, Sistema IA Ñ's own player): Grabaciones/grab_AAMMDD_HHMMSS.avi. The video keeps real
 * time: a slot with no picture is an empty frame (the last picture again).
 * (FFmpeg with an encoder was 1.8 MB: it did not fit in the modules' pack.) */
#include "../../include/kapi.h"
#include "../../include/disco.h"
#include "grabar.h"

const char mod_ayuda[] = "grabar [SEGUNDOS [FOTOS/S]] | grabar parar  Graba la pantalla en Grabaciones/*.avi (Herramientas > Grabar pantalla)";
const struct Kapi *K;
int jpeg_rgb(const unsigned char *rgb, int w, int h, int quality, void (*out)(void *ctx, void *data, int n), void *ctx);

static struct Grab G;
static void put_err(const char *s) { u32 i = 0; while (s[i] && i < 95) { G.error[i] = s[i]; i++; } G.error[i] = 0; }
static u32 cat(char *o, u32 k, const char *s) { while (*s && k < 126) o[k++] = *s++; o[k] = 0; return k; }
static u32 num(char *o, u32 k, u32 v, u32 digits) { char t[12]; u32 n = 0; do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v || n < digits); while (n && k < 126) o[k++] = t[--n]; o[k] = 0; return k; }

/* ---- Memory, all of it taken at the start ---- */
#define T 64u
#define PIECE_BYTES (4u << 20)
#define MAX_PIECES 128u                         /* 512 MiB for the changed squares */
#define STAGE_BYTES (8u << 20)                  /* what goes to the disk next */
static u8 *pieces[MAX_PIECES]; static u32 npieces, pfill, piece_used;
static u32 *prev, *cur; static u8 *rgb, *stage; static u64 canvas_pages, rgb_pages;
static void mem_back(void) {
	for (u32 i = 0; i < npieces; i++) K->free(pieces[i], PIECE_BYTES / 4096);
	npieces = pfill = piece_used = 0;
	if (prev) K->free(prev, canvas_pages); if (cur) K->free(cur, canvas_pages);
	if (rgb) K->free(rgb, rgb_pages); if (stage) K->free(stage, STAGE_BYTES / 4096);
	prev = cur = 0; rgb = stage = 0;
}
struct Rec { u32 shot, tile; };                  /* then the square's pixels (T*T, cut at the edges) */
static int rec_add(u32 shot, u32 tile, const u32 *src, u32 stride, u32 w, u32 h) {
	u32 need = ((u32)sizeof(struct Rec) + w * h * 4 + 15) & ~15u;
	if (!pfill || piece_used + need > PIECE_BYTES) { if (pfill == npieces) return 0; pfill++; piece_used = 0; }
	u8 *at = pieces[pfill - 1] + piece_used; struct Rec *r = (struct Rec *)at; r->shot = shot; r->tile = tile;
	u32 *d = (u32 *)(at + sizeof(struct Rec));
	for (u32 y = 0; y < h; y++) for (u32 x = 0; x < w; x++) d[y * w + x] = src[(u64)y * stride + x];
	piece_used += need; return 1;
}

/* ---- The file on the disk: a free extent named at once with its full size, written in whole sectors, named
 * again at the end with the size it got ---- */
static struct Disco *D; static u64 f_lba, f_room, f_flushed; static u32 s_fill; static int f_fail;
static void flush(int all) {
	if (f_fail) return;
	u32 secs = all ? (s_fill + 511) / 512 : s_fill / 512;
	if (!secs) return;
	if (all) for (u32 i = s_fill; i < secs * 512; i++) stage[i] = 0;
	if (f_flushed + secs * 512ull > f_room || !D->escribir_lba(f_lba + f_flushed / 512, stage, secs)) { f_fail = 1; return; }
	f_flushed += secs * 512ull;
	u32 keep = all ? 0 : s_fill - secs * 512; for (u32 i = 0; i < keep; i++) stage[i] = stage[secs * 512 + i];
	s_fill = keep;
}
static u64 pos(void) { return f_flushed + s_fill; }
static void put(const void *data, u64 n) {
	const u8 *s = data;
	while (n && !f_fail) { u64 k = STAGE_BYTES - s_fill; if (k > n) k = n; for (u64 i = 0; i < k; i++) stage[s_fill + i] = s[i]; s_fill += (u32)k; s += k; n -= k; if (s_fill == STAGE_BYTES) flush(0); }
}
static void put32(u32 v) { u8 b[4] = {(u8)v, (u8)(v >> 8), (u8)(v >> 16), (u8)(v >> 24)}; put(b, 4); }
static void jpeg_out(void *ctx, void *data, int n) { (void)ctx; put(data, (u64)n); }
/* The first 1024 bytes: RIFF, hdrl, JUNK up to 1012, then LIST movi (its size at 1016). */
static void avi_head(u8 *h, u32 W, u32 H, u32 fps, u32 frames, u64 total, u64 movi_bytes) {
	for (u32 i = 0; i < 1024; i++) h[i] = 0;
	u32 o = 0;
#define S4(s) do { h[o] = (s)[0]; h[o + 1] = (s)[1]; h[o + 2] = (s)[2]; h[o + 3] = (s)[3]; o += 4; } while (0)
#define D4(v) do { u32 v_ = (v); h[o] = (u8)v_; h[o + 1] = (u8)(v_ >> 8); h[o + 2] = (u8)(v_ >> 16); h[o + 3] = (u8)(v_ >> 24); o += 4; } while (0)
#define D2(v) do { u32 v_ = (v); h[o] = (u8)v_; h[o + 1] = (u8)(v_ >> 8); o += 2; } while (0)
	S4("RIFF"); D4((u32)(total - 8)); S4("AVI ");
	S4("LIST"); D4(4 + 64 + 12 + 64 + 48); S4("hdrl");
	S4("avih"); D4(56); D4(1000000 / fps); D4(0); D4(0); D4(0x10); D4(frames); D4(0); D4(1); D4(W * H * 3); D4(W); D4(H); D4(0); D4(0); D4(0); D4(0);
	S4("LIST"); D4(4 + 64 + 48); S4("strl");
	S4("strh"); D4(56); S4("vids"); S4("MJPG"); D4(0); D2(0); D2(0); D4(0); D4(1); D4(fps); D4(0); D4(frames); D4(W * H * 3); D4(0xffffffffu); D4(0); D2(0); D2(0); D2(W); D2(H);
	S4("strf"); D4(40); D4(40); D4(W); D4(H); D2(1); D2(24); S4("MJPG"); D4(W * H * 3); D4(0); D4(0); D4(0); D4(0);
	S4("JUNK"); D4(1012 - o - 4); o = 1012;
	S4("LIST"); D4((u32)movi_bytes); S4("movi");
}

/* ---- The log, Grabaciones/grabar_registro.txt (2026-11-27: on the HP the recording stopped at a change of
 * screen; the gaps say when the task could not run and for how long) ---- */
static char LOG[16384]; static u32 log_n;
static void lg(const char *s) { while (*s && log_n < sizeof LOG - 1) LOG[log_n++] = *s++; }
static void lgn(u64 v) { char t[24]; u32 n = 0; do { t[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n && log_n < sizeof LOG - 1) LOG[log_n++] = t[--n]; }
/* ---- Recording, in its own task ---- */
#define MAX_SLOTS (600u * 15u + 1u)
static u32 shot_slot[MAX_SLOTS], idx_off[MAX_SLOTS], idx_len[MAX_SLOTS];
static volatile u32 stop; static u32 want_secs, want_fps;
static u32 W, H, STRIDE; static volatile u32 *FB;
static void grab_task(void *arg) {
	(void)arg;
	u32 tw = (W + T - 1) / T, th = (H + T - 1) / T, shots = 0, full = 0;
	/* 1. Record: a picture per slot of 1/fps; only what changed. A late picture takes the slot it is in. */
	u64 t0 = K->ticks(), period = 1000 / want_fps, slots = (u64)want_secs * want_fps, last_slot = 0, cap_max = 0, cap_sum = 0;
	G.inicio_ms = t0;
	log_n = 0; lg("GRABAR "); lgn(W); lg("x"); lgn(H); lg(", "); lgn(want_secs); lg(" s a "); lgn(want_fps); lg(" fotos/s, memoria "); lgn((u64)npieces * 4); lg(" MiB, reloj "); lgn(t0); lg(" ms\n");
	while (!stop) {
		u64 slot = (K->ticks() - t0) / period;
		if (slot >= slots) { lg("fin: tiempo cumplido\n"); break; }
		if (shots && slot > last_slot + 1) { lg("hueco a los "); lgn((last_slot + 1) * period / 1000); lg(" s: "); lgn((slot - last_slot - 1) * period); lg(" ms sin poder capturar\n"); }
		last_slot = slot; u64 c0 = K->ticks();
		for (u32 y = 0; y < H; y++) { u32 *d = cur + (u64)y * W; const volatile u32 *s = FB + (u64)y * STRIDE; u64 n = W; __asm__ volatile("rep movsl" : "+D"(d), "+S"(s), "+c"(n) :: "memory"); }
		for (u32 ty = 0; ty < th && !full; ty++) for (u32 tx = 0; tx < tw && !full; tx++) {
			u32 x0 = tx * T, y0 = ty * T, w = W - x0 < T ? W - x0 : T, h = H - y0 < T ? H - y0 : T, diff = shots == 0;
			for (u32 y = 0; y < h && !diff; y++) { const u32 *a = cur + (u64)(y0 + y) * W + x0, *b = prev + (u64)(y0 + y) * W + x0; for (u32 x = 0; x < w; x++) if (a[x] != b[x]) { diff = 1; break; } }
			if (diff && !rec_add(shots, ty * tw + tx, cur + (u64)y0 * W + x0, W, w, h)) full = 1;
		}
		if (full) { put_err("Memoria de la grabacion llena: se ha guardado hasta ahi"); lg("fin: memoria llena\n"); break; }
		u32 *t = prev; prev = cur; cur = t;
		shot_slot[shots++] = (u32)slot; G.fotos = shots;
		{ u64 c = K->ticks() - c0; cap_sum += c; if (c > cap_max) cap_max = c; }
		u64 next = t0 + (slot + 1) * period;
		while (!stop && K->ticks() < next) K->dormir(2);
	}
	if (stop) lg("fin: parado por el usuario\n");
	lg("fotos "); lgn(shots); lg(", ultima en el hueco "); lgn(shots ? shot_slot[shots - 1] : 0); lg(", captura media "); lgn(shots ? cap_sum / shots : 0); lg(" ms, maxima "); lgn(cap_max); lg(" ms, memoria usada "); lgn((u64)pfill * 4); lg(" MiB, duro "); lgn(K->ticks() - t0); lg(" ms\n");
	if (!shots) { put_err("No se ha grabado nada"); goto end; }
	/* 2. The AVI, straight to the disk. */
	G.estado = 2;
	{
		u32 nslots = shot_slot[shots - 1] + 1;
		u64 per_shot = (u64)W * H * 3 / 4 + 16;
		f_room = (1024 + shots * per_shot + (u64)nslots * 24 + 8 + 4095) & ~4095ull;
		u8 t[6] = {0}; if (KAPI_HAS(K, rtc)) K->rtc(t);
		char name[128]; u32 k = cat(name, 0, "Grabaciones/grab_"); k = num(name, k, t[2], 2); k = num(name, k, t[1], 2); k = num(name, k, t[0], 2); k = cat(name, k, "_"); k = num(name, k, t[3], 2); k = num(name, k, t[4], 2); k = num(name, k, t[5], 2); cat(name, k, ".avi");
		D = (struct Disco *)K->find("disco"); if (!D) { K->run("disco", ""); D = (struct Disco *)K->find("disco"); }
		if (!D || D->magic != DISCO_MAGIC || !D->reservar || !D->abrir()) { put_err("No se abre el disco de datos"); goto end; }
		f_lba = D->reservar(f_room); f_flushed = 0; s_fill = 0; f_fail = 0;
		/* Named at once with all its room, so nothing else is written there meanwhile. */
		if (!f_lba || !D->anotar(name, f_lba, f_room)) { put_err("No hay sitio en el disco de datos"); D->cerrar(); goto end; }
		u8 head[1024]; avi_head(head, W, H, want_fps, 0, 0, 0); put(head, 1024);
		u64 movi = 1020, limit = f_room - (u64)nslots * 16 - 8 - 16;
		u32 pi = 0, off = 0, s = 0, done = 0;
		for (u32 slot = 0; slot < nslots && !f_fail; slot++) {
			if (s < shots && shot_slot[s] == slot) {
				while (pi < pfill) {
					u32 used = pi == pfill - 1 ? piece_used : PIECE_BYTES;
					if (off + sizeof(struct Rec) > used) { pi++; off = 0; continue; }
					struct Rec *r = (struct Rec *)(pieces[pi] + off); if (r->shot != s) break;
					u32 tx = r->tile % tw, ty = r->tile / tw, x0 = tx * T, y0 = ty * T, w = W - x0 < T ? W - x0 : T, h = H - y0 < T ? H - y0 : T;
					const u32 *p = (const u32 *)((u8 *)r + sizeof(struct Rec));
					for (u32 y = 0; y < h; y++) for (u32 x = 0; x < w; x++) prev[(u64)(y0 + y) * W + x0 + x] = p[y * w + x];
					off += ((u32)sizeof(struct Rec) + w * h * 4 + 15) & ~15u;
					if (off >= used) { pi++; off = 0; }
				}
				s++;
				if (pos() + 8 + per_shot > limit) { put_err("Sin sitio reservado: video cortado"); break; }
				/* A whole picture fits in what is left of the stage: its size can be filled in there. */
				if (s_fill + 8 + per_shot + 16 > STAGE_BYTES) flush(0);
				for (u64 i = 0, n = (u64)W * H; i < n; i++) { u32 c = prev[i]; rgb[i * 3] = (u8)(c >> 16); rgb[i * 3 + 1] = (u8)(c >> 8); rgb[i * 3 + 2] = (u8)c; }
				u64 at = pos(); put("00dc", 4); put32(0);
				if (!jpeg_rgb(rgb, (int)W, (int)H, 70, jpeg_out, 0)) { put_err("Error al hacer la foto JPEG"); break; }
				u32 len = (u32)(pos() - at - 8); if (len & 1) put("", 1);
				/* The chunk's size, back where it was (still in the stage, or already on the disk). */
				if (at + 4 >= f_flushed) { u64 q = at + 4 - f_flushed; stage[q] = (u8)len; stage[q + 1] = (u8)(len >> 8); stage[q + 2] = (u8)(len >> 16); stage[q + 3] = (u8)(len >> 24); }
				else { static u8 sec[1024]; u64 sa = (at + 4) / 512; if (D->leer(f_lba + sa, sec, 2)) { u32 q = (u32)(at + 4 - sa * 512); sec[q] = (u8)len; sec[q + 1] = (u8)(len >> 8); sec[q + 2] = (u8)(len >> 16); sec[q + 3] = (u8)(len >> 24); D->escribir_lba(f_lba + sa, sec, 2); } }
				idx_off[slot] = (u32)(at - movi); idx_len[slot] = len; done = slot + 1;
			} else { idx_off[slot] = (u32)(pos() - movi); idx_len[slot] = 0; put("00dc", 4); put32(0); done = slot + 1; }
			G.hechas = done; G.bytes = pos(); K->ceder();
		}
		u64 movi_end = pos();
		put("idx1", 4); put32(done * 16);
		for (u32 i = 0; i < done; i++) { put("00dc", 4); put32(idx_len[i] ? 0x10 : 0); put32(idx_off[i]); put32(idx_len[i]); }
		u64 total = pos();
		flush(1);
		avi_head(head, W, H, want_fps, done, total, movi_end - movi);
		if (!f_fail && !D->escribir_lba(f_lba, head, 2)) f_fail = 1;
		if (f_fail) put_err("Error al escribir en el disco");
		else if (D->anotar(name, f_lba, total)) { for (u32 i = 0; i < 95 && name[i]; i++) G.nombre[i] = name[i]; G.nombre[95] = 0; G.bytes = total; }
		else put_err("No se ha podido anotar el archivo");
		D->cerrar();
	}
end:
	mem_back();
	/* The log, always under the same name (replaced each time). */
	{ lg(G.nombre[0] ? "video: " : "sin video"); lg(G.nombre); lg("\n"); if (G.error[0]) { lg("error: "); lg(G.error); lg("\n"); }
	  struct Disco *d = (struct Disco *)K->find("disco");
	  if (d && d->magic == DISCO_MAGIC && d->abrir()) { static u8 out[16384 + 512]; for (u32 i = 0; i < log_n; i++) out[i] = (u8)LOG[i]; for (u32 i = log_n; i < ((log_n + 511) & ~511u); i++) out[i] = 0; d->escribir("Grabaciones/grabar_registro.txt", out, log_n); d->cerrar(); } }
	G.estado = 0;
}
static int g_empezar(u32 secs, u32 fps) {
	if (G.estado) { put_err("Ya esta grabando"); return 0; }
	const struct BootInfo *bi = K->boot_info();
	FB = (volatile u32 *)bi->framebuffer; W = bi->width; H = bi->height; STRIDE = bi->pitch / 4;
	want_secs = secs < 1 ? 1 : secs > 600 ? 600 : secs; want_fps = fps < 1 ? 1 : fps > 15 ? 15 : fps;
	G.error[0] = 0; G.nombre[0] = 0; G.fotos = G.hechas = 0; G.bytes = 0; G.segundos = want_secs; G.fps = want_fps; stop = 0;
	canvas_pages = ((u64)W * H * 4 + 4095) / 4096; rgb_pages = ((u64)W * H * 3 + 4095) / 4096;
	prev = K->alloc(canvas_pages); cur = K->alloc(canvas_pages); rgb = K->alloc(rgb_pages); stage = K->alloc(STAGE_BYTES / 4096);
	npieces = pfill = piece_used = 0;
	while (npieces < MAX_PIECES) { u8 *p = K->alloc(PIECE_BYTES / 4096); if (!p) break; pieces[npieces++] = p; }
	if (!prev || !cur || !rgb || !stage || npieces < 4) { mem_back(); put_err("No hay memoria para grabar"); return 0; }
	G.estado = 1;
	if (K->tarea(grab_task, 0, 64) < 0) { G.estado = 0; mem_back(); put_err("No hay sitio para otra tarea"); return 0; }
	return 1;
}
static void g_parar(void) { if (G.estado == 1) stop = 1; }

static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
static u32 read_num(const char **p) { const char *s = *p; u32 v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (u32)(*s++ - '0'); while (*s == ' ') s++; *p = s; return v; }
u64 mod_main(const struct Kapi *k, const char *args) {
	struct Grab *g = (struct Grab *)k->find("grabar");
	if (!g || g->magic != GRAB_MAGIC) {
		K = k; if (!KAPI_HAS(k, tarea_fin)) { k->print("GRABAR necesita el nucleo con tareas.\n"); return 1; }
		G.magic = GRAB_MAGIC; G.empezar = g_empezar; G.parar = g_parar;
		k->publish("grabar", (u64)&G); k->keep(); g = &G;
	}
	const char *s = args ? args : ""; while (*s == ' ') s++;
	if (word(&s, "lama")) return grabar_ventana(k, g);
	char m[128]; u32 n;
	if (word(&s, "parar")) {
		if (g->estado != 1) { k->print("Grabar: no se esta grabando.\n"); return 0; }
		g->parar(); k->print("Grabar: parado; se guarda el video (\"grabar\" dice como va).\n"); return 0;
	}
	if ((*s >= '0' && *s <= '9') || !*s) {
		if (g->estado) {
			n = cat(m, 0, g->estado == 1 ? "Grabar: grabando, fotos " : "Grabar: guardando, fotos "); n = num(m, n, g->estado == 1 ? g->fotos : g->hechas, 1);
			cat(m, n, "\n"); k->print(m); return 0;
		}
		if (!*s && (g->nombre[0] || g->error[0])) {
			if (g->error[0]) { n = cat(m, 0, "Grabar: "); n = cat(m, n, g->error); cat(m, n, "\n"); k->print(m); }
			if (g->nombre[0]) { n = cat(m, 0, "Grabar: ultima grabacion en "); n = cat(m, n, g->nombre); cat(m, n, "\n"); k->print(m); }
			return 0;
		}
		u32 secs = *s ? read_num(&s) : 60, fps = *s ? read_num(&s) : 5;
		if (!g->empezar(secs, fps)) { n = cat(m, 0, "Grabar: "); n = cat(m, n, g->error); cat(m, n, "\n"); k->print(m); return 0; }
		n = cat(m, 0, "Grabar: grabando "); n = num(m, n, g->segundos, 1); n = cat(m, n, " s a "); n = num(m, n, g->fps, 1);
		cat(m, n, " fotos/s. \"grabar parar\" lo termina antes.\n"); k->print(m); return 0;
	}
	k->print("Uso: grabar [SEGUNDOS [FOTOS/S]] | grabar parar | grabar lama (la ventana)\n");
	return 0;
}
