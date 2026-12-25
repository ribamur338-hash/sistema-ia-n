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
	/* Version 2 (2026-12-21, the voice mode for a blind user): the microphone. The codec's ADC is joined to the mic
	 * jack (or the line in) and an input stream fills a ring at 48 kHz; every 2 ms it becomes 16 kHz mono for oir(). */
	u32 entrada;                   /* 1 = an input was found */
	volatile u32 enchufado;        /* the jack says a plug is in (1), or it cannot tell (2); 0 = nothing plugged */
	char micro[48];                /* "microfono 0x18" / "entrada de linea 0x1a" */
	int (*escuchar)(u32 on);       /* the input stream on (1) or off (0); 1 = done */
	u32 (*oir)(short *pcm, u32 max);   /* 16 kHz mono since the last call (the oldest are lost past 30 s) */
	volatile u32 nivel;            /* the loudest sample of the last 100 ms, 0..32767 */
	/* Version 3 (2026-12-22): the microphone's own volume, 0..100 (50 = as it comes, 100 = four times), and both kept
	 * on the data disk (Sistema/sonido.txt) from one day to the next. */
	volatile u32 vol_mic;
	void (*volumen_mic)(u32 pct);
	int (*guardar)(void);
	/* Version 4 (2026-12-23, the voice mode hears while the system speaks: "para"): oir with, for each sample,
	 * what the speakers were playing at that moment, so the system's own voice can be taken away from what it hears. */
	u32 (*oir2)(short *pcm, short *altavoz, u32 max);
};
#endif
