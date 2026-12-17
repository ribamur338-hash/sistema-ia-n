/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_CONDITIONS100_H
#define SYSAI_CONDITIONS100_H
/* Restrictions only. No authorization or policy fields. */
struct Guard100 {u32 slot,revision,generation;};
struct Ui100 {u32 required,sequence,token,call,valid,count;struct Guard100 source[4];};
_Static_assert(2048+sizeof(struct Ui82)+sizeof(struct Ui83)+sizeof(struct Ui85)+sizeof(struct Ui86)+sizeof(struct Ui100)<=4096,"same supervisor page");
static volatile struct Ui100 *u100(void){return (void *)((u64)u86()+sizeof(struct Ui86));}
#endif
