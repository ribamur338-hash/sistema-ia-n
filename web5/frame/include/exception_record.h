/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Diagnostico volatil System AI 0.07. El encabezado C es documental. */
#ifndef SYSTEMAI_EXCEPTION_RECORD_H
#define SYSTEMAI_EXCEPTION_RECORD_H
#include <stdint.h>
#define SYSTEMAI_EXCEPTION_RECORD_ADDRESS 0xE200u
#define SYSTEMAI_IDT_ADDRESS 0x90000u
struct SystemAIExceptionRecordV1 {
    char magic[8];                    /* SYSAIEXC */
    uint16_t version, size;            /* 1,128 */
    uint32_t state;                    /* 0 none,1 recording,2 halted,3 nested */
    uint32_t count, vector;            /* 16,20 */
    uint32_t has_cpu_error, idt_loaded; /* 24,28 */
    uint64_t error, fault_rip, cs, rflags; /* 32..56 */
    uint64_t cr2;                      /* 64: valid for vector 14 only */
    uint64_t normalized_frame_address; /* 72: vector,error,RIP,CS,RFLAGS */
    uint64_t diagnostic_stack_top;     /* 80: ordinary=0x98000; DF=IST1 entry RSP */
    uint64_t idt_address, idt_limit;    /* 88,96 */
    uint64_t interrupted_rsp;           /* 104: CPU saved RSP */
    uint64_t observed_cr2;             /* 112: CR2 snapshot, includes DF delivery */
    uint64_t task_register_selector;   /* 120: STR value */
};
_Static_assert(sizeof(struct SystemAIExceptionRecordV1)==128,"exception record ABI");
/* PF console decodes P, W/R, U/S, RSVD, I/D; raw CPU error unchanged.
   Guards: IST1 [0x98000,0x99000), diagnostic [0x93000,0x94000). */
/* No recovery interface: critical handlers never IRETQ to the faulting code.
   UD has no CPU error code; stored zero is synthetic and has_cpu_error is 0. */
#endif
