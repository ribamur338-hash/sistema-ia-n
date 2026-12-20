/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* CALC.MOD: the calculator, started with the console word "calc" or from Aplicaciones > Utilidades.
 * A window of frosted glass over whatever is on the screen; it gives the screen back as it was.
 * Numbers are decimal, not binary, so 0,1 + 0,2 is exactly 0,3. Text is drawn from strokes with
 * smooth edges. The kernel is not touched: it draws on the framebuffer and reads the shared input.
 * Function keys close it and go on to the system: a window must not swallow them. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
__attribute__((used)) const char mod_ayuda[] = "Calculadora (lamas: Aplicaciones > Calculadora)";
typedef int32_t s32;typedef int64_t s64;
/* nucleo2: its state and its working memory are its own pages (mod_main). */
static struct Ctx *ctx_mem;
static u8 *sink_mem;
#define CTX ctx_mem
#define SINK sink_mem
#define SINK_BYTES 0x800000u
#define SINK_KEEP 0x10000u /* The end of the sink holds the Asistente's conversation. */
#define CLOCK (reloj_ms()/10)
#define PTR_W 12u
#define PTR_H 18u
#define PTR_SHAPE_MAX (PTR_W*PTR_H)
#define HIST_MAX 72u
/* ---- Decimal numbers: m x 10^e, with m below 10^18 and no trailing zeros ---- */
#define TEN18 1000000000000000000ull
struct Dec {u64 m;s32 e;u32 neg;};
enum {ERR_NONE,ERR_DIV0,ERR_BIG,ERR_DOMAIN};
enum {OP_NONE,OP_ADD,OP_SUB,OP_MUL,OP_DIV};
enum {K_0,K_1,K_2,K_3,K_4,K_5,K_6,K_7,K_8,K_9,K_DOT,K_ADD,K_SUB,K_MUL,K_DIV,K_EQ,K_CLEAR,K_BACK,K_SIGN,K_PCT,K_SQRT,K_SQ,K_INV,K_CODES};
enum {KIND_NUM,KIND_FN,KIND_OP,KIND_CLR,KIND_EQ};
#define KEYS 24u
#define HOVER_CLOSE 100u
#define HOVER_MIN 101u
#define NO_KEY 255u
struct Ctx {
 u32 s,ox,oy,rw,rh,m,pw,ph,bytes;
 u32 *glass,*canvas;u8 *saved;
 u32 *dst;u32 tx,ty,tw,th;
 u32 px,py,under_on,buttons;u64 mx,my;u32 under[PTR_SHAPE_MAX];
 u32 hover,flash,dirty_display,dirty_all,closing;u64 flash_until;
 /* From here on: the calculation, kept in its slot while the calculator is put away (disco/estado.h). */
 struct Dec acc,cur,last_b;u32 op,last_op,err,have,typing;
 char entry[20];u32 elen,dot,eneg,shift;
 char hist[HIST_MAX];
};
#define KEPT_BYTES ((u32)(sizeof(struct Ctx)-__builtin_offsetof(struct Ctx,acc)))
_Static_assert(sizeof(struct Ctx)<=HUECO_BYTES-HUECO_CABEZA,"KEPT_BYTES fits its slot");
static u32 digits_of(u64 m){u32 n=1;while(m>=10){m/=10;n++;}return n;}
static struct Dec dec_norm(struct Dec a){
 while(a.m>=TEN18){a.m=(a.m+5)/10;a.e++;}
 if(!a.m){a.e=0;a.neg=0;return a;}
 while(a.m%10==0){a.m/=10;a.e++;}
 return a;
}
static struct Dec dec_int(u64 v){struct Dec d={v,0,0};return dec_norm(d);}
static struct Dec dec_add(struct Dec a,struct Dec b){
 if(!a.m)return b;if(!b.m)return a;
 if(a.e<b.e){struct Dec t=a;a=b;b=t;}
 while(a.e>b.e&&a.m<TEN18/10){a.m*=10;a.e--;}
 while(a.e>b.e&&b.m){b.m=(b.m+5)/10;b.e++;}
 if(!b.m)return dec_norm(a);
 struct Dec r;r.e=a.e;
 if(a.neg==b.neg){r.m=a.m+b.m;r.neg=a.neg;}
 else if(a.m>=b.m){r.m=a.m-b.m;r.neg=a.neg;}
 else{r.m=b.m-a.m;r.neg=b.neg;}
 return dec_norm(r);
}
static struct Dec dec_neg(struct Dec a){if(a.m)a.neg=!a.neg;return a;}
static struct Dec dec_mul(struct Dec a,struct Dec b){
 struct Dec r;r.neg=a.neg^b.neg;r.e=a.e+b.e;
 unsigned __int128 p=(unsigned __int128)a.m*b.m;u64 hi=(u64)(p>>64),lo=(u64)p,last=0;
 /* The 128-bit product comes down by tens, with the machine's own division. */
 while(hi||lo>=TEN18){u64 q=hi/10,r0=hi%10,ql,rem;__asm__ volatile("divq %4":"=a"(ql),"=d"(rem):"0"(lo),"1"(r0),"r"(10ull));hi=q;lo=ql;last=rem;r.e++;}
 r.m=lo+(last>=5);return dec_norm(r);
}
static struct Dec dec_div(struct Dec a,struct Dec b){
 struct Dec r;r.neg=a.neg^b.neg;r.e=a.e-b.e;
 u64 q=a.m/b.m,rem=a.m%b.m;
 /* rem is below b, below 10^18: times ten it still fits in 64 bits. */
 while(rem&&q<TEN18/10){rem*=10;q=q*10+rem/b.m;rem%=b.m;r.e--;}
 r.m=q+(rem*2>=b.m);return dec_norm(r);
}
static s32 dec_sci(struct Dec a){return a.e+(s32)digits_of(a.m)-1;}
static struct Dec dec_sqrt(struct Dec a){
 if(!a.m)return a;
 struct Dec half={5,-1,0},x;s32 sci=dec_sci(a);x.m=sci%2?3:1;x.neg=0;x.e=sci>=0?sci/2:-((1-sci)/2);
 for(u32 i=0;i<24;i++)x=dec_mul(dec_add(x,dec_div(a,x)),half);
 return x;
}
/* ---- Text of a number, with the Spanish comma and thousands dot ---- */
static u32 put_grouped(char *o,u32 k,const char *d,u32 n,u32 neg){
 if(neg)o[k++]='-';
 for(u32 i=0;i<n;i++){o[k++]=d[i];u32 left=n-1-i;if(left&&left%3==0)o[k++]='.';}
 return k;
}
static void dec_text(struct Dec a,char *o){
 if(!a.m){o[0]='0';o[1]=0;return;}
 u32 n=digits_of(a.m);u64 m=a.m;s32 e=a.e;
 /* Fifteen digits are shown: three more kept inside make 1/3*3 come out as 1. */
 if(n>15){u32 drop=n-15;u64 p=1;for(u32 i=1;i<drop;i++)p*=10;m=(m/p+5)/10;e+=(s32)drop;}
 while(m&&m%10==0){m/=10;e++;}
 char d[24];n=0;{u64 v=m;char b[24];u32 c=0;do{b[c++]=(char)('0'+v%10);v/=10;}while(v);while(c)d[n++]=b[--c];}
 s32 sci=e+(s32)n-1;u32 k=0;
 if(sci>=15||sci<-6){
  if(a.neg)o[k++]='-';
  o[k++]=d[0];if(n>1){o[k++]=',';for(u32 i=1;i<n;i++)o[k++]=d[i];}
  o[k++]='e';o[k++]=sci<0?'-':'+';u32 v=(u32)(sci<0?-sci:sci);if(v>=10)o[k++]=(char)('0'+v/10);o[k++]=(char)('0'+v%10);o[k]=0;return;
 }
 if(sci<0){if(a.neg)o[k++]='-';o[k++]='0';o[k++]=',';for(s32 i=-1;i>sci;i--)o[k++]='0';for(u32 i=0;i<n;i++)o[k++]=d[i];o[k]=0;return;}
 u32 whole=(u32)sci+1;char w[24];for(u32 i=0;i<whole;i++)w[i]=i<n?d[i]:'0';
 k=put_grouped(o,k,w,whole,a.neg);
 if(n>whole){o[k++]=',';for(u32 i=whole;i<n;i++)o[k++]=d[i];}
 o[k]=0;
}
/* ---- The calculator's logic ---- */
static struct Dec entry_value(void){
 struct Ctx *x=CTX;struct Dec d;d.m=0;d.neg=x->eneg;d.e=0;
 for(u32 i=0;i<x->elen;i++)d.m=d.m*10+(u64)(x->entry[i]-'0');
 if(x->dot)d.e=-(s32)(x->elen-(x->dot-1));
 return dec_norm(d);
}
static struct Dec value(void){return CTX->typing?entry_value():CTX->cur;}
static void hist_clear(void){CTX->hist[0]=0;}
static u32 hist_put(u32 k,const char *t){char *h=CTX->hist;while(*t&&k+1<HIST_MAX)h[k++]=*t++;h[k]=0;return k;}
#define SYM_SQRT "\x01"
#define SYM_BACK "\x02"
#define SYM_SIGN "\x03"
#define SYM_DIV "\x04"
#define SYM_MUL "\x05"
#define SYM_TWO "\x06"
static const char OP_TEXT[5][2]={"","+","-",SYM_MUL,SYM_DIV};
static u32 hist_num(u32 k,struct Dec v){char t[40];dec_text(v,t);return hist_put(k,t);}
static void all_clear(void){struct Ctx *x=CTX;zero(&x->acc,sizeof(x->acc));zero(&x->cur,sizeof(x->cur));zero(&x->last_b,sizeof(x->last_b));x->op=x->last_op=x->err=x->have=x->typing=0;x->elen=x->dot=x->eneg=0;hist_clear();}
static void fail(u32 e){all_clear();CTX->err=e;}
/* Too large is an error and too small is zero, as the display has two digits of exponent. */
static int settle(struct Dec *v){if(!v->m)return 1;s32 sci=dec_sci(*v);if(sci>99){fail(ERR_BIG);return 0;}if(sci<-99){v->m=0;v->e=0;v->neg=0;}return 1;}
static int apply(u32 op,struct Dec a,struct Dec b,struct Dec *out){
 switch(op){
  case OP_ADD:*out=dec_add(a,b);break;
  case OP_SUB:*out=dec_add(a,dec_neg(b));break;
  case OP_MUL:*out=dec_mul(a,b);break;
  case OP_DIV:if(!b.m){fail(ERR_DIV0);return 0;}*out=dec_div(a,b);break;
  default:*out=b;break;
 }
 return settle(out);
}
static void press_digit(u32 d){
 struct Ctx *x=CTX;if(x->err)all_clear();
 if(!x->typing){x->typing=1;x->elen=x->dot=x->eneg=0;if(!x->op)hist_clear();}
 u32 sig=0;for(u32 i=0;i<x->elen;i++)if(x->entry[i]!='0'||sig)sig++;
 if(sig>=15||x->elen>=18)return;
 if(x->elen==1&&x->entry[0]=='0'&&!x->dot)x->elen=0;
 x->entry[x->elen++]=(char)('0'+d);x->have=1;
}
static void press_dot(void){
 struct Ctx *x=CTX;if(x->err)all_clear();
 if(!x->typing){x->typing=1;x->elen=x->eneg=x->dot=0;if(!x->op)hist_clear();x->entry[x->elen++]='0';}
 if(!x->dot)x->dot=x->elen+1;
 x->have=1;
}
static void press_back(void){
 struct Ctx *x=CTX;if(x->err){all_clear();return;}
 if(!x->typing){if(!x->op)hist_clear();return;}
 if(x->dot&&x->dot==x->elen+1){x->dot=0;return;}
 if(x->elen)x->elen--;
 if(!x->elen){x->entry[0]='0';x->elen=1;x->eneg=0;}
}
static void press_sign(void){
 struct Ctx *x=CTX;if(x->err)return;
 if(x->typing)x->eneg=!x->eneg;else{x->cur=dec_neg(x->cur);x->have=1;}
}
static void press_op(u32 o){
 struct Ctx *x=CTX;if(x->err)return;
 struct Dec v=value();
 if(x->op&&x->have){struct Dec r;if(!apply(x->op,x->acc,v,&r))return;x->acc=r;}
 else if(!x->op)x->acc=v;
 x->cur=x->acc;x->op=o;x->typing=0;x->have=0;
 u32 k=hist_num(0,x->acc);k=hist_put(k," ");hist_put(k,OP_TEXT[o]);
}
static void press_eq(void){
 struct Ctx *x=CTX;if(x->err)return;
 struct Dec a,b;u32 op;
 if(x->op){a=x->acc;b=x->have?value():x->acc;op=x->op;}
 else if(x->last_op){a=value();b=x->last_b;op=x->last_op;}
 else{a=value();u32 k=hist_num(0,a);hist_put(k," =");x->cur=a;x->typing=0;x->have=0;return;}
 struct Dec r;if(!apply(op,a,b,&r))return;
 u32 k=hist_num(0,a);k=hist_put(k," ");k=hist_put(k,OP_TEXT[op]);k=hist_put(k," ");k=hist_num(k,b);hist_put(k," =");
 x->cur=x->acc=r;x->last_op=op;x->last_b=b;x->op=0;x->typing=0;x->have=0;
}
static void press_unary(u32 code){
 struct Ctx *x=CTX;if(x->err)return;
 struct Dec v=value(),r;u32 k=0;
 if(x->op){k=hist_num(0,x->acc);k=hist_put(k," ");k=hist_put(k,OP_TEXT[x->op]);k=hist_put(k," ");}
 switch(code){
  case K_SQRT:if(v.neg){fail(ERR_DOMAIN);return;}r=dec_sqrt(v);k=hist_put(k,SYM_SQRT "(");k=hist_num(k,v);hist_put(k,")");break;
  case K_SQ:r=dec_mul(v,v);k=hist_put(k,"(");k=hist_num(k,v);hist_put(k,")" SYM_TWO);break;
  case K_INV:if(!v.m){fail(ERR_DIV0);return;}r=dec_div(dec_int(1),v);k=hist_put(k,"1/(");k=hist_num(k,v);hist_put(k,")");break;
  default:{/* With + or - pending, a percent is of the first number, as on a pocket calculator. */
   struct Dec hundred=dec_int(100);r=dec_div(v,hundred);if(x->op==OP_ADD||x->op==OP_SUB)r=dec_mul(x->acc,r);k=hist_num(k,r);break;}
 }
 if(!settle(&r))return;
 x->cur=r;x->typing=0;x->have=1;
}
static void press(u32 code){
 if(code<=K_9){press_digit(code);return;}
 switch(code){
  case K_DOT:press_dot();break;
  case K_ADD:press_op(OP_ADD);break;
  case K_SUB:press_op(OP_SUB);break;
  case K_MUL:press_op(OP_MUL);break;
  case K_DIV:press_op(OP_DIV);break;
  case K_EQ:press_eq();break;
  case K_CLEAR:all_clear();break;
  case K_BACK:press_back();break;
  case K_SIGN:press_sign();break;
  default:press_unary(code);break;
 }
}
static void display_text(char *o){
 struct Ctx *x=CTX;
 if(!x->typing){dec_text(x->cur,o);return;}
 u32 whole=x->dot?x->dot-1:x->elen,k=put_grouped(o,0,x->entry,whole,x->eneg);
 if(x->dot){o[k++]=',';for(u32 i=whole;i<x->elen;i++)o[k++]=x->entry[i];}
 o[k]=0;
}
/* ---- Pixels: the canvas holds 0xRRGGBB and only the blit knows the screen's format ---- */
static u32 pack_rgb(u32 c){return c&0xffffff;}
static u32 unpack_rgb(u32 c){return c&0xffffff;}
static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}
static u32 gpx(u32 x,u32 y){return px_get(x,y);}
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
static u32 isqrt(u64 v){u64 r=0,bit=1ull<<40;while(bit>v)bit>>=2;while(bit){if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}return (u32)r;}
static void put_px(s32 x,s32 y,u32 rgb,u32 a){
 struct Ctx *c=CTX;if(x<(s32)c->tx||y<(s32)c->ty||x>=(s32)(c->tx+c->tw)||y>=(s32)(c->ty+c->th)||!a)return;
 u32 *d=c->dst+(u64)((u32)y-c->ty)*c->tw+((u32)x-c->tx);*d=a>=255?rgb:mix(*d,rgb,a);
}
/* Signed distance to a rounded rectangle, in sixteenths of a pixel: negative inside. */
static s32 rr_dist(s32 px,s32 py,s32 x,s32 y,s32 w,s32 h,s32 r){
 s32 cx=x*16+w*8,cy=y*16+h*8,dx=px*16+8-cx,dy=py*16+8-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
 dx-=w*8-r*16;dy-=h*8-r*16;
 if(dx>0&&dy>0)return (s32)isqrt((u64)((s64)dx*dx+(s64)dy*dy))-r*16;
 return (dx>dy?dx:dy)-r*16;
}
/* A rounded rectangle with a vertical gradient and smooth edges. */
static void rr_fill(s32 x,s32 y,s32 w,s32 h,s32 r,u32 top,u32 bottom,u32 alpha){
 for(s32 j=y;j<y+h;j++){u32 col=mix(top,bottom,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8)continue;u32 a=d<=-8?alpha:alpha*(u32)(8-d)/16;put_px(i,j,col,a);}}
}
/* Only the ring of a rounded rectangle, one pixel wide times thick. */
static void rr_ring(s32 x,s32 y,s32 w,s32 h,s32 r,s32 thick,u32 c0,u32 c1,u32 alpha){
 s32 inner=thick*16;
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){if(j>=y+r&&j<y+h-r&&i>=x+thick+1&&i<x+w-thick-1)continue;s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8||d<=-inner-8)continue;
   u32 a=alpha;if(d>-8)a=a*(u32)(8-d)/16;else if(d<-inner+8)a=a*(u32)(d+inner+8)/16;put_px(i,j,col,a);}}
}
/* ---- Strokes: code, width, then x,y pairs; 255 lifts the pen, 254 ends ---- */
#define UP 255
#define END 254
#define GLYPH_BYTES 44
static const u8 GLYPHS[][GLYPH_BYTES]={
 {'0',6,1,0,5,0,6,1,6,9,5,10,1,10,0,9,0,1,1,0,END},
 {'1',4,0,2,2,0,2,10,END},
 {'2',6,0,2,1,0,5,0,6,1,6,4,0,10,6,10,END},
 {'3',6,0,1,1,0,5,0,6,1,6,4,5,5,2,5,UP,5,5,6,6,6,9,5,10,1,10,0,9,END},
 {'4',6,5,10,5,0,0,7,6,7,END},
 {'5',6,6,0,1,0,0,5,5,5,6,6,6,9,5,10,1,10,0,9,END},
 {'6',6,5,0,2,0,0,3,0,9,1,10,5,10,6,9,6,6,5,5,1,5,0,6,END},
 {'7',6,0,0,6,0,2,10,END},
 {'8',6,1,0,5,0,6,1,6,4,5,5,1,5,0,4,0,1,1,0,UP,1,5,0,6,0,9,1,10,5,10,6,9,6,6,5,5,END},
 {'9',6,1,10,4,10,6,7,6,1,5,0,1,0,0,1,0,4,1,5,5,5,6,4,END},
 {',',2,1,9,1,10,0,12,END},
 {'.',2,1,10,1,10,END},
 {'-',6,1,5,5,5,END},
 {'+',6,1,5,5,5,UP,3,3,3,7,END},
 {'=',6,1,4,5,4,UP,1,6,5,6,END},
 {'%',7,6,0,1,10,UP,1,0,0,1,1,2,2,1,1,0,UP,5,8,6,9,5,10,4,9,5,8,END},
 {'/',4,4,0,0,10,END},
 {'(',3,3,0,1,3,1,7,3,10,END},
 {')',3,0,0,2,3,2,7,0,10,END},
 {'x',5,0,4,5,10,UP,5,4,0,10,END},
 {'e',6,0,7,6,7,6,5,5,4,1,4,0,5,0,9,1,10,5,10,END},
 {'C',6,6,2,5,0,1,0,0,2,0,8,1,10,5,10,6,8,END},
 {'a',6,1,4,5,4,6,5,6,10,UP,6,7,1,7,0,8,0,9,1,10,5,10,6,9,END},
 {'c',6,6,5,5,4,1,4,0,5,0,9,1,10,5,10,6,9,END},
 {'d',6,6,0,6,10,UP,6,5,5,4,1,4,0,5,0,9,1,10,5,10,6,9,END},
 {'l',3,1,0,1,9,2,10,END},
 {'o',6,1,4,5,4,6,5,6,9,5,10,1,10,0,9,0,5,1,4,END},
 {'r',5,0,4,0,10,UP,0,6,2,4,5,4,END},
 {'u',6,0,4,0,9,1,10,5,10,6,9,UP,6,4,6,10,END},
 {1,8,0,6,1,6,3,10,5,0,8,0,END},
 {2,8,0,5,8,5,UP,0,5,3,2,UP,0,5,3,8,END},
 {3,6,1,3,5,3,UP,3,1,3,5,UP,1,8,5,8,END},
 {4,6,1,5,5,5,UP,3,2,3,2,UP,3,8,3,8,END},
 {5,6,1,3,5,7,UP,5,3,1,7,END},
 {6,4,0,1,1,0,3,0,4,1,4,2,0,5,4,5,END},
};
#define GLYPH_COUNT (sizeof(GLYPHS)/GLYPH_BYTES)
static const u8 *glyph_of(u8 c){for(u32 i=0;i<GLYPH_COUNT;i++)if(GLYPHS[i][0]==c)return GLYPHS[i];return 0;}
/* Advance of a glyph, in grid units; a space is three. */
static u32 glyph_w(u8 c){if(c==' ')return 3;const u8 *g=glyph_of(c);return g?g[1]+2u:0;}
static u32 text_w(const char *t){u32 w=0;while(*t)w+=glyph_w((u8)*t++);return w?w-2:0;}
/* One glyph: unit is the pixels of a grid unit, in sixteenths; radius and glow likewise. */
static void draw_glyph(s32 ox16,s32 oy16,u8 ch,s32 unit,s32 radius,u32 rgb,s32 glow,u32 glow_rgb){
 const u8 *g=glyph_of(ch);if(!g)return;
 s32 seg[24][4];u32 n=0;
 {u32 i=2;s32 lx=0,ly=0;int pen=0;while(g[i]!=END&&n<24){if(g[i]==UP){pen=0;i++;continue;}s32 px=ox16+(s32)g[i]*unit,py=oy16+(s32)g[i+1]*unit;i+=2;if(pen){seg[n][0]=lx;seg[n][1]=ly;seg[n][2]=px;seg[n][3]=py;n++;}else if(g[i]==END||g[i]==UP){seg[n][0]=seg[n][2]=px;seg[n][1]=seg[n][3]=py;n++;}lx=px;ly=py;pen=1;}}
 s32 reach=radius+glow+16;
 s32 x0=(ox16-reach)>>4,x1=(ox16+(s32)g[1]*unit+reach)>>4,y0=(oy16-reach)>>4,y1=(oy16+12*unit+reach)>>4;
 struct Ctx *c=CTX;if(x0<(s32)c->tx)x0=(s32)c->tx;if(y0<(s32)c->ty)y0=(s32)c->ty;if(x1>=(s32)(c->tx+c->tw))x1=(s32)(c->tx+c->tw)-1;if(y1>=(s32)(c->ty+c->th))y1=(s32)(c->ty+c->th)-1;
 s64 limit=(s64)(radius+glow+8)*(radius+glow+8);
 for(s32 y=y0;y<=y1;y++)for(s32 x=x0;x<=x1;x++){
  s32 px=x*16+8,py=y*16+8;s64 best=limit+1;
  for(u32 k=0;k<n;k++){s64 ax=seg[k][0],ay=seg[k][1],dx=seg[k][2]-ax,dy=seg[k][3]-ay,rx=px-ax,ry=py-ay,len=dx*dx+dy*dy;
   if(len){s64 t=rx*dx+ry*dy;if(t<0)t=0;else if(t>len)t=len;rx-=dx*t/len;ry-=dy*t/len;}
   s64 d2=rx*rx+ry*ry;if(d2<best)best=d2;}
  if(best>limit)continue;
  s32 d=(s32)isqrt((u64)best);
  if(glow&&d>radius-8){s32 f=glow+radius+8-d;if(f>0){u32 a=(u32)((s64)f*f*90/((s64)(glow+16)*(glow+16)));put_px(x,y,glow_rgb,a);}}
  if(d<radius+8){u32 a=d<=radius-8?255:(u32)(radius+8-d)*255/16;put_px(x,y,rgb,a);}
 }
}
static void draw_text(s32 x,s32 y,const char *t,s32 unit,s32 radius,u32 rgb,s32 glow,u32 glow_rgb){
 s32 ox=x*16;for(;*t;t++){u8 ch=(u8)*t;if(ch!=' ')draw_glyph(ox,y*16,ch,unit,radius,rgb,glow,glow_rgb);ox+=(s32)glyph_w(ch)*unit;}
}
/* The system's font, for the sentences that have letters without strokes. */
static void font_text(u32 x,u32 y,const char *t,u32 rgb){
 u32 s=CTX->s;t=idioma_tr(K,t);   /* translated (include/idioma.h) */
 while(*t){u16 rows[16];u32 w=idioma_letra16(K,&t,rows);
  for(u32 r=0;r<16;r++){u32 bits=rows[r];if(!bits)continue;for(u32 k=0;k<w;k++)if(bits&(0x8000u>>k))for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)put_px((s32)(x+k*s+b),(s32)(y+r*s+a),rgb,255);}
  x+=w*s;}
}
/* ---- Layout, in design pixels times s ---- */
#define S_ ((s32)CTX->s)
#define PANEL_W 340
#define PANEL_H 500
#define MARGIN 18
#define RADIUS 28
#define TITLE_H 42
#define WELL_Y 44
#define WELL_H 104
#define KEY_Y 158
#define KEY_W 72
#define KEY_H 50
#define KEY_GAP 6
#define KEY_X 14
struct KeyDef {u8 code,kind,col,row,wide;char label[4];};
static const struct KeyDef KEYDEF[KEYS-1]={
 {K_PCT,KIND_FN,0,0,1,"%"},{K_SQRT,KIND_FN,1,0,1,SYM_SQRT},{K_SQ,KIND_FN,2,0,1,"x" SYM_TWO},{K_INV,KIND_FN,3,0,1,"1/x"},
 {K_CLEAR,KIND_CLR,0,1,1,"C"},{K_BACK,KIND_FN,1,1,1,SYM_BACK},{K_SIGN,KIND_FN,2,1,1,SYM_SIGN},{K_DIV,KIND_OP,3,1,1,SYM_DIV},
 {K_7,KIND_NUM,0,2,1,"7"},{K_8,KIND_NUM,1,2,1,"8"},{K_9,KIND_NUM,2,2,1,"9"},{K_MUL,KIND_OP,3,2,1,SYM_MUL},
 {K_4,KIND_NUM,0,3,1,"4"},{K_5,KIND_NUM,1,3,1,"5"},{K_6,KIND_NUM,2,3,1,"6"},{K_SUB,KIND_OP,3,3,1,"-"},
 {K_1,KIND_NUM,0,4,1,"1"},{K_2,KIND_NUM,1,4,1,"2"},{K_3,KIND_NUM,2,4,1,"3"},{K_ADD,KIND_OP,3,4,1,"+"},
 {K_0,KIND_NUM,0,5,2,"0"},{K_DOT,KIND_NUM,2,5,1,","},{K_EQ,KIND_EQ,3,5,1,"="},
};
#define KEY_COUNT (sizeof(KEYDEF)/sizeof(KEYDEF[0]))
static s32 panel_x(void){return (s32)CTX->m;}
static s32 panel_y(void){return (s32)CTX->m;}
static s32 key_x(const struct KeyDef *k){return panel_x()+(KEY_X+(s32)k->col*(KEY_W+KEY_GAP))*S_;}
static s32 key_y(const struct KeyDef *k){return panel_y()+(KEY_Y+(s32)k->row*(KEY_H+KEY_GAP))*S_;}
static s32 key_w(const struct KeyDef *k){return ((s32)k->wide*KEY_W+((s32)k->wide-1)*KEY_GAP)*S_;}
static s32 close_x(void){return panel_x()+(PANEL_W-38)*S_;}
static s32 close_y(void){return panel_y()+10*S_;}
#define CLOSE_D 24
/* ---- The pointer ---- */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))spx(x->px+i,x->py+j,x->under[j*PTR_W+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;u32 black=pack_rgb(0),white=pack_rgb(0xffffff);for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){x->under[j*PTR_W+i]=gpx(x->px+i,x->py+j);spx(x->px+i,x->py+j,k==1?black:white);}}x->under_on=1;}
/* ---- Glass ---- */
/* Three passes of a running box over a line make a soft blur, with no multiplication per radius. */
static void blur_line(u32 *p,u32 n,u32 step,u32 radius,u32 *tmp){
 for(u32 pass=0;pass<3;pass++){
  u32 r=0,g=0,b=0,w=2*radius+1;
  for(u32 i=0;i<n;i++)tmp[i]=p[(u64)i*step];
  for(s32 i=-(s32)radius;i<=(s32)radius;i++){u32 c=tmp[i<0?0:(u32)i>=n?n-1:(u32)i];r+=(c>>16)&255;g+=(c>>8)&255;b+=c&255;}
  for(u32 i=0;i<n;i++){
   p[(u64)i*step]=(r/w)<<16|(g/w)<<8|(b/w);
   u32 c=tmp[i+radius+1>=n?n-1:i+radius+1],o=tmp[i<radius?0:i-radius];
   r+=((c>>16)&255)-((o>>16)&255);g+=((c>>8)&255)-((o>>8)&255);b+=(c&255)-(o&255);
  }
 }
}
static void target(u32 *dst,u32 tx,u32 ty,u32 tw,u32 th){struct Ctx *x=CTX;x->dst=dst;x->tx=tx;x->ty=ty;x->tw=tw;x->th=th;}
static u32 saved_px(u32 i,u32 j){struct Ctx *x=CTX;return ((const u32 *)x->saved)[(u64)j*x->rw+i]&0xffffff;}
static void build_glass(void){
 struct Ctx *x=CTX;u32 w=x->rw,h=x->rh,*g=x->glass,s=x->s;s32 pw=(s32)x->pw,ph=(s32)x->ph,px=panel_x(),py=panel_y(),m16=(s32)x->m*16;
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)g[(u64)j*w+i]=saved_px(i,j);
 for(u32 j=0;j<h;j++)blur_line(g+(u64)j*w,w,1,7*s,x->canvas);
 for(u32 i=0;i<w;i++)blur_line(g+i,h,w,7*s,x->canvas);
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++){
  s32 d=rr_dist((s32)i,(s32)j,px,py,pw,ph,RADIUS*S_);u32 *o=g+(u64)j*w+i,orig=saved_px(i,j),out;
  /* Outside, the shadow falls on the sharp screen, a little below the window. */
  s32 sd=rr_dist((s32)i,(s32)j-4*S_,px,py,pw,ph,RADIUS*S_);u32 sh=0;
  if(sd<m16){s32 f=m16-(sd>0?sd:0);sh=(u32)((s64)f*f*170/((s64)m16*m16));}
  u32 back=mix(orig,0,sh);
  u32 glass=mix(*o,mix(0x18284au,0x0a1020u,(j*255)/h),190);
  if(d>=8)out=back;else{out=glass;if(d>-8)out=mix(back,glass,(u32)(8-d)*255/16);}
  *o=out;
 }
 target(g,0,0,w,h);
 /* A thin light rim, cyan above and violet below, as the orb on Inicio. */
 rr_ring(px,py,pw,ph,RADIUS*S_,S_,0x67e8f9u,0xa78bfau,210);
 rr_ring(px+S_,py+S_,pw-2*S_,ph-2*S_,RADIUS*S_-S_,S_,0xffffffu,0xffffffu,26);
 /* The little orb and the name. */
 s32 ox=px+18*S_,oy=py+14*S_,od=18*S_;
 rr_fill(ox,oy,od,od,od/2,0x22d3eeu,0x6d28d9u,255);rr_fill(ox+4*S_,oy+3*S_,6*S_,4*S_,2*S_,0xffffffu,0xbfe9ffu,170);
 /* The strokes only have the Spanish name's letters: another language writes it with the system's font. */
 static const char CN[]="Calculadora";if(idioma_tr(K,CN)==CN)draw_text(ox+od+8*S_,oy-1*S_,"Calculadora",(s32)(24*s)+0,(s32)(12*s),0xe7f0ffu,0,0);
 else font_text((u32)(ox+od+8*S_),(u32)(oy+1*S_),"Calculadora",0xe7f0ffu);
 /* The well of the display. */
 rr_fill(px+KEY_X*S_,py+WELL_Y*S_,pw-2*KEY_X*S_,WELL_H*S_,18*S_,0x040816u,0x0a1226u,190);
 rr_ring(px+KEY_X*S_,py+WELL_Y*S_,pw-2*KEY_X*S_,WELL_H*S_,18*S_,1,0x2a3a5eu,0x18243cu,200);
}
/* ---- Tiles: drawn on the canvas over the glass, then shown at once, so nothing flickers ---- */
static void tile_begin(u32 x,u32 y,u32 w,u32 h){
 struct Ctx *c=CTX;target(c->canvas,x,y,w,h);
 for(u32 j=0;j<h;j++){u32 *d=c->canvas+(u64)j*w;const u32 *q=c->glass+(u64)(y+j)*c->rw+x;u64 n=w;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(n)::"memory");}
}
static void tile_end(void){
 struct Ctx *c=CTX;u32 x=c->tx,y=c->ty,w=c->tw,h=c->th;
 pointer_hide();
 for(u32 j=0;j<h;j++){const u32 *q=c->canvas+(u64)j*w;u32 fy=c->oy+y+j,fx=c->ox+x;
  volatile u32 *d=P.fb+(u64)fy*P.stride+fx;for(u32 i=0;i<w&&fx+i<P.width;i++)d[i]=q[i];}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
/* ---- Painting ---- */
static void paint_key(u32 i){
 struct Ctx *c=CTX;const struct KeyDef *k=&KEYDEF[i];s32 x=key_x(k),y=key_y(k),w=key_w(k),h=KEY_H*S_,r=16*S_;
 tile_begin((u32)x,(u32)y,(u32)w,(u32)h);
 u32 top,bottom,label=0xffffffu,ring=0xffffffu,ring_a=34;
 switch(k->kind){
  case KIND_FN:top=0x24345au;bottom=0x18243eu;label=0x9fdcffu;break;
  case KIND_OP:top=0x4f7cffu;bottom=0x2746d8u;ring=0xbfd0ffu;ring_a=70;break;
  case KIND_CLR:top=0xff9548u;bottom=0xe5582bu;ring=0xffe0c0u;ring_a=70;break;
  case KIND_EQ:top=0x22d3eeu;bottom=0x8b5cf6u;ring=0xe0fbffu;ring_a=110;break;
  default:top=0x31405eu;bottom=0x212c46u;break;
 }
 int down=c->flash==i,hover=c->hover==i;
 if(down){top=mix(top,0,70);bottom=mix(bottom,0,70);}else if(hover){top=mix(top,0xffffffu,40);bottom=mix(bottom,0xffffffu,40);}
 rr_fill(x,y,w,h,r,top,bottom,235);
 rr_ring(x,y,w,h,r,1,ring,mix(ring,0,160),(u32)ring_a);
 s32 unit=(k->kind==KIND_NUM?36:32)*S_,rad=(k->kind==KIND_NUM?14:13)*S_;
 if(k->label[1]){unit=24*S_;rad=8*S_;}
 s32 tw=(s32)text_w(k->label)*unit/16,th=10*unit/16;
 draw_text(x+(w-tw)/2,y+(h-th)/2+(down?S_:0),k->label,unit,rad,label,0,0);
 tile_end();
}
/* 2026-12-18: "-", to minimise (include/minimo.h). */
static s32 min_x(void){return close_x()-30*S_;}
static void paint_min(void){
 if(!ventana_puede())return;
 s32 x=min_x(),y=close_y(),d=CLOSE_D*S_;int on=CTX->hover==HOVER_MIN;
 tile_begin((u32)x,(u32)y,(u32)d,(u32)d);
 rr_fill(x,y,d,d,d/2,0xffffffu,0xffffffu,on?90:20);
 rr_fill(x+d*3/10,y+d/2-S_,d-2*(d*3/10),2*S_,0,on?0xffffffu:0xc8d6eeu,on?0xffffffu:0xc8d6eeu,255);
 tile_end();
}
static void paint_close(void){
 struct Ctx *c=CTX;s32 x=close_x(),y=close_y(),d=CLOSE_D*S_;
 tile_begin((u32)x,(u32)y,(u32)d,(u32)d);
 int on=c->hover==HOVER_CLOSE;
 if(on)rr_fill(x,y,d,d,d/2,0xf0524bu,0xc42b1cu,255);else rr_fill(x,y,d,d,d/2,0xffffffu,0xffffffu,20);
 s32 unit=20*S_;draw_glyph((x+(d-6*unit/16)/2)*16,(y+(d-10*unit/16)/2)*16,5,unit,9*S_,on?0xffffffu:0xc8d6ee,0,0);
 tile_end();
 paint_min();
}
static void paint_display(void){
 struct Ctx *c=CTX;s32 px=panel_x(),py=panel_y(),x=px+KEY_X*S_,y=py+WELL_Y*S_,w=(s32)c->pw-2*KEY_X*S_,h=WELL_H*S_;
 tile_begin((u32)x,(u32)y,(u32)w,(u32)h);
 s32 room=w-28*S_,right=x+w-14*S_;
 if(c->err){
  const char *t=c->err==ERR_DIV0?"No se puede dividir por cero":c->err==ERR_BIG?"Resultado demasiado grande":"Entrada no v\xa0lida";
  u32 len=idioma_celdas(K,t);
  font_text((u32)(x+(w-(s32)len*8*S_)/2),(u32)(y+(h-16*S_)/2),t,0xffb48au);
 }else{
  /* The operation above, soft and small; the number below, large and lit. */
  u32 hw=text_w(c->hist);
  if(hw){s32 unit=28*S_;if((s32)hw*unit/16>room)unit=room*16/(s32)hw;s32 tw=(s32)hw*unit/16;draw_text(right-tw,y+10*S_,c->hist,unit,unit*42/100,0x8ea6cc,0,0);}
  char t[48];display_text(t);u32 tw=text_w(t);
  s32 unit=68*S_;if((s32)tw*unit/16>room)unit=room*16/(s32)tw;
  s32 glow=(unit*9/8)<6*16*S_?unit*9/8:6*16*S_,pw=(s32)tw*unit/16,base=y+h-14*S_;
  draw_text(right-pw,base-10*unit/16,t,unit,unit*42/100,0xe6fbff,glow,0x22d3ee);
 }
 tile_end();
}
static void paint_all(void){paint_display();paint_close();for(u32 i=0;i<KEY_COUNT;i++)paint_key(i);}
/* ---- Input ---- */
static u32 key_index(u32 code){for(u32 i=0;i<KEY_COUNT;i++)if(KEYDEF[i].code==code)return i;return NO_KEY;}
static void flash_key(u32 code){
 struct Ctx *c=CTX;u32 i=key_index(code);if(i==NO_KEY)return;
 u32 was=c->flash;c->flash=i;c->flash_until=CLOCK+12;if(was!=NO_KEY&&was!=i)paint_key(was);paint_key(i);
}
static void do_key(u32 code){press(code);flash_key(code);paint_display();}
/* Scan code to a key of the calculator, on the Spanish layout. The kernel's USB table has no numeric
 * pad (frame/src/usb_hid_native.h, uscan), so those keys never arrive here. */
static u32 code_of(u8 k,u32 shift){
 if(shift){switch(k){case 0x08:return K_DIV;case 0x0b:return K_EQ;case 0x06:return K_PCT;case 0x1b:return K_MUL;default:break;}}
 if(k>=0x02&&k<=0x0a)return (u32)(k-1);
 switch(k){
  case 0x0b:return K_0;
  case 0x33:case 0x34:return K_DOT;
  case 0x1b:return K_ADD;
  case 0x35:return K_SUB;
  case 0x2d:return K_MUL;
  case 0x1c:return K_EQ;
  case 0x0e:return K_BACK;
  case 0x2e:return K_CLEAR;
  case 0x13:return K_SQRT;
  default:return K_CODES;
 }
}
/* Returns 0 to go on, 1 to leave, or the function key that must go on to the system. */
static u32 keys(void){
 struct Ctx *x=CTX;int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;
  if(k==0x2a||k==0x36){x->shift=1;continue;}
  if(k==0xaa||k==0xb6){x->shift=0;continue;}
  if(k>=0x80)continue;
  if(k==0x01)return 1;
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)return k;
  u32 code=code_of(k,x->shift);
  if(code<K_CODES)do_key(code);
 }
 return 0;
}
static u32 hit(u32 fx,u32 fy){
 struct Ctx *c=CTX;if(fx<c->ox||fy<c->oy)return NO_KEY;s32 x=(s32)(fx-c->ox),y=(s32)(fy-c->oy);
 s32 cx=close_x(),cy=close_y(),d=CLOSE_D*S_;
 if(x>=cx&&x<cx+d&&y>=cy&&y<cy+d)return HOVER_CLOSE;
 if(x>=min_x()&&x<min_x()+d&&y>=cy&&y<cy+d&&ventana_puede())return HOVER_MIN;
 for(u32 i=0;i<KEY_COUNT;i++){const struct KeyDef *k=&KEYDEF[i];s32 kx=key_x(k),ky=key_y(k);if(x>=kx&&x<kx+key_w(k)&&y>=ky&&y<ky+KEY_H*S_)return i;}
 return NO_KEY;
}
static void paint_slot(u32 i){if(i==HOVER_CLOSE)paint_close();else if(i==HOVER_MIN)paint_min();else if(i!=NO_KEY)paint_key(i);}
static int mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){
  pointer_hide();x->px=nx;x->py=ny;pointer_show();
  u32 h=hit(x->px,x->py);if(h!=x->hover){u32 was=x->hover;x->hover=h;paint_slot(was);paint_slot(h);}
 }
 u32 b=raton->buttons,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 h=hit(x->px,x->py);
 if(h==HOVER_CLOSE){x->closing=1;return 1;}
 if(h==HOVER_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h!=NO_KEY)do_key(KEYDEF[h].code);
 /* A click outside the window closes it, as a menu does; it is what lets the system go on. */
 else if(x->px<x->ox+x->m||x->py<x->oy+x->m||x->px>=x->ox+x->m+x->pw||x->py>=x->oy+x->m+x->ph)return 1;
 return 0;
}
static u32 loop(void){
 struct Ctx *x=CTX;u64 serviced=0;
 for(;;){
  u64 now=CLOCK;
  /* The USB keyboard and mouse are polled by the frame service, as in SERVICIO.MOD. */
  (void)serviced;
  u32 k=keys();if(k)return k;
  if(mouse())return 1;
  if(x->flash!=NO_KEY&&now>=x->flash_until){u32 f=x->flash;x->flash=NO_KEY;paint_key(f);}
  __asm__ volatile("hlt");
 }
}
static void region_copy(int restore){
 struct Ctx *x=CTX;
 for(u32 j=0;j<x->rh;j++){volatile u32 *fb=P.fb+(u64)(x->oy+j)*P.stride+x->ox;u32 *m=(u32 *)x->saved+(u64)j*x->rw;
  for(u32 i=0;i<x->rw;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}
}
__attribute__((used,noinline)) static u64 calc_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"calc");int from_lama=word(&arg,"lama");
 (void)caller;
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=P.height>=1080?2:1;x->m=MARGIN*x->s;x->pw=PANEL_W*x->s;x->ph=PANEL_H*x->s;
 x->rw=x->pw+2*x->m;x->rh=x->ph+2*x->m;
 if(x->rw>P.width||x->rh>P.height){text("Calc: pantalla demasiado pequena\n");return 1;}
 /* Three pieces of the sink: the screen under the window, the glass, and the working tile. */
 u64 region=(u64)x->rw*x->rh*4,room=SINK_BYTES-SINK_KEEP;
 if(region*2+(u64)x->pw*(WELL_H+KEY_H)*x->s*4+(u64)(x->rw>x->rh?x->rw:x->rh)*4>room){text("Calc: pantalla demasiado grande\n");return 1;}
 x->saved=SINK;x->glass=(u32 *)(SINK+region);x->canvas=(u32 *)(SINK+region*2);
 x->ox=(P.width-x->rw)/2;x->oy=(P.height-x->rh)/2;
 x->flash=NO_KEY;x->hover=NO_KEY;
 x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;
 teclas_vaciar();
 region_copy(0);build_glass();if(!hueco_leer(HUECO_CALC,&x->acc,KEPT_BYTES))all_clear();x->hover=hit(x->px,x->py);
 /* The whole window first, so the keys appear on the glass and not on the old screen. */
 {u32 w=x->rw,*g=x->glass;for(u32 j=0;j<x->rh;j++){const u32 *q=g+(u64)j*w;u32 fy=x->oy+j;for(u32 i=0;i<w;i++)spx(x->ox+i,fy,pack_rgb(q[i]));}}
 paint_all();pointer_show();
 u32 out=loop();
 pointer_hide();region_copy(1);teclas_vaciar();
 /* Put away, it keeps its calculation; its X closes it for good. */
 if(x->closing)hueco_quitar(HUECO_CALC);else hueco_guardar(HUECO_CALC,"Calculadora","calc",&x->acc,KEPT_BYTES);
 (void)out;(void)from_lama;
 return 1;
}
/* nucleo2: the lamas call it ("calc lama"); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=SINK_BYTES/4096;
 ctx_mem=k->alloc(cp);sink_mem=k->alloc(sp);
 if(!ctx_mem||!sink_mem){text("Calculadora: sin memoria\n");if(ctx_mem)k->free(ctx_mem,cp);if(sink_mem)k->free(sink_mem,sp);return 1;}
 char line[64]="calc ";u32 n=5;for(u32 i=0;args[i]&&n<63;i++)line[n++]=args[i];line[n]=0;
 calc_impl(line,0);
 k->free(ctx_mem,cp);k->free(sink_mem,sp);return 0;
}
