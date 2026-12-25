/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* VOZ.MOD: the system's voice (2026-11-22, user: "voz de la IA", natural, a man's and a woman's). Started once
 * ("voz"), it stays in memory and publishes "voz" (include/voz.h). espeak-ng turns the text into phonemes clause by
 * clause (its Spanish data in Voz/espeak-ng-data); the phonemes go to a Piper voice (Voz/hombre.onnx = davefx,
 * Voz/mujer.onnx = sharvard, speaker 1) run by onnx.c; each sentence's sound goes to AUDIO.MOD while the next one is
 * being made. Console: voz [decir TEXTO | callar | hombre | mujer]. */
#include "../../include/kapi.h"
#include "../../include/cpu.h"
#include "../../include/disco.h"
#include "../../include/audio.h"
#include "../../include/voz.h"
#include <espeak-ng/espeak_ng.h>
#include <espeak-ng/speak_lib.h>
#include <string.h>
#include "onnx.h"
#include "fonemas.h"

const char mod_ayuda[] = "voz [decir TEXTO | callar | hombre | mujer]  La voz del sistema (Piper)";
const struct Kapi *K;
static struct Voz V;
static void e9(const char *s) { while (*s) __asm__ volatile("outb %0,$0xe9" :: "a"(*s++)); }
static void e9n(u64 v) { char b[24]; int n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); while (n) { char c[2] = { b[--n], 0 }; e9(c); } }
static void put_err(const char *s) { u32 i = 0; while (s[i] && i < 95) { V.error[i] = s[i]; i++; } V.error[i] = 0; }

static char reg[24576];
static int reg_n_room(u32 n) {   /* full: the oldest half goes, from a line's start */
	if (V.registro_n + n + 200 < sizeof reg) return 0;
	u32 h = V.registro_n / 2; while (h < V.registro_n && reg[h] != '\n') h++; if (h < V.registro_n) h++;
	u32 k = 0; for (u32 i = h; i < V.registro_n; i++) reg[k++] = reg[i]; V.registro_n = k; reg[k] = 0;
	return 1;
}
/* ---- The voice model, read whole from the disk; onnx.c keeps its own copy of the weights ---- */
static struct Onnx *model, *models[2];   /* both stay read: two take turns to speak (2026-12-24) */
static int load_model(u32 mujer) {
	model = models[mujer]; if (model) return 1;
	struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	if (!d || d->magic != DISCO_MAGIC || !d->abrir()) { put_err("No se abre el disco de datos"); return 0; }
	const char *want = mujer ? "Voz/mujer.onnx" : "Voz/hombre.onnx"; int e = -1;
	for (u32 i = 0; i < d->total; i++) { if (!d->dir[i].used) continue; const char *a = d->dir[i].name, *b = want; while (*a && *a == *b) { a++; b++; } if (*a == *b) { e = (int)i; break; } }
	if (e < 0) { d->cerrar(); put_err(mujer ? "Falta Voz/mujer.onnx" : "Falta Voz/hombre.onnx"); return 0; }
	u64 bytes = d->dir[e].bytes, lba = d->dir[e].lba, pages = (bytes + 4095) / 4096 + 1;
	u8 *buf = K->alloc(pages); if (!buf) { d->cerrar(); put_err("La voz no cabe en la memoria"); return 0; }
	u64 sec = (bytes + 511) / 512; int ok = 1;
	for (u64 s = 0; s < sec && ok; s += 128) { u32 c = sec - s > 128 ? 128 : (u32)(sec - s); ok = d->leer(lba + s, buf + s * 512, c); }
	d->cerrar();
	if (ok) model = onnx_load(buf, (size_t)bytes);
	K->free(buf, pages);
	if (!model) { put_err(ok ? "La voz no se puede leer (ONNX)" : "Error de lectura de la voz"); return 0; }
	models[mujer] = model; return 1;
}
extern char path_home[];
static const char *path_home_ext(void) { return path_home; }
static int espeak_on;
static int espeak_ready(void) {
	if (espeak_on) return 1;
	espeak_ng_InitializePath("espeak-ng-data");
	espeak_ng_ERROR_CONTEXT ctx = 0;
	espeak_ng_STATUS st = espeak_ng_Initialize(&ctx);
	if (st != ENS_OK) { char m[96] = "espeak no arranca: estado "; u32 k = 0; while (m[k]) k++; for (int i = 28; i >= 0; i -= 4) m[k++] = "0123456789abcdef"[(st >> i) & 15]; m[k++] = ' '; const char *ph = path_home_ext(); while (*ph && k < 94) m[k++] = *ph++; m[k] = 0; put_err(m); return 0; }
	espeak_ng_InitializeOutput(ENOUTPUT_MODE_SYNCHRONOUS, 0, 0);
	if (espeak_ng_SetVoiceByName("roa/es") != ENS_OK) { put_err("espeak: falta Voz/espeak-ng-data/lang/roa/es"); return 0; }
	espeak_on = 1; return 1;
}
static int phon_id(u32 cp) { for (u32 i = 0; i < sizeof FONEMA / sizeof FONEMA[0]; i++) if (FONEMA[i][0] == cp) return (int)FONEMA[i][1]; return -1; }

/* ---- Speaking, in its own task ---- */
static struct Audio *AU;
/* 2026-12-22 (user: the pause at each full stop): the sound made goes to a queue of its own (60 s) and a second task hands
 * it to AUDIO.MOD, whose ring holds only ~1.3 s; so the next sentences are made while the voice speaks, not after. */
#define FIFO (22050u * 60u)
static volatile u32 stop;
static short *fifo; static volatile u32 f_head, f_tail, f_flush, feed_on;
static u32 fifo_len(void) { return f_head - f_tail; }
static void feeder(void *arg) {
	(void)arg;
	for (;;) {
		if (f_flush) { f_tail = f_head; __asm__ volatile("mfence" ::: "memory"); f_flush = 0; continue; }
		u32 n = fifo_len();
		if (!n || !AU) { K->dormir(10); continue; }
		u32 at = f_tail % FIFO, k = n; if (k > FIFO - at) k = FIFO - at; if (k > 4096) k = 4096;
		u32 t = AU->escribir(fifo + at, k, 22050, 1);
		__asm__ volatile("mfence" ::: "memory"); f_tail += t;
		if (t < k) K->dormir(10);
	}
}
static void fifo_put(const short *p, u32 k) {
	u32 off = 0;
	while (off < k && !stop) {
		u32 room = FIFO - fifo_len(); if (!room) { K->dormir(10); continue; }
		u32 at = f_head % FIFO, c = k - off; if (c > room) c = room; if (c > FIFO - at) c = FIFO - at;
		for (u32 i = 0; i < c; i++) fifo[at + i] = p[off + i];
		__asm__ volatile("mfence" ::: "memory"); f_head += c; off += c;
	}
}
/* ---- The record of times (voz.h version 3) ---- */
static u64 t_decir, t_end; static int first_piece; static const char *cs, *ce;
static void reg_add(const char *s, u32 n) {
	if (reg_n_room(n)) {}
	for (u32 i = 0; i < n; i++) reg[V.registro_n + i] = s[i];
	V.registro_n += n; reg[V.registro_n] = 0;
}
static void reg_s(const char *s) { u32 n = 0; while (s[n]) n++; reg_add(s, n); }
static void reg_d(u64 v) { char b[24]; int n = 0; do b[n++] = (char)('0' + v % 10); while (v /= 10); char o[24]; int j = 0; while (n) o[j++] = b[--n]; reg_add(o, (u32)j); }
static void reg_time(void) { u8 r[6]; K->rtc(r); char o[12]; o[0] = '['; o[1] = (char)('0' + r[3] / 10); o[2] = (char)('0' + r[3] % 10); o[3] = ':'; o[4] = (char)('0' + r[4] / 10); o[5] = (char)('0' + r[4] % 10); o[6] = ':'; o[7] = (char)('0' + r[5] / 10); o[8] = (char)('0' + r[5] % 10); o[9] = ']'; o[10] = ' '; reg_add(o, 11); }
static void fifo_clear(void) { if (!feed_on) return; f_flush = 1; while (f_flush) K->dormir(2); }
static volatile u32 stop, busy, have_text, con; static char text[8192];
#define MAXIDS 4000
static int64_t ids[MAXIDS]; static u32 nids;
static void add(int64_t v) { if (nids < MAXIDS - 2) ids[nids++] = v; }
static void say_ids(void) {
	if (nids <= 3) return;
	add(2);
	int64_t sh[2] = { 1, nids }, one = 1, three = 3;
	Tensor *in = onnx_tensor(ONNX_I64, 2, sh); for (u32 i = 0; i < nids; i++) ((int64_t *)in->d)[i] = ids[i];
	Tensor *len = onnx_tensor(ONNX_I64, 1, &one); ((int64_t *)len->d)[0] = nids;
	Tensor *sc = onnx_tensor(ONNX_F32, 1, &three); float *s = sc->d; s[0] = 0.5f; s[1] = (float)V.velocidad / 100.0f; s[2] = 0.333f;
	Tensor *sid = onnx_tensor(ONNX_I64, 1, &one); ((int64_t *)sid->d)[0] = 1;
	onnx_set_input(model, "input", in); onnx_set_input(model, "input_lengths", len); onnx_set_input(model, "scales", sc);
	if (!onnx_set_input(model, "sid", sid)) onnx_free_tensor(sid);
	onnx_seed(model, (uint32_t)K->ticks());
	u64 t0 = K->ticks(); e9("[voz: "); e9n(nids); e9(" fonemas]\n"); u32 nph = nids / 2;
	if (!onnx_run(model)) { put_err(onnx_error(model)); e9("[voz: error "); e9(V.error); e9("]\n"); return; }
	e9("[voz: calculado en "); e9n(K->ticks() - t0); e9(" ms]\n");
	Tensor *o = onnx_output(model, "output"); if (!o || stop) return;
	{	u64 now = K->ticks(), dur = (u64)o->n * 1000 / 22050;
		reg_time(); reg_s("  trozo de "); reg_d(nph); reg_s(" sonidos: calculo "); reg_d(now - t0); reg_s(" ms, suena "); reg_d(dur); reg_s(" ms, ");
		if (first_piece) { reg_s("empieza a sonar "); reg_d(now - t_decir); reg_s(" ms tras pedirlo"); }
		else if (now > t_end + 30) { reg_s("HUECO de silencio "); reg_d(now - t_end); reg_s(" ms"); }
		else { reg_s("sin hueco (le quedaban "); reg_d(t_end > now ? t_end - now : 0); reg_s(" ms por sonar)"); }
		reg_s(" | "); { u32 n = 0; while (cs && cs + n < ce && n < 60 && cs[n]) n++; reg_add(cs ? cs : "", n); if (cs && cs + n < ce) reg_s("..."); } reg_s("\n");
		first_piece = 0; t_end = (t_end > now ? t_end : now) + dur; }
	const float *y = o->d; float mx = 0.01f; for (int64_t i = 0; i < o->n; i++) { float a = y[i] < 0 ? -y[i] : y[i]; if (a > mx) mx = a; }
	static short pcm[4096]; int64_t done = 0;
	while (done < o->n && !stop) {
		u32 k = o->n - done > 4096 ? 4096 : (u32)(o->n - done);
		for (u32 i = 0; i < k; i++) { float v = y[done + i] * 30000.0f / mx; pcm[i] = (short)(v > 32767 ? 32767 : v < -32767 ? -32767 : v); }
		if (feed_on) fifo_put(pcm, k);
		else { u32 off = 0; while (off < k && !stop) { u32 t = AU->escribir(pcm + off, k - off, 22050, 1); off += t; if (off < k) K->dormir(10); } }
		done += k;
	}
}
/* 2026-12-22 (user: "no respeta las comas ni los puntos ... la frase no tiene fin"; the log: 728 letters as one piece, 120 s
 * before any sound): the pieces came from espeak's clauses, which skip a full stop before a small letter and more. VOZ cuts
 * the text itself: after , . ; : ? ! followed by a space or line end, at each line end, and after 15 words with no mark.
 * Each piece is made alone and sounds while the next one is made. A mark with no space after it (BLACKJAK.BAS, 3.5) does
 * not cut. */
static int is_sp(char c) { return c == ' ' || c == '\n' || c == '\t' || c == '\r'; }
static void say_piece(const char *a, const char *b) {
	static char piece[2048]; u32 n = 0;
	while (a < b && is_sp(*a)) a++;
	while (b > a && is_sp(b[-1])) b--;
	if (a >= b) return;
	for (const char *s = a; s < b && n < sizeof piece - 1; s++) piece[n++] = (*s == '\n' || *s == '\t' || *s == '\r') ? ' ' : *s;
	piece[n] = 0;
	char end = strchr(",.;:?!", piece[n - 1]) ? piece[n - 1] : ',';
	nids = 0; add(1); add(0); cs = a; ce = b;
	const void *p = piece; int any = 0;
	while (p && !stop) {
		const char *ph = espeak_TextToPhonemes(&p, espeakCHARS_UTF8, espeakPHONEMES_IPA);
		if (!ph) break;
		if (any) { add(3); add(0); }
		for (const unsigned char *u = (const unsigned char *)ph; *u;) {
			u32 cp = *u++;
			if (cp >= 0xc0) { int k = cp >= 0xf0 ? 3 : cp >= 0xe0 ? 2 : 1; cp &= cp >= 0xf0 ? 7 : cp >= 0xe0 ? 15 : 31; while (k-- && (*u & 0xc0) == 0x80) cp = cp << 6 | (*u++ & 63); }
			int id = phon_id(cp); if (id >= 0) { add(id); add(0); any = 1; }
		}
		if (nids > MAXIDS - 400) break;
	}
	{ int id = phon_id((u8)end); if (id >= 0) { add(id); add(0); } }
	if (!stop) say_ids();
}
static void speak(const char *t) {
	first_piece = 1;
	const char *a = t; u32 words = 0; int inword = 0;
	for (const char *s = t; *s && !stop; s++) {
		char c = *s;
		if (!is_sp(c)) { if (!inword) words++; inword = 1; } else inword = 0;
		int cut = 0;
		if (c == '\n') cut = 1;
		else if (strchr(",.;:?!", c) && (is_sp(s[1]) || !s[1])) cut = 1;
		else if (is_sp(c) && words >= 15) cut = 1;
		if (cut) { say_piece(a, s + 1); a = s + 1; words = 0; inword = 0; }
	}
	if (!stop) say_piece(a, a + strlen(a));
}
static void voz_task(void *arg) {
	(void)arg;
	for (;;) {
		while (!have_text) K->dormir(20);
		have_text = 0; stop = 0;
		u64 t0 = K->ticks(); int ok = espeak_ready(); e9("[voz: espeak "); e9(ok ? "bien" : V.error); e9(", "); e9n(K->ticks() - t0); e9(" ms]\n");
		if (ok) { t0 = K->ticks(); ok = load_model(con) || load_model(!con); e9("[voz: modelo "); e9(ok ? con ? "mujer" : "hombre" : V.error); e9(", "); e9n(K->ticks() - t0); e9(" ms]\n"); }
		if (ok) { V.error[0] = 0; speak(text); }
		while (!stop && !have_text && (fifo_len() || AU->en_cola())) K->dormir(20);
		if (stop) { fifo_clear(); AU->vaciar(); }
		busy = 0;
	}
}
static int task_on;
static int v_decir_con(const char *t, u32 mujer) {
	AU = (struct Audio *)K->find("audio"); if (!AU) { K->run("audio", ""); AU = (struct Audio *)K->find("audio"); }
	if (!AU || AU->magic != AUDIO_MAGIC || !AU->listo) { put_err("No hay sonido (AUDIO.MOD)"); return 0; }
	if (busy) { stop = 1; while (busy && !have_text) K->dormir(5); }
	/* The text is cut into pieces in speak() (marks, line ends, 15 words). */
	u32 j = 0; while (t[j] && j < sizeof text - 1) { text[j] = t[j]; j++; }
	text[j] = 0;
	{ u64 now = K->ticks(); reg_time(); reg_s("decir "); reg_d(j); reg_s(" letras"); if (t_end && now > t_end) { reg_s(", "); reg_d(now - t_end); reg_s(" ms despues de acabar lo anterior"); } reg_s("\n"); t_decir = now; }
	con = mujer ? 1 : 0; busy = 1; have_text = 1;
	if (!feed_on) { u64 pg = ((u64)FIFO * 2 + 4095) / 4096; fifo = K->alloc(pg); if (fifo && K->tarea(feeder, 0, 16) >= 0) feed_on = 1; }
	if (!task_on) { if (K->tarea(voz_task, 0, 256) < 0) { busy = 0; have_text = 0; put_err("No hay sitio para otra tarea"); return 0; } task_on = 1; }
	return 1;
}
static int v_decir(const char *t) { return v_decir_con(t, V.mujer); }
static int v_repetir(void) {
	if (!text[0]) return 0;
	static char again[sizeof text]; u32 i = 0; while (text[i]) { again[i] = text[i]; i++; } again[i] = 0;
	return v_decir_con(again, con);
}
static void v_callar(void) { if (busy) { stop = 1; while (busy) K->dormir(5); } }
static u32 v_hablando(void) { return busy; }
static void v_elegir(u32 m) { V.mujer = m ? 1 : 0; }
static void start(void) {
	if (V.magic == VOZ_MAGIC) return;
	V.magic = VOZ_MAGIC; V.version = 4; V.decir_con = v_decir_con; V.registro = reg; V.repetir = v_repetir; V.velocidad = 125;   /* 2026-12-21, user: "es muy rapida": 25 % slower */
	V.decir = v_decir; V.callar = v_callar; V.hablando = v_hablando; V.elegir = v_elegir;
	K->publish("voz", (u64)&V);
	K->keep();
}
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
u64 mod_main(const struct Kapi *k, const char *args) {
	struct Voz *v = (struct Voz *)k->find("voz");
	if (!v) { K = k; if (!KAPI_HAS(k, tarea_fin)) { k->print("VOZ necesita el nucleo con tareas.\n"); return 1; } if (!cpu_avx2()) { k->print("La voz necesita un procesador con AVX2.\n"); return 1; } start(); v = &V; }
	const char *s = args ? args : ""; while (*s == ' ') s++;
	if (word(&s, "decir")) { if (!v->decir(s)) { k->print("Voz: "); k->print(v->error); k->print("\n"); } return 0; }
	if (word(&s, "callar")) { v->callar(); return 0; }
	if (word(&s, "mujer")) { v->elegir(1); k->print("Voz: mujer\n"); return 0; }
	if (word(&s, "hombre")) { v->elegir(0); k->print("Voz: hombre\n"); return 0; }
	k->print(v->error[0] ? "Voz: " : "Voz: lista (Piper, "); k->print(v->error[0] ? v->error : v->mujer ? "mujer)" : "hombre)"); k->print("\n");
	return 0;
}
