/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/demo74.h"
/* Client code: only messages, its own state and the read-only BIOS font. */
static u32 font_pixel74(u32 x,u32 y,u32 ox,u32 oy,const char *s,u32 fg,u32 bg){if(x<ox||y<oy||y-oy>=16)return bg;u32 col=(x-ox)/8;for(u32 i=0;s[i];i++)if(i==col)return byte(0xb000+(u32)(u8)s[i]*16+y-oy)&(128>>((x-ox)%8))?fg:bg;return bg;}
static int in_field74(int32_t x,int32_t y){return x>=6&&x<190&&y>=8&&y<32;}
static int in_button74(int32_t x,int32_t y){return x>=10&&x<154&&y>=36&&y<64;}
static void local74(volatile struct Control74 *c,const struct Message74 *m,u32 kind){c->local_x=m->x;c->local_y=m->y;c->last=kind;}
__attribute__((noinline)) static struct Reply74 demo74(const struct Message74 *m){
 struct Reply74 r={1,0,0};volatile struct Demo74 *d=&DEMO74[m->window];volatile struct Control74 *c=&d->control;volatile struct Text74 *t=&d->text;
 if(m->type==CREATE74){zero((void *)d,sizeof(*d));return r;}
 if(m->type==CLOSE74){c->armed=0;return r;}
 if(m->type==DRAW74){u32 x=m->x,y=m->y,color=m->window?0xd6eddf:0xe4edf5;
  if(in_field74(x,y)){color=0xffffff;if(x==6||x==189||y==8||y==31)color=m->focused?0xffa000:0x708090;for(u32 i=0;i<t->length;i++){char ch[2]={(char)t->value[i],0};color=font_pixel74(x,y,10+i*8,12,ch,0x142638,color);}if(m->focused&&x==10+t->pos*8&&y>=11&&y<28)color=0x244d78;}
  if(in_button74(x,y)){color=c->armed?0x16344f:0x3377aa;if(x==10||x==153||y==36||y==63)color=0x142638;color=font_pixel74(x,y,22,42,"Incrementar",0xffffff,color);}
  color=font_pixel74(x,y,6,76,"Clics:",0x142638,color);u32 value=c->clicks,n=1,power=1;while(value/power>=10&&power<=100000000){power*=10;n++;}for(u32 i=0;i<n;i++){char digit[2]={(char)('0'+value/power%10),0};color=font_pixel74(x,y,62+i*8,76,digit,0x142638,color);power/=10;}r.rgb=color;return r;
 }
 if(m->type==KEY74){if(!m->focused){r.handled=0;return r;}u32 key=m->key;
  if(key==27||key==13){r.actions=BLUR74;return r;}
  if(key==256){if(t->pos)t->pos--;}else if(key==257){if(t->pos<t->length)t->pos++;}else if(key==258)t->pos=0;else if(key==259)t->pos=t->length;
  else if(key==8){if(t->pos){for(u32 i=t->pos-1;i<t->length;i++)t->value[i]=t->value[i+1];t->pos--;t->length--;}}
  else if(key==260){if(t->pos<t->length){for(u32 i=t->pos;i<t->length;i++)t->value[i]=t->value[i+1];t->length--;}}
  else if(key>=32&&key<=126&&t->length<20){for(u32 i=t->length+1;i>t->pos;i--)t->value[i]=t->value[i-1];t->value[t->pos++]=(u8)key;t->length++;}r.actions=INVALIDATE74;return r;
 }
 if(m->type==MOUSE74){
  if(m->phase==CANCEL74){c->cancels++;c->armed=0;local74(c,m,4);r.actions=RELEASE74|INVALIDATE74;return r;}
  if(m->phase==DOWN74){
   if(in_field74(m->x,m->y)){u32 pos=m->x<10?0:(m->x-10)/8;if(pos>t->length)pos=t->length;t->pos=pos;r.actions=FOCUS74|INVALIDATE74;return r;}
   r.actions=BLUR74;if(in_button74(m->x,m->y)){c->presses++;c->armed=1;local74(c,m,1);r.actions|=CAPTURE74|INVALIDATE74;}return r;
  }
  /* Capture is supplied by the host, never inferred from unrelated releases. */
  if(m->captured){u32 inside=in_button74(m->x,m->y);if(m->phase==UP74){c->releases++;local74(c,m,2);if(inside){c->clicks++;local74(c,m,3);}else{c->cancels++;local74(c,m,4);}c->armed=0;r.actions=RELEASE74|INVALIDATE74;}
   else if(c->armed!=inside){c->armed=inside;r.actions=INVALIDATE74;}}
  return r;
 }
 r.handled=0;return r;
}
