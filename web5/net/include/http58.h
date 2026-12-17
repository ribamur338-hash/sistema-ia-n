/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_HTTP58_H
#define SYSAI_HTTP58_H
#include <stdint.h>
#define HTTP58_ADDRESS 0x88f40u
#define HTTP58_BASE 0x170000u
#define HTTP58_MAX_PAGES 8u
#define HTTP58_MAGIC 0x3835484941535953ull
struct Http58Control {
 uint64_t magic;uint32_t version,size,state,error,loads,failures;
 uint64_t bytes,pages,entry,original_pte[8],tcp[7];uint32_t busy,owned;uint64_t client_get_api;
};
_Static_assert(sizeof(struct Http58Control)==192,"HTTP58 control ABI");
static inline volatile struct Http58Control *http58(void){return (void *)HTTP58_ADDRESS;}
/* Resident reference extension occupies the reserved gap before the v1 control. */
#define HTTP60_REFS_ADDRESS 0x88f30u
struct Http60Refs {uint32_t refs,operation_ref,refs_peak,ref_error;};
_Static_assert(sizeof(struct Http60Refs)==16,"reference extension size");
_Static_assert(HTTP60_REFS_ADDRESS+sizeof(struct Http60Refs)==HTTP58_ADDRESS,"reference boundary");
static inline volatile struct Http60Refs *http60_refs(void){return (void *)HTTP60_REFS_ADDRESS;}
#endif
