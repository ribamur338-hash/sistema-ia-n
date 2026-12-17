/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The sound service AUDIO.MOD publishes as "audio" (2026-11-21, user: audio is part of the system; any program that
 * needs sound comes here). Intel HD Audio: the card plays from a ring by itself at 48 kHz, 16 bits, stereo; what
 * has been played is turned to silence, so nothing old repeats. Messages go to error[], never to the screen. */
#ifndef NUCLEO2_AUDIO_H
#define NUCLEO2_AUDIO_H
#define AUDIO_MAGIC 0x4f445541u /* "AUDO" */
struct Audio {
	u32 magic, version;
	u32 listo;                     /* 1 = a card is playing (silence when nothing is sent) */
	char tarjeta[64];              /* what was found: "Intel HDA 8086:xxxx, codec 10ec:xxxx, 2 salidas" */
	char error[96];
	/* PCM: 16-bit samples, 1 or 2 channels, any rate (converted to 48 kHz). Never waits: the frames taken. */
	u32 (*escribir)(const short *pcm, u32 frames, u32 rate, u32 channels);
	u32 (*en_cola)(void);          /* milliseconds still to play */
	void (*vaciar)(void);          /* what is queued, to silence now */
	void (*volumen)(u32 pct);      /* 0..100 */
	/* A WAV file of the data disk (PCM 8/16 bits), played in its own task while everything else goes on. */
	int (*tocar)(const char *nombre);
	void (*parar)(void);
	u32 (*sonando)(void);          /* 1 while a file plays */
	u32 vol;                       /* the volume now, 0..100 */
	u32 pos_ms, total_ms;          /* the file that plays: where it is, how long it is */
};
#endif
