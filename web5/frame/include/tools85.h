/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_TOOLS85_H
#define SYSAI_TOOLS85_H
/* Supervisor-owned, never mapped writable to clients or supplied by a model. */
enum Tool85 {T85_COMMAND=1,T85_LIST,T85_OPEN,T85_CLICK,T85_KEY,T85_CLOSE,T85_DESKTOP,T85_WEB,T85_UI,T86_SEARCH,T86_ADMIN,T86_NEXT,T95_FOCUS};
struct Audit85 {u32 sequence,call,tool,status;};
struct Ui85 {
 u32 mode,pending,call,tool,last_call,expires,granted,denied,executed,errors,audit_head,target_slot,refused;
 u64 target_generation;
 char arg[64],out[176];struct Audit85 audit[8];
};
_Static_assert(2048+sizeof(struct Ui82)+sizeof(struct Ui83)+sizeof(struct Ui85)<=4096,"existing supervisor page");
static volatile struct Ui85 *u85(void){return (void *)((u64)u83()+sizeof(struct Ui83));}
#define COMMAND85_API 0x95d0ull
#endif
