/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The processor's temperature, as TERMICO.MOD publishes it ("termico"), read every 2 s. Degrees Celsius. */
#ifndef NUCLEO2_TERMICO_H
#define NUCLEO2_TERMICO_H
#define TERMICO_MAGIC 0x4d524554u /* "TERM" */
#define TERMICO_N 300u          /* ten minutes */
struct Termico {
	u32 magic, version;
	volatile u32 lee;            /* 1 = this processor's sensor is known */
	volatile u32 ahora, minima, maxima, limite;   /* limite: 0 = the processor does not tell it */
	volatile u32 n;              /* readings since the start; the last ones in hist[(n - 1) % TERMICO_N] */
	volatile u8 hist[TERMICO_N];
};
#endif
