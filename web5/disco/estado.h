/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Multitasking, stage 1 (user, 2026-11-12: "multitarea, es muy importante"): each full-screen program keeps
 * its work in a slot of its own, so leaving it and coming back finds it as it was. Esc, a click outside or a
 * function key put it away; its own X closes it and drops the slot. MONDAT.BIN shows the kept ones in the bar.
 * Until the kernel hands out memory (stage 2), the slots live at the end of the module-pack area, which the
 * pack itself may not reach (build_web5.py checks it). Every boot reads that area from disk again, and a
 * checksum keeps old bytes from passing for a slot. Kernel-only memory, like the rest of the first 2 MiB. */
#ifndef SYSAI_ESTADO_H
#define SYSAI_ESTADO_H
#pragma clang diagnostic ignored "-Wunused-function"
#define SLOTS_OFF 0xC0000ull
#define SLOTS_KVA (BIG_KVA+SLOTS_OFF)
#define SLOT_BYTES 0x8000u
#define SLOT_HEAD 64u
enum {SLOT_CALC,SLOT_DAMAS,SLOT_AJEDREZ,SLOT_ARCHIVOS,SLOT_EDITOR,SLOTS};
_Static_assert(SLOTS_OFF+SLOTS*SLOT_BYTES<=0xEF000ull,"slots stop before the AI status page");
#define SLOT_MAGIC 0x544f4c53u /* "SLOT" */
struct SlotHead {unsigned magic,bytes,sum,order;char name[16];char line[24];};
_Static_assert(sizeof(struct SlotHead)<=SLOT_HEAD,"slot head");
static volatile struct SlotHead *slot_head(unsigned i){return (volatile struct SlotHead *)(SLOTS_KVA+(unsigned long long)i*SLOT_BYTES);}
static unsigned char *slot_data(unsigned i){return (unsigned char *)(SLOTS_KVA+(unsigned long long)i*SLOT_BYTES+SLOT_HEAD);}
static unsigned slot_sum(const unsigned char *p,unsigned n){unsigned h=2166136261u;for(unsigned i=0;i<n;i++)h=(h^p[i])*16777619u;return h;}
/* The kept work, or 0 when there is none (or it is not this program's, or not whole). */
static int slot_get(unsigned i,void *to,unsigned n){
 volatile struct SlotHead *h=slot_head(i);if(i>=SLOTS||h->magic!=SLOT_MAGIC||h->bytes!=n||n>SLOT_BYTES-SLOT_HEAD)return 0;
 const unsigned char *d=slot_data(i);if(slot_sum(d,n)!=h->sum)return 0;
 unsigned char *o=to;for(unsigned k=0;k<n;k++)o[k]=d[k];return 1;
}
/* name: what the bar shows; line: the console order that brings it back. */
static void slot_put(unsigned i,const char *name,const char *line,const void *from,unsigned n){
 if(i>=SLOTS||n>SLOT_BYTES-SLOT_HEAD)return;volatile struct SlotHead *h=slot_head(i);h->magic=0;
 unsigned char *d=slot_data(i);const unsigned char *s=from;for(unsigned k=0;k<n;k++)d[k]=s[k];
 unsigned k=0;for(;k<15&&name[k];k++)h->name[k]=name[k];h->name[k]=0;
 k=0;for(;k<23&&line[k];k++)h->line[k]=line[k];h->line[k]=0;
 unsigned top=0;for(unsigned j=0;j<SLOTS;j++)if(slot_head(j)->magic==SLOT_MAGIC&&slot_head(j)->order>top)top=slot_head(j)->order;
 h->order=top+1;h->bytes=n;h->sum=slot_sum(d,n);h->magic=SLOT_MAGIC;
}
static void slot_drop(unsigned i){if(i<SLOTS)slot_head(i)->magic=0;}
static int slot_live(unsigned i){volatile struct SlotHead *h=slot_head(i);return i<SLOTS&&h->magic==SLOT_MAGIC&&h->bytes<=SLOT_BYTES-SLOT_HEAD&&slot_sum(slot_data(i),h->bytes)==h->sum;}
#endif
