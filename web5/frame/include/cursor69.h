/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_CURSOR69_H
#define SYSAI_CURSOR69_H
#include <stdint.h>
#define SYSAI_CURSOR69_ADDRESS 0x9700u
#define SYSAI_CURSOR69_SAVED 0x9800u
#define SYSAI_CURSOR69_MAGIC 0x3936434941535953ull
#define CURSOR69_WIDTH 16u
#define CURSOR69_HEIGHT 24u
/* Supervisor-only diagnostic state. Hotspot uses full-screen coordinates;
 * the sprite is clipped at the right/bottom edges. No mouse events consumed. */
struct Cursor69Info {
 uint64_t magic;uint32_t version,enabled,visible,x,y,sprite_width,sprite_height,mouse_ready;
 uint64_t last_x,last_y,packets,moves,draws,restores,background_updates,saved;
 uint32_t screen_width,screen_height,error,reserved;
};
#endif
