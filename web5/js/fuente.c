/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* FUENTE (js/fuente.h): TrueType letters for the browser. The fonts are inside JS.BIN (js/fuentes.S);
 * letters are drawn once per face, size and character and kept in a cache in the engine's variables,
 * which are fresh at every opening of the browser. Nothing here reads the page: only NAV's text runs. */
#include <stdint.h>
#include <string.h>
#include <math.h>
#include "fuente.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef int32_t s32;typedef int16_t s16;
/* stb_truetype's temporary memory: a bump area, emptied before each letter. */
#define SCRATCH (192u*1024u)
static u8 SCR[SCRATCH] __attribute__((aligned(16)));static u32 SCRN;
static void *scr_alloc(size_t n){n=(n+15)&~(size_t)15;if(SCRN+n>SCRATCH)return 0;void *p=SCR+SCRN;SCRN+=(u32)n;return p;}
#define STBTT_malloc(x,u) ((void)(u),scr_alloc(x))
#define STBTT_free(x,u) ((void)(x),(void)(u))
#define STBTT_assert(x) ((void)0)
#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#include "descargas/stb/stb_truetype.h"
extern const u8 fu_font0[],fu_font1[],fu_font2[],fu_font3[],fu_font4[],fu_font5[],fu_font6[];
static const u8 *const FONT_DATA[FU_FACES]={fu_font0,fu_font1,fu_font2,fu_font3,fu_font4,fu_font5,fu_font6};
static stbtt_fontinfo F[FU_FACES];static s32 ASC[FU_FACES],DESC[FU_FACES],GAP[FU_FACES];static u8 READY[FU_FACES];
static int face_ok(u32 f){
 if(f>=FU_FACES)return 0;if(READY[f])return READY[f]==1;
 READY[f]=2;if(!stbtt_InitFont(&F[f],FONT_DATA[f],0))return 0;
 int a,d,g;stbtt_GetFontVMetrics(&F[f],&a,&d,&g);ASC[f]=a;DESC[f]=d;GAP[f]=g;READY[f]=1;return 1;
}
static u32 clamp_px(u32 px){return px<FU_MIN_PX?FU_MIN_PX:px>FU_MAX_PX?FU_MAX_PX:px;}
/* Windows-1252 <-> Unicode. */
static const u16 W1252[32]={0x20AC,0,0x201A,0x0192,0x201E,0x2026,0x2020,0x2021,0x02C6,0x2030,0x0160,0x2039,0x0152,0,0x017D,0,
 0,0x2018,0x2019,0x201C,0x201D,0x2022,0x2013,0x2014,0x02DC,0x2122,0x0161,0x203A,0x0153,0,0x017E,0x0178};
static u32 to_unicode(u8 c){return c>=0x80&&c<0xA0?W1252[c-0x80]:c;}
uint8_t fu_from_unicode(uint32_t v){
 if(v<0x80||(v>=0xA0&&v<0x100))return (u8)v;
 for(u32 i=0;i<32;i++)if(W1252[i]&&W1252[i]==v)return (u8)(0x80+i);
 /* Common letters outside the table, as their nearest. */
 if(v==0x2010||v==0x2011||v==0x2012||v==0x2212)return '-';if(v==0x2032)return 0x27;if(v==0x2033)return '"';
 if(v==0x200B||v==0x200C||v==0x200D||v==0xFEFF||v==0x00AD)return 0;
 if(v==0x2009||v==0x200A||v==0x2002||v==0x2003||v==0x202F||v==0x2007||v==0x2008)return ' ';
 return 0;
}
uint32_t fu_encode(uint32_t v,uint8_t out[2]){
 if(v>=FU_CYR_BASE&&v<FU_CYR_BASE+0xC0){out[0]=FU_PRE_CYR;out[1]=(u8)(0x40+v-FU_CYR_BASE);return 2;}
 if(v>=FU_GRK_BASE&&v<FU_GRK_BASE+0x90){out[0]=FU_PRE_GRK;out[1]=(u8)(0x40+v-FU_GRK_BASE);return 2;}
 u8 c=fu_from_unicode(v);if(!c)return 0;out[0]=c;return 1;
}
/* Page 0 is Windows-1252; pages 1 and 2 are the letters after a Cyrillic or Greek prefix. */
static u32 page_of(u8 pre){return pre==FU_PRE_CYR?1:pre==FU_PRE_GRK?2:0;}
static u32 page_unicode(u32 page,u8 c){if(!page)return to_unicode(c);if(c<0x40)return 0;return (page==1?FU_CYR_BASE:FU_GRK_BASE)+c-0x40;}
/* Advances in 1/64 px of the last 32 faces, sizes and pages asked. */
#define ADVS 32u
static u16 ADV[ADVS][256];static u32 ADVK[ADVS],ADVNEXT;
static const u16 *adv_row(u32 f,u32 px,u32 page){
 u32 key=f<<8|px|0x10000u|page<<17;for(u32 i=0;i<ADVS;i++)if(ADVK[i]==key)return ADV[i];
 u32 k=ADVNEXT++%ADVS;ADVK[k]=key;float sc=stbtt_ScaleForMappingEmToPixels(&F[f],(float)px);
 for(u32 c=0;c<256;c++){u32 v=page_unicode(page,(u8)c);int a=0,l=0;if(v>=32&&!(page==0&&fu_is_pre((u8)c)))stbtt_GetCodepointHMetrics(&F[f],(int)v,&a,&l);float x=(float)a*sc*64.0f+0.5f;ADV[k][c]=(u16)(x>65535.0f?65535:x<0?0:x);}
 return ADV[k];
}
static s32 adv64(u32 f,u32 px,u8 c){return adv_row(f,px,0)[c];}
int32_t fu_len64(uint32_t face,uint32_t px,const uint8_t *w,uint32_t n){
 if(!face_ok(face))return (s32)(px*32*n);px=clamp_px(px);s32 t=0;
 for(u32 i=0;i<n;i++){u32 pg=fu_is_pre(w[i])?page_of(w[i]):0;if(pg){if(i+1<n)t+=adv_row(face,px,pg)[w[++i]];}else t+=adv64(face,px,w[i]);}
 return t;
}
int32_t fu_adv(uint32_t face,uint32_t px,uint32_t ch){if(!face_ok(face))return (s32)px/2;return (adv64(face,clamp_px(px),(u8)ch)+32)>>6;}
int32_t fu_adv64(uint32_t face,uint32_t px,uint32_t ch);
int32_t fu_adv64(uint32_t face,uint32_t px,uint32_t ch){if(!face_ok(face))return (s32)px*32;return adv64(face,clamp_px(px),(u8)ch);}
int32_t fu_height(uint32_t face,uint32_t px){
 px=clamp_px(px);if(!face_ok(face))return (s32)(px*6/5);
 float sc=stbtt_ScaleForMappingEmToPixels(&F[face],(float)px);return (s32)((float)(ASC[face]-DESC[face]+GAP[face])*sc+0.5f);
}
static s32 ascent(u32 f,u32 px){float sc=stbtt_ScaleForMappingEmToPixels(&F[f],(float)px);return (s32)((float)(ASC[f]+GAP[f]/2)*sc+0.5f);}
/* ---- The letters already drawn ---- */
#define SLOTS 4096u
#define POOL (448u*1024u)
struct Glyph {u32 key,off;u16 w,h;s16 xo,yo;};
static struct Glyph G[SLOTS];static u32 GN;static u8 POOLB[POOL];static u32 POOLN;
static void cache_clear(void){memset(G,0,sizeof(G));GN=0;POOLN=0;}
static const struct Glyph *glyph(u32 f,u32 px,u32 page,u8 c){
 u32 key=(page<<20|f<<16|px<<8|c)+1,h=(key*2654435761u)>>20;
 for(u32 i=0;i<SLOTS;i++){struct Glyph *g=&G[(h+i)&(SLOTS-1)];if(g->key==key)return g;if(!g->key)break;}
 float sc=stbtt_ScaleForMappingEmToPixels(&F[f],(float)px);u32 v=page_unicode(page,c);
 int x0,y0,x1,y1;stbtt_GetCodepointBitmapBox(&F[f],(int)v,sc,sc,&x0,&y0,&x1,&y1);
 u32 w=x1>x0?(u32)(x1-x0):0,hh=y1>y0?(u32)(y1-y0):0;if(w>255)w=255;if(hh>255)hh=255;
 if(GN>=SLOTS*3/4||POOLN+w*hh>POOL)cache_clear();
 struct Glyph *g=0;for(u32 i=0;i<SLOTS;i++){struct Glyph *q=&G[(h+i)&(SLOTS-1)];if(!q->key){g=q;break;}}if(!g)return 0;
 g->key=key;g->off=POOLN;g->w=(u16)w;g->h=(u16)hh;g->xo=(s16)x0;g->yo=(s16)y0;GN++;
 if(w&&hh){SCRN=0;stbtt_MakeCodepointBitmap(&F[f],POOLB+POOLN,(int)w,(int)hh,(int)w,sc,sc,(int)v);POOLN+=w*hh;}
 return g;
}
static u32 blend(u32 d,u32 s,u32 a){
 u32 ia=255-a;
 u32 r=(((s>>16)&255)*a+((d>>16)&255)*ia+127)/255,g=(((s>>8)&255)*a+((d>>8)&255)*ia+127)/255,b=((s&255)*a+(d&255)*ia+127)/255;
 return r<<16|g<<8|b;
}

uint32_t fu_draw(struct FuJob *j){
 
 if(j->magic!=FU_MAGIC||!face_ok(j->face)||!j->surface||!j->text)return 0;

 u32 f=j->face,px=clamp_px(j->px);s32 W=(s32)j->width,base=j->y+ascent(f,px);u32 col=j->color&0xFFFFFF;s32 pen=0;
 for(u32 i=0;i<j->len;i++){u8 c=j->text[i];u32 pg=fu_is_pre(c)?page_of(c):0;if(pg){if(i+1>=j->len)break;c=j->text[++i];}
  s32 gx=j->x+((pen+32)>>6);pen+=adv_row(f,px,pg)[c];
  if((!pg&&(c==' '||c==0xA0))||gx>=W)continue;
  const struct Glyph *g=glyph(f,px,pg,c);if(!g||!g->w)continue;
  const u8 *a=POOLB+g->off;
  for(u32 r=0;r<g->h;r++){s32 py=base+g->yo+(s32)r;if(py<j->top||py>=j->bottom)continue;u32 *row=j->surface+(uint64_t)py*j->width;
   for(u32 k=0;k<g->w;k++){u32 al=a[r*g->w+k];if(!al)continue;s32 qx=gx+g->xo+(s32)k;if(qx<0||qx>=W)continue;row[qx]=al==255?col:blend(row[qx],col,al);}}
 }
 
 if(j->uline){s32 uy=base+(s32)(px/10>1?px/10:1),x0=j->x,x1=j->x+((pen+32)>>6);if(uy>=j->top&&uy<j->bottom){u32 *row=j->surface+(uint64_t)uy*j->width;if(x0<0)x0=0;if(x1>W)x1=W;for(s32 x=x0;x<x1;x++)row[x]=col;}}
 return 1;
}
