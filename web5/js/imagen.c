/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The browser's picture decoders (JPEG, PNG, GIF), moved from NAV.BIN into JS.BIN on 2026-11-12: NAV.BIN may
 * only have 11 code pages and the layout with CSS needed the room. Same code (nav/apps/img.h); the pixels still
 * go to NAV's own picture area, which NAV lends for each call through the ImgJob. */
#include <stdint.h>
#include "maqueta.h"
#include "../nav/apps/img.h"
static struct ImgJob *IJ;
static void *img_alloc(u32 n){n=(n+15)&~15u;if(IJ->top+n>IJ->end)return 0;void *p=(void *)IJ->top;IJ->top+=n;return p;}
static u64 img_mark(void){return IJ->top;}
static void img_release(u64 m){IJ->top=m;}
static void img_yield(void){if(IJ->yield)IJ->yield();}
__attribute__((used,noinline)) uint32_t img_decode_impl(struct ImgJob *job){
 if(!job||job->magic!=IMG_MAGIC||!job->data||job->top>job->end)return 0;
 IJ=job;struct Image im;
 if(!image_decode(job->data,job->len,&im))return 0;
 job->w=im.w;job->h=im.h;job->px=im.px;job->frames=im.frames;for(u32 i=0;i<im.frames&&i<48;i++)job->delay[i]=im.delay[i];return 1;
}
/* Inflate for the browser's own connections (js/red/red.c: gzip and deflate bodies), on its own scratch. */
static uint8_t inflate_area[4096] __attribute__((aligned(16)));
int js_inflate(const u8 *in,u32 n,u8 *out,u32 cap,u32 *used){
 struct ImgJob job;struct ImgJob *keep=IJ;job.top=(u64)inflate_area;job.end=(u64)inflate_area+sizeof(inflate_area);job.yield=0;IJ=&job;
 int ok=inflate_raw(in,n,out,cap,used);IJ=keep;return ok;
}
