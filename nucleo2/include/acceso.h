/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The voice mode's service, as ACCESO.MOD publishes it ("acceso", 2026-12-21, user: a blind man who can only use his
 * voice). INTERFAZ starts it on every boot ("acceso inicio"); it stays only when the data disk has
 * Acceso/modo_voz.txt ("acceso si" / "acceso no"). It plays the recorded sentences (Acceso/NOMBRE.wav, made on the
 * Lenovo with Piper: the AI is loaded on demand, so the first words cannot be its own), listens to the microphone,
 * turns speech into text with its own recogniser (OIDO, Whisper's network, Acceso/oido.bin) and does the system's
 * orders itself, with no AI: time, date, volume, repeat, stop, help, open a program, power off.
 * Anything else is a question for the AI: it is left in pregunta (code page 437, as the AI's box) with nuevo = 1;
 * whoever takes it (INTERFAZ, or the AI's bubble while it is open) sets nuevo = 0. */
#ifndef NUCLEO2_ACCESO_H
#define NUCLEO2_ACCESO_H
#define ACCESO_MAGIC 0x31434341u /* "ACC1" */
struct Acceso {
	u32 magic, version;
	volatile u32 nuevo;            /* 1 = pregunta holds a question for the AI */
	volatile u32 estado;           /* 0 starting, 1 greeting, 2 listening, 3 hearing someone, 4 turning it to text,
	                                * 5 loading the recogniser, 9 no mic, 10 no recogniser */
	char pregunta[204];            /* code page 437 */
	char oido[256];                /* the last thing heard (UTF-8), for the screen and the console */
	char error[96];
	int (*frase)(const char *nombre);   /* plays Acceso/NOMBRE.wav and waits for its end; 1 = it was played */
	volatile u32 cerrar;           /* 1 = the speaker said goodbye ("adiós", "cierra"): the AI's bubble closes */
	char pedida[24];               /* a sentence another module wants said, played by ACCESO's task ("" = none) */
	/* The AI takes over (2026-12-21, user: "cuando el programa reciba la orden de encender la ia, quedará en segundo
	 * plano y la ia se hará cargo de los procesos de comunicación y ejecución"). encender = 1: the speaker asked for the
	 * AI with no question ("enciende la inteligencia artificial"); INTERFAZ switches it on. ia_manda = 1 once it is on
	 * for the voice: ACCESO is only the ear, every sentence goes to the AI, which answers and acts. Back to 0 (ACCESO in
	 * charge again) as soon as no AI is loaded. */
	volatile u32 encender, ia_manda;
	/* Version 2 (2026-12-22): Inicio's microphone button ("acceso boton"). boton = 1: no greeting, and it hears only
	 * after a press, one sentence (pulsado = 1 until it is heard, 10 s go by, or another press). estado 6 = waiting for
	 * a press. otra(): the task again after "no mic" or "no recogniser". */
	volatile u32 boton, pulsado;
	int (*otra)(void);
	/* Version 3 (2026-12-23, user: the program that greets must run the laptop with no AI): who has the screen, as
	 * INTERFAZ says (0 not yet, 1 Inicio, 2 the lamas, 3 a program opened by voice, 4 the AI's bubble), and a program
	 * to open: ACCESO fills palabra and argumentos and sets abrir = 1; INTERFAZ runs it from Inicio and sets it to 0.
	 * cerrando = 1: Esc is being typed to close programs, Inicio does not take it as its own. pausa = 1: the
	 * microphone button of Inicio put the always-listening mode to rest until the next press (or boot). */
	volatile u32 donde, abrir, cerrando, pausa;
	char palabra[12], argumentos[128];
	void (*probar)(const char *utf8);   /* the sentence, as if it had been said */
};
#endif
