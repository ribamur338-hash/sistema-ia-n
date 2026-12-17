/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_INTENT81_H
#define SYSAI_INTENT81_H
#include <stdint.h>
#define INTENT81_MAGIC 0x3138544e49414953ull
enum Intent81 { I81_CLARIFY=0,I81_DESKTOP=1,I81_HOME=2,I81_HELP=3,I81_READ=4,I81_VOICE=5,I81_WEB=6,I81_IMAGE=7,I81_TEXT=8,I81_STATUS=9,I81_ACCESS=10 };
struct IntentRequest81 {uint64_t magic;uint32_t sequence,source,length,reserved;char text[128];};
_Static_assert(sizeof(struct IntentRequest81)==152,"bounded private request");
#endif
