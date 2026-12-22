/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* A laptop's own microphone, when it is not behind the HD Audio card ("micro.interno", MICAMD.MOD): AUDIO.MOD hears
 * from it. 48 kHz, 2 channels, 32 bits, in a ring; pos() = bytes since it was switched on. */
#ifndef NUCLEO2_MICINT_H
#define NUCLEO2_MICINT_H
#define MICINT_MAGIC 0x3143494du /* "MIC1" */
struct MicInt { u32 magic, bytes; const volatile int *anillo; int (*encender)(u32 on); u32 (*pos)(void); };
#endif
