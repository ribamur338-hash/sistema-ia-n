/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
static void signed72(Output o,int32_t v){if(v<0){o('-');number(o,0-(u64)(int64_t)v);}else number(o,(u32)v);}
static void status72(Output o){if(!o)return;for(u32 i=0;i<2;i++){volatile struct Control74 *c=&DEMO74[i].control;text(o,"CONTROL window=");number(o,i+1);text(o," press=");number(o,c->presses);text(o," release=");number(o,c->releases);text(o," click=");number(o,c->clicks);text(o," cancel=");number(o,c->cancels);text(o," last=");number(o,c->last);text(o," local=");signed72(o,c->local_x);o(',');signed72(o,c->local_y);text(o,"\n");}}
