/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* OIDO: Sistema IA Ñ's own speech recogniser (2026-12-21, user: "el reconocimiento de voz ha de reconocer todas las
 * instrucciones", even with no AI downloaded). Whisper's network (OpenAI, MIT) with the weights of a whisper.cpp ggml
 * file (Acceso/oido.bin), computed here in plain C with AVX2/FMA/F16C: no library, no other program. Checked against
 * trabajo_fuentes/oido/referencia.py (numpy). Free of the kernel: the caller gives the memory. */
#ifndef OIDO_H
#define OIDO_H
#include <stdint.h>
#include <stddef.h>
typedef void *(*oido_mem)(size_t bytes);           /* zeroed memory that is never given back while the model is in use */
struct OidoT { const void *d; int f16; int ne[3]; };
struct Oido {
	int n_vocab, n_audio_ctx, d, n_audio_head, n_audio_layer, n_text_ctx, n_text_head, n_text_layer, n_mels;
	int ctxmax;                                    /* encoder positions this instance was given memory for */
	const float *filters; int n_fft_bins;          /* mel filters [n_mels][n_fft_bins] */
	const uint8_t *const *tok; const int *tok_len; int n_tok;   /* the text pieces (bytes) */
	int n_t; const char *names[1200]; struct OidoT t[1200];   /* large-v3 has about 1170 */
	/* work memory */
	float *mel, *cols, *c1, *x, *h, *q, *k, *v, *a, *ff, *wrow, *sc, *ck, *cv, *sk, *sv, *logits, *win, *cs, *sn;
	int pista[96], npista;                         /* text given before, as Whisper's <|startofprev|> */
	uint8_t *mudo;                                 /* tokens never said: (música), [risas], notes */
	char error[96];
	float ms_enc, ms_dec;                          /* the last transcription: milliseconds, as now() says */
	uint64_t (*now)(void);                         /* optional clock for the timings */
};
/* The file stays where it is (the weights are read from it). 1 = ready. */
int oido_cargar(struct Oido *o, const uint8_t *file, size_t bytes, int ctxmax, oido_mem mem);
/* Sound at 16 kHz mono in [-1, 1]; the text in UTF-8 (at most cap - 1 bytes). Returns its length, -1 on error. */
/* Words the speaker is likely to use (the system's orders): they help with short commands. */
void oido_pista(struct Oido *o, const char *texto_utf8);
int oido_texto(struct Oido *o, const float *pcm, int n, char *out, int cap);
#endif
