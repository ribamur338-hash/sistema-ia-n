/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI hardware inventory v1. Privileged SysV x86-64; little endian.
 * No syscall is added. Pointers belong to supervisor memory.
 */
#ifndef SYSAI_HARDWARE39_H
#define SYSAI_HARDWARE39_H
#include <stdint.h>
#include <stddef.h>
#define SYSAI_HW_ADDRESS 0x6600u
#define SYSAI_HW_RAM_VALID 1u
#define SYSAI_HW_PMM_VALID 2u
#define SYSAI_HW_SCHEDULER_VALID 4u
#define SYSAI_HW_TSC_VALID 8u
#define SYSAI_CPUID1_EDX_TSC (1u<<4)
#define SYSAI_CPUID1_EDX_MMX (1u<<23)
#define SYSAI_CPUID1_EDX_SSE (1u<<25)
#define SYSAI_CPUID1_EDX_SSE2 (1u<<26)
#define SYSAI_CPUID1_ECX_SSE3 (1u<<0)
#define SYSAI_CPUID1_ECX_SSSE3 (1u<<9)
#define SYSAI_CPUID1_ECX_SSE41 (1u<<19)
#define SYSAI_CPUID1_ECX_SSE42 (1u<<20)
#define SYSAI_CPUID1_ECX_AES (1u<<25)
#define SYSAI_CPUID1_ECX_XSAVE (1u<<26)
#define SYSAI_CPUID1_ECX_OSXSAVE (1u<<27)
#define SYSAI_CPUID1_ECX_AVX (1u<<28)
#define SYSAI_CPUID7_EBX_AVX2 (1u<<5)
#define SYSAI_CPUID_EXT_EDX_NX (1u<<20)
#define SYSAI_CPUID_EXT_EDX_LONG_MODE (1u<<29)

typedef struct SysaiHardware39 {
    char magic[8];                    /* SYSAIH39 */
    uint16_t version, size;           /* 1, 512 */
    uint32_t ready;
    uint32_t max_basic, signature, leaf1_ebx, max_extended;
    char vendor[16];                  /* NUL terminated */
    uint32_t leaf1_ecx, leaf1_edx;
    uint32_t leaf7_ebx, leaf7_ecx, leaf7_edx;
    uint32_t ext1_ecx, ext1_edx, brand_valid;
    uint8_t reserved80[48];
    uint64_t sample;
    uint64_t firmware_usable_bytes, usable_above_1m_bytes;
    uint64_t managed_pages, free_pages, occupied_pages;
    uint64_t user_preemptions, user_resumptions, tsc;
    uint64_t managed_bytes, free_bytes, occupied_bytes;
    uint32_t address_bits;           /* CPUID 80000008:EAX raw */
    uint32_t reserved228;
    uint32_t snapshot_flags, reserved236;
    uint64_t query_entry, init_entry;
    char brand[49];
    uint8_t reserved305[207];
} SysaiHardware39;
typedef const SysaiHardware39 *(*SysaiHardwareQuery39)(void);
_Static_assert(sizeof(SysaiHardware39)==512,"hardware ABI size");
_Static_assert(offsetof(SysaiHardware39,sample)==128,"snapshot offset");
_Static_assert(offsetof(SysaiHardware39,query_entry)==240,"entry offset");
_Static_assert(offsetof(SysaiHardware39,brand)==256,"brand offset");
#endif
