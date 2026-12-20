/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* 2026-12-18 (user: "he visto que ya no se pueden minimizar"): the programs of the lamas run in a task of their
 * own, started by UTIL.MOD's resident copy ("ventana.min"). To minimise, the program's task keeps its whole
 * screen and sleeps; the lamas go on and show its name in their footer; volver() puts its screen back and wakes it
 * exactly where it was. Nothing in the kernel. */
#ifndef NUCLEO2_MINIMO_H
#define NUCLEO2_MINIMO_H
#include "kapi.h"
#define MINIMO_MAGIC 0x304e494du /* "MIN0" */
#define MINIMO_MAX 8u
struct MinimoVentana { volatile u32 estado; volatile int tarea; char palabra[12], args[48], titulo[32]; };   /* estado: 0 free, 1 in front, 2 minimised */
struct Minimo {
	u32 magic, version;
	struct MinimoVentana v[MINIMO_MAX];
	void (*lanzar)(const char *palabra, const char *args, const char *titulo);   /* back when it closes or is minimised */
	void (*volver)(u32 i);                                                       /* the same */
	int (*puede)(void);                                                          /* the calling program has a lama to go back to */
	int (*minimizar)(void);                                                      /* back when the user returns to it */
};
#endif
