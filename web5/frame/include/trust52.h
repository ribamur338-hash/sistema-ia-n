/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_TRUST52_H
#define SYSAI_TRUST52_H
#include <stdint.h>
#define ROOT52_INFO 0x88c00u
#define ROOT52_MAGIC 0x3235545249415953ull
#define ROOT52_DER_MAX 2048u
struct Root52Info {
 uint64_t magic;uint32_t version,size,ready,error,count,active;
 uint64_t generation,mutations,reads,reserved;
 uint32_t capacity,max_capacity,bank_sectors,disk_sectors;
 uint32_t pending,authorized,package_count,package_added;uint64_t approval_until;
};
_Static_assert(sizeof(struct Root52Info)==104,"Root52 ABI");
void trust52_prepare(void);
int trust52_apply(void *);
void trust52_command(void (*)(unsigned),const char *);
#endif
