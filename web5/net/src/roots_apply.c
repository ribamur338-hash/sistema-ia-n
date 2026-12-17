/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Replaces trust52_apply: loads root certificates embedded in the kernel image instead
 * of reading the dedicated ATA root disk, which does not exist on a real PC. Calls the
 * same wolfSSL routines scan() uses, at their fixed addresses in the linked TLS module. */
#include <stdint.h>
#include "../include/trust52.h"
#include "roots_table.h"
typedef int (*AllocCopyDerFn)(void **,const void *,uint32_t,int,void *);
typedef int (*AddCaFn)(void *,void **,int,int);
__attribute__((section(".text.entry"))) int roots_apply(void *ctx){
 volatile struct Root52Info *r=(void *)ROOT52_INFO;uint32_t loaded=0;
 for(uint32_t i=0;i<ROOT_COUNT;i++){
  void *der=0;
  if(((AllocCopyDerFn)0x245044ull)(&der,(const void *)root_address(i),root_length(i),6,0))return 0;
  if(((AddCaFn)0x22a59cull)(*(void **)((char *)ctx+0x48),&der,1,0)!=1)return 0;
  loaded++;
 }
 r->ready=1;r->error=0;r->count=loaded;r->reads++;return 1;
}
