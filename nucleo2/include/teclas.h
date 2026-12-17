/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Keys the kernel's console does not need (F2-F12, arrows), published by the keyboard driver as "teclas"
 * (k->find("teclas")), so modules get them without changing the kernel. A ring of 64 presses: the driver
 * advances head; each reader keeps its own copy of head and reads ring[i & 63] up to it. */
#ifndef NUCLEO2_TECLAS_H
#define NUCLEO2_TECLAS_H
#define TECLAS_MAGIC 0x534c4354u /* "TCLS" */
enum { TK_F1 = 0x81, TK_F2, TK_F3, TK_F4, TK_F5, TK_F6, TK_F7, TK_F8, TK_F9, TK_F10, TK_F11, TK_F12,
       TK_RIGHT = 0x90, TK_LEFT, TK_DOWN, TK_UP };
struct Teclas {
	u32 magic;
	volatile u32 head;
	volatile u8 ring[64];
};
#endif
