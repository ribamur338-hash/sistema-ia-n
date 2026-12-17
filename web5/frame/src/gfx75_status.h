/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
static void status75(Output o){if(!o)return;text(o,"APPS90 error=");number(o,*(volatile u32 *)0x9594);text(o,"\n");for(u32 id=0;id<WINDOWS95;id++){volatile struct Gfx75 *g=app76(id);text(o,"app ");number(o,id+1);text(o,g&&g->active?" active ":" idle ");if(g){for(u32 n=0;n<13&&g->name[n];n++)o(g->name[n]);text(o," gen=");number(o,g->generation);text(o," error=");number(o,g->error);text(o," tx=");number(o,g->replies);}text(o,"\n");}}
