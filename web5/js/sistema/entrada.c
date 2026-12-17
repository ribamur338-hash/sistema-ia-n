/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* JS.BIN's door for the browser (CPL3). The first bytes of the code are jumps (js/jsmapa.h, JS_ENTRY_*).
 * The engine runs on its own stack, under its code page: the browser's own stack is only 32 KB.
 * Its clock: the time JSCARGA.BIN left in JsInfo, moved on with the processor's counter. */
#include <stdint.h>
#include "../pagina.h"
#include "../jsmapa.h"
#include "../maqueta.h"
#include "../fuente.h"
#include "../libc/libc.h"
/* The engine's stack ends where its code starts (JS_STACK_TOP_OFF == JS_CODE_OFF); on nucleo2 that address is
 * only known at run time. */
#ifdef NUCLEO2_MOTOR
#define N2_STACK "leaq js_n2_base(%rip),%rsp"
#else
#define N2_STACK "movabsq $0x97600000,%rsp"
#endif
#define INFO ((const volatile struct JsInfo *)JS_UVA(JS_INFO_OFF))
static uint64_t tsc(void){uint32_t lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (uint64_t)hi<<32|lo;}
static long long now(void){const volatile struct JsInfo *i=INFO;uint64_t hz=i->tsc_hz?i->tsc_hz:3000000000ull;return (long long)(i->unix_ms+(tsc()-i->tsc0)/(hz/1000));}
static int ready;
__attribute__((used,noinline)) unsigned js_page_impl(unsigned char *html,unsigned len,unsigned cap){
 if(INFO->ready!=JS_READY)return len;
 /* The variables are fresh at every opening of the browser, so this runs once per opening. */
 if(!ready){if(!js_page_init((void *)JS_UVA(JS_HEAP_OFF),JS_QJS_BYTES,now))return len;ready=1;}
 unsigned r=js_page_core(html,len,cap,3000);
 /* 2026-12-04: the AI's engine ran thousands of codes on one start; its memory never merges freed blocks, ran out
  * ("out of memory") and QuickJS was left broken (page fault on the HP). After a failed allocation, or with the
  * arena nearly all carved, the next call starts the engine afresh on a clean arena. */
 if(sysai_libc_fails()||sysai_libc_carved()>JS_QJS_BYTES-JS_QJS_BYTES/8)ready=0;
 return r;
}
__attribute__((naked)) unsigned js_page_entry(unsigned char *html __attribute__((unused)),unsigned len __attribute__((unused)),unsigned cap __attribute__((unused))){
 __asm__("pushq %rbx\nmovq %rsp,%rbx\n" N2_STACK "\nsubq $64,%rsp\ncall js_page_impl\nmovq %rbx,%rsp\npopq %rbx\nret\n");
}
#ifndef NUCLEO2_MOTOR
_Static_assert(JS_UVA(JS_STACK_TOP_OFF)==0x97600000ull,"the stack in js_page_entry");
#endif
/* The browser's layout with CSS (js/maqueta.c), on the same stack. */
uint32_t mq_layout_impl(struct MqJob *job);
__attribute__((naked)) uint32_t mq_entry(struct MqJob *job __attribute__((unused))){
 __asm__("pushq %rbx\nmovq %rsp,%rbx\n" N2_STACK "\nsubq $64,%rsp\ncall mq_layout_impl\nmovq %rbx,%rsp\npopq %rbx\nret\n");
}
/* The picture decoders (js/imagen.c), on the same stack. */
uint32_t img_decode_impl(struct ImgJob *job);
__attribute__((naked)) uint32_t img_entry(struct ImgJob *job __attribute__((unused))){
 __asm__("pushq %rbx\nmovq %rsp,%rbx\n" N2_STACK "\nsubq $64,%rsp\ncall img_decode_impl\nmovq %rbx,%rsp\npopq %rbx\nret\n");
}
/* The browser's own connections (js/red/red.c), on the same stack. */
struct NetJob;
uint32_t red_impl(struct NetJob *job);
__attribute__((naked)) uint32_t red_entry(struct NetJob *job __attribute__((unused))){
 __asm__("pushq %rbx\nmovq %rsp,%rbx\n" N2_STACK "\nsubq $64,%rsp\ncall red_impl\nmovq %rbx,%rsp\npopq %rbx\nret\n");
}
/* NAV's text runs with TrueType letters (js/fuente.c), on the same stack. */
__attribute__((naked)) uint32_t fu_entry(struct FuJob *job __attribute__((unused))){
 __asm__("pushq %rbx\nmovq %rsp,%rbx\n" N2_STACK "\nsubq $64,%rsp\ncall fu_draw\nmovq %rbx,%rsp\npopq %rbx\nret\n");
}
/* Jumps at +0 (scripts), +8 (layout), +24 (pictures), +32 (connections) and +48 (letters); at +16 the mark that
 * says the layout and the pictures are there (js/maqueta.h), at +40 the one for the connections (js/red/red.h),
 * at +56 the one for the letters (js/fuente.h). */
__attribute__((naked,section(".text.entry"))) void js_entries(void){__asm__(".globl js_n2_base\n.hidden js_n2_base\njs_n2_base:\njmp js_page_entry\n.p2align 3\njmp mq_entry\n.p2align 3\n.quad 0x3141544555514d41\njmp img_entry\n.p2align 3\njmp red_entry\n.p2align 3\n.quad 0x3154454e42455757\njmp fu_entry\n.p2align 3\n.quad 0x3153455445554546\n");}
_Static_assert(FU_ENTRY_OFF==48&&FU_SIGN_OFF==56&&FU_SIGN==0x3153455445554546ull,"the jumps above");
