/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* MAQUETA: the browser's layout with CSS, inside JS.BIN (user, 2026-11-12: "no se ve igual que en Chrome,
 * no enmarca, continua con la verticalidad"). NAV.BIN keeps its own one-pass layout as the way back.
 * NAV fills a MqJob with its arena's tables; the engine builds the document tree, reads the page's styles
 * (<style>, style="", and the external sheets NAV fetched into the CSS buffer), cascades them, and lays out
 * blocks, lines, floats, flex rows, grids and tables. It writes the same items NAV already draws, plus boxes
 * (background and border) and a colour per text run. Everything the page sends is data: nothing runs. */
#ifndef SYSAI_MAQUETA_H
#define SYSAI_MAQUETA_H
#include <stdint.h>
/* NAV's own records (nav/apps/html.h), same layout. */
#define MQ_BOLD 1u
#define MQ_ULINE 2u
#define MQ_LINK 4u
#define MQ_HEAD 8u
#define MQ_RULE 16u
#define MQ_IMAGE 32u
#define MQ_MONO 64u
#define MQ_INPUT 128u
/* A box: background colour in off (MQ_NONE: none), border colour in len (bit 24: there is a border), border
 * width in scale and its sides in img (1 top, 2 right, 4 bottom, 8 left). MQ_MONO is never on text from here. */
#define MQ_BOX (MQ_RULE|MQ_MONO)
#define MQ_NONE 0xFFFFFFFFu
#define MQ_HAS_BORDER 0x1000000u
/* A text run with its own colour: img = low 16 bits, pad[0] = high 8 bits, pad[1] = 1. */
struct MqItem {int32_t x,y;uint32_t w,h,off,len;uint16_t link,img;uint8_t scale,flags;uint8_t pad[2];};
_Static_assert(sizeof(struct MqItem)==32,"NAV's struct Item");
struct MqPicture {char url[192];uint32_t state,w,h,tries;uint32_t *px;};
enum {MQ_P_PENDING,MQ_P_READY,MQ_P_FAILED};
struct MqField {char name[48],value[192];uint16_t form;uint8_t kind,keep;};
enum {MQ_F_HIDDEN,MQ_F_TEXT,MQ_F_SUBMIT};
#define MQ_MAGIC 0x3151414du /* "MAQ1" */
#define MQ_SHEETS 8u
struct MqJob {
 uint32_t magic,size;
 const uint8_t *html;uint32_t n,width;const char *base;char *title;
 struct MqItem *items;uint32_t max_items;uint8_t *text;uint32_t max_text;
 char (*links)[192];uint32_t max_links;struct MqPicture *pics;uint32_t max_pics;
 struct MqField *fields;uint32_t max_fields;char (*forms)[192];uint32_t max_forms;
 /* External sheets already fetched by NAV, one after another; and the ones the page asks for. */
 const uint8_t *css;uint32_t css_len,nsheets;char sheets[MQ_SHEETS][192];
 void (*yield)(void);
 /* In and out: NAV's counters. known: fields that keep what was typed across relayouts. */
 uint32_t nitems,ntext,nlinks,npics,nfields,nforms,known,doc_h;
 /* Out: what the engine did, for the status line. */
 uint32_t elements,rules,error;
};
/* The engine's door: second jump of JS.BIN's entry table; the bytes at +16 say it is there. */
#define MQ_ENTRY_OFF 8u
#define MQ_SIGN_OFF 16u
#define MQ_SIGN 0x3141544555514d41ull /* "AMQUETA1" */
typedef uint32_t (*MqLayout)(struct MqJob *job);
/* The picture decoders (js/imagen.c): third jump, at +24 (the same mark at +16 says it is there).
 * NAV lends its picture area [top, end); the pixels stay there and top comes back moved. */
#define IMG_ENTRY_OFF 24u
#define IMG_MAGIC 0x31474d49u /* "IMG1" */
/* frames and delay (1/100 s) since 2026-11-13: animated GIFs. NAV sets frames to 1 before the call. */
struct ImgJob {uint32_t magic,len;const uint8_t *data;uint64_t top,end;void (*yield)(void);uint32_t w,h;uint32_t *px;uint32_t frames,pad2;uint16_t delay[48];};
typedef uint32_t (*ImgDecode)(struct ImgJob *job);
/* Where NAV keeps both jobs: the start of the CSS area (js/jsmapa.h); the sheets' text from +4096. */
#define MQ_JOB_AT 0u
#define IMG_JOB_AT 3072u
#endif
