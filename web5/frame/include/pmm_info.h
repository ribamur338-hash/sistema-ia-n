/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ABI PMM v1 conservada en System AI 0.17; little-endian, x86-64. */
#ifndef SYSTEMAI_PMM_INFO_H
#define SYSTEMAI_PMM_INFO_H
#include <stdint.h>
#define SYSTEMAI_PMM_ADDRESS 0x6100u
#define SYSTEMAI_PMM_PAGE_BYTES 4096u
#define SYSTEMAI_PMM_READY 1u
#define SYSTEMAI_PMM_PROTECTED 0u
#define SYSTEMAI_PMM_FREE 1u
#define SYSTEMAI_PMM_RESERVED 2u
#define SYSTEMAI_PMM_TABLE_PINNED 3u
#define SYSTEMAI_PMM_MAPPED 4u
#define SYSTEMAI_PMM_SHARED_PINNED 5u
#define SYSTEMAI_PMM_KERNEL_PINNED 6u
struct SystemAIPmmInfoV1 {
    char magic[8];                    /* 0: SYSAIPMM */
    uint16_t version, size;            /* 8,10: 1,128 */
    uint32_t flags;                    /* 12: READY */
    uint32_t page_bytes, capacity_pages; /* 16,20 */
    uint64_t managed_pages;            /* 24 */
    uint64_t free_pages;               /* 32 */
    uint64_t allocated_pages;          /* 40 */
    uint64_t states_address;           /* 48: 0x10000, read-only to clients */
    uint64_t states_bytes;             /* 56: 262144 */
    uint64_t physical_limit_exclusive; /* 64: 1 GiB */
    uint64_t boot_reservation_end;     /* 72: 1 MiB */
    uint32_t next_hint, last_error;    /* 80,84 */
    uint64_t alloc_entry, free_entry, reserve_entry, query_entry; /* 88..112 */
    uint64_t first_eligible_physical_page; /* 120 */
};
_Static_assert(sizeof(struct SystemAIPmmInfoV1)==128,"PMM ABI size");
static inline const volatile struct SystemAIPmmInfoV1 *systemai_pmm_info(void) {
    return (const volatile struct SystemAIPmmInfoV1 *)(uintptr_t)SYSTEMAI_PMM_ADDRESS;
}
/* Entry addresses use the native AMD64 register ABI described in pmm_abi.md.
   Do not call them with the Windows x64 ABI. Header not compiler-tested yet.
   All returned pages are PHYSICAL addresses, not mapped pointers. */
#endif
