/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The screen saver PANTALLA.MOD publishes as "pantalla" (2026-12-24). */
#ifndef NUCLEO2_PANTALLA_H
#define NUCLEO2_PANTALLA_H
#define PANTALLA_MAGIC 0x544e4150u /* "PANT" */
struct Pantalla {
	u32 magic, version;
	volatile u32 minutos;       /* without use before it comes; 0 = never */
	volatile u32 activo;        /* 1 while it is on */
	volatile u32 ahora;         /* set to 1: now */
};
#endif
