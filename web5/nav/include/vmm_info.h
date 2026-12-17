/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ABI VMM v1, x86-64 little endian. No motor de IA en esta version. */
#ifndef SYSTEMAI_VMM_INFO_H
#define SYSTEMAI_VMM_INFO_H
#include <stdint.h>
#define SYSTEMAI_VMM_INFO_ADDRESS 0xD000u
#define SYSTEMAI_VMM_BASE 0x40000000u
#define SYSTEMAI_VMM_END  0x40200000u
#define SYSTEMAI_VMM_READONLY 0u
#define SYSTEMAI_VMM_READWRITE 2u
#define SYSTEMAI_VMM_READ_EXECUTE 8u /* ABI permission, not hardware PWT */
struct SystemAIVmmInfoV1 {
    char magic[8];                      /* SYSAIVMM */
    uint16_t version, size;              /* 1,128 */
    uint32_t ready;
    uint64_t arena_base, arena_end;       /* 16,24 */
    uint64_t pd_physical, pt_physical;    /* 32,40 */
    uint64_t mapped_pages, capacity_pages; /* 48,56 */
    uint64_t invlpg_count;               /* 64 */
    uint32_t last_error, table_pages;    /* 72,76 */
    uint64_t map_entry, unmap_entry, query_entry, info_entry; /* 80..104 */
    uint64_t cr3_reload_count, kernel_rx_pages;  /* 112,120 */
};
_Static_assert(sizeof(struct SystemAIVmmInfoV1)==128,"VMM ABI size");
/* Native entry addresses use register ABI in vmm_abi.md, NOT Windows x64 ABI.
   Header is documentation; a compiled C caller has not been verified. */
#endif
