/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What the kernel keeps for the process manager (2026-11-28, k->procesos()). Read only, except through
 * k->parar(). Cycles are TSC cycles; CPU use = their growth over the TSC's growth in the same time. */
#ifndef NUCLEO2_PROCESOS_H
#define NUCLEO2_PROCESOS_H
struct ProcMod {
	char name[16];               /* "RED.MOD" */
	u64 base, end;               /* its pages */
	volatile u64 cycles;         /* CPU time spent in its code (tasks, calls, timers) */
	u32 image_pages;
	volatile u8 state;           /* 0 free, 1 running (called and not yet back), 2 resident, 3 stopped */
	u8 spare[3];
	volatile long long pages;    /* pages it asked k->alloc for, less those it gave back */
	u64 spare2;
};
struct ProcInfo {
	u64 version;                 /* 1 */
	volatile u64 *idle, *kernel; /* cycles in hlt, and in the kernel */
	volatile u8 *task_state;     /* 16: 0 free, 1 ready, 2 sleeping, 3 ended, 4 being made, 5 paused (k->parar) */
	volatile u8 *task_owner;     /* 16: module place + 1, 0 = the kernel */
	volatile u64 *pages_total, *pages_free;
	u64 mods_count;              /* 32 */
	struct ProcMod *mods;
	volatile u64 *task_pages;    /* 16: stack pages of each task */
	volatile u32 *cur_task;
};
#endif
