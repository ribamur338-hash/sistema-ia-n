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

/* ---- The voice model, read whole from the disk; onnx.c keeps its own copy of the weights ---- */
static struct Onnx *model; static int model_of = -1;
static int load_model(u32 mujer) {
	if (model && model_of == (int)mujer) return 1;
	model = 0; model_of = -1;   /* the previous one stays allocated: switching voices is rare */
	struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	if (!d || d->magic != DISCO_MAGIC || !d->abrir()) { put_err("No se abre el disco de datos"); return 0; }
	const char *want = mujer ? "Voz/mujer.onnx" : "Voz/hombre.onnx"; int e = -1;
	for (u32 i = 0; i < MAX_FILES; i++) { if (!d->dir[i].used) continue; const char *a = d->dir[i].name, *b = want; while (*a && *a == *b) { a++; b++; } if (*a == *b) { e = (int)i; break; } }
	if (e < 0) { d->cerrar(); put_err(mujer ? "Falta Voz/mujer.onnx" : "Falta Voz/hombre.onnx"); return 0; }
	u64 bytes = d->dir[e].bytes, lba = d->dir[e].lba, pages = (bytes + 4095) / 4096 + 1;
	u8 *buf = K->alloc(pages); if (!buf) { d->cerrar(); put_err("La voz no cabe en la memoria"); return 0; }
	u64 sec = (bytes + 511) / 512; int ok = 1;
	for (u64 s = 0; s < sec && ok; s += 128) { u32 c = sec - s > 128 ? 128 : (u32)(sec - s); ok = d->leer(lba + s, buf + s * 512, c); }
	d->cerrar();
	if (ok) model = onnx_load(buf, (size_t)bytes);
	K->free(buf, pages);
	if (!model) { put_err(ok ? "La voz no se puede leer (ONNX)" : "Error de lectura de la voz"); return 0; }
	model_of = (int)mujer; return 1;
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
static volatile u32 stop, busy, have_text; static char text[8192];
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
	u64 t0 = K->ticks(); e9("[voz: "); e9n(nids); e9(" fonemas]\n");
	if (!onnx_run(model)) { put_err(onnx_error(model)); e9("[voz: error "); e9(V.error); e9("]\n"); return; }
	e9("[voz: calculado en "); e9n(K->ticks() - t0); e9(" ms]\n");
	Tensor *o = onnx_output(model, "output"); if (!o || stop) return;
	const float *y = o->d; float mx = 0.01f; for (int64_t i = 0; i < o->n; i++) { float a = y[i] < 0 ? -y[i] : y[i]; if (a > mx) mx = a; }
	static short pcm[4096]; int64_t done = 0;
	while (done < o->n && !stop) {
		u32 k = o->n - done > 4096 ? 4096 : (u32)(o->n - done);
		for (u32 i = 0; i < k; i++) { float v = y[done + i] * 30000.0f / mx; pcm[i] = (short)(v > 32767 ? 32767 : v < -32767 ? -32767 : v); }
		u32 off = 0; while (off < k && !stop) { u32 t = AU->escribir(pcm + off, k - off, 22050, 1); off += t; if (off < k) K->dormir(10); }
		done += k;
	}
}
static void speak(const char *t) {
	const void *p = t; nids = 0; add(1); add(0);
	while (p && !stop) {
		const char *start = p;
		const char *ph = espeak_TextToPhonemes(&p, espeakCHARS_UTF8, espeakPHONEMES_IPA);
		if (!ph) break;
		for (const unsigned char *u = (const unsigned char *)ph; *u;) {
			u32 cp = *u++;
			if (cp >= 0xc0) { int n = cp >= 0xf0 ? 3 : cp >= 0xe0 ? 2 : 1; cp &= cp >= 0xf0 ? 7 : cp >= 0xe0 ? 15 : 31; while (n-- && (*u & 0xc0) == 0x80) cp = cp << 6 | (*u++ & 63); }
			int id = phon_id(cp); if (id >= 0) { add(id); add(0); }
		}
		/* The clause's punctuation, as Piper's phonemizer keeps it; a sentence's end makes the sound now. */
		char end = 0; const char *q = p ? (const char *)p : start + strlen(start);
		while (q > start && (q[-1] == ' ' || q[-1] == '\n' || q[-1] == '\t' || q[-1] == '\r')) q--;
		if (q > start && strchr(",.;:?!", q[-1])) end = q[-1];
		if (end) { int id = phon_id((u8)end); if (id >= 0) { add(id); add(0); } }
		if (!p || end == '.' || end == '?' || end == '!' || nids > MAXIDS - 400) { say_ids(); nids = 0; add(1); add(0); }
		else { add(3); add(0); }
	}
	if (!stop) say_ids();
}
static void voz_task(void *arg) {
	(void)arg;
	for (;;) {
		while (!have_text) K->dormir(20);
		have_text = 0; stop = 0;
		u64 t0 = K->ticks(); int ok = espeak_ready(); e9("[voz: espeak "); e9(ok ? "bien" : V.error); e9(", "); e9n(K->ticks() - t0); e9(" ms]\n");
		if (ok) { t0 = K->ticks(); ok = load_model(V.mujer); e9("[voz: modelo "); e9(ok ? "bien" : V.error); e9(", "); e9n(K->ticks() - t0); e9(" ms]\n"); }
		if (ok) { V.error[0] = 0; speak(text); }
		while (!stop && !have_text && AU->en_cola()) K->dormir(20);
		if (stop) AU->vaciar();
		busy = 0;
	}
}
static int task_on;
static int v_decir(const char *t) {
	AU = (struct Audio *)K->find("audio"); if (!AU) { K->run("audio", ""); AU = (struct Audio *)K->find("audio"); }
	if (!AU || AU->magic != AUDIO_MAGIC || !AU->listo) { put_err("No hay sonido (AUDIO.MOD)"); return 0; }
	if (busy) { stop = 1; while (busy && !have_text) K->dormir(5); }
	u32 i = 0; while (t[i] && i < sizeof text - 1) { text[i] = t[i]; i++; } text[i] = 0;
	busy = 1; have_text = 1;
	if (!task_on) { if (K->tarea(voz_task, 0, 256) < 0) { busy = 0; have_text = 0; put_err("No hay sitio para otra tarea"); return 0; } task_on = 1; }
	return 1;
}
static void v_callar(void) { if (busy) { stop = 1; while (busy) K->dormir(5); } }
static u32 v_hablando(void) { return busy; }
static void v_elegir(u32 m) { V.mujer = m ? 1 : 0; }
static void start(void) {
	if (V.magic == VOZ_MAGIC) return;
	V.magic = VOZ_MAGIC; V.version = 1; V.velocidad = 100;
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
