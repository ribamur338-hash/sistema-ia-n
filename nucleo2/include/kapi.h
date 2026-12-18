/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The link table of nucleo2: the only door between the kernel and a module.
 * The kernel calls a module's entry as  u64 main(const struct Kapi *k, const char *args).
 * Rules that keep it from ever needing retouching:
 *  - entries are only added at the END; none is moved, removed or changed in meaning;
 *  - a module checks k->count covers the last entry it uses (KAPI_HAS) before calling it;
 *  - modules reach each other through publish/find by name ("disco.leer", "escritorio"...),
 *    never through the kernel or fixed addresses. */
#ifndef NUCLEO2_KAPI_H
#define NUCLEO2_KAPI_H
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef unsigned long long u64;

/* Filled by boot/stage2.S at 0x6000. */
struct BootInfo {
	u32 magic, drive;
	u64 framebuffer;
	u32 pitch, width, height, bpp;
	u64 reserved[3];
	u64 pack;          /* module pack in memory, 0 without one */
	u32 pack_bytes, pad;
};

struct Kapi {
	u64 version;       /* 1 */
	u64 count;         /* entries after these two words */
	void (*putc)(int c);
	void (*print)(const char *s);
	int  (*getkey)(void);
	void *(*alloc)(u64 pages);          /* zeroed, contiguous 4 KiB pages; 0 if none */
	void (*free)(void *p, u64 pages);
	u64  (*ticks)(void);                /* milliseconds since start */
	const struct BootInfo *(*boot_info)(void);
	void (*print_hex)(u64 v);
	void (*print_dec)(u64 v);
	void (*cls)(void);
	int  (*publish)(const char *name, u64 value);   /* value 0 removes it */
	u64  (*find)(const char *name);                 /* 0 if nobody published it */
	long (*trykey)(void);               /* next key, or -1 at once */
	void (*rtc)(u8 out[6]);             /* day, month, year 00-99, hour, minute, second (PC clock) */
	void (*key_scan)(u8 code);          /* a keyboard driver hands one PS/2 set-1 byte: same layout for all */
	int  (*map_uncached)(u64 phys, u64 bytes);      /* device registers: no cache */
	int  (*timer_add)(void (*fn)(void), u64 ms);    /* fn runs from the clock interrupt: short, never waits */
	void (*run)(const char *name, const char *args); /* runs NAME.MOD: how the interface and the AI call modules */
	void (*keep)(void);                 /* the calling module stays in memory when it returns */
	/* Multitasking (2026-11-21): tasks share this core, switched by the clock every 10 ms. Code with
	 * interrupts closed is not switched away from. */
	int  (*tarea)(void (*fn)(void *), void *arg, u64 stack_pages);  /* number, or -1; ends when fn returns */
	void (*ceder)(void);                /* the rest of this slice to the others */
	void (*dormir)(u64 ms);             /* sleep; the others run */
	u32  (*tarea_actual)(void);         /* 0 = the first task (console, interface) */
	void (*tarea_fin)(void);            /* end the calling task now (not task 0) */
	/* Process manager (2026-11-28, include/procesos.h). */
	const void *(*procesos)(void);      /* struct ProcInfo */
	int  (*parar)(u32 place);           /* pause a module's tasks and timers; how many, -1 if none there */
	int  (*reanudar)(u32 place);        /* give them back; how many, -1 if none there */
	/* 2026-12-18, other PCs: device registers at any physical address. Returns the address to use (the same one
	 * when it is inside the map, as always on the HP), 0 if it cannot. Takes the place of map_uncached. */
	u64  (*mapear)(u64 phys, u64 bytes);
};
#define KAPI_HAS(k, field) ((k)->count >= ((__builtin_offsetof(struct Kapi, field) / 8) - 1))

/* Module header, written by build.py in front of the image. */
struct ModHead {
	char magic[8];     /* "SAIMOD2\0" */
	u32 entry, image_bytes, memory_bytes, reloc_offset, reloc_count, pad;
};
#endif
