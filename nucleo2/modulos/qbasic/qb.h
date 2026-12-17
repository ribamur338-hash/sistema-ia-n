/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC for Sistema IA Ñ (2026-12-13, user: "un qbasic para system ai ... ha de ser un ejecutable, QBASIC.MOD"; "tiene
 * que ser completo"). Our own interpreter, written from nothing: the whole QBasic language, its text screen,
 * graphics, sound and files. The interpreter (qb_*.h, joined in qb.c) needs no library and knows nothing of the
 * machine: everything it needs from outside comes through this table. Sistema IA Ñ gives it in qbasic.c (the
 * module); the Lenovo gives it in prueba/ (a Windows window to try it and a console runner for the tests). */
#ifndef QB_H
#define QB_H
#ifndef QB_NO_STDINT   /* qbasic.c: ventana.h already gave them */
#include <stdint.h>
#endif

struct QbHost {
	void *(*alloc)(uint64_t bytes);             /* zeroed, 4 KiB aligned; 0 = no memory */
	void (*free)(void *p, uint64_t bytes);
	uint64_t (*ms)(void);                       /* milliseconds, any start */
	int (*key)(void);                           /* -1 none; a character, or 0x100 + scan code for the extended keys */
	void (*present)(const uint32_t *rgb, int w, int h);   /* the screen, 0x00RRGGBB; 0 = no screen (runner) */
	void (*tone)(uint32_t hz, uint32_t ms);     /* queue a tone (hz 0 = silence); 0 = no sound */
	uint32_t (*tone_left)(void);                /* ms of sound still queued */
	int (*load)(const char *name, uint8_t **data, uint64_t *bytes);   /* data from alloc(); 1 = found */
	int (*save)(const char *name, const uint8_t *data, uint64_t bytes);
	int (*kill)(const char *name);
	int (*rename)(const char *from, const char *to);
	int (*files)(const char *pattern, void (*one)(void *ctx, const char *name, uint64_t bytes), void *ctx);
	void (*clock)(int *year, int *month, int *day, int *hour, int *min, int *sec);
	void (*out)(const char *s, int n);          /* a copy of everything printed on the screen, as text */
	int (*stop)(void);                          /* 1 = stop the program (Ctrl+Pausa, time out) */
	void (*idle)(void);                         /* waiting: give the processor back a moment */
	const uint8_t *font16;                      /* 256 CP437 letters, 8x16, one byte a row */
	const char *input;                          /* runner: the lines INPUT reads instead of the keyboard; 0 = keyboard */
	int (*mods)(void);                          /* keys held: 1 Shift, 2 Ctrl, 4 Alt; 0 = not known */
	int (*mouse)(int *x, int *y, int *wheel);  /* buttons (1 left, 2 right), -1 = no mouse; x, y in the last picture's
	                                            * pixels; wheel = its clicks added up (up positive) (2026-12-13) */
	int (*window)(int op, const char *arg);   /* other QBASIC windows (2026-12-13), see QW_*; 0 = only this one */
	void *user;
};

/* window ops: a new editor window (arg: file or ""), the next window, how many there are, which one this is
 * (from 1), a program run in a new window (LANZAR), a program run here and waited for (SHELL, RUN "x").
 * NEW/LAUNCH/CALL give 0 or more when done, -1 when the file is not there, -2 when there is no room. */
enum { QW_NEW, QW_NEXT, QW_COUNT, QW_INDEX, QW_LAUNCH, QW_CALL, QW_TITLE };   /* TITLE: the window's title is arg */
#define QK_CLOSE 0x3000     /* key: the window's X was clicked */
/* Runs a program. Returns 0 when it ended well, or the QBasic error number that stopped it; the message is
 * in qb_message (Spanish, with its line). */
int qb_run(const struct QbHost *host, const char *source, uint32_t bytes);
extern char qb_message[160];
extern int qb_error_line;                      /* the line of the last error, 0 none */
/* The environment: the blue editor with its menus, F5 runs. file = program to open, or 0. */
int qb_ide(const struct QbHost *host, const char *file);
#endif
