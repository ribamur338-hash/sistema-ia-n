/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* On the Lenovo: the Piper voice through onnx.c, to compare with referencia.py (onnxruntime).
 * onnx_prueba MODELO.onnx IDS_FILE SALIDA.f32 [noise noise_w] */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "onnx.h"
int main(int argc, char **argv) {
	if (argc < 4) return 1;
	FILE *f = fopen(argv[1], "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
	uint8_t *buf = malloc(n); fread(buf, 1, n, f); fclose(f);
	clock_t t0 = clock();
	struct Onnx *m = onnx_load(buf, (size_t)n); if (!m) { puts("no carga"); return 2; }
	int64_t ids[4096]; int k = 0; f = fopen(argv[2], "r"); while (k < 4096 && fscanf(f, "%lld", (long long *)&ids[k]) == 1) k++; fclose(f);
	int64_t sh[2] = { 1, k }, one = 1, three = 3;
	Tensor *in = onnx_tensor(ONNX_I64, 2, sh); for (int i = 0; i < k; i++) ((int64_t *)in->d)[i] = ids[i];
	Tensor *len = onnx_tensor(ONNX_I64, 1, &one); ((int64_t *)len->d)[0] = k;
	Tensor *sc = onnx_tensor(ONNX_F32, 1, &three); float *s = sc->d; s[0] = argc > 4 ? (float)atof(argv[4]) : 0; s[1] = 1; s[2] = argc > 5 ? (float)atof(argv[5]) : 0;
	{ Tensor *sid = onnx_tensor(ONNX_I64, 1, &one); ((int64_t *)sid->d)[0] = 1; if (!onnx_set_input(m, "sid", sid)) onnx_free_tensor(sid); }
	onnx_set_input(m, "input", in); onnx_set_input(m, "input_lengths", len); onnx_set_input(m, "scales", sc);
	clock_t t1 = clock();
	if (!onnx_run(m)) { printf("error: %s\n", onnx_error(m)); return 3; }
	clock_t t2 = clock();
	Tensor *o = onnx_output(m, "output"); if (!o) { puts("sin salida"); return 4; }
	f = fopen(argv[3], "wb"); fwrite(o->d, 4, (size_t)o->n, f); fclose(f);
	printf("%lld muestras; carga %.2f s, voz %.2f s\n", (long long)o->n, (double)(t1 - t0) / CLOCKS_PER_SEC, (double)(t2 - t1) / CLOCKS_PER_SEC);
	return 0;
}
