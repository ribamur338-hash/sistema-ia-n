/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ABI de datos del nucleo, x86-64 little-endian. Sin motor de IA todavia. */
#ifndef SYSTEMAI_HARDWARE_INFO_H
#define SYSTEMAI_HARDWARE_INFO_H
#include <stdint.h>
#define SYSTEMAI_HW_ADDRESS 0x6000u
#define SYSTEMAI_E820_HEADER_ADDRESS 0x5000u
#define SYSTEMAI_HW_VERSION 1u
#define SYSTEMAI_HW_VENDOR_VALID 1u
#define SYSTEMAI_HW_BRAND_VALID 2u
#define SYSTEMAI_HW_E820_COMPLETE 4u
#define SYSTEMAI_HW_E820_PRESENT 8u
#define SYSTEMAI_HW_RAM_ACCOUNTING_VALID 16u

struct SystemAIE820Entry {
    uint64_t base, length;
    uint32_t type, attributes;
};
struct SystemAIE820Header {
    char magic[4];
    uint16_t count, status, stride, capacity;
    uint32_t reserved;
};
struct SystemAIHardwareInfoV1 {
    char magic[8];                   /* 0: SYSAIHW followed by NUL */
    uint16_t version, size;           /* 8,10: version 1; 128 bytes */
    uint32_t flags;                   /* 12: validity flags above */
    char cpu_vendor[13];              /* 16: CPUID EBX:EDX:ECX, NUL */
    uint8_t reserved_vendor[3];
    char cpu_brand[49];               /* 32: leaves 80000002..4, NUL */
    uint8_t reserved_brand[7];
    uint32_t cpuid_max_basic;         /* 88 */
    uint32_t cpuid_max_extended;      /* 92 */
    uint32_t cpuid_signature;         /* 96: CPUID.1:EAX */
    uint32_t e820_physical_address;   /* 100: 0x5010, map not owned */
    uint16_t e820_count, e820_stride;  /* 104,106 */
    uint16_t e820_status, reserved;   /* 108,110 */
    uint64_t firmware_usable_bytes;   /* 112: enabled E820 type 1 */
    uint64_t available_after_boot_reservation_bytes; /* 120 */
};
_Static_assert(sizeof(struct SystemAIE820Entry)==24,"E820 ABI size");
_Static_assert(sizeof(struct SystemAIE820Header)==16,"E820 header ABI size");
_Static_assert(sizeof(struct SystemAIHardwareInfoV1)==128,"hardware ABI size");
static inline const volatile struct SystemAIHardwareInfoV1 *systemai_hardware_info(void) {
    return (const volatile struct SystemAIHardwareInfoV1 *)(uintptr_t)SYSTEMAI_HW_ADDRESS;
}
/* Solo leer totales si RAM_ACCOUNTING_VALID; no implica paginas ya mapeadas.
   E820 status: 0 unavailable, 1 complete, 2 truncated, 3 invalid response.
   Invalid/overlapping/unsorted/overflowing maps leave accounting invalid.
   El mapa y la estructura son RAM volatil, validos durante este arranque. */
#endif
