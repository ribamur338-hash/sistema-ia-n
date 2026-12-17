/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The small ONNX engine of VOZ.MOD (onnx.c). */
#ifndef VOZ_ONNX_H
#define VOZ_ONNX_H
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
enum { ONNX_F32 = 1, ONNX_I64 = 7, ONNX_BOOL = 9 };
typedef struct { int dt, nd; int64_t sh[8]; int64_t n; void *d; int borrowed; } Tensor;
struct Onnx;
struct Onnx *onnx_load(const uint8_t *buf, size_t len);
Tensor *onnx_tensor(int dt, int nd, const int64_t *sh);
void onnx_free_tensor(Tensor *t);
int onnx_set_input(struct Onnx *m, const char *name, Tensor *t);   /* the engine owns t afterwards */
int onnx_run(struct Onnx *m);
Tensor *onnx_output(struct Onnx *m, const char *name);
const char *onnx_error(struct Onnx *m);
void onnx_seed(struct Onnx *m, uint32_t s);
#endif
