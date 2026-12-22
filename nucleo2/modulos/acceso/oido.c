/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* OIDO: Whisper computed in plain C (2026-12-21). See oido.h. The steps are those of referencia.py: log-mel of the
 * sound (25 ms windows every 10 ms, Whisper's 80 filters, which come in the model file), the encoder over only the
 * frames the sound needs, then the decoder token by token (kept keys and values), greedy, Spanish, no timestamps. */
#include "oido.h"
#include <immintrin.h>

enum { EOT = 50257, SOT = 50258, SOT_PREV = 50361, LANG_ES = 50262, TRANSCRIBE = 50359, NOTS = 50363 };

/* ---- A little maths of our own (no libc here) ---- */
static float fl(float x) { return __builtin_floorf(x); }
static float ex(float x) {
	if (x < -87.0f) return 0.0f;
	if (x > 88.0f) x = 88.0f;
	float k = fl(x * 1.44269504f + 0.5f);
	float r = x - k * 0.693145752f - k * 1.42860677e-6f;
	float p = 1.0f + r * (1.0f + r * (0.5f + r * (0.166666672f + r * (0.0416666679f + r * (0.00833333377f + r * 0.00138888892f)))));
	union { float f; int32_t i; } u = { p }; u.i += (int32_t)k << 23; return u.f;
}
static float lg(float x) {   /* natural log, x > 0 */
	union { float f; int32_t i; } u = { x };
	int e = ((u.i >> 23) & 255) - 127; u.i = (u.i & 0x7fffff) | 0x3f800000;
	float m = u.f; if (m > 1.41421356f) { m *= 0.5f; e++; }
	float s = (m - 1.0f) / (m + 1.0f), s2 = s * s;
	return 2.0f * s * (1.0f + s2 * (0.333333333f + s2 * (0.2f + s2 * (0.142857143f + s2 * 0.111111111f)))) + (float)e * 0.693147181f;
}
static float sq(float x) { return _mm_cvtss_f32(_mm_sqrt_ss(_mm_set_ss(x))); }
static double cosd(double x) {   /* cos for the tables, double, any x */
	const double tp = 6.283185307179586;
	x -= tp * __builtin_floor(x / tp + 0.5);
	double t = 1, s = 1, x2 = x * x;
	for (int i = 1; i < 14; i++) { t *= -x2 / ((2 * i - 1) * (2 * i)); s += t; }
	return s;
}
static float gelu(float x) { float t = 0.7978845608f * (x + 0.044715f * x * x * x); return 0.5f * x * (2.0f - 2.0f / (ex(2.0f * t) + 1.0f)); }

/* ---- Vectors ---- */
static float hsum(__m256 v) { __m128 a = _mm_add_ps(_mm256_castps256_ps128(v), _mm256_extractf128_ps(v, 1)); a = _mm_add_ps(a, _mm_movehl_ps(a, a)); a = _mm_add_ss(a, _mm_movehdup_ps(a)); return _mm_cvtss_f32(a); }
static float dot32(const float *x, const float *y, int n) {
	__m256 a0 = _mm256_setzero_ps(), a1 = _mm256_setzero_ps(); int i = 0;
	for (; i + 16 <= n; i += 16) { a0 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i), _mm256_loadu_ps(y + i), a0); a1 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i + 8), _mm256_loadu_ps(y + i + 8), a1); }
	for (; i + 8 <= n; i += 8) a0 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i), _mm256_loadu_ps(y + i), a0);
	float s = hsum(_mm256_add_ps(a0, a1)); for (; i < n; i++) s += x[i] * y[i]; return s;
}
static float h2f(uint16_t h) { return _mm_cvtss_f32(_mm_cvtph_ps(_mm_cvtsi32_si128(h))); }
static void row32(const struct OidoT *w, int o, int n, float *out) {
	if (!w->f16) { const float *s = (const float *)w->d + (size_t)o * n; for (int i = 0; i < n; i++) out[i] = s[i]; return; }
	const uint16_t *s = (const uint16_t *)w->d + (size_t)o * n; int i = 0;
	for (; i + 8 <= n; i += 8) _mm256_storeu_ps(out + i, _mm256_cvtph_ps(_mm_loadu_si128((const __m128i *)(s + i))));
	for (; i < n; i++) out[i] = h2f(s[i]);
}
static float dot16(const float *x, const uint16_t *w, int n) {
	__m256 a0 = _mm256_setzero_ps(), a1 = _mm256_setzero_ps(); int i = 0;
	for (; i + 16 <= n; i += 16) {
		a0 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i), _mm256_cvtph_ps(_mm_loadu_si128((const __m128i *)(w + i))), a0);
		a1 = _mm256_fmadd_ps(_mm256_loadu_ps(x + i + 8), _mm256_cvtph_ps(_mm_loadu_si128((const __m128i *)(w + i + 8))), a1);
	}
	float s = hsum(_mm256_add_ps(a0, a1)); for (; i < n; i++) s += x[i] * h2f(w[i]); return s;
}
/* y[t][o] = x[t][.] . W[o][.] + b[o], for t < rows; W in f16 or f32; four output rows at a time. */
static void lin(struct Oido *m, float *y, const float *x, int rows, int in, const struct OidoT *w, const struct OidoT *b, int out) {
	const float *bb = b ? (const float *)b->d : 0;
	if (rows == 1 && w->f16) { for (int o = 0; o < out; o++) y[o] = dot16(x, (const uint16_t *)w->d + (size_t)o * in, in) + (bb ? bb[o] : 0); return; }
	float *r = m->wrow;
	for (int o = 0; o < out; o += 4) {
		int k = out - o < 4 ? out - o : 4;
		for (int j = 0; j < k; j++) row32(w, o + j, in, r + (size_t)j * in);
		for (int t = 0; t < rows; t++) {
			const float *xt = x + (size_t)t * in; float *yt = y + (size_t)t * out + o;
			if (k == 4) {
				__m256 a0 = _mm256_setzero_ps(), a1 = a0, a2 = a0, a3 = a0; int i = 0;
				for (; i + 8 <= in; i += 8) {
					__m256 xv = _mm256_loadu_ps(xt + i);
					a0 = _mm256_fmadd_ps(xv, _mm256_loadu_ps(r + i), a0);
					a1 = _mm256_fmadd_ps(xv, _mm256_loadu_ps(r + in + i), a1);
					a2 = _mm256_fmadd_ps(xv, _mm256_loadu_ps(r + 2 * in + i), a2);
					a3 = _mm256_fmadd_ps(xv, _mm256_loadu_ps(r + 3 * in + i), a3);
				}
				float s0 = hsum(a0), s1 = hsum(a1), s2 = hsum(a2), s3 = hsum(a3);
				for (; i < in; i++) { s0 += xt[i] * r[i]; s1 += xt[i] * r[in + i]; s2 += xt[i] * r[2 * in + i]; s3 += xt[i] * r[3 * in + i]; }
				yt[0] = s0; yt[1] = s1; yt[2] = s2; yt[3] = s3;
			} else for (int j = 0; j < k; j++) yt[j] = dot32(xt, r + (size_t)j * in, in);
			if (bb) for (int j = 0; j < k; j++) yt[j] += bb[o + j];
		}
	}
}
static void norm(float *y, const float *x, int rows, int d, const struct OidoT *w, const struct OidoT *b) {
	const float *g = w->d, *bb = b->d;
	for (int t = 0; t < rows; t++) {
		const float *xt = x + (size_t)t * d; float *yt = y + (size_t)t * d; float mu = 0, v = 0;
		for (int i = 0; i < d; i++) mu += xt[i];
		mu /= d; for (int i = 0; i < d; i++) { float e = xt[i] - mu; v += e * e; }
		float r = 1.0f / sq(v / d + 1e-5f);
		for (int i = 0; i < d; i++) yt[i] = (xt[i] - mu) * r * g[i] + bb[i];
	}
}
static void add(float *y, const float *x, size_t n) { for (size_t i = 0; i < n; i++) y[i] += x[i]; }
/* Attention of rows queries over keys 0..nk-1 (row t may see only keys up to t + causal_from when causal_from >= 0). */
static void attend(struct Oido *m, float *out, const float *q, const float *k, const float *v, int rows, int nk, int d, int heads, int causal_from) {
	int hd = d / heads; float scale = 1.0f / sq((float)hd); float *s = m->sc;
	for (int t = 0; t < rows; t++) for (int h = 0; h < heads; h++) {
		int lim = causal_from >= 0 ? causal_from + t + 1 : nk;
		const float *qt = q + (size_t)t * d + h * hd; float mx = -1e30f;
		for (int j = 0; j < lim; j++) { s[j] = dot32(qt, k + (size_t)j * d + h * hd, hd) * scale; if (s[j] > mx) mx = s[j]; }
		float sum = 0; for (int j = 0; j < lim; j++) { s[j] = ex(s[j] - mx); sum += s[j]; }
		float *ot = out + (size_t)t * d + h * hd; for (int i = 0; i < hd; i++) ot[i] = 0;
		for (int j = 0; j < lim; j++) { float p = s[j] / sum; const float *vj = v + (size_t)j * d + h * hd; for (int i = 0; i < hd; i++) ot[i] += p * vj[i]; }
	}
}

/* ---- The file ---- */
static int32_t rd(const uint8_t *p) { return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24); }
static int same(const char *a, const char *b, int n) { for (int i = 0; i < n; i++) if (a[i] != b[i]) return 0; return b[n] == 0; }
static void say(struct Oido *o, const char *s) { int i = 0; while (s[i] && i < 95) { o->error[i] = s[i]; i++; } o->error[i] = 0; }
static const struct OidoT *T(struct Oido *o, const char *a, int l, const char *b) {
	char n[96]; int k = 0;
	while (*a) n[k++] = *a++;
	if (l >= 0) { if (l >= 10) n[k++] = (char)('0' + l / 10); n[k++] = (char)('0' + l % 10); }
	while (*b) n[k++] = *b++;
	n[k] = 0;
	for (int i = 0; i < o->n_t; i++) { const char *s = o->names[i]; int j = 0; while (s[j] && s[j] == n[j]) j++; if (s[j] == 0 && n[j] == 0) return &o->t[i]; }
	return 0;
}
static const struct OidoT *E(struct Oido *o, int l, const char *b) { return T(o, "encoder.blocks.", l, b); }
static const struct OidoT *D(struct Oido *o, int l, const char *b) { return T(o, "decoder.blocks.", l, b); }

int oido_cargar(struct Oido *o, const uint8_t *f, size_t bytes, int ctxmax, oido_mem mem) {
	const uint8_t *p = f, *end = f + bytes;
	if (bytes < 64 || rd(p) != 0x67676d6c) { say(o, "Acceso/oido.bin no es un modelo de Whisper (ggml)"); return 0; }
	p += 4;
	int hp[11]; for (int i = 0; i < 11; i++, p += 4) hp[i] = rd(p);
	o->n_vocab = hp[0]; o->n_audio_ctx = hp[1]; o->d = hp[2]; o->n_audio_head = hp[3]; o->n_audio_layer = hp[4];
	o->n_text_ctx = hp[5]; o->n_text_head = hp[7]; o->n_text_layer = hp[8]; o->n_mels = hp[9];
	if (hp[2] != hp[6] || o->n_vocab != 51865 || o->n_mels != 80) { say(o, "Modelo de Whisper no admitido (hace falta uno multilingue)"); return 0; }
	int nm = rd(p), nf = rd(p + 4); p += 8; o->filters = (const float *)p; o->n_fft_bins = nf; p += (size_t)nm * nf * 4;
	if (nm != 80 || nf != 201) { say(o, "Filtros de Whisper inesperados"); return 0; }
	int nv = rd(p); p += 4;
	uint8_t const **tok = mem(sizeof(void *) * (size_t)nv); int *tl = mem(sizeof(int) * (size_t)nv);
	if (!tok || !tl) { say(o, "Sin memoria"); return 0; }
	for (int i = 0; i < nv && p < end; i++) { tl[i] = rd(p); tok[i] = p + 4; p += 4 + tl[i]; }
	o->tok = tok; o->tok_len = tl; o->n_tok = nv;
	o->n_t = 0;
	while (p + 12 <= end && o->n_t < 1200) {
		int nd = rd(p), nl = rd(p + 4), tt = rd(p + 8); p += 12;
		int ne[3] = {1, 1, 1}; size_t cnt = 1;
		for (int i = 0; i < nd; i++, p += 4) { ne[i] = rd(p); cnt *= (size_t)ne[i]; }
		o->names[o->n_t] = (const char *)p;      /* not NUL-terminated: copied below */
		char *nm2 = mem((size_t)nl + 1); if (!nm2) { say(o, "Sin memoria"); return 0; }
		for (int i = 0; i < nl; i++) nm2[i] = (char)p[i];
		nm2[nl] = 0; o->names[o->n_t] = nm2; p += nl;
		struct OidoT *t = &o->t[o->n_t++]; t->d = p; t->f16 = tt == 1; t->ne[0] = ne[0]; t->ne[1] = ne[1]; t->ne[2] = ne[2];
		p += cnt * (tt == 1 ? 2 : 4);
		if (p > end) { say(o, "Acceso/oido.bin esta cortado"); return 0; }
	}
	(void)same;
	if (!T(o, "decoder.ln.weight", -1, "") || !E(o, o->n_audio_layer - 1, ".mlp.2.bias")) { say(o, "Faltan pesos en el modelo"); return 0; }
	/* Work memory for ctxmax encoder positions (2 * ctxmax frames of 10 ms). */
	if (ctxmax > o->n_audio_ctx) ctxmax = o->n_audio_ctx;
	o->ctxmax = ctxmax;
	size_t d = (size_t)o->d, fr = (size_t)ctxmax * 2, cx = (size_t)ctxmax, L = (size_t)o->n_text_layer, tc = (size_t)o->n_text_ctx;
	o->mel = mem(80 * fr * 4); o->cols = mem(fr * (d * 3 > 240 ? d * 3 : 240) * 4); o->c1 = mem(fr * d * 4);
	o->x = mem(cx * d * 4); o->h = mem(cx * d * 4); o->q = mem(cx * d * 4); o->k = mem(cx * d * 4); o->v = mem(cx * d * 4);
	o->a = mem(cx * d * 4); o->ff = mem(cx * d * 4 * 4); o->wrow = mem(4 * d * 4 * 4); o->sc = mem((cx > tc ? cx : tc) * 4);
	o->ck = mem(L * cx * d * 4); o->cv = mem(L * cx * d * 4); o->sk = mem(L * tc * d * 4); o->sv = mem(L * tc * d * 4);
	o->logits = mem((size_t)o->n_vocab * 4); o->win = mem(400 * 4); o->cs = mem(400 * 4); o->sn = mem(400 * 4);
	if (!o->mel || !o->cols || !o->c1 || !o->x || !o->h || !o->q || !o->k || !o->v || !o->a || !o->ff || !o->wrow || !o->sc ||
	    !o->ck || !o->cv || !o->sk || !o->sv || !o->logits || !o->win || !o->cs || !o->sn) { say(o, "Sin memoria para el oido"); return 0; }
	for (int i = 0; i < 400; i++) { double c = cosd(6.283185307179586 * i / 400); o->win[i] = (float)(0.5 - 0.5 * c); o->cs[i] = (float)c; o->sn[i] = (float)cosd(6.283185307179586 * i / 400 - 1.5707963267948966); }
	/* Never said: pieces that begin a sound's description, "(música)", "[risas]", "♪" (Whisper's own suppression). */
	o->mudo = mem(EOT + 1); if (!o->mudo) { say(o, "Sin memoria"); return 0; }
	for (int v = 0; v < EOT && v < nv; v++) {
		const uint8_t *s = tok[v]; int l = tl[v], j = l && s[0] == ' ' ? 1 : 0;
		if (j < l && (s[j] == '(' || s[j] == '[' || s[j] == '*' || (s[j] == 0xe2 && j + 2 < l && s[j + 1] == 0x99))) o->mudo[v] = 1;
	}
	o->error[0] = 0;
	return 1;
}
/* The longest pieces of the vocabulary that match, one after the other (not Whisper's exact BPE, but pieces it knows). */
void oido_pista(struct Oido *o, const char *t) {
	o->npista = 0;
	const uint8_t *s = (const uint8_t *)t; int n = 0; while (s[n]) n++;
	for (int i = 0; i < n && o->npista < 96;) {
		int best = -1, bl = 0;
		for (int v = 0; v < o->n_tok && v < EOT; v++) {
			int l = o->tok_len[v]; if (l <= bl || i + l > n) continue;
			const uint8_t *p = o->tok[v]; int j = 0; while (j < l && p[j] == s[i + j]) j++;
			if (j == l) { best = v; bl = l; }
		}
		if (best < 0) { i++; continue; }
		o->pista[o->npista++] = best; i += bl;
	}
}

/* ---- Log-mel: 25 ms Hann windows every 10 ms, centred (mirrored ends), the sound padded with silence ---- */
static void log_mel(struct Oido *o, const float *pcm, int n, int frames) {
	int need = frames * 160;
	float *mel = o->mel, mx = -1e30f; float re[201], im[201], fr[400];
	for (int f = 0; f < frames; f++) {
		for (int i = 0; i < 400; i++) {
			int j = f * 160 + i - 200;                       /* reflect padding of 200 at both ends of [0, need) */
			if (j < 0) j = -j; else if (j >= need) j = 2 * need - 2 - j;
			fr[i] = (j < n ? pcm[j] : 0.0f) * o->win[i];
		}
		for (int k = 0; k <= 200; k++) {
			float r = 0, s = 0; int idx = 0;
			for (int i = 0; i < 400; i++) { r += fr[i] * o->cs[idx]; s += fr[i] * o->sn[idx]; idx += k; if (idx >= 400) idx -= 400; }
			re[k] = r; im[k] = s;
		}
		for (int k = 0; k <= 200; k++) re[k] = re[k] * re[k] + im[k] * im[k];
		for (int b = 0; b < 80; b++) {
			float v = dot32(o->filters + b * 201, re, 201);
			v = lg(v > 1e-10f ? v : 1e-10f) * 0.434294482f;
			mel[(size_t)b * frames + f] = v; if (v > mx) mx = v;
		}
	}
	for (size_t i = 0; i < (size_t)80 * frames; i++) { float v = mel[i] < mx - 8.0f ? mx - 8.0f : mel[i]; mel[i] = (v + 4.0f) * 0.25f; }
}

static void encode(struct Oido *o, int ctx) {
	int d = o->d, fr = ctx * 2;
	/* conv1 (80 -> d, 3 wide, stride 1) as rows of 240 */
	for (int t = 0; t < fr; t++) for (int i = 0; i < 80; i++) for (int k = 0; k < 3; k++) { int s = t + k - 1; o->cols[(size_t)t * 240 + i * 3 + k] = s >= 0 && s < fr ? o->mel[(size_t)i * fr + s] : 0; }
	lin(o, o->c1, o->cols, fr, 240, T(o, "encoder.conv1.weight", -1, ""), T(o, "encoder.conv1.bias", -1, ""), d);
	for (size_t i = 0; i < (size_t)fr * d; i++) o->c1[i] = gelu(o->c1[i]);
	/* conv2 (d -> d, 3 wide, stride 2) */
	for (int t = 0; t < ctx; t++) for (int i = 0; i < d; i++) for (int k = 0; k < 3; k++) { int s = 2 * t + k - 1; o->cols[(size_t)t * d * 3 + i * 3 + k] = s >= 0 && s < fr ? o->c1[(size_t)s * d + i] : 0; }
	lin(o, o->x, o->cols, ctx, d * 3, T(o, "encoder.conv2.weight", -1, ""), T(o, "encoder.conv2.bias", -1, ""), d);
	const float *pos = T(o, "encoder.positional_embedding", -1, "")->d;
	for (size_t i = 0; i < (size_t)ctx * d; i++) o->x[i] = gelu(o->x[i]) + pos[i];
	size_t n = (size_t)ctx * d;
	for (int l = 0; l < o->n_audio_layer; l++) {
		norm(o->h, o->x, ctx, d, E(o, l, ".attn_ln.weight"), E(o, l, ".attn_ln.bias"));
		lin(o, o->q, o->h, ctx, d, E(o, l, ".attn.query.weight"), E(o, l, ".attn.query.bias"), d);
		lin(o, o->k, o->h, ctx, d, E(o, l, ".attn.key.weight"), 0, d);
		lin(o, o->v, o->h, ctx, d, E(o, l, ".attn.value.weight"), E(o, l, ".attn.value.bias"), d);
		attend(o, o->a, o->q, o->k, o->v, ctx, ctx, d, o->n_audio_head, -1);
		lin(o, o->h, o->a, ctx, d, E(o, l, ".attn.out.weight"), E(o, l, ".attn.out.bias"), d); add(o->x, o->h, n);
		norm(o->h, o->x, ctx, d, E(o, l, ".mlp_ln.weight"), E(o, l, ".mlp_ln.bias"));
		lin(o, o->ff, o->h, ctx, d, E(o, l, ".mlp.0.weight"), E(o, l, ".mlp.0.bias"), 4 * d);
		for (size_t i = 0; i < n * 4; i++) o->ff[i] = gelu(o->ff[i]);
		lin(o, o->h, o->ff, ctx, 4 * d, E(o, l, ".mlp.2.weight"), E(o, l, ".mlp.2.bias"), d); add(o->x, o->h, n);
	}
	norm(o->x, o->x, ctx, d, T(o, "encoder.ln_post.weight", -1, ""), T(o, "encoder.ln_post.bias", -1, ""));
	/* The cross-attention's keys and values, once for every token */
	for (int l = 0; l < o->n_text_layer; l++) {
		lin(o, o->ck + (size_t)l * o->ctxmax * d, o->x, ctx, d, D(o, l, ".cross_attn.key.weight"), 0, d);
		lin(o, o->cv + (size_t)l * o->ctxmax * d, o->x, ctx, d, D(o, l, ".cross_attn.value.weight"), D(o, l, ".cross_attn.value.bias"), d);
	}
}

/* One token at position pos through the decoder; the logits when want. */
static void step(struct Oido *o, int tok, int pos, int ctx, int want) {
	int d = o->d; float *x = o->x, *h = o->h, *q = o->q, *a = o->a;
	const struct OidoT *emb = T(o, "decoder.token_embedding.weight", -1, "");
	row32(emb, tok, d, x);
	const float *pe = (const float *)T(o, "decoder.positional_embedding", -1, "")->d + (size_t)pos * d;
	for (int i = 0; i < d; i++) x[i] += pe[i];
	for (int l = 0; l < o->n_text_layer; l++) {
		float *K = o->sk + (size_t)l * o->n_text_ctx * d, *V = o->sv + (size_t)l * o->n_text_ctx * d;
		norm(h, x, 1, d, D(o, l, ".attn_ln.weight"), D(o, l, ".attn_ln.bias"));
		lin(o, q, h, 1, d, D(o, l, ".attn.query.weight"), D(o, l, ".attn.query.bias"), d);
		lin(o, K + (size_t)pos * d, h, 1, d, D(o, l, ".attn.key.weight"), 0, d);
		lin(o, V + (size_t)pos * d, h, 1, d, D(o, l, ".attn.value.weight"), D(o, l, ".attn.value.bias"), d);
		attend(o, a, q, K, V, 1, pos + 1, d, o->n_text_head, pos);
		lin(o, h, a, 1, d, D(o, l, ".attn.out.weight"), D(o, l, ".attn.out.bias"), d); add(x, h, d);
		norm(h, x, 1, d, D(o, l, ".cross_attn_ln.weight"), D(o, l, ".cross_attn_ln.bias"));
		lin(o, q, h, 1, d, D(o, l, ".cross_attn.query.weight"), D(o, l, ".cross_attn.query.bias"), d);
		attend(o, a, q, o->ck + (size_t)l * o->ctxmax * d, o->cv + (size_t)l * o->ctxmax * d, 1, ctx, d, o->n_text_head, -1);
		lin(o, h, a, 1, d, D(o, l, ".cross_attn.out.weight"), D(o, l, ".cross_attn.out.bias"), d); add(x, h, d);
		norm(h, x, 1, d, D(o, l, ".mlp_ln.weight"), D(o, l, ".mlp_ln.bias"));
		lin(o, o->ff, h, 1, d, D(o, l, ".mlp.0.weight"), D(o, l, ".mlp.0.bias"), 4 * d);
		for (int i = 0; i < 4 * d; i++) o->ff[i] = gelu(o->ff[i]);
		lin(o, h, o->ff, 1, 4 * d, D(o, l, ".mlp.2.weight"), D(o, l, ".mlp.2.bias"), d); add(x, h, d);
	}
	if (!want) return;
	norm(h, x, 1, d, T(o, "decoder.ln.weight", -1, ""), T(o, "decoder.ln.bias", -1, ""));
	const uint16_t *e = emb->d;
	for (int v = 0; v <= EOT; v++) o->logits[v] = dot16(h, e + (size_t)v * d, d);
}

int oido_texto(struct Oido *o, const float *pcm, int n, char *out, int cap) {
	if (!o->mel) { say(o, "El oido no esta cargado"); return -1; }
	/* The sound and a second of silence after it, as encoder positions (2 frames each). */
	int ctx = (n / 160 + 100) / 2 + 1; if (ctx > o->ctxmax) { ctx = o->ctxmax; n = ctx * 2 * 160 - 16000; if (n < 0) n = 0; }
	uint64_t t0 = o->now ? o->now() : 0;
	log_mel(o, pcm, n, ctx * 2);
	encode(o, ctx);
	uint64_t t1 = o->now ? o->now() : 0;
	static const int start[4] = {SOT, LANG_ES, TRANSCRIBE, NOTS};
	int toks[448], nt = 0, pos = 0;
	if (o->npista) { step(o, SOT_PREV, pos++, ctx, 0); for (int i = 0; i < o->npista; i++) step(o, o->pista[i], pos++, ctx, 0); }
	for (int i = 0; i < 4; i++, pos++) step(o, start[i], pos, ctx, i == 3);
	int most = 8 + n / 2000; if (most > o->n_text_ctx - 8) most = o->n_text_ctx - 8;   /* 8 tokens a second at most */
	while (nt < most) {
		float best = -1e30f; int k = 0;
		for (int v = 0; v <= EOT; v++) {
			if (nt == 0 && (v == EOT || v == 220)) continue;          /* no empty answer, no leading blank */
			if (o->mudo[v]) continue;
			if (o->logits[v] > best) { best = o->logits[v]; k = v; }
		}
		if (k == EOT) break;
		toks[nt++] = k;
		/* Whisper's known fault with short sound: it says the same again and again. The repeat is cut. */
		int rep = 0;
		for (int L = 2; L * 2 <= nt && !rep; L++) { rep = 1; for (int i = 0; i < L; i++) if (toks[nt - 1 - i] != toks[nt - 1 - L - i]) { rep = 0; break; } if (rep) nt -= L; }
		if (rep) break;
		step(o, k, pos++, ctx, 1);
	}
	uint64_t t2 = o->now ? o->now() : 0;
	o->ms_enc = (float)(t1 - t0); o->ms_dec = (float)(t2 - t1);
	int len = 0;
	for (int i = 0; i < nt; i++) {
		if (toks[i] >= o->n_tok) continue;
		const uint8_t *s = o->tok[toks[i]]; int l = o->tok_len[toks[i]];
		for (int j = 0; j < l && len < cap - 1; j++) { if (len == 0 && s[j] == ' ') continue; out[len++] = (char)s[j]; }
	}
	out[len] = 0;
	return len;
}
