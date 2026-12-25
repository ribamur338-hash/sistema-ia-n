/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The voice service VOZ.MOD publishes as "voz" (2026-11-22): Spanish text spoken with a Piper voice (neural, its
 * network run by VOZ.MOD's own ONNX engine; espeak-ng gives the phonemes), through AUDIO.MOD. In its own task:
 * decir() returns at once. Files on the data disk: Voz/hombre.onnx, Voz/mujer.onnx, Voz/espeak-ng-data/... */
#ifndef NUCLEO2_VOZ_H
#define NUCLEO2_VOZ_H
#define VOZ_MAGIC 0x205a4f56u /* "VOZ " */
struct Voz {
	u32 magic, version;
	char error[96];
	int (*decir)(const char *texto_utf8);   /* what was being said stops; 1 = it will be said */
	void (*callar)(void);
	u32 (*hablando)(void);
	void (*elegir)(u32 mujer);              /* 0 man (davefx), 1 woman (sharvard) */
	volatile u32 mujer;
	u32 velocidad;                          /* 100 = normal; 120 slower, 80 faster */
	/* Version 2 (2026-12-21, the voice mode: "repite"): the last text said, again. 0 if there is none. */
	int (*repetir)(void);
	/* Version 3 (2026-12-22, user: "has de hacer un registro de tiempos"): what was said and how long each piece took
	 * (making it, its sound, the wait before it and any silence), lines of text; the oldest go when it is full. */
	const char *registro;
	volatile u32 registro_n;
	/* Version 4 (2026-12-24: Tomás, the voice program, is a man and Lucía, the AI, a woman): this text with this voice
	 * (0 man, 1 woman), leaving "mujer", which is what decir() uses (the book reader's), as it was. */
	int (*decir_con)(const char *texto_utf8, u32 mujer);
};
#endif
