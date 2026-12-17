/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Each guard is authenticated and bound to ONE monotonic native call. */
static void clear100(void){u100()->valid=0;u100()->count=0;u100()->call=0;}
static void bind100(u32 sequence,const char *p){
 volatile struct Ui100 *g=u100();u32 token,call,count;
 if(!g->required||!u85()->mode||!u81()->pending||!u83()->waiting||sequence!=u81()->sequence||!decimal81(&p,&token)||token!=u83()->token||!decimal81(&p,&call)||call!=u85()->last_call+1||call>16||u85()->pending){u83()->rejected++;return;}
 g->valid=0;g->sequence=sequence;g->token=token;g->call=call;g->count=0;
 if(!decimal81(&p,&count)||count>4){u83()->rejected++;return;}
 for(u32 i=0;i<count;i++){u32 slot,rev,gen;if(!decimal81(&p,&slot)||slot<1||slot>WINDOWS95||!decimal81(&p,&rev)||!rev||!decimal81(&p,&gen)||!gen){u83()->rejected++;return;}
  for(u32 j=0;j<i;j++)if(g->source[j].slot==slot){u83()->rejected++;return;}
  g->source[i]=(struct Guard100){slot,rev,gen};
 }
 if(*p){u83()->rejected++;return;}g->count=count;g->valid=1;
}
static u32 evidence100(void){
 volatile struct Ui100 *g=u100();
 if(!g->required)return 1;
 if(!g->valid||g->sequence!=u81()->sequence||g->token!=u83()->token||g->call!=u85()->call||g->count>4)return 0;
 for(u32 i=0;i<g->count;i++){volatile struct Guard100 *q=&g->source[i];volatile struct Gfx75 *a=app76(q->slot-1);
  if(!a||!a->active||a->generation!=q->generation||a->controls.magic!=GUI93_MAGIC||a->controls.sequence!=q->revision||a->controls.count>CONTROL96_LIMIT)return 0;
 }
 return 1;
}
