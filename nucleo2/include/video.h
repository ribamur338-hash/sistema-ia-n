/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The video service VIDEO.MOD publishes as "video" (2026-11-21, user: video is part of the system; programs that need
 * it come here). FFmpeg inside (MP4/MOV, MKV/WebM, AVI, MPEG-PS/TS, OGG; H.264, HEVC, VP8, VP9, MPEG-1/2/4, MJPEG,
 * Theora; the sound through AUDIO.MOD: AAC, MP3, Opus, Vorbis, FLAC, PCM). A file plays in its own task, scaled into
 * the given part of the screen, the picture following the sound's clock. Messages go to error[]. */
#ifndef NUCLEO2_VIDEO_H
#define NUCLEO2_VIDEO_H
#define VIDEO_MAGIC 0x4f444956u /* "VIDO" */
struct Video {
	u32 magic, version;
	char error[96];
	/* NAME of the data disk into x, y, w, h of the screen (w = 0: the whole screen). 1 = it started. */
	int (*tocar)(const char *nombre, u32 x, u32 y, u32 w, u32 h);
	void (*parar)(void);
	void (*pausa)(void);           /* pauses, or goes on */
	void (*saltar)(int segundos);  /* forwards or back */
	u32 (*sonando)(void);          /* 1 while a file plays (also when paused) */
	volatile u32 pos_ms, total_ms, ancho, alto, pausado;
	char formato[64];              /* "h264 1280x720, aac 48000 Hz" */
};
#endif
