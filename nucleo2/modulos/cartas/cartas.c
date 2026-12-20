/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* CARTAS.MOD: el juego de cartas de las tribus de Europa (user, 2026-11-29: "prueba en qemu el juego con estas
 * reglas"), started with the console word "cartas" or from Juegos > Tribus (cartas). The cards (datos.h, made by
 * datos.py from Desktop\fichas\valores.txt) are drawn here: the pack has no room for their pictures.
 * Rules (Desktop\fichas\reglas.txt, as the user told them on 2026-11-29): the player and the computer throw the die and
 * the lower starts (again on a draw); the starter takes 6 cards from the central pack, then the other. In each hand,
 * in turn, each throws the die and plays at most that many cards (fewer if he likes) from his hand of 6 and his own
 * pile, and refills the hand to 6 from the central pack at once. Positive cards add to his battle points, negative
 * ones take them from the other. The higher total wins: he puts in his pile his cards and the loser's (in a draw each
 * keeps his own). Whoever has no cards left (hand, pile, and the pack empty) loses. The computer plays the cards that
 * weigh most. Mouse or keys: 1-6 choose cards, Enter (or space) throws / plays / goes on, N new game, Esc closes.
 * 2026-12-08 (user: "envia tambien la ultima version del juego de cartas"): the rules and the computer of the Windows
 * version (Desktop\fichas\juego_windows\tribus.c, 5-dic): a pack of 150, no draw for who starts ("Repartir"), the cards
 * always face down and both at once, a score (marcador) that adds the points of both to the winner of each hand from the
 * first one, and without the central pack the cards played leave the game; levels 1 and 2 (buttons). Not the log file. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "datos.h"
__attribute__((used)) const char mod_ayuda[] = "Juego de cartas de las tribus de Europa (lamas: Juegos > Tribus)";
typedef int32_t s32;typedef int64_t s64;typedef signed char s8;typedef uint16_t u16;
#define PTR_W 12u
#define PTR_H 18u
#define NO_HIT 0xffffu
#define PAGINA 9u
enum {H_MIN=99,H_CLOSE=100,H_MAIN,H_NEW,H_PREV,H_NEXT,H_NIV=200,H_PILE=1000};
enum {F_SORTEO,F_TIRAR,F_ELEGIR,F_RESULTADO,F_FIN};
struct Ctx {
 u32 s,k,ox,oy,rw,rh,m;
 u32 *glass,*canvas;u8 *saved;u64 sink_pages;u8 *sink;
 u32 *dst;u32 tx,ty,tw,th;s32 cx0,cy0,cx1,cy1;
 u32 px,py,under_on,buttons;u32 under[PTR_W*PTR_H];
 u32 hover;
 u8 mazo[MAZO];u32 nmazo;               /* the central pack */
 u8 mano[2][6];u32 nmano[2];            /* 0 = the player, 1 = the computer */
 u8 mon[2][MAZO];u32 nmon[2];           /* each one's own pile: the cards won, which he can play too */
 u8 jug[2][6];u32 njug[2];              /* the cards on the table this hand */
 u8 sel[6];u8 selm[MAZO];u32 pag;
 u32 dado[2];s32 puntos[2];u32 fase,ganador,primero;
 u32 tap,fuera,nfuera,de_mano[2],repone[2];s32 marc[2];   /* as Tribus.exe: face down, out of the game, score */
 char msg[160];
 u64 seed;
};
static struct Ctx *CTX;
#define X CTX
#define Z(v) ((s32)((s64)(v)*(s32)X->k/1000))
/* ---- Pixels (as CUATRO.MOD, with a clip box) ---- */
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
static u32 isqrt(u64 v){u64 r=0,bit=1ull<<40;while(bit>v)bit>>=2;while(bit){if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}return (u32)r;}
static void put_px(s32 x,s32 y,u32 rgb,u32 a){
 struct Ctx *c=CTX;if(x<c->cx0||y<c->cy0||x>=c->cx1||y>=c->cy1||!a)return;
 if(x<(s32)c->tx||y<(s32)c->ty||x>=(s32)(c->tx+c->tw)||y>=(s32)(c->ty+c->th))return;
 u32 *d=c->dst+(u64)((u32)y-c->ty)*c->tw+((u32)x-c->tx);*d=a>=255?rgb:mix(*d,rgb,a);
}
static void clip(s32 x,s32 y,s32 w,s32 h){X->cx0=x;X->cy0=y;X->cx1=x+w;X->cy1=y+h;}
static void noclip(void){X->cx0=-100000;X->cy0=-100000;X->cx1=100000;X->cy1=100000;}
static s32 rr_dist(s32 px,s32 py,s32 x,s32 y,s32 w,s32 h,s32 r){
 s32 cx=x*16+w*8,cy=y*16+h*8,dx=px*16+8-cx,dy=py*16+8-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
 dx-=w*8-r*16;dy-=h*8-r*16;
 if(dx>0&&dy>0)return (s32)isqrt((u64)((s64)dx*dx+(s64)dy*dy))-r*16;
 return (dx>dy?dx:dy)-r*16;
}
static void rr_fill(s32 x,s32 y,s32 w,s32 h,s32 r,u32 top,u32 bottom,u32 alpha){
 if(w<=0||h<=0)return;if(r*2>w)r=w/2;if(r*2>h)r=h/2;
 for(s32 j=y;j<y+h;j++){u32 col=mix(top,bottom,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8)continue;u32 a=d<=-8?alpha:alpha*(u32)(8-d)/16;put_px(i,j,col,a);}}
}
static void rr_ring(s32 x,s32 y,s32 w,s32 h,s32 r,s32 thick,u32 c0,u32 c1,u32 alpha){
 if(r*2>w)r=w/2;if(r*2>h)r=h/2;s32 inner=thick*16;
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){if(j>=y+r+thick&&j<y+h-r-thick&&i>=x+thick+1&&i<x+w-thick-1)continue;s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8||d<=-inner-8)continue;
   u32 a=alpha;if(d>-8)a=a*(u32)(8-d)/16;else if(d<-inner+8)a=a*(u32)(d+inner+8)/16;put_px(i,j,col,a);}}
}
static void line(s32 x0,s32 y0,s32 x1,s32 y1,s32 rad,u32 rgb){
 if(rad<1)rad=1;
 s32 lo_x=(x0<x1?x0:x1)-rad-1,hi_x=(x0>x1?x0:x1)+rad+1,lo_y=(y0<y1?y0:y1)-rad-1,hi_y=(y0>y1?y0:y1)+rad+1;
 s64 ax=x0*16,ay=y0*16,dx=(x1-x0)*16,dy=(y1-y0)*16,len=dx*dx+dy*dy;
 for(s32 y=lo_y;y<=hi_y;y++)for(s32 x=lo_x;x<=hi_x;x++){s64 rx=x*16+8-ax,ry=y*16+8-ay;
  if(len){s64 t=rx*dx+ry*dy;if(t<0)t=0;else if(t>len)t=len;rx-=dx*t/len;ry-=dy*t/len;}
  s32 d=(s32)isqrt((u64)(rx*rx+ry*ry))-rad*16;if(d>=8)continue;put_px(x,y,rgb,d<=-8?255:(u32)(8-d)*255/16);}
}
static void disc(s32 cx,s32 cy,s32 r,u32 top,u32 bot){if(r<1)r=1;rr_fill(cx-r,cy-r,2*r,2*r,r,top,bot,255);}
static void font_text(s32 x,s32 y,const char *t,u32 rgb,u32 k){
 t=idioma_tr(K,t);
 while(*t){u16 rows[16];u32 w=idioma_letra16(K,&t,rows);
  for(u32 r=0;r<16;r++){u32 bits=rows[r];if(!bits)continue;
   for(u32 b=0;b<w;b++)if(bits&(0x8000u>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)put_px(x+(s32)(b*k+e),y+(s32)(r*k+a),rgb,255);}
  x+=(s32)(w*k);}
}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* A drawn text's width in 8-pixel cells, translated (include/idioma.h). */
static u32 tlen(const char *t){return idioma_ancho16(K,idioma_tr(K,t))/8;}
static void text_c(s32 cx,s32 y,const char *t,u32 rgb,u32 k){font_text(cx-(s32)(tlen(t)*8*k)/2,y,t,rgb,k);}
static void text_sh(s32 x,s32 y,const char *t,u32 rgb,u32 k){font_text(x+1,y+1,t,0x05080f,k);font_text(x,y,t,rgb,k);}
static char *num(char *o,s32 v,int signo){char t[12];u32 n=0,u=(u32)(v<0?-v:v);do{t[n++]=(char)('0'+u%10);u/=10;}while(u);u32 i=0;if(v<0)o[i++]='-';else if(signo&&v>0)o[i++]='+';while(n)o[i++]=t[--n];o[i]=0;return o;}
static void cat(char *d,const char *s){while(*d)d++;while(*s)*d++=*s++;*d=0;}
/* ---- Pointer and glass (as CUATRO.MOD) ---- */
static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}
static u32 gpx(u32 x,u32 y){return px_get(x,y);}
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))spx(x->px+i,x->py+j,x->under[j*PTR_W+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){x->under[j*PTR_W+i]=gpx(x->px+i,x->py+j);spx(x->px+i,x->py+j,k==1?0:0xffffff);}}x->under_on=1;}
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
 struct Ctx *x=CTX;u32 w=x->rw,h=x->rh,*g=x->glass;s32 m=(s32)x->m,pw=(s32)w-2*m,ph=(s32)h-2*m,R=Z(28),m16=m*16;
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)g[(u64)j*w+i]=saved_px(i,j);
 for(u32 j=0;j<h;j++)blur_line(g+(u64)j*w,w,1,7,x->canvas);
 for(u32 i=0;i<w;i++)blur_line(g+i,h,w,7,x->canvas);
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++){
  s32 d=rr_dist((s32)i,(s32)j,m,m,pw,ph,R);u32 *o=g+(u64)j*w+i,orig=saved_px(i,j),out;
  s32 sd=rr_dist((s32)i,(s32)j-4,m,m,pw,ph,R);u32 sh=0;
  if(sd<m16){s32 f=m16-(sd>0?sd:0);sh=(u32)((s64)f*f*170/((s64)m16*m16));}
  u32 back=mix(orig,0,sh),glass=mix(*o,mix(0x2a1d14u,0x120c08u,(j*255)/h),205);
  if(d>=8)out=back;else{out=glass;if(d>-8)out=mix(back,glass,(u32)(8-d)*255/16);}
  *o=out;
 }
 target(g,0,0,w,h);noclip();
 rr_ring(m,m,pw,ph,R,2,0xecd38eu,0x8f6528u,230);
 /* table cloth */
 rr_fill(Z(190),Z(168),Z(590),Z(246),Z(14),0x1e3a24u,0x142a1au,235);
 rr_ring(Z(190),Z(168),Z(590),Z(246),Z(14),1,0xc99a52u,0x6e5226u,160);
 text_sh(Z(40),Z(30),"Tribus de Europa",0xf1e3bf,2*x->s);
}
static void blit(void){
 struct Ctx *c=CTX;pointer_hide();
 for(u32 j=0;j<c->rh;j++){const u32 *q=c->canvas+(u64)j*c->rw;volatile u32 *d=P.fb+(u64)(c->oy+j)*P.stride+c->ox;for(u32 i=0;i<c->rw;i++)d[i]=q[i];}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
static void region_copy(int restore){
 struct Ctx *x=CTX;
 for(u32 j=0;j<x->rh;j++){volatile u32 *fb=P.fb+(u64)(x->oy+j)*P.stride+x->ox;u32 *m=(u32 *)x->saved+(u64)j*x->rw;
  for(u32 i=0;i<x->rw;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}
}
/* ---- Card pictures ---- */
static void tri(s32 cx,s32 top,s32 base,s32 half,u32 c0,u32 c1){
 for(s32 y=top;y<=base;y++){s32 w=half*(y-top)/(base-top>0?base-top:1);u32 c=mix(c0,c1,(u32)((y-top)*255/(base-top>0?base-top:1)));for(s32 x=cx-w;x<=cx+w;x++)put_px(x,y,c,255);}
}
static void heart(s32 cx,s32 cy,s32 sz,u32 c0,u32 c1){
 disc(cx-sz*26/100,cy-sz*12/100,sz*28/100,c0,c1);disc(cx+sz*26/100,cy-sz*12/100,sz*28/100,c0,c1);
 s32 top=cy-sz*6/100,bot=cy+sz*50/100;
 for(s32 y=top;y<=bot;y++){s32 w=sz*53/100*(bot-y)/(bot-top);u32 c=mix(c0,c1,(u32)((y-top)*200/(bot-top)+55));for(s32 x=cx-w;x<=cx+w;x++)put_px(x,y,c,255);}
}
static void spiral(s32 cx,s32 cy,s32 r,s32 rad,u32 col,u32 a0){
 s32 px=cx,py=cy;for(u32 i=1;i<=40;i++){s32 rr=r*(s32)i/40;u32 ang=(a0+i*9)%360;
  /* small integer sine table by halves: use a 16-step approximation */
  static const s32 SIN[24]={0,259,500,707,866,966,1000,966,866,707,500,259,0,-259,-500,-707,-866,-966,-1000,-966,-866,-707,-500,-259};
  s32 s=SIN[(ang/15)%24],c=SIN[((ang/15)+6)%24];s32 nx=cx+rr*c/1000,ny=cy+rr*s/1000;line(px,py,nx,ny,rad,col);px=nx;py=ny;}
}
static void picture(const struct Carta *k,s32 ax,s32 ay,s32 aw,s32 ah){
 s32 m=aw<ah?aw:ah,cx=ax+aw/2,cy=ay+ah/2,u=m/60+1;u32 c1=k->c1,c2=k->c2;
 u32 metal=0xc9ccd1,wood=0x7a5230,skin=0xe3b48c;
 switch(k->icono){
 case I_GUERRERO:case I_GUERRERA:case I_DRUIDA:
  line(cx-m*38/100,cy+m*50/100,cx-m*38/100,cy-m*40/100,u,wood);tri(cx-m*38/100,cy-m*50/100,cy-m*38/100,m*4/100,metal,0x6b7179);
  if(k->icono!=I_GUERRERO)rr_fill(cx-m*18/100,cy-m*30/100,m*36/100,m*50/100,m*16/100,c2,mix(c2,0,90),255);
  rr_fill(cx-m*36/100,cy+m*8/100,m*72/100,m*52/100,m*16/100,mix(c1,0xffffff,50),mix(c1,0,80),255);
  rr_fill(cx-m*5/100,cy-m*2/100,m*10/100,m*12/100,2,mix(skin,0,40),skin,255);
  disc(cx,cy-m*12/100,m*15/100,mix(skin,0xffffff,50),skin);
  disc(cx-m*5/100,cy-m*13/100,u,0x1a120c,0x1a120c);disc(cx+m*5/100,cy-m*13/100,u,0x1a120c,0x1a120c);
  if(k->icono==I_GUERRERO){
   rr_fill(cx-m*12/100,cy-m*6/100,m*24/100,m*15/100,m*7/100,c2,mix(c2,0,90),255);
   rr_fill(cx-m*17/100,cy-m*30/100,m*34/100,m*15/100,m*12/100,0xe8ebef,0x6b7179,255);line(cx,cy-m*18/100,cx,cy-m*7/100,u,0x8a9098);
  }else if(k->icono==I_DRUIDA){
   rr_fill(cx-m*10/100,cy-m*6/100,m*20/100,m*32/100,m*9/100,0xf4f2ea,0xbdbab0,255);
   line(cx-m*15/100,cy-m*24/100,cx+m*15/100,cy-m*24/100,u+1,0x5f8a3a);
  }else{
   rr_fill(cx-m*16/100,cy-m*28/100,m*32/100,m*12/100,m*10/100,c2,mix(c2,0,60),255);
   disc(cx,cy-m*4/100,u,0xb05a5a,0xb05a5a);
  }
  break;
 case I_ESPADA:case I_PUNAL:{
  s32 l=k->icono==I_ESPADA?100:65;
  line(cx-m*20*l/10000,cy+m*22*l/10000,cx+m*28*l/10000,cy-m*30*l/10000,m*4/100,metal);
  line(cx-m*18*l/10000,cy+m*18*l/10000,cx+m*26*l/10000,cy-m*28*l/10000,u/2+1,0xf4f6f8);
  line(cx-m*28*l/10000,cy+m*12*l/10000,cx-m*12*l/10000,cy+m*30*l/10000,m*3/100,0xc9a24a);
  line(cx-m*22*l/10000,cy+m*24*l/10000,cx-m*34*l/10000,cy+m*36*l/10000,m*3/100,0x4b3121);
  disc(cx-m*36*l/10000,cy+m*38*l/10000,m*4/100,0xd9b446,0x8a6a1a);
  break;}
 case I_HACHA:
  line(cx-m*26/100,cy+m*38/100,cx+m*14/100,cy-m*30/100,m*3/100,wood);
  disc(cx+m*20/100,cy-m*16/100,m*17/100,0xeef1f4,0x6b7179);disc(cx+m*6/100,cy-m*26/100,m*7/100,0x6b7179,0x4e535a);
  break;
 case I_LANZA:
  line(cx-m*30/100,cy+m*44/100,cx+m*22/100,cy-m*30/100,m*2/100+1,wood);
  line(cx+m*20/100,cy-m*27/100,cx+m*30/100,cy-m*41/100,m*5/100,metal);line(cx+m*28/100,cy-m*38/100,cx+m*34/100,cy-m*47/100,m*2/100,metal);
  break;
 case I_ARCO:{
  static const s32 CS[9][2]={{-866,-500},{-940,-342},{-985,-174},{-1000,0},{-985,174},{-940,342},{-866,500},{-766,643},{-643,766}};
  s32 R=m*44/100,bx=cx+m*26/100;s32 lx=bx+R*(-643)/1000,ly=cy-R*766/1000;
  for(u32 i=0;i<9;i++){s32 nx=bx+R*CS[i][0]/1000,ny=cy+R*CS[i][1]/1000;line(lx,ly,nx,ny,m*3/100,0x5a3618);lx=nx;ly=ny;}
  line(bx+R*(-643)/1000,cy-R*766/1000,bx+R*(-643)/1000,cy+R*766/1000,1,0xefe6d0);
  line(cx-m*30/100,cy,cx+m*36/100,cy,u,0xb8925a);tri(cx-m*34/100,cy-m*4/100,cy+m*4/100,0,metal,metal);
  break;}
 case I_HONDA:
  line(cx-m*20/100,cy-m*40/100,cx-m*4/100,cy+m*14/100,u,0xc9b48a);line(cx+m*20/100,cy-m*40/100,cx+m*4/100,cy+m*14/100,u,0xc9b48a);
  disc(cx,cy+m*18/100,m*9/100,0x7a5a3a,0x4a3220);disc(cx,cy+m*15/100,m*6/100,0xc8c8c0,0x7a7a72);
  break;
 case I_MAZA:
  line(cx-m*20/100,cy+m*40/100,cx+m*6/100,cy-m*4/100,m*3/100,wood);
  rr_fill(cx-m*2/100,cy-m*40/100,m*22/100,m*40/100,m*9/100,0x7a5230,0x3a2414,255);
  for(s32 i=0;i<3;i++)for(s32 j=0;j<2;j++)disc(cx+m*3/100+j*m*10/100,cy-m*32/100+i*m*12/100,u+1,0xe8ebef,0x6b7179);
  break;
 case I_ESCUDO:
  disc(cx,cy,m*40/100,mix(c1,0xffffff,70),mix(c1,0,90));rr_ring(cx-m*30/100,cy-m*30/100,m*60/100,m*60/100,m*30/100,u+1,c2,c2,230);
  disc(cx,cy,m*9/100,0xeef1f4,0x6b7179);rr_ring(cx-m*40/100,cy-m*40/100,m*80/100,m*80/100,m*40/100,u+1,0x4b3121,0x2a1a10,255);
  break;
 case I_FUEGO:
  line(cx-m*30/100,cy+m*36/100,cx+m*30/100,cy+m*24/100,m*5/100,0x3a2414);line(cx+m*30/100,cy+m*36/100,cx-m*30/100,cy+m*24/100,m*5/100,0x4a2e1a);
  rr_fill(cx-m*22/100,cy-m*30/100,m*44/100,m*58/100,m*22/100,0xffb02e,0xc2280e,255);
  rr_fill(cx-m*14/100,cy-m*14/100,m*28/100,m*40/100,m*14/100,0xfff2b0,0xf0641a,255);
  disc(cx-m*24/100,cy+m*8/100,m*10/100,0xf0641a,0xc2280e);disc(cx+m*24/100,cy+m*6/100,m*11/100,0xf0641a,0xc2280e);
  break;
 case I_SOL:
  for(u32 i=0;i<12;i++){static const s32 C12[12][2]={{1000,0},{866,500},{500,866},{0,1000},{-500,866},{-866,500},{-1000,0},{-866,-500},{-500,-866},{0,-1000},{500,-866},{866,-500}};
   line(cx+m*28*C12[i][0]/100000,cy+m*28*C12[i][1]/100000,cx+m*42*C12[i][0]/100000,cy+m*42*C12[i][1]/100000,u+1,0xffe27a);}
  disc(cx,cy,m*22/100,0xfff3b0,0xf2b02a);
  break;
 case I_LUNA:
  for(u32 i=0;i<14;i++)disc(ax+(s32)((i*37)%100)*aw/100,ay+(s32)((i*61)%100)*ah/100,1,0xffffff,0xffffff);
  disc(cx,cy,m*26/100,0xf3f0dc,0xcfcab4);disc(cx+m*12/100,cy-m*8/100,m*24/100,0x0b1430,0x16264a);
  break;
 case I_LUNA_LLENA:
  disc(cx,cy,m*30/100,0xf4f1e2,0xbab4a0);disc(cx-m*8/100,cy-m*8/100,m*6/100,0xcfcab4,0xb8b29c);disc(cx+m*10/100,cy+m*6/100,m*8/100,0xcfcab4,0xb8b29c);
  break;
 case I_BOSQUE:
  for(s32 i=-1;i<=1;i++){s32 tx=cx+i*m*28/100,h=m*(i?60:80)/100;line(tx,cy+m*40/100,tx,cy+m*30/100,u+1,0x3a2a1a);
   tri(tx,cy+m*34/100-h,cy+m*30/100,h*34/100,0x5f8a58,0x22401f);}
  break;
 case I_PRADERA:
  disc(cx-m*30/100,cy+m*60/100,m*50/100,0x9cd860,0x5a8f34);disc(cx+m*30/100,cy+m*64/100,m*50/100,0x8cc85a,0x4a7f24);
  for(u32 i=0;i<10;i++)disc(ax+(s32)((i*29+7)%90+5)*aw/100,cy+(s32)((i*17)%30+8)*ah/100,u+1,i%2?0xf4e04a:0xe05a7a,0xffffff);
  break;
 case I_AGUA:
  for(s32 r=0;r<4;r++){s32 y=cy-m*20/100+r*m*14/100,px=ax,py=y;for(s32 i=1;i<=16;i++){s32 nx=ax+aw*i/16,ny=y+((i%4==1||i%4==2)?-m*4/100:m*4/100);line(px,py,nx,ny,u,r%2?0xe6f2f8:0x2a6a8e);px=nx;py=ny;}}
  break;
 case I_LLUVIA:case I_TORMENTA:{
  u32 nube=k->icono==I_LLUVIA?0x8a929c:0x3a3e4a;
  disc(cx-m*18/100,cy-m*16/100,m*16/100,nube,mix(nube,0,60));disc(cx+m*2/100,cy-m*24/100,m*20/100,nube,mix(nube,0,60));disc(cx+m*22/100,cy-m*14/100,m*15/100,nube,mix(nube,0,60));
  if(k->icono==I_LLUVIA)for(s32 i=0;i<7;i++){s32 x=cx-m*28/100+i*m*9/100;line(x,cy+m*4/100+(i%2)*m*6/100,x-m*4/100,cy+m*18/100+(i%2)*m*6/100,u/2+1,0xdfe8f0);}
  else{line(cx+m*4/100,cy-m*4/100,cx-m*8/100,cy+m*16/100,u+1,0xfff6a0);line(cx-m*8/100,cy+m*16/100,cx+m*6/100,cy+m*16/100,u+1,0xfff6a0);line(cx+m*6/100,cy+m*16/100,cx-m*6/100,cy+m*40/100,u+1,0xfff6a0);}
  break;}
 case I_NIEVE:
  for(u32 f=0;f<3;f++){s32 fx=cx+(s32)(f==0?-m*22/100:f==1?m*18/100:0),fy=cy+(s32)(f==0?-m*14/100:f==1?-m*4/100:m*22/100),r=m*(f==2?16:12)/100;
   line(fx-r,fy,fx+r,fy,u,0xffffff);line(fx-r/2,fy-r*87/100,fx+r/2,fy+r*87/100,u,0xffffff);line(fx+r/2,fy-r*87/100,fx-r/2,fy+r*87/100,u,0xffffff);}
  break;
 case I_NIEBLA:
  for(s32 r=0;r<5;r++){s32 y=cy-m*28/100+r*m*14/100,o=(r%2)*m*10/100;line(ax+aw*10/100+o,y,ax+aw*80/100+o,y,m*4/100,mix(0xe8ecec,0x9aa6a8,(u32)r*40));}
  break;
 case I_VIENTO:
  for(s32 r=0;r<3;r++){s32 y=cy-m*20/100+r*m*18/100,px=ax+aw/10,py=y;for(s32 i=1;i<=8;i++){s32 nx=ax+aw/10+aw*7*i/80,ny=y-(i>5?(i-5)*m*4/100:0);line(px,py,nx,ny,u,0xffffff);px=nx;py=ny;}}
  disc(cx+m*28/100,cy+m*24/100,m*6/100,0x5f8a3a,0x3f6a28);
  break;
 case I_FLOR:
  line(cx,cy+m*44/100,cx,cy,u+1,0x3f6a28);disc(cx-m*10/100,cy+m*26/100,m*7/100,0x6aa83a,0x3f6a28);
  for(u32 i=0;i<6;i++){static const s32 C6[6][2]={{1000,0},{500,866},{-500,866},{-1000,0},{-500,-866},{500,-866}};disc(cx+m*14*C6[i][0]/100000,cy-m*14/100+m*14*C6[i][1]/100000,m*10/100,0xffe0ea,0xe890b0);}
  disc(cx,cy-m*14/100,m*8/100,0xffe066,0xd9a020);
  break;
 case I_HOJA:
  for(s32 i=0;i<=10;i++){s32 r=m*(i<5?i*3:(10-i)*3)/100+u;disc(cx-m*30/100+i*m*6/100,cy+m*24/100-i*m*5/100,r,0xe8b84a,0xc84a1a);}
  line(cx-m*32/100,cy+m*28/100,cx+m*30/100,cy-m*26/100,u/2+1,0x8a3a1a);
  break;
 case I_BOTA:
  rr_fill(cx-m*18/100,cy-m*36/100,m*22/100,m*56/100,m*5/100,mix(c1,0xffffff,50),mix(c1,0,80),255);
  rr_fill(cx-m*18/100,cy+m*6/100,m*44/100,m*16/100,m*8/100,mix(c1,0xffffff,40),mix(c1,0,90),255);
  rr_fill(cx-m*20/100,cy+m*20/100,m*48/100,m*5/100,2,0x2a1a10,0x1a100a,255);
  for(s32 i=0;i<4;i++)line(cx-m*16/100,cy-m*24/100+i*m*8/100,cx+m*2/100,cy-m*20/100+i*m*8/100,u/2+1,0xc9b48a);
  break;
 case I_PERRO:
  rr_fill(cx-m*26/100,cy+m*2/100,m*30/100,m*42/100,m*12/100,mix(c1,0xffffff,40),mix(c1,0,80),255);
  disc(cx-m*6/100,cy-m*8/100,m*18/100,mix(c1,0xffffff,50),c1);
  rr_fill(cx+m*2/100,cy-m*8/100,m*28/100,m*15/100,m*7/100,mix(c1,0xffffff,40),mix(c1,0,60),255);
  disc(cx+m*28/100,cy-m*4/100,m*4/100,0x2a2420,0x0a0806);
  rr_fill(cx-m*20/100,cy-m*24/100,m*12/100,m*26/100,m*6/100,c2,mix(c2,0,80),255);
  disc(cx+m*2/100,cy-m*14/100,u,0x1a120c,0x1a120c);
  break;
 case I_CABALLO:
  line(cx-m*14/100,cy+m*44/100,cx-m*2/100,cy-m*14/100,m*14/100,c1);
  line(cx-m*2/100,cy-m*18/100,cx+m*26/100,cy+m*12/100,m*10/100,c1);line(cx+m*24/100,cy+m*10/100,cx+m*30/100,cy+m*16/100,m*8/100,mix(c1,0,70));
  line(cx-m*20/100,cy+m*40/100,cx-m*10/100,cy-m*24/100,m*4/100,c2);
  line(cx-m*6/100,cy-m*24/100,cx-m*8/100,cy-m*36/100,u+1,c1);line(cx,cy-m*24/100,cx,cy-m*36/100,u+1,c1);
  disc(cx+m*4/100,cy-m*12/100,u,0x1a120c,0x1a120c);disc(cx+m*30/100,cy+m*16/100,u,0x1a120c,0x1a120c);
  break;
 case I_SALUD:
  heart(cx,cy-m*8/100,m*80/100,0xf05a62,0xa01c24);spiral(cx,cy-m*4/100,m*14/100,u/2+1,0xf1d27a,0);
  break;
 case I_ENFERMEDAD:
  heart(cx,cy-m*8/100,m*80/100,0x8a9a5a,0x4a5a2a);
  line(cx,cy-m*22/100,cx-m*6/100,cy-m*6/100,u,0x141a0c);line(cx-m*6/100,cy-m*6/100,cx+m*6/100,cy+m*6/100,u,0x141a0c);line(cx+m*6/100,cy+m*6/100,cx-m*2/100,cy+m*26/100,u,0x141a0c);
  break;
 }
}
static void art_back(const struct Carta *k,u32 *a,u32 *b){
 switch(k->icono){
 case I_GUERRERO:case I_GUERRERA:case I_DRUIDA:*a=0xf3d7a6;*b=0xb5834e;break;
 case I_ESPADA:case I_PUNAL:case I_HACHA:case I_LANZA:case I_ARCO:case I_HONDA:case I_MAZA:case I_ESCUDO:case I_BOTA:*a=0x6a4628;*b=0x2a1a10;break;
 case I_FUEGO:case I_LUNA:case I_LUNA_LLENA:*a=0x0b1430;*b=0x2a3d63;break;
 case I_SALUD:*a=0x3a120e;*b=0x120806;break;
 case I_ENFERMEDAD:*a=0x1a2414;*b=0x080a06;break;
 case I_LLUVIA:case I_TORMENTA:case I_NIEBLA:*a=0x4a5260;*b=0x9aa2ac;break;
 case I_NIEVE:*a=0x9aa8b8;*b=0xe8eef4;break;
 case I_HOJA:*a=0xe0c8a8;*b=0x8a5a2a;break;
 default:*a=0x86b8e6;*b=0xd8ecd0;break;
 }
}
/* A card: f 1 = back, 2 = chosen, 4 = dim. */
static void card(s32 x,s32 y,s32 w,s32 h,u32 id,u32 f){
 s32 r=w/12+1;
 rr_fill(x+2,y+3,w,h,r,0,0,90);
 if(f&2)rr_fill(x-4,y-4,w+8,h+8,r+3,0xfff3a0,0xd9a020,255);
 rr_fill(x,y,w,h,r,0x2a1d14,0x1e140d,255);
 rr_fill(x+2,y+2,w-4,h-4,r-1,0xecd38e,0x8f6528,255);
 s32 e=w/16+2;
 if(f&1){
  rr_fill(x+e,y+e,w-2*e,h-2*e,r/2+1,0x5a1d14,0x2a0c06,255);
  s32 cx=x+w/2,cy=y+h/2,R=w*30/100;
  disc(cx,cy,R,0x5a2416,0x220c06);rr_ring(cx-R,cy-R,2*R,2*R,R,2,0xecd38e,0x8f6528,255);
  for(u32 i=0;i<3;i++)spiral(cx,cy,R*70/100,w/60+1,0xe3c47c,i*120);
  return;
 }
 const struct Carta *k=&CARTA[id];
 rr_fill(x+e,y+e,w-2*e,h-2*e,r/2+1,0xf1e3bf,0xddc796,255);
 /* type bar */
 s32 by=y+e+1,bh=h*11/100;
 rr_fill(x+e+2,by,w-2*e-4,bh,bh/3,mix(k->banda,0xffffff,30),k->banda,255);
 clip(x+e+2,by,w-2*e-4,bh);
 if((s32)tlen(k->tipo)*8<=w-2*e-6)text_c(x+w/2,by+(bh-16)/2,k->tipo,0xf1e3bf,1);
 noclip();
 /* picture */
 s32 ax=x+e+2,ay=by+bh+3,aw=w-2*e-4,ah=h*54/100;u32 a,b;art_back(k,&a,&b);
 rr_fill(ax,ay,aw,ah,4,a,b,255);
 clip(ax,ay,aw,ah);picture(k,ax,ay,aw,ah);noclip();
 rr_ring(ax,ay,aw,ah,4,1,0x5e4320,0x5e4320,255);
 /* value */
 s32 mr=w*14/100+2,mx=ax+mr-2,my=ay+mr-2;char v[12];num(v,k->valor,k->valor!=100);
 u32 mc=k->valor==100?0x6e1a14:k->valor<0?0xa01e1e:0x2e6a2e;
 disc(mx,my,mr,0xecd38e,0x8f6528);disc(mx,my,mr-3,mix(mc,0xffffff,40),mc);
 text_c(mx,my-8,v,0xf6ead0,1);
 /* name in up to the lines that fit */
 s32 ny=ay+ah+3,lines=(y+h-e-ny)/16,maxc=(w-2*e)/8;const char *n=idioma_tr(K,k->nombre);
 for(s32 l=0;l<lines&&*n;l++){
  char t[32];s32 len=0,last=-1;
  while(n[len]&&len<maxc&&len<31){if(n[len]==' ')last=len;len++;}
  if(n[len]&&last>0)len=last;else if(n[len]&&len>1&&(u8)n[len-1]>=1&&(u8)n[len-1]<=8)len--;  /* not in the middle of a two-byte letter */
  for(s32 i=0;i<len;i++)t[i]=n[i];t[len]=0;
  text_c(x+w/2,ny+l*16,t,0x2e2016,1);
  n+=len;while(*n==' ')n++;
 }
 if(f&4)rr_fill(x,y,w,h,r,0,0,120);
}
static void die(s32 x,s32 y,s32 d,u32 v){
 rr_fill(x+2,y+3,d,d,d/5,0,0,100);rr_fill(x,y,d,d,d/5,0xffffff,0xd8d4cc,255);
 if(!v){text_c(x+d/2,y+d/2-8,"?",0x2a1d14,1);return;}
 static const u8 PIPS[7][7]={{0},{1,4},{2,0,8},{3,0,4,8},{4,0,2,6,8},{5,0,2,4,6,8},{6,0,2,3,5,6,8}};
 for(u32 i=1;i<=PIPS[v][0];i++){u32 p=PIPS[v][i];disc(x+d/4+(s32)(p%3)*d/4,y+d/4+(s32)(p/3)*d/4,d/12+1,0x3a1a10,0x1a0a06);}
}
/* ---- Layout (design 1000 x 740, scaled by k/1000) ---- */
static void hand_rect(u32 i,s32 *x,s32 *y,s32 *w,s32 *h){*w=Z(112);*h=Z(164);*x=Z(110)+(s32)i*Z(130);*y=Z(508)-(X->sel[i]?Z(14):0);}
static void pile_rect(u32 k,s32 *x,s32 *y,s32 *w,s32 *h){*w=Z(52);*h=Z(76);*x=Z(206)+(s32)k*Z(62);*y=Z(420)-(X->selm[X->pag*PAGINA+k]?Z(8):0);}
static void prev_btn(s32 *x,s32 *y,s32 *w,s32 *h){*x=Z(170);*y=Z(420);*w=Z(28);*h=Z(76);}
static void next_btn(s32 *x,s32 *y,s32 *w,s32 *h){*x=Z(770);*y=Z(420);*w=Z(28);*h=Z(76);}
static void main_btn(s32 *x,s32 *y,s32 *w,s32 *h){*x=Z(300);*y=Z(694);*w=Z(200);*h=Z(36);}
static void new_btn(s32 *x,s32 *y,s32 *w,s32 *h){*x=Z(530);*y=Z(694);*w=Z(200);*h=Z(36);}
static void close_btn(s32 *x,s32 *y,s32 *d){*d=Z(26);*x=(s32)X->rw-(s32)X->m-*d-Z(14);*y=(s32)X->m+Z(14);}
static void niv_btn(u32 i,s32 *x,s32 *y,s32 *w,s32 *h){*x=Z(640)+(s32)i*Z(100);*y=Z(24);*w=Z(90);*h=Z(30);}
static u32 nivel=1;   /* the computer's level, 1 or 2; kept while the system runs ("cartas.nivel") */
static const char *main_label(void){
 switch(X->fase){case F_SORTEO:return "Repartir";case F_TIRAR:return "Tirar dados";case F_ELEGIR:return "Jugar";
  case F_RESULTADO:return X->njug[0]||X->njug[1]?"Seguir":"Empezar";default:return "Otra partida";}
}
static void button(s32 x,s32 y,s32 w,s32 h,const char *t,int hov){
 rr_fill(x+2,y+3,w,h,h/2,0,0,90);
 rr_fill(x,y,w,h,h/2,hov==2?0x6fbf5a:hov?0xd9a84e:0xb8862e,hov==2?0x2e6a22:hov?0x8a5a1a:0x6e4a14,255);   /* 2 = the level chosen */rr_ring(x,y,w,h,h/2,1,0xfff0c0,0x4a3010,160);
 text_c(x+w/2,y+(h-16)/2,t,0xffffff,1);
}
static u32 nsel(void){u32 n=0;for(u32 i=0;i<6;i++)n+=X->sel[i];for(u32 i=0;i<X->nmon[0];i++)n+=X->selm[i];return n;}
static u32 paginas(void){return X->nmon[0]?(X->nmon[0]+PAGINA-1)/PAGINA:1;}
static void paint(void){
 struct Ctx *x=CTX;u32 w=x->rw,h=x->rh;
 for(u64 i=0;i<(u64)w*h;i++)x->canvas[i]=x->glass[i];
 target(x->canvas,0,0,w,h);noclip();
 char t[120],v[16];
 t[0]=0;cat(t,"Mazo central: ");cat(t,num(v,(s32)x->nmazo,0));cat(t,"   Tu mont\242n: ");cat(t,num(v,(s32)x->nmon[0],0));
 cat(t,"   Mont\242n del ordenador: ");cat(t,num(v,(s32)x->nmon[1],0));
 font_text(Z(40),Z(30)+40,t,0xd9c9a0,1);
 /* the computer: its hand face down and its pile */
 for(u32 i=0;i<x->nmano[1];i++)card(Z(420)+(s32)i*Z(58),Z(84),Z(50),Z(74),0,1);
 if(x->nmon[1]){t[0]=0;cat(t,"+");cat(t,num(v,(s32)x->nmon[1],0));cat(t," en su mont\242n");font_text(Z(420)+6*Z(58)+Z(4),Z(112),t,0xd9c9a0,1);}
 /* dice and points */
 text_sh(Z(40),Z(176),"ORDENADOR",0xf1e3bf,1);die(Z(40),Z(200),Z(44),x->dado[1]);
 text_sh(Z(40),Z(304),"TU",0xf1e3bf,1);die(Z(40),Z(328),Z(44),x->dado[0]);
 if(x->fase==F_RESULTADO&&(x->njug[0]||x->njug[1])){
  text_sh(Z(96),Z(208),num(v,x->puntos[1],0),x->ganador==1?0x86efac:0xffd0a0,2);
  text_sh(Z(96),Z(336),num(v,x->puntos[0],0),x->ganador==0?0x86efac:0xffd0a0,2);
 }
 /* where the cards played came from, and how many came back to the hand from the pack */
 for(u32 p=0;p<2;p++)if(x->njug[p]&&x->fase==F_RESULTADO){s32 yy=p?Z(252):Z(380);
  t[0]=0;cat(t,num(v,(s32)x->de_mano[p],0));cat(t," mano (repone ");cat(t,num(v,(s32)x->repone[p],0));cat(t,")");font_text(Z(40),yy,t,0x8ea6cc,1);
  t[0]=0;cat(t,num(v,(s32)(x->njug[p]-x->de_mano[p]),0));cat(t," del mont\242n");font_text(Z(40),yy+16,t,0x8ea6cc,1);}
 /* the levels */
 for(u32 i=0;i<2;i++){s32 bx,by,bw,bh;niv_btn(i,&bx,&by,&bw,&bh);char n[8]="Nivel 1";n[6]=(char)('1'+i);button(bx,by,bw,bh,n,nivel==i+1?2:x->hover==H_NIV+i);}
 /* table: the computer's cards face down until both are shown */
 for(u32 i=0;i<x->njug[1];i++)card(Z(206)+(s32)i*Z(80),Z(174),Z(72),Z(104),x->jug[1][i],x->tap&&x->fase==F_ELEGIR?1:0);
 for(u32 i=0;i<x->njug[0];i++)card(Z(206)+(s32)i*Z(80),Z(302),Z(72),Z(104),x->jug[0][i],0);
 text_c(Z(485),Z(282),x->msg,0xfff3c0,1);
 /* right column: what the points mean and the central pack */
 font_text(Z(812),Z(176),"Suman tus (+)",0xd9c9a0,1);font_text(Z(812),Z(194),"y restan las",0xd9c9a0,1);font_text(Z(812),Z(212),"del otro (-).",0xd9c9a0,1);
 if(x->nmazo)card(Z(840),Z(262),Z(76),Z(108),0,1);
 text_c(Z(878),Z(376),num(v,(s32)x->nmazo,0),0xf1e3bf,1);
 if(x->nfuera){t[0]=0;cat(t,num(v,(s32)x->nfuera,0));cat(t," fuera");text_c(Z(878),Z(394),t,0xe0a0a0,1);}
 /* the score: the points of each hand go to its winner from the first one */
 rr_fill(Z(812),Z(416),Z(140),Z(86),Z(10),0x1a3320,0x10200f,235);rr_ring(Z(812),Z(416),Z(140),Z(86),Z(10),1,0xc99a52,0x6e5226,190);
 text_c(Z(882),Z(420),"MARCADOR",0xf1e3bf,1);
 font_text(Z(820),Z(442),"Ordenador",0xd9c9a0,1);font_text(Z(820),Z(462),"T\243",0xd9c9a0,1);
 {char a[12],b[12];num(a,x->marc[1],0);num(b,x->marc[0],0);
  font_text(Z(944)-(s32)tlen(a)*8,Z(442),a,x->marc[1]>x->marc[0]?0x86efac:0xffd0a0,1);font_text(Z(944)-(s32)tlen(b)*8,Z(462),b,x->marc[0]>x->marc[1]?0x86efac:0xffd0a0,1);}
 /* my pile, a page at a time */
 text_sh(Z(40),Z(428),"TU MONTON",0xf1e3bf,1);
 t[0]=0;cat(t,num(v,(s32)x->nmon[0],0));cat(t," cartas");font_text(Z(40),Z(448),t,0xd9c9a0,1);
 if(x->nmon[0]>PAGINA){t[0]=0;cat(t,"p\240gina ");cat(t,num(v,(s32)x->pag+1,0));cat(t,"/");cat(t,num(v,(s32)paginas(),0));font_text(Z(40),Z(468),t,0x8ea6cc,1);}
 for(u32 k=0;k<PAGINA&&x->pag*PAGINA+k<x->nmon[0];k++){u32 i=x->pag*PAGINA+k;s32 cx,cy,cw,ch;pile_rect(k,&cx,&cy,&cw,&ch);
  u32 f=x->selm[i]?2:0;if(x->fase==F_ELEGIR&&!x->selm[i]&&nsel()>=x->dado[0])f|=4;card(cx,cy,cw,ch,x->mon[0][i],f);}
 if(x->nmon[0]>PAGINA){s32 bx,by,bw,bh;prev_btn(&bx,&by,&bw,&bh);button(bx,by,bw,bh,"<",x->hover==H_PREV);next_btn(&bx,&by,&bw,&bh);button(bx,by,bw,bh,">",x->hover==H_NEXT);}
 /* my hand */
 for(u32 i=0;i<x->nmano[0];i++){s32 cx,cy,cw,ch;hand_rect(i,&cx,&cy,&cw,&ch);
  u32 f=x->sel[i]?2:0;if(x->fase==F_ELEGIR&&!x->sel[i]&&nsel()>=x->dado[0])f|=4;card(cx,cy,cw,ch,x->mano[0][i],f);
  char d[2]={(char)('1'+i),0};text_c(cx+cw/2,Z(674),d,0x8ea6cc,1);}
 /* buttons */
 s32 bx,by,bw,bh;main_btn(&bx,&by,&bw,&bh);button(bx,by,bw,bh,main_label(),x->hover==H_MAIN);
 new_btn(&bx,&by,&bw,&bh);button(bx,by,bw,bh,"Nueva partida",x->hover==H_NEW);
 s32 cx,cy,d;close_btn(&cx,&cy,&d);int on=x->hover==H_CLOSE;
 if(on)disc(cx+d/2,cy+d/2,d/2,0xf0524b,0xc42b1c);else rr_fill(cx,cy,d,d,d/2,0xffffff,0xffffff,30);
 s32 a=d*3/10,b=d-a;u32 col=on?0xffffff:0xc8d6ee;line(cx+a,cy+a,cx+b-1,cy+b-1,1,col);line(cx+b-1,cy+a,cx+a,cy+b-1,1,col);
 /* 2026-12-18: "-", to minimise (include/minimo.h). */
 if(ventana_puede()){cx-=d+Z(6);on=x->hover==H_MIN;rr_fill(cx,cy,d,d,d/2,0xffffff,0xffffff,on?100:30);rr_fill(cx+a,cy+d/2-1,d-2*a,2,0,0xffffff,0xffffff,on?255:200);}
 blit();
}
/* ---- The game (as Tribus.exe, Desktop\fichas\juego_windows\tribus.c of 2026-12-05) ---- */
static u64 rnd(void){u64 v=X->seed;v^=v<<13;v^=v>>7;v^=v<<17;X->seed=v;return v;}
static void msg(const char *a,const char *b,const char *c){X->msg[0]=0;cat(X->msg,a);if(b)cat(X->msg,b);if(c)cat(X->msg,c);}
static void ms(const char *s){cat(X->msg,s);}
static void mn(s32 v){char t[12];cat(X->msg,num(t,v,0));}
/* The hand is never more than 6; it refills from the central pack only. */
static void refill(u32 p){struct Ctx *x=CTX;while(x->nmano[p]<6&&x->nmazo)x->mano[p][x->nmano[p]++]=x->mazo[--x->nmazo];}
static int has_cards(u32 p){return X->nmano[p]+X->nmon[p]>0;}
static void clear_sel(void){for(u32 i=0;i<6;i++)X->sel[i]=0;for(u32 i=0;i<MAZO;i++)X->selm[i]=0;}
static void new_game(void){
 struct Ctx *x=CTX;u32 n=0;
 for(u32 i=0;i<NCARTAS;i++)for(u32 c=0;c<CARTA[i].copias;c++)x->mazo[n++]=(u8)i;
 for(u32 i=n-1;i;i--){u32 j=(u32)(rnd()%(i+1));u8 t=x->mazo[i];x->mazo[i]=x->mazo[j];x->mazo[j]=t;}
 x->nmazo=n;x->nmano[0]=x->nmano[1]=0;x->nmon[0]=x->nmon[1]=0;x->njug[0]=x->njug[1]=0;x->pag=0;clear_sel();
 x->nfuera=0;x->fuera=0;x->marc[0]=x->marc[1]=0;
 x->fase=F_SORTEO;x->dado[0]=x->dado[1]=0;x->primero=2;
 msg("Pulsa Repartir. Cartas tapadas; el nivel 2 es m\240s dif\241cil.",0,0);
}
/* No draw: with the cards face down nobody plays first. */
static void deal(void){
 struct Ctx *x=CTX;x->dado[0]=x->dado[1]=0;
 x->primero=1;refill(1);refill(0);
 msg("Cartas repartidas.",0,0);
 x->fase=F_RESULTADO;x->ganador=2;
}
/* The computer (user, 5-dic: "el nivel tres es el adecuado ... deja ese como primer nivel, y crea un segundo nivel mas
 * dificil"). Both throw a die and see both; the computer puts its cards face down, the player chooses his and they are
 * shown together. Nobody sees the other's: each card counts by its size |value|.
 * Level 1: studies the player (how strong he plays against what he could, his last 40 hands), imagines his play 1500
 *   times with that habit, counts what each card is worth and that the hand refills from the pack, and between plays
 *   almost as good picks one at random (bluff).
 * Level 2: the same, but also thinks of what the player would do knowing how it plays: imagines 800 hands of his and
 *   looks for the mix of plays he cannot exploit (both learn at once, 300 rounds). Against that mix, and as far as it
 *   already knows him, his habit too, it chooses; not knowing him yet it plays the mix. */
static s32 weigh(u8 id){s32 v=CARTA[id].valor;return v<0?-v:v;}
static u8 HIST[40];static u32 NHIST;   /* how strong the player played, in % of the strongest he could */
/* A possible play: the a best of the hand (or the weakest, wh) and the b best of the pile (or the weakest, wp). */
struct Cand {s32 s,m,a,hm,pb,pw,sv;};   /* sv: their sum with sign (for the pot without the pack) */
static u32 OH[6],ONH,ONP;static s32 OC;static u32 OP[MAZO];
static struct Cand candidate(u32 a,u32 b,u32 wh,u32 wp){
 struct Ctx *x=CTX;struct Cand c={0,0,(s32)(a+wh),0,(s32)b,(s32)wp,0};
 for(u32 i=0;i<a+wh;i++){u32 q=wh?OH[ONH-1]:OH[i];s32 w=weigh(x->mano[1][q]);c.hm|=1<<q;c.s+=w;c.m+=w+OC;c.sv+=CARTA[x->mano[1][q]].valor;}
 for(u32 i=0;i<b+wp;i++){u32 q=wp?OP[ONP-1]:OP[i];s32 w=weigh(x->mon[1][q]);c.s+=w;c.m+=w+OC;c.sv+=CARTA[x->mon[1][q]].valor;}
 return c;
}
/* The strongest a side can play with its die (for the player's habit). */
static s32 best_possible(u32 p,u32 d){
 struct Ctx *x=CTX;static s32 w[6+MAZO];u32 n=0;s32 s=0;
 for(u32 i=0;i<x->nmano[p];i++)w[n++]=weigh(x->mano[p][i]);
 for(u32 i=0;i<x->nmon[p];i++)w[n++]=weigh(x->mon[p][i]);
 for(u32 k=0;k<d&&k<n;k++){u32 b=k;for(u32 i=k+1;i<n;i++)if(w[i]>w[b])b=i;s32 t=w[k];w[k]=w[b];w[b]=t;s+=w[k];}
 return s;
}
/* What the computer wins with play c if the player plays suyo (mat: what his cards are worth for its pile). */
static double RS;static s32 REPO;
static s32 payoff(const struct Cand *c,s32 suyo,s32 mat){
 s32 bote=c->sv+(s32)(suyo*RS);
 if(X->fuera){s32 nk=c->a+c->pb+c->pw;   /* the winner takes to the score the points of both */
  return (c->s>suyo?bote:c->s==suyo?0:-bote)-nk*OC;}
 return (c->s>suyo?mat+bote:c->s==suyo?0:-c->m-bote)+c->a*REPO;   /* the score counts from the first hand */
}
#define NT 800   /* level 2: hands of the player imagined */
#define NU 7     /* the player's plays: the weakest, or his k best (k = 1..6) */
static s32 A2[64][NT][NU];static u8 nu2[NT];static float hab[NT][NU];
static double Rc[64],Sc[64],Ru[NT][NU],Su[NT][NU],pc[64],pu[NT][NU],vq[64];
static void computer_choose(u8 *qh,u8 *qm){
 struct Ctx *x=CTX;u32 d=x->dado[1];OC=8;ONH=x->nmano[1];ONP=x->nmon[1];
 for(u32 i=0;i<ONH;i++){s32 w=weigh(x->mano[1][i]);u32 j=i;while(j&&weigh(x->mano[1][OH[j-1]])<w){OH[j]=OH[j-1];j--;}OH[j]=i;}
 for(u32 i=0;i<ONP;i++){s32 w=weigh(x->mon[1][i]);u32 j=i;while(j&&weigh(x->mon[1][OP[j-1]])<w){OP[j]=OP[j-1];j--;}OP[j]=i;}
 static struct Cand cs[64];u32 nc=0;
 for(u32 a=0;a<=ONH&&a<=d;a++)for(u32 b=0;b<=ONP&&a+b<=d;b++)if(a+b)cs[nc++]=candidate(a,b,0,0);
 if(ONH)cs[nc++]=candidate(0,0,1,0);
 if(ONP)cs[nc++]=candidate(0,0,0,1);
 /* what it does not see: the pack and the player's hand */
 static u8 pool[MAZO+6];u32 np=0;s64 suma=0;
 for(u32 i=0;i<x->nmazo;i++)suma+=pool[np++]=(u8)weigh(x->mazo[i]);
 for(u32 i=0;i<x->nmano[0];i++)suma+=pool[np++]=(u8)weigh(x->mano[0][i]);
 RS=1;   /* what each point of weight it does not see is worth with sign, on average */
 {s64 sv=0;for(u32 i=0;i<x->nmazo;i++)sv+=CARTA[x->mazo[i]].valor;for(u32 i=0;i<x->nmano[0];i++)sv+=CARTA[x->mano[0][i]].valor;
  for(u32 i=0;i<x->nmon[0];i++)sv+=CARTA[x->mon[0][i]].valor;
  s64 sp=suma;for(u32 i=0;i<x->nmon[0];i++)sp+=weigh(x->mon[0][i]);if(sp)RS=(double)sv/(double)sp;}
 REPO=x->nmazo&&np?(s32)(suma/np)+OC:0;   /* what refilling a card of the hand is worth */
 u8 m6[6];u32 nm=0;   /* the player's pile, in sight: its 6 best */
 for(u32 i=0;i<x->nmon[0];i++){u8 w=(u8)weigh(x->mon[0][i]);u32 j;
  if(nm<6)j=nm++;else if(w>m6[5])j=5;else continue;
  while(j&&m6[j-1]<w){m6[j]=m6[j-1];j--;}m6[j]=w;}
 /* the player's habit: half strong and half weak while it learns, and what he has done */
 u8 cost[42];u32 ncost=0;cost[ncost++]=100;cost[ncost++]=0;
 for(u32 i=0;i<NHIST;i++)cost[ncost++]=HIST[i];
 u32 d0=x->dado[0],hn=x->nmano[0]<np?x->nmano[0]:np,best=0;
 if(nivel==1){
  static s64 ev[64];for(u32 q=0;q<64;q++)ev[q]=0;u32 veces=1500;
  for(u32 t=0;t<veces;t++){
   u8 c[12];u32 n=0;s32 floja=1000;
   for(u32 i=0;i<hn;i++){u32 j=i+(u32)(rnd()%(np-i));u8 tmp=pool[i];pool[i]=pool[j];pool[j]=tmp;c[n++]=pool[i];if(pool[i]<floja)floja=pool[i];}
   for(u32 i=0;i<nm;i++){c[n++]=m6[i];if(!hn&&m6[i]<floja)floja=m6[i];}
   if(!n)continue;
   for(u32 i=1;i<n;i++){u8 v=c[i];u32 j=i;while(j&&c[j-1]<v){c[j]=c[j-1];j--;}c[j]=v;}
   u32 kmax=d0<n?d0:n;
   s32 r=cost[rnd()%ncost],suyo,mat;
   if(r<20){suyo=floja;mat=floja+OC;}                       /* gives his weakest card */
   else{s32 k=(r*(s32)kmax+50)/100;if(k<1)k=1;suyo=0;for(s32 i=0;i<k;i++)suyo+=c[i];mat=suyo+k*OC;}
   for(u32 q=0;q<nc;q++)ev[q]+=payoff(&cs[q],suyo,mat);
  }
  for(u32 k=1;k<nc;k++)if(ev[k]*8+cs[k].a>ev[best]*8+cs[best].a)best=k;
  /* bluff: among those almost as good as the best (4 points on average), one at random */
  u32 casi[64],ncasi=0;
  for(u32 k=0;k<nc;k++)if((ev[best]-ev[k])<=4LL*veces)casi[ncasi++]=k;
  best=casi[rnd()%ncasi];
 }else{
  /* Level 2. A2[q][t][u]: what it wins with its play q if the player's hand is t and he plays u. */
  u32 T=0;
  for(u32 t=0;t<NT;t++){
   u8 c[12];u32 n=0;s32 floja=1000;
   for(u32 i=0;i<hn;i++){u32 j=i+(u32)(rnd()%(np-i));u8 tmp=pool[i];pool[i]=pool[j];pool[j]=tmp;c[n++]=pool[i];if(pool[i]<floja)floja=pool[i];}
   for(u32 i=0;i<nm;i++){c[n++]=m6[i];if(!hn&&m6[i]<floja)floja=m6[i];}
   if(!n)continue;
   for(u32 i=1;i<n;i++){u8 v=c[i];u32 j=i;while(j&&c[j-1]<v){c[j]=c[j-1];j--;}c[j]=v;}
   u32 kmax=d0<n?d0:n;nu2[T]=(u8)(kmax+1);
   for(u32 u=0;u<=kmax;u++){
    s32 suyo=0,mat;
    if(!u){suyo=floja;mat=floja+OC;}else{for(u32 i=0;i<u;i++)suyo+=c[i];mat=suyo+(s32)u*OC;}
    for(u32 q=0;q<nc;q++)A2[q][T][u]=payoff(&cs[q],suyo,mat);
   }
   for(u32 u=0;u<NU;u++)hab[T][u]=0;   /* the player's habit in this hand */
   for(u32 i=0;i<ncost;i++){s32 r=cost[i];u32 u;if(r<20)u=0;else{s32 k=(r*(s32)kmax+50)/100;u=k<1?1:(u32)k;}hab[T][u]+=1.f/(float)ncost;}
   T++;
  }
  if(!T){best=nc-1;goto fin;}
  /* both learn at once (regret for what was not played): the mix the player cannot exploit comes out */
  for(u32 q=0;q<64;q++){Rc[q]=0;Sc[q]=0;}
  for(u32 t=0;t<NT;t++)for(u32 u=0;u<NU;u++){Ru[t][u]=0;Su[t][u]=0;}
  for(u32 it=0;it<300;it++){
   double z=0;for(u32 q=0;q<nc;q++)z+=Rc[q]>0?Rc[q]:0;
   for(u32 q=0;q<nc;q++)pc[q]=z>0?(Rc[q]>0?Rc[q]/z:0):1.0/nc;
   for(u32 t=0;t<T;t++){double zu=0;for(u32 u=0;u<nu2[t];u++)zu+=Ru[t][u]>0?Ru[t][u]:0;
    for(u32 u=0;u<nu2[t];u++)pu[t][u]=zu>0?(Ru[t][u]>0?Ru[t][u]/zu:0):1.0/nu2[t];}
   /* what each play of its own wins against the player's mix of now */
   double media=0;
   for(u32 q=0;q<nc;q++){double s=0;for(u32 t=0;t<T;t++)for(u32 u=0;u<nu2[t];u++)s+=pu[t][u]*A2[q][t][u];
    vq[q]=s/T;media+=pc[q]*vq[q];}
   for(u32 q=0;q<nc;q++){Rc[q]+=vq[q]-media;Sc[q]+=pc[q];}
   /* what the player wins (what it loses) with each play of his against its mix of now */
   for(u32 t=0;t<T;t++){double vu[NU],mu=0;
    for(u32 u=0;u<nu2[t];u++){double s=0;for(u32 q=0;q<nc;q++)s-=pc[q]*A2[q][t][u];vu[u]=s;mu+=pu[t][u]*s;}
    for(u32 u=0;u<nu2[t];u++){Ru[t][u]+=vu[u]-mu;Su[t][u]+=pu[t][u];}}
  }
  /* the more it knows him, the more his habit counts (up to a half) */
  double w=NHIST>=10?0.5*NHIST/40:0,mejor=-1e300;
  if(w==0){   /* it does not know him yet: it plays the mix */
   double z=0;for(u32 q=0;q<nc;q++)z+=Sc[q];
   double r=(double)(rnd()%1000000)/1000000*z;best=nc-1;
   for(u32 q=0;q<nc;q++){r-=Sc[q];if(r<0){best=q;break;}}
  }else
  for(u32 q=0;q<nc;q++){double s=0;
   for(u32 t=0;t<T;t++){double zu=0;for(u32 u=0;u<nu2[t];u++)zu+=Su[t][u];
    for(u32 u=0;u<nu2[t];u++)s+=((1-w)*(zu>0?Su[t][u]/zu:1.0/nu2[t])+w*hab[t][u])*A2[q][t][u];}
   if(s>mejor){mejor=s;best=q;}}
 }
fin:;
 struct Cand c=cs[best];
 for(u32 i=0;i<6;i++)if(c.hm>>i&1)qh[i]=1;
 for(s32 i=0;i<c.pb;i++)qm[OP[i]]=1;
 if(c.pw)qm[OP[ONP-1]]=1;
}
/* The computer plays (it has thrown its die): its cards, face down. */
static void computer_turn(void){
 struct Ctx *x=CTX;x->njug[1]=0;x->de_mano[1]=0;x->repone[1]=0;
 if(!(x->nmano[1]+x->nmon[1])){refill(1);return;}
 u8 qh[6]={0};static u8 qm[MAZO];for(u32 i=0;i<MAZO;i++)qm[i]=0;
 computer_choose(qh,qm);
 u32 m=0;for(u32 i=0;i<x->nmano[1];i++){if(qh[i])x->jug[1][x->njug[1]++]=x->mano[1][i];else x->mano[1][m++]=x->mano[1][i];}x->nmano[1]=m;
 x->de_mano[1]=x->njug[1];
 m=0;for(u32 i=0;i<x->nmon[1];i++){if(qm[i])x->jug[1][x->njug[1]++]=x->mon[1][i];else x->mon[1][m++]=x->mon[1][i];}x->nmon[1]=m;
 u32 antes=x->nmano[1];refill(1);x->repone[1]=x->nmano[1]-antes;
}
static void resolve(void){
 struct Ctx *x=CTX;
 for(u32 p=0;p<2;p++){s32 s=0;for(u32 i=0;i<x->njug[p];i++){s32 v=CARTA[x->jug[p][i]].valor;if(v>0)s+=v;}
  for(u32 i=0;i<x->njug[1-p];i++){s32 v=CARTA[x->jug[1-p][i]].valor;if(v<0)s+=v;}x->puntos[p]=s;}
 x->ganador=x->puntos[0]>x->puntos[1]?0:x->puntos[1]>x->puntos[0]?1:2;
 s32 bote=x->puntos[0]+x->puntos[1];   /* user, 30-nov: the score adds from the first hand */
 if(x->ganador<2)x->marc[x->ganador]+=bote;
 if(!x->fuera){
  if(x->ganador==0){msg("\255Ganas la jugada! Te llevas sus cartas y sumas ",0,0);mn(bote);ms(" al marcador.");}
  else if(x->ganador==1){msg("Gana el ordenador: se lleva tus cartas y suma ",0,0);mn(bote);ms(" al marcador.");}
  else msg("Empate: cada uno guarda sus cartas; nadie suma.",0,0);
 }else{   /* user, 29-nov: the points of both go to the winner; the cards leave the game */
  u32 g=x->ganador;
  if(g<2){msg(g==0?"\255Ganas la jugada! Sumas ":"Gana el ordenador: suma ",0,0);mn(x->puntos[g]);ms(" + ");mn(x->puntos[1-g]);ms(" = ");mn(bote);ms(" al marcador. Las cartas salen del juego.");}
  else msg("Empate: nadie suma. Las cartas salen del juego.",0,0);
 }
 x->fase=F_RESULTADO;
}
static void start_hand(void){
 struct Ctx *x=CTX;x->njug[0]=x->njug[1]=0;x->dado[0]=x->dado[1]=0;clear_sel();
 int sin0=!has_cards(0),sin1=!has_cards(1);
 if(sin0||sin1){
  x->fase=F_FIN;
  if(x->marc[0]!=x->marc[1]){
   if(x->marc[0]>x->marc[1]){msg("\255Has ganado la partida por el marcador! ",0,0);mn(x->marc[0]);ms(" a ");mn(x->marc[1]);ms(".");}
   else{msg("Gana el ordenador por el marcador: ",0,0);mn(x->marc[1]);ms(" a ");mn(x->marc[0]);ms(".");}
  }
  else if(sin0&&sin1)msg("Partida empatada: los dos sin cartas.",0,0);
  else if(sin1)msg("\255Has ganado la partida! El ordenador se ha quedado sin cartas.",0,0);
  else msg("Gana el ordenador: te has quedado sin cartas.",0,0);
  return;
 }
 x->tap=1;                 /* always face down (user, 5-dic) */
 x->fuera=!x->nmazo;       /* user, 29-nov: without the central pack, what is played leaves the game */
 if(x->fuera)msg("Sin mazo: quien gane la jugada suma los puntos de los dos. Tirad los dados.",0,0);
 else msg("Cartas tapadas: tirad los dados.",0,0);
 x->fase=F_TIRAR;
}
static void throw_die(void){
 struct Ctx *x=CTX;x->dado[0]=1+(u32)(rnd()%6);x->fase=F_ELEGIR;clear_sel();
 x->dado[1]=1+(u32)(rnd()%6);computer_turn();   /* it puts its cards face down */
 if(!has_cards(0))msg("No tienes cartas: pulsa Jugar.",0,0);
 else{msg("El ordenador pone ",0,0);mn((s32)x->njug[1]);ms(x->njug[1]==1?" tapada. Juega hasta ":" tapadas. Juega hasta ");mn((s32)x->dado[0]);ms(" de tu mano o tu mont\242n.");}
}
static void toggle(u32 i){
 struct Ctx *x=CTX;if(x->fase!=F_ELEGIR||i>=x->nmano[0])return;
 if(x->sel[i])x->sel[i]=0;else if(nsel()<x->dado[0])x->sel[i]=1;
}
static void toggle_pile(u32 i){
 struct Ctx *x=CTX;if(x->fase!=F_ELEGIR||i>=x->nmon[0])return;
 if(x->selm[i])x->selm[i]=0;else if(nsel()<x->dado[0])x->selm[i]=1;
}
static void play(void){
 struct Ctx *x=CTX;
 if(has_cards(0)&&!nsel()){msg("Elige al menos una carta.",0,0);return;}
 {s32 pos=best_possible(0,x->dado[0]),s=0;   /* the player's habit, for the computer */
  for(u32 i=0;i<x->nmano[0];i++)if(x->sel[i])s+=weigh(x->mano[0][i]);
  for(u32 i=0;i<x->nmon[0];i++)if(x->selm[i])s+=weigh(x->mon[0][i]);
  if(pos>0&&!x->fuera){if(NHIST==40){for(u32 i=0;i<39;i++)HIST[i]=HIST[i+1];NHIST--;}HIST[NHIST++]=(u8)(s*100/pos);}}
 u32 k=0;x->njug[0]=0;
 for(u32 i=0;i<x->nmano[0];i++){if(x->sel[i])x->jug[0][x->njug[0]++]=x->mano[0][i];else x->mano[0][k++]=x->mano[0][i];}
 x->nmano[0]=k;x->de_mano[0]=x->njug[0];k=0;
 for(u32 i=0;i<x->nmon[0];i++){if(x->selm[i])x->jug[0][x->njug[0]++]=x->mon[0][i];else x->mon[0][k++]=x->mon[0][i];}
 x->nmon[0]=k;u32 k2=x->nmano[0];clear_sel();if(x->pag>=paginas())x->pag=paginas()-1;
 refill(0);x->repone[0]=x->nmano[0]-k2;
 resolve();
}
static void go_on(void){
 struct Ctx *x=CTX;
 if(x->fuera)x->nfuera+=x->njug[0]+x->njug[1];
 else for(u32 p=0;p<2;p++)for(u32 i=0;i<x->njug[p];i++){u32 to=x->ganador<2?x->ganador:p;x->mon[to][x->nmon[to]++]=x->jug[p][i];}
 start_hand();
}
static void main_action(void){
 switch(X->fase){case F_SORTEO:deal();break;case F_TIRAR:throw_die();break;case F_ELEGIR:play();break;case F_RESULTADO:go_on();break;default:new_game();}
}
static void set_level(u32 n){
 if(n==nivel)return;
 nivel=n;K->publish("cartas.nivel",n);
 msg(n==1?"Nivel 1: el ordenador te estudia y lo calcula todo.":"Nivel 2: m\240s dif\241cil: busca la jugada que no puedes aprovechar.",0,0);
}
static void page(s32 d){struct Ctx *x=CTX;s32 p=(s32)x->pag+d;if(p<0||p>=(s32)paginas())return;x->pag=(u32)p;}
/* ---- Input ---- */
static u32 hit(u32 fx,u32 fy){
 struct Ctx *c=CTX;if(fx<c->ox||fy<c->oy)return NO_HIT;s32 x=(s32)(fx-c->ox),y=(s32)(fy-c->oy),bx,by,bw,bh,d;
 close_btn(&bx,&by,&d);if(x>=bx&&x<bx+d&&y>=by&&y<by+d)return H_CLOSE;
 bx-=d+Z(6);if(x>=bx&&x<bx+d&&y>=by&&y<by+d&&ventana_puede())return H_MIN;
 main_btn(&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return H_MAIN;
 new_btn(&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return H_NEW;
 for(u32 i=0;i<2;i++){niv_btn(i,&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return H_NIV+i;}
 if(c->nmon[0]>PAGINA){prev_btn(&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return H_PREV;
  next_btn(&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return H_NEXT;}
 for(u32 i=0;i<c->nmano[0];i++){hand_rect(i,&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return i;}
 for(u32 k=0;k<PAGINA&&c->pag*PAGINA+k<c->nmon[0];k++){pile_rect(k,&bx,&by,&bw,&bh);if(x>=bx&&x<bx+bw&&y>=by&&y<by+bh)return H_PILE+c->pag*PAGINA+k;}
 return NO_HIT;
}
static u32 keys(void){
 int r;u32 changed=0;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;if(k>=0x80||k==0xe0)continue;
  if(k==0x01)return 1;
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)return k;
  if(k>=0x02&&k<=0x07){toggle((u32)(k-0x02));changed=1;}
  else if(k==0x1c||k==0x39){main_action();changed=1;}
  else if(k==0x31){new_game();changed=1;}
  else if(k==0x4b){page(-1);changed=1;}
  else if(k==0x4d){page(1);changed=1;}
 }
 if(changed)paint();
 return 0;
}
static int mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){
  pointer_hide();x->px=nx;x->py=ny;pointer_show();
  u32 h=hit(x->px,x->py);if(h<6||h>=H_PILE)h=NO_HIT;
  if(h!=x->hover){x->hover=h;paint();}
 }
 u32 b=raton->buttons,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 h=hit(x->px,x->py);
 if(h==H_CLOSE)return 1;
 if(h==H_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h==H_MAIN)main_action();else if(h==H_NEW)new_game();else if(h==H_NIV||h==H_NIV+1)set_level(h-H_NIV+1);else if(h==H_PREV)page(-1);else if(h==H_NEXT)page(1);
 else if(h<6)toggle(h);else if(h>=H_PILE&&h!=NO_HIT)toggle_pile(h-H_PILE);else return 0;
 paint();return 0;
}
static u32 loop(void){for(;;){u32 k=keys();if(k)return k;if(mouse())return 1;__asm__ volatile("hlt");}}
static int layout(const struct Kapi *k){
 struct Ctx *x=CTX;
 u32 kw=P.width*940/1000,kh=P.height*940/740;x->k=kw<kh?kw:kh;if(x->k<600)return 0;
 x->s=x->k>=1800?2:1;x->rw=(u32)Z(1000);x->rh=(u32)Z(740);x->m=(u32)Z(12);
 u64 region=(u64)x->rw*x->rh*4;x->sink_pages=(region*3+4095)/4096;
 x->sink=k->alloc(x->sink_pages);if(!x->sink)return 0;
 x->saved=x->sink;x->glass=(u32 *)(x->sink+region);x->canvas=(u32 *)(x->sink+region*2);
 return 1;
}
u64 mod_main(const struct Kapi *k,const char *args){
 (void)args;
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096;CTX=k->alloc(cp);
 if(!CTX){text("Cartas: sin memoria\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));noclip();
 if(!layout(k)){text("Cartas: pantalla demasiado peque\244a o sin memoria\n");k->free(CTX,cp);return 1;}
 x->ox=(P.width-x->rw)/2;x->oy=(P.height-x->rh)/2;
 {u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));x->seed=(((u64)hi<<32|lo)^(reloj_ms()*0x9e3779b97f4a7c15ull))|1;}
 {u64 n=k->find("cartas.nivel");nivel=n==2?2:1;}
 x->hover=NO_HIT;x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;
 teclas_vaciar();region_copy(0);build_glass();new_game();paint();
 u32 out=loop();
 pointer_hide();region_copy(1);teclas_vaciar();
 if(out==0x3b)K->publish("lamas.f1",1);
 k->free(x->sink,x->sink_pages);k->free(CTX,cp);return 0;
}
