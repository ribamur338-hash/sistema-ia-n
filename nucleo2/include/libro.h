/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What LIBRO.MOD publishes as "libro" while it is open (2026-12-23, user: the program that greets a blind person must
 * read books by voice): ACCESO.MOD leaves an order in orden, LIBRO does it within 10 ms and puts it back to 0.
 * "libro leer ARCHIVO" opens that file and starts reading aloud where it was left. */
#ifndef NUCLEO2_LIBRO_H
#define NUCLEO2_LIBRO_H
#define LIBRO_MAGIC 0x3142494cu /* "LIB1" */
enum { LO_NADA, LO_PAUSA, LO_SIGUE, LO_ATRAS, LO_ADELANTE, LO_PARRAFO_ATRAS, LO_PARRAFO_ADELANTE, LO_LENTO, LO_RAPIDO, LO_VOZ, LO_CIERRA, LO_INICIO };
struct Libro {
	u32 magic, version;
	volatile u32 orden;
	volatile u32 leyendo;          /* 1 = reading aloud (between two pieces too) */
	volatile u32 abierto;          /* 1 = a book is open, 0 = the list */
	volatile u32 fin;              /* 1 = it stopped because the text is over */
	char error[160];               /* why the file could not be opened, "" if it was (UTF-8) */
};
#endif
