/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Body destination: the browser's large buffer when it set one, otherwise the fixed page buffer. */
static void body_store(u8 ch){
 volatile struct Http47 *c=http47();u32 cap=c->sink?c->sink_cap:SYSAI_HTTP47_BODY;
 if(c->n.body_length>=cap){c->n.flags|=H47_PARTIAL;return;}
 if(c->sink)((volatile u8 *)c->sink)[c->n.body_length++]=ch;else c->body[c->n.body_length++]=ch;
}
