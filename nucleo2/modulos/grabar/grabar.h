/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* GRABAR.MOD's service, published as "grabar" by the copy that stays in memory (grabar.c); its window (ui.c) and
 * the console use it. */
#ifndef GRABAR_H
#define GRABAR_H
#define GRAB_MAGIC 0x32425247u /* "GRB2" */
struct Grab {
	u32 magic;
	int (*empezar)(u32 segundos, u32 fps);
	void (*parar)(void);
	volatile u32 estado;      /* 0 libre, 1 grabando, 2 guardando */
	volatile u32 fotos, hechas, segundos, fps;
	volatile u64 inicio_ms, bytes;
	char nombre[96], error[96];
};
u64 grabar_ventana(const struct Kapi *k, struct Grab *g);
#endif
