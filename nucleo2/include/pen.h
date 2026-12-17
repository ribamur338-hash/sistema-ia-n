/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The USB memory stick's files, as PEN.MOD publishes them: k->find("pen") (2026-11-19). The explorer shows the
 * stick as "USB (D:)" through it. FAT32 and exFAT, the stick's main folder only. 1 = done; else error[] says why. */
#ifndef NUCLEO2_PEN_H
#define NUCLEO2_PEN_H
#define PEN_MAGIC 0x314e4550u /* "PEN1" */
struct PenItem { char nombre[64]; u64 bytes; u32 carpeta, pad; };
struct Pen {
	u32 magic, version;
	int (*abrir)(void);                                 /* reads the stick's main folder again */
	u32 (*listar)(struct PenItem *out, u32 max);         /* what abrir read */
	int (*a_usb)(const char *nombre_hp);                 /* a file of the data disk to the stick */
	int (*al_hp)(const char *nombre_usb, const char *como); /* a file of the stick to the data disk */
	char error[80];
	char nombre[40];                                    /* the stick's maker and model */
	u64 bytes;                                          /* its size */
	u32 formato, pad;                                   /* 1 FAT32, 2 exFAT */
};
#endif
