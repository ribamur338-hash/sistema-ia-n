/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_PERMISSIONS86_H
#define SYSAI_PERMISSIONS86_H
enum Permission86 {P86_DENY=0,P86_ASK=1,P86_AUTO=2};
struct Ui86 {
 u32 magic,panel,selected,revision,auto_runs,manual_runs,revocations,buttons,paused_auto;
 u32 legacy_intent,legacy_deadline,legacy_sequence,legacy_token;
 u8 mode[14];char legacy_input[128];u32 external_seen;
};
_Static_assert(2048+sizeof(struct Ui82)+sizeof(struct Ui83)+sizeof(struct Ui85)+sizeof(struct Ui86)<=4096,"same supervisor page");
static volatile struct Ui86 *u86(void){return (void *)((u64)u85()+sizeof(struct Ui85));}
#endif
