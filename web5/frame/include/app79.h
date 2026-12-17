/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_APP79_H
#define SYSAI_APP79_H
#include "app78.h"
/* Negative errno on failure. Rights: 0 revoke, 1 read, 2 read/write.
   Target tokens bind a live slot to its generation; no inherited grants. */
static inline int64_t app_shared_create(uint64_t pages){return heap78_call(11,pages,0,0);}
static inline int64_t app_shared_grant(uint64_t handle,uint64_t token,uint64_t rights){return heap78_call(12,handle,token,rights);}
static inline int64_t app_shared_map(uint64_t handle){return heap78_call(13,handle,0,0);}
static inline int64_t app_shared_unmap(uint64_t handle){return heap78_call(14,handle,0,0);}
static inline int64_t app_shared_release(uint64_t handle){return heap78_call(15,handle,0,0);}
static inline int64_t app_process_token(uint64_t slot){return heap78_call(16,slot,0,0);}
#endif
