/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* INICIO.BIN: draws the conversation panel of the Inicio page (hook op 7). Called by the frame when
 * it repaints Inicio and by IA.MOD between words, on whatever stack they are on: no large locals.
 * It only reads the text IA.MOD left in the Inicio page and draws with the frame's own functions.
 * Not a console command (no .MOD name). */
#include <stdint.h>
#include "../frame/include/ui81.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
struct Glyph82 {u32 offset;u16 w,h,advance;int16_t dx,dy;};
#define UI ((volatile struct Ui81 *)*(volatile u64 *)UI81_POINTER)
/* UTF-8 to the codes the screen fonts have (the same set as the frame's code81). */
static u32 dec(const char **s){
 u32 c=(u8)*(*s)++;
 if(c>=0xc2&&c<=0xdf&&((u8)**s&0xc0)==0x80)c=((c&31)<<6)|((u8)*(*s)++&63);
 else if(c==0xe2&&(u8)(*s)[0]==0x80&&(u8)(*s)[1]==0x94){*s+=2;return 196;}
 else if(c>=0x80){while(((u8)**s&0xc0)==0x80)(*s)++;return '?';}
 switch(c){case 191:return 168;case 161:return 173;case 233:return 130;case 225:return 160;case 237:return 161;case 243:return 162;case 250:return 163;case 241:return 164;case 209:return 165;case 252:return 129;case 220:return 154;case 201:return 144;default:return c<128?c:'?';}
}
__attribute__((section(".text.entry"))) u64 inicio_entry(u64 arg){
 (void)arg;volatile struct Ui81 *u=UI;if(!u||u->magic!=UI81_MAGIC||!u->home)return 0;
 volatile struct Ui81Ai *a=(void *)((u64)u+UI81_AI);if(a->magic!=UI81_AI_MAGIC||!a->active||!a->width)return 0;
 u32 W=a->width,H=a->height,vh=W*2/3,m=H>vh?(H-vh)/2:0;
#define X(v) ((v)*W/1536)
#define Y(v) (m+(v)*W/1536)
 u32 x0=X(234),w=X(1302)-x0,y0=Y(96),y1=Y(586);if(y1<y0+60)return 0;u32 h=y1-y0;
 void (*alpha)(int32_t,int32_t,u32,u32)=(void *)a->alpha;void (*glyph)(int32_t,int32_t,u8,u32,u32)=(void *)a->glyph;
 const struct Glyph82 *G=(const void *)a->fonts;const u16 *Z=(const u16 *)a->sizes;
 /* Opaque panel: repainting it never darkens what is already there. */
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++){u32 edge=j<2||j>=h-2||i<2||i>=w-2;alpha((int32_t)(x0+i),(int32_t)(y0+j),edge?0x2a6f9a:0x07152b,255);}
 u32 font=u->scale==3?1:0,lh=Z[font]+4,rows=(h-24)/lh,left=x0+20,right=x0+w-20,total=0;const struct Glyph82 *F=G+font*256;
 /* Two passes: count the wrapped rows, then draw the last ones that fit (the answer scrolls up). */
 for(u32 pass=0;pass<2;pass++){
  u32 skip=pass&&total>rows?total-rows:0,row=0,x=left,color=0xe7edfa,bol=1;const char *s=(const char *)UI81_AI_TEXT;
  while(*s){
   if(*s=='\n'){s++;row++;x=left;bol=1;continue;}
   if(bol){color=*s=='>'?0x8de9ff:0xe7edfa;bol=0;}
   if(*s==' '&&x>left){const char *t=s+1;u32 ww=F[' '].advance;while(*t&&*t!=' '&&*t!='\n')ww+=F[dec(&t)].advance;if(x+ww>right){s++;row++;x=left;continue;}}
   u32 c=dec(&s),adv=F[c].advance;if(x+adv>right){row++;x=left;}
   if(pass&&row>=skip&&row-skip<rows)glyph((int32_t)x,(int32_t)(y0+12+(row-skip)*lh),(u8)c,font,color);
   x+=adv;
  }
  total=row+1;
 }
 return 1;
}
