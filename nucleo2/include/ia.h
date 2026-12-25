/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The AI's service, as IA.MOD publishes it ("ia"). IA.MOD is started once (boot list) and stays in memory with its
 * model; the interface, the lamas and the console reach it here (a later "ia ..." run hands its line to it).
 * orden() takes the old console orders of the AI (web5/ia/ia.c, ia_command), among them:
 *   "auto"                start the network (no model is loaded: version 3, below)
 *   "ventana inicio"      the bubble over Inicio for the question left in pregunta (code page 437)
 *   "ventana lama"        the Asistente window (lama IA > Asistente)
 *   "investigacion lama"  IA > Investigacion; "autonomo lama" IA > Automatizacion; "autonomo inicio" after
 *                         10 minutes without use on Inicio
 * The windows give the screen back as they found it; tecla says which function key closed one (TK_F1.., 0 for
 * Esc or its X), for the caller to act on (F4: the lamas). */
#ifndef NUCLEO2_IA_H
#define NUCLEO2_IA_H
#define IA_SRV_MAGIC 0x31414941u /* "IAA1" */
struct Ia {
	u32 magic, version;
	u64 (*orden)(const char *line);
	char pregunta[204];
	volatile u32 cargada;          /* a model is loaded */
	volatile u32 tecla;            /* function key that closed the last window */
	volatile u32 ocupada;          /* inside orden() */
	u32 pad;
	/* What the monitor and Configuracion show (updated after every order): */
	volatile u32 hilos, mwait;     /* cores working for the AI (1 = only this one); they wait with MWAIT */
	volatile u64 arena, usada, modelo_bytes;   /* its memory: reserved, in use; the model file */
	char modelo[48];               /* the model loaded, "" if none */
	/* version 2 (2026-11-24, Herramientas > Diagnostico): the programming model (coder) */
	volatile u32 programacion, pad2;   /* 1 = loaded */
	char modelo_prog[48];
	/* version 3 (2026-12-03, the two buttons of Inicio): what is being switched on (1 = the AI, 2 = coder, 0 = nothing);
	 * parar = 1 asks that loading to stop and give its memory back. */
	volatile u32 cargando, parar;
	/* version 4 (2026-12-24, user: "mientras lee, piensa o escribe no funciona nada mas"): a question asked in a window is
	 * answered in a task of its own. respondiendo = 1 meanwhile (parar = 1 stops it). burbuja = 1: the bubble of Inicio
	 * was left (F4, a program opened by voice) with its answer going on: Inicio opens it again, "ventana inicio". */
	volatile u32 respondiendo, burbuja;
};
/* Version 3: nothing is loaded at boot. "fondo encender ia", "fondo encender coder", "fondo apagar ia", "fondo apagar
 * coder" do it in a task of their own and return 1 at once (0: busy); the same orders without "fondo" (console:
 * "ia encender coder") wait. "auto fondo" only starts the network. "directo": pregunta is a plain "abre X", which needs
 * no model; 1 if it was. */
/* Orders for the lamas, beside the console ones: "modelo NOMBRE.gguf" loads that model without writing on the
 * console and keeps it in ia.cfg for the next boot. */
/* The interface publishes "interfaz.estado": void (*)(const char *cp437), its status line on Inicio. */
#endif
