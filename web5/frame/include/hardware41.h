/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Additive RAM descriptor at hardware v1 +472. Includes the unchanged CPU ABI. */
#ifndef SYSAI_HARDWARE41_H
#define SYSAI_HARDWARE41_H
#include "hardware40.h"
#define SYSAI_HW_RAM41_VALID 32u
#define SYSAI_RAM41_DESCRIPTOR_OFFSET 472u
#define SYSAI_RAM41_E820_VALID 1u
#define SYSAI_RAM41_PMM_VALID 2u
#define SYSAI_RAM41_COHERENT 4u
#define SYSAI_RAM41_ERROR_E820 1u
#define SYSAI_RAM41_ERROR_PMM 2u
#define SYSAI_RAM41_ERROR_RELATION 4u
#define SYSAI_RAM41_NO_PERCENT UINT32_MAX
#define SYSAI_RAM41_BP_PER_PERCENT 100u

typedef struct SysaiRam41Descriptor {
    char magic[8];                  /* SYSAIR41 */
    uint16_t version, snapshot_size;/* 1, 512 (pointed snapshot, not descriptor size) */
    uint32_t flags;
    uint64_t snapshot_address, sample, reserved32;
} SysaiRam41Descriptor;

typedef struct SysaiRam41 {
    char magic[8];                  /* SYSAIRM1 */
    uint16_t version, size;         /* 1, 512 */
    uint32_t flags, error, page_size;
    uint64_t sample;
    uint64_t e820_usable_bytes, e820_nonusable_described_bytes;
    uint64_t low_excluded_bytes, above_pmm_limit_bytes, alignment_excluded_bytes;
    uint64_t e820_eligible_bytes;
    uint64_t managed_bytes, free_bytes, occupied_bytes;
    uint64_t reserved_pmm_bytes, assigned_nonfixed_bytes, unmanaged_bytes;
    uint64_t reserved_total_usable_bytes, pmm_limit, protected_outside_pmm_bytes;
    uint64_t pmm_state_pages[8];
    uint32_t usable_bp, managed_bp, unmanaged_bp;
    uint32_t occupied_bp, free_bp, reserved_pmm_bp, assigned_nonfixed_bp;
    uint32_t reserved_total_bp, protected_bp, above_limit_bp;
    uint32_t e820_error, pmm_error;
    uint8_t reserved264[248];
} SysaiRam41;
_Static_assert(sizeof(SysaiRam41Descriptor)==40,"RAM descriptor size");
_Static_assert(SYSAI_RAM41_DESCRIPTOR_OFFSET+sizeof(SysaiRam41Descriptor)==sizeof(SysaiHardware39),"descriptor fits hardware v1");
_Static_assert(sizeof(SysaiRam41)==512,"RAM snapshot size");
_Static_assert(offsetof(SysaiRam41,e820_usable_bytes)==32,"E820 offset");
_Static_assert(offsetof(SysaiRam41,managed_bytes)==80,"PMM offset");
_Static_assert(offsetof(SysaiRam41,pmm_state_pages)==152,"ownership offset");
_Static_assert(offsetof(SysaiRam41,usable_bp)==216,"percent offset");
_Static_assert(offsetof(SysaiRam41,e820_error)==256,"error offset");

/* Invoke the unchanged hw->query_entry before reading. Validate both magics,
 * version/size, descriptor flags and sample. Copy base + RAM snapshots before
 * another query; the pointers are borrowed, privileged and not ring-3 addresses.
 * BP values are floor(part*10000/base). BAD is unavailable, never zero percent.
 */
static inline const SysaiRam41Descriptor *sysai_ram41_descriptor(const SysaiHardware39 *hw) {
    return (const SysaiRam41Descriptor *)((const uint8_t *)hw+SYSAI_RAM41_DESCRIPTOR_OFFSET);
}
static inline const SysaiRam41 *sysai_ram41(const SysaiRam41Descriptor *d) {
    return (const SysaiRam41 *)(uintptr_t)d->snapshot_address;
}
#endif
