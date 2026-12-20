/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The disk service DISCO.MOD publishes as "disco": Sistema IA Ñ's data partition (LBA 65536 on, type 0xDB) and
 * its file system (superblock, directory, contiguous extents), on the AHCI disk. The directory has no fixed size
 * (user, 2026-12-20: the only limit is to be the space of the disk): it grows by itself, so count with total. Writes below the
 * data partition are refused by the module itself. Messages go to error[], never to the screen. */
#ifndef NUCLEO2_DISCO_H
#define NUCLEO2_DISCO_H
#define DISCO_MAGIC 0x4f435344u /* "DSCO" */
#define DATA_LBA 65536ull
#define DISCO_NADA 0xffffffffu   /* buscar: no file of that name */
struct Entry {char name[96]; u64 lba, bytes; u32 used, pad[3];};
struct Disco {
	u32 magic, version;
	int (*abrir)(void);            /* finds the disk, checks the file system, reads the directory; 1 = ready */
	void (*cerrar)(void);
	int (*leer)(u64 lba, void *data, u32 sectors);              /* any sector (read only) */
	int (*escribir)(const char *name, const u8 *data, u64 bytes); /* a file in the data partition */
	int (*borrar)(const char *name);
	const struct Entry *volatile dir; /* total entries, valid between abrir and cerrar; it may move when a file is added */
	u64 sectors;                   /* of the whole disk */
	char error[96];
	/* Big files a piece at a time (BAJAR.MOD, 2026-11-19): a free extent is found, filled, and only then named. */
	u64 (*reservar)(u64 bytes);                                 /* first sector of a free extent, 0 if none */
	int (*escribir_lba)(u64 lba, const void *data, u32 sectors); /* inside the files area only; data below 4 GiB */
	int (*anotar)(const char *name, u64 lba, u64 bytes);         /* the directory entry, replacing one of that name */
	/* Version 2 (2026-11-20, user: modules by the service, not by USB): the update by parts (nucleo2/parte.py),
	 * sent signed by the Lenovo. Written to the system area only when the HMAC with the key of sector 65535 is
	 * right and every block on the disk is the expected old one (or already the new one); read back after.
	 * pkg: "SAIPARTE" sector, 63 table sectors, the 16 KiB blocks, 32-byte tag; below 4 GiB. 1 = installed. */
	int (*aplicar)(const u8 *pkg, u64 bytes);
	/* Version 3 (2026-12-18): 1 = the disk is left alone (INSTALAR.MOD is at work), 0 = taken back. */
	void (*soltar)(int on);
	/* Version 4 (2026-12-20): the directory grows. */
	volatile u32 total;                                         /* entries in dir, used or not */
	u32 (*buscar)(const char *name);                            /* the index in dir, or DISCO_NADA */
	u64 (*libre)(void);                                         /* free sectors of the files area */
};
#endif
