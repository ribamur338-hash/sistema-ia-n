/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native entropy provider v1. Supervisor SysV AMD64, UP, non-blocking. */
#ifndef SYSAI_ENTROPY481_H
#define SYSAI_ENTROPY481_H
#include <stdint.h>
#define SYSAI_ENTROPY481_ADDRESS 0x8a800u
#define SYSAI_ENTROPY481_MAGIC 0x31474e5249415953ull
#define SYSAI_ENTROPY481_MAX 256u
enum Entropy481State {R481_IDLE,R481_ABSENT,R481_READY,R481_WAIT,R481_FAILED,R481_STOPPED};
enum Entropy481Error {R481_OK,R481_NO_SOURCE,R481_INVENTORY,R481_UNSUPPORTED,R481_PCI,R481_BUSY,R481_MEMORY,R481_QUEUE,R481_AGAIN,R481_ARGUMENT,R481_TIMEOUT,R481_DEVICE,R481_DMA_RETAINED};
struct Entropy481Info {
 uint64_t magic;uint32_t version,size,state,error,bdf,io,queue_size,available,pending,source;
 uint64_t ticks,deadline,requests,delivered,received,failures,generation,queue_pa;
 uint64_t init_api,get_api,poll_api,stop_api,info_api,reserved;
};
_Static_assert(sizeof(struct Entropy481Info)==160,"entropy v1 ABI");
typedef int (*SysaiEntropyInit)(void);
/* 1: exactly n fresh source bytes written. 0: failure, destination unchanged. */
typedef int (*SysaiEntropyGet)(uint8_t *,uint32_t);
typedef int (*SysaiEntropyPoll)(void);
typedef int (*SysaiEntropyStop)(void);
typedef const volatile struct Entropy481Info *(*SysaiEntropyInfo)(void);
#endif
