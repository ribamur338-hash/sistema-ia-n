/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Windows test of SYSTEM AI's engine (modulos/ia/motor.h) with Qwen3.5 against the official reference.
 * prueba35 MODELO.gguf BASE [texto]  -- BASE.ids are the prompt tokens, BASE.logits the reference scores for the
 * next token, BASE.resp the reference greedy answer. With "texto" it also tokenizes the given text with the engine. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
static void *pal_alloc(unsigned long long bytes);
static void pal_parallel(void (*fn)(void *, unsigned, unsigned), void *arg);
#include "../nucleo2/modulos/ia/motor.h"
#include "../nucleo2/modulos/ia/ojo.h"
static void *pal_alloc(u64 bytes) { return calloc(1, bytes ? bytes : 1); }
#define NT 8
struct Job { void (*fn)(void *, u32, u32); void *arg; u32 i; };
static DWORD WINAPI run_job(LPVOID p) { struct Job *j = p; j->fn(j->arg, j->i, NT); return 0; }
static void pal_parallel(void (*fn)(void *, u32, u32), void *arg) {
	HANDLE h[NT]; struct Job j[NT];
	for (u32 i = 1; i < NT; i++) { j[i].fn = fn; j[i].arg = arg; j[i].i = i; h[i] = CreateThread(0, 0, run_job, &j[i], 0, 0); }
	fn(arg, 0, NT);
	for (u32 i = 1; i < NT; i++) { WaitForSingleObject(h[i], INFINITE); CloseHandle(h[i]); }
}
static u8 *slurp(const char *f, u64 *n) { FILE *h = fopen(f, "rb"); if (!h) return 0; _fseeki64(h, 0, SEEK_END); *n = _ftelli64(h); _fseeki64(h, 0, SEEK_SET); u8 *p = malloc(*n + 1); fread(p, 1, *n, h); fclose(h); p[*n] = 0; return p; }
static u32 ids(const char *f, u32 *o, u32 cap) { u64 n; char *s = (char *)slurp(f, &n); if (!s) return 0; u32 k = 0; char *e = s; while (k < cap) { long v = strtol(e, &e, 10); if (!*e && v == 0 && e == s + n) break; o[k++] = (u32)v; while (*e == ' ') e++; if (!*e) break; } return k; }
int main(int argc, char **argv) { setvbuf(stdout, 0, _IONBF, 0);
	u64 n; u8 *f = slurp(argv[1], &n); if (!f) { printf("no se puede leer %s\n", argv[1]); return 1; }
	static struct Model m; const char *err; LARGE_INTEGER t0, t1, fq; QueryPerformanceFrequency(&fq);
	if (!model_load(&m, f, n, 2048, NT, &err)) { printf("model_load: %s\n", err); return 1; }
	printf("cargado: q35=%u capas=%u embd=%u cabezas=%u/%u dim=%u nrot=%u sec=%u,%u,%u ssm k=%u kh=%u vh=%u inner=%u conv=%u\n", m.q35, m.layers, m.embd, m.heads, m.heads_kv, m.dim, m.nrot, m.sec[0], m.sec[1], m.sec[2], m.ssm_k, m.ssm_kh, m.ssm_vh, m.ssm_inner, m.conv_k);
	char b[512]; u32 t[4096]; snprintf(b, sizeof b, "%s.ids", argv[2]); u32 nt = ids(b, t, 4096);
	if (argc > 4) { for (int a = 3; a < argc; a++) { u32 o[512]; u32 k = tokenize(&m.v, argv[a], strlen(argv[a]), o, 512); printf("%s:", argv[a]); for (u32 i = 0; i < k; i++) printf(" %u", o[i]); printf("\n"); } return 0; }
	if (argc > 3 && !strstr(argv[3], ".gguf")) { u64 tn; snprintf(b, sizeof b, "%s.txt", argv[2]); char *tx = (char *)slurp(b, &tn); u32 o[512]; u32 k = tokenize(&m.v, tx, tn, o, 512); printf("motor:"); for (u32 i = 0; i < k; i++) printf(" %u", o[i]); printf("\nrefer:"); for (u32 i = 0; i < nt; i++) printf(" %u", t[i]); printf("\n"); }
	/* With an eye (argv[3] ends in .gguf): the reference pixels go through it and its vectors replace <|image_pad|>. */
	float *img = 0; u32 gh = 0, gw = 0;
	if (argc > 3 && strstr(argv[3], ".gguf")) {
		u64 on; u8 *of = slurp(argv[3], &on); static struct Ojo o; if (!of || !ojo_cargar(&o, of, on, 4096, NT, &err)) { printf("ojo: %s\n", of ? err : "no se lee"); return 1; }
		snprintf(b, sizeof b, "%s.rejilla", argv[2]); u32 g3[3]; ids(b, g3, 3); gh = g3[1]; gw = g3[2];
		snprintf(b, sizeof b, "%s.pix", argv[2]); u64 pn; float *pix = (float *)slurp(b, &pn);
		img = malloc((u64)gh * gw / 4 * o.proj * 4); QueryPerformanceCounter(&t0);
		if (!ojo_ver(&o, pix, gh, gw, img)) { printf("ojo_ver fallo\n"); return 1; }
		QueryPerformanceCounter(&t1); snprintf(b, sizeof b, "%s.ojo", argv[2]); u64 rn; float *ro = (float *)slurp(b, &rn);
		double d = 0, rr = 1e-30; if (rn == (u64)gh * gw / 4 * o.proj * 4) for (u64 i = 0; i < (u64)gh * gw / 4 * o.proj; i++) { d += (img[i] - ro[i]) * (img[i] - ro[i]); rr += ro[i] * ro[i]; }
		printf("ojo: %ux%u piezas en %.0f ms, error rel %.5f frente a la referencia\n", gh, gw, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart, sqrt(d / rr));
	}
	QueryPerformanceCounter(&t0);
	for (u32 i = 0, k = 0; i < nt; i++) {
		if (img && t[i] == 248056) {   /* image pieces at (start, start+row, start+col), then text goes on after the largest */
			u32 st = m.rpos, lh = gh / 2, lw = gw / 2;
			if (getenv("UNO")) { for (u32 r = 0; r < lh; r++) for (u32 c = 0; c < lw; c++, k++) { u32 p3[3] = {st, st + r, st + c}; if (!forward_emb(&m, img + (u64)k * m.embd, p3, 0)) { printf("forward_emb fallo\n"); return 1; } } }
			else for (u32 at = 0; at < lh * lw;) { u32 nb = lh * lw - at > NB ? NB : lh * lw - at, P3[3 * NB];
				for (u32 b = 0; b < nb; b++) { u32 q = at + b; memcpy(m.bx + (u64)b * m.embd, img + (u64)q * m.embd, m.embd * 4); P3[3 * b] = st; P3[3 * b + 1] = st + q / lw; P3[3 * b + 2] = st + q % lw; }
				if (!forward35_batch(&m, nb, P3, 0)) { printf("forward35_batch fallo\n"); return 1; } at += nb; }
			m.rpos = st + (lh > lw ? lh : lw); i += lh * lw - 1; continue;
		}
		if (getenv("UNO")) { if (!forward(&m, t[i], i + 1 == nt)) { printf("forward fallo en %u\n", i); return 1; } continue; }
		u32 k = 0; while (i + k < nt && k < NB && !(img && t[i + k] == 248056)) k++;
		if (!forward_batch(&m, t + i, k, i + k == nt)) { printf("forward_batch fallo en %u\n", i); return 1; }
		i += k - 1;
	}
	QueryPerformanceCounter(&t1); printf("%u tokens en %.0f ms\n", nt, (t1.QuadPart - t0.QuadPart) * 1000.0 / fq.QuadPart);
	snprintf(b, sizeof b, "%s.logits", argv[2]); u64 ln; float *ref = (float *)slurp(b, &ln);
	if (ref) { double d = 0, rr = 0, dot = 0, aa = 0; u32 ba = 0, br = 0; for (u32 i = 0; i < m.v.count; i++) { double a = m.logits[i], r = ref[i]; d += (a - r) * (a - r); rr += r * r; dot += a * r; aa += a * a; if (a > m.logits[ba]) ba = i; if (r > ref[br]) br = i; }
		printf("logits: error rel %.4f, correlacion %.5f, mejor motor %u referencia %u\n", sqrt(d / rr), dot / sqrt(aa * rr), ba, br); }
	snprintf(b, sizeof b, "%s.resp", argv[2]); u32 rs[256]; u32 nr = ids(b, rs, 256); u32 same = 0, stop = 0; char txt[4096]; u32 tl = 0;
	QueryPerformanceCounter(&t0);
	for (u32 i = 0; i < nr && !stop; i++) { u32 g = pick_greedy(&m); if (g == rs[i] && same == i) same++; tl += detoken(&m.v, g, txt + tl, 4000 - tl, 0); if (!forward(&m, g, 1)) break; if (g == 248046 || g == 248044) stop = 1; }
	QueryPerformanceCounter(&t1); txt[tl] = 0;
	printf("respuesta (%u de %u tokens iguales a la referencia, %.1f t/s): %s\n", same, nr, nr * 1.0 / ((t1.QuadPart - t0.QuadPart) * 1.0 / fq.QuadPart), txt);
	return 0;
}
