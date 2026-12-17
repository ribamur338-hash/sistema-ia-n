/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Copy and validate app-owned metadata only while accepting its own IPC reply. */
static u32 clean93(const char *s,u32 cap){u32 n=0;for(;n<cap&&s[n];n++)if(!((s[n]>='a'&&s[n]<='z')||(s[n]>='A'&&s[n]<='Z')||(s[n]>='0'&&s[n]<='9')||s[n]==' '||s[n]=='_'||s[n]=='-'))return 0;return n&&n<cap;}
static volatile struct Control93 *items96(volatile struct Gfx75 *g){return g->controls96_page?(volatile struct Control93 *)g->controls96_page:g->controls.item;}
static void drop96(volatile struct Gfx75 *g){if(g->controls96_page){u64 p=g->controls96_page;g->controls96_page=0;zero((void *)p,4096);*(volatile u8 *)(0x10000+(p>>12))=2;release(p);}zero((void *)&g->controls,sizeof(g->controls));}
static u32 snapshot93(volatile struct Gfx75 *g){
 volatile struct Controls96 *source=(void *)(g->context+0x300);
 u32 magic=source->magic,version=source->version,sequence=source->sequence,count=source->count;
 zero((void *)&g->controls,sizeof(g->controls));
 if(magic!=GUI93_MAGIC){
  drop96(g);
  if(g->frame.count>1){g->controls.magic=GUI93_MAGIC;g->controls.version=1;g->controls.sequence=g->frame.sequence;g->controls.count=1;
   volatile struct Control93 *q=&g->controls.item[0];q->id=1;q->role=BUTTON93;q->flags=ENABLED93;q->x=g->frame.rect[1].x;q->y=g->frame.rect[1].y;q->w=g->frame.rect[1].w;q->h=g->frame.rect[1].h;const char *s="Accion";for(u32 i=0;i<7;i++)q->label[i]=s[i];}
  return 1;
 }
 if((version!=1&&version!=2)||sequence!=g->frame.sequence||count>(version==1?GUI93_MAX:CONTROL96_LIMIT)){drop96(g);return 0;}
 if(version==2&&count>GUI93_MAX&&!g->controls96_page){
  u32 used=0;for(u32 i=0;i<WINDOWS95;i++){volatile struct Gfx75 *a=app76(i);if(a&&a->controls96_page)used+=4096;}
  if(used+4096>CONTROL96_BYTES){drop96(g);return 0;}
  u64 p=allocate();if(!p){drop96(g);return 0;}pin71(p);zero((void *)p,4096);g->controls96_page=p;
 }else if(count<=GUI93_MAX)drop96(g);
 volatile struct Control93 *dest=items96(g);
 for(u32 i=0;i<count;i++){
  struct Control93 q=source->item[i];
  if(!q.id||q.id>65535||q.role<BUTTON93||q.role>ENTRY93||(q.flags&~3u)||!q.w||!q.h||(u32)q.x+q.w>196||(u32)q.y+q.h>94||!clean93(q.label,13)||q.reserved[0]||q.reserved[1]||q.reserved[2]||(q.role==TOGGLE93&&q.value>1)){drop96(g);return 0;}
  for(u32 j=0;j<i;j++)if(dest[j].id==q.id){drop96(g);return 0;}
  dest[i]=q;
 }
 g->controls.magic=magic;g->controls.version=version;g->controls.sequence=sequence;g->controls.count=count;return 1;
}
