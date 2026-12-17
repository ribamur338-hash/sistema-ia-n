/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_FRAME68_H
#define SYSAI_FRAME68_H
#include <stdint.h>
#define SYSAI_FRAME68_ADDRESS 0x9400u
#define SYSAI_FRAME68_MAGIC 0x3842464941535953ull
/* Supervisor-only ABI v1. Colors are 0x00RRGGBB; coordinates are unsigned.
 * Pixel returns 0 outside the mode. Rect clips partial intersections. */
typedef int (*SysaiPixel68)(uint32_t x,uint32_t y,uint32_t rgb);
typedef int (*SysaiRect68)(uint32_t x,uint32_t y,uint32_t width,uint32_t height,uint32_t rgb);
struct Frame68Info {
 uint64_t magic;uint32_t version,ready,error,mode;
 uint32_t width,height,pitch,bpp;uint64_t physical,virt,bytes;
 uint32_t rs,rp,gs,gp,bs,bp;
 uint64_t pixel_api,rect_api,pixels,rejected,shadow;
 uint32_t cursor,console_y,console_x,pt_count;uint64_t pt[16];uint32_t test_pass;uint64_t render_target;uint32_t pat_wc;
};
#endif
