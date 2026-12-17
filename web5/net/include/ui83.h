/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_UI83_H
#define SYSAI_UI83_H
/* Private supervisor tail. No additional resident page or public syscall. */
struct Ui83 {u32 capable,waiting,token,source,started,model_requests,model_replies,fallbacks,rejected,last_engine;};
_Static_assert(2048+sizeof(struct Ui82)+sizeof(struct Ui83)<=4096,"same supervisor page");
static volatile struct Ui83 *u83(void){return (void *)((u64)u82()+sizeof(struct Ui82));}
#endif
