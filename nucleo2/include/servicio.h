/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SERVICIO.MOD in the background ("servicio fondo", 2026-11-27): published as "servicio" while its task runs and
 * after. Herramientas > Servicio and the task list use it. */
#ifndef NUCLEO2_SERVICIO_H
#define NUCLEO2_SERVICIO_H
#define SERVICIO_MAGIC 0x31565253u /* "SRV1" */
#define SERV_LOG 2048u
struct Servicio {
	u32 magic, version;
	volatile u32 estado;           /* 0 apagado, 1 llamando al Lenovo, 2 conectado */
	volatile u32 quiere_parar;     /* set by the window: the task ends at its next wait */
	volatile u32 ordenes;          /* orders served since it started */
	char equipo[20];               /* the address it calls */
	volatile u32 reg_n;            /* characters written to the log (it wraps at SERV_LOG) */
	char registro[SERV_LOG];
	int (*conectar)(void);         /* starts the task if it is not running; 1 = running */
};
#endif
