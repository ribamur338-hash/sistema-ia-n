/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_APP80_H
#define SYSAI_APP80_H
#include "app79.h"
#define APP_EVENT_NOTIFY 1
#define APP_EVENT_WAIT 2
/* Grants are independent of shared-memory permissions; both are required.
   Wait returns 1, or negative errno after denial/cancellation. No polling. */
static inline int64_t app_event_grant(uint64_t handle,uint64_t token,uint64_t rights){return heap78_call(17,handle,token,rights);}
static inline int64_t app_event_notify(uint64_t handle,uint64_t token){return heap78_call(18,handle,token,0);}
static inline int64_t app_event_wait(uint64_t handle){return heap78_call(19,handle,0,0);}
#endif
