/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* CUATRO.MOD: cuatro en raya against the computer (user, 2026-11-28: "haz otro modulo con otro juego"),
 * started with the console word "cuatro" or from Juegos > Cuatro en raya. The same window as DAMAS.MOD:
 * frosted glass over the screen, given back on closing. Seven columns, six rows; a disc falls to the
 * lowest free place of its column; four in a line (across, down or diagonal) wins; a full board is a
 * draw. The player has red and starts. Arrows and Enter (or 1-7, or a click) drop a disc; N, a new
 * game; Esc closes. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
__attribute__((used)) const char mod_ayuda[] = "Cuatro en raya contra el ordenador (lamas: Juegos > Cuatro en raya)";
typedef int32_t s32;typedef int64_t s64;typedef signed char s8;typedef uint16_t u16;
static struct Ctx *ctx_mem;
static u8 *sink_mem;
#define CTX ctx_mem
#define SINK sink_mem
#define SINK_BYTES 0x800000u
#define CLOCK (reloj_ms()/10)
#define PTR_W 12u
#define PTR_H 18u
#define COLS 7
#define ROWS 6
#define CELLS 42u
#define HOVER_CLOSE 100u
#define HOVER_MIN 101u
#define HOVER_NEW 101u
#define NO_HIT 255u
#define MAXDEPTH 12u
#define BUDGET 500000u
#define WIN 30000
enum {PLAYING,RED_WON,YELLOW_WON,DRAWN};
/* What a cell shows: the disc (0 none, 1 red, 2 yellow) and these marks. Only changed cells are painted. */
enum {LK_LAST=4,LK_WIN=8,LK_COL=16};
struct Ctx {
 u32 s,ox,oy,rw,rh,m,pw,ph,sq,bx,by,sy;
 u32 *glass,*canvas;u8 *saved;
 u32 *dst;u32 tx,ty,tw,th;
 u32 px,py,under_on,buttons;u32 under[PTR_W*PTR_H];
 u32 hover,closing;
 s8 b[CELLS];u16 look[CELLS];
 s32 turn;u32 over,cur,last;u64 winmask;
 u64 think_at,nodes;u32 abort;
};
/* ---- Rules ---- */
static const u8 ORDER[COLS]={3,2,4,1,5,0,6};
static const s32 DIR[4][2]={{0,1},{1,0},{1,1},{1,-1}};
static int on(s32 r,s32 c){return r>=0&&r<ROWS&&c>=0&&c<COLS;}
static s32 drop_row(const s8 *b,u32 c){for(s32 r=ROWS-1;r>=0;r--)if(!b[r*COLS+(s32)c])return r;return -1;}
/* The cells of a line of four or more through (r,c), or 0. */
static u64 line_at(const s8 *b,s32 r,s32 c){
 s8 p=b[r*COLS+c];if(!p)return 0;u64 all=0;
 for(u32 d=0;d<4;d++){s32 dr=DIR[d][0],dc=DIR[d][1];u64 m=1ull<<(r*COLS+c);u32 n=1;
  for(s32 k=1;on(r+k*dr,c+k*dc)&&b[(r+k*dr)*COLS+c+k*dc]==p;k++){n++;m|=1ull<<((r+k*dr)*COLS+c+k*dc);}
  for(s32 k=1;on(r-k*dr,c-k*dc)&&b[(r-k*dr)*COLS+c-k*dc]==p;k++){n++;m|=1ull<<((r-k*dr)*COLS+c-k*dc);}
  if(n>=4)all|=m;}
 return all;
}
static int full(const s8 *b){for(u32 c=0;c<COLS;c++)if(!b[c])return 0;return 1;}
/* ---- The computer: alpha-beta, deeper while the node budget lasts ---- */
static s32 window(s32 a,s32 o){if(a&&o)return 0;if(a==3)return 6;if(a==2)return 2;if(o==3)return -6;if(o==2)return -2;return 0;}
static s32 eval(const s8 *b){
 s32 v=0;
 for(s32 r=0;r<ROWS;r++){if(b[r*COLS+3]>0)v+=3;else if(b[r*COLS+3]<0)v-=3;}
 for(s32 r=0;r<ROWS;r++)for(s32 c=0;c<COLS;c++)for(u32 d=0;d<4;d++){
  s32 dr=DIR[d][0],dc=DIR[d][1];if(!on(r+3*dr,c+3*dc))continue;s32 a=0,o=0;
  for(s32 k=0;k<4;k++){s8 p=b[(r+k*dr)*COLS+c+k*dc];if(p>0)a++;else if(p<0)o++;}
  v+=window(a,o);}
 return v;
}
static s32 search(s8 *b,s32 side,u32 depth,u32 ply,s32 alpha,s32 beta){
 struct Ctx *x=CTX;if(++x->nodes>BUDGET)x->abort=1;if(x->abort)return 0;
 int any=0;
 for(u32 j=0;j<COLS;j++){u32 c=ORDER[j];s32 r=drop_row(b,c);if(r<0)continue;any=1;
  b[r*COLS+(s32)c]=(s8)side;s32 v;
  if(line_at(b,r,(s32)c))v=WIN-(s32)ply;
  else if(!depth)v=side*eval(b);
  else v=-search(b,-side,depth-1,ply+1,-beta,-alpha);
  b[r*COLS+(s32)c]=0;if(x->abort)return 0;
  if(v>alpha)alpha=v;if(alpha>=beta)break;}
 return any?alpha:0;
}
static u32 think(void){
 struct Ctx *x=CTX;u32 order[COLS],n=0;
 for(u32 j=0;j<COLS;j++)if(drop_row(x->b,ORDER[j])>=0)order[n++]=ORDER[j];
 u32 best=order[0];if(n<2)return best;x->nodes=0;x->abort=0;
 for(u32 depth=1;depth<=MAXDEPTH;depth++){
  s32 alpha=-WIN-1;u32 at=0;
  for(u32 j=0;j<n;j++){u32 c=order[j];s32 r=drop_row(x->b,c);x->b[r*COLS+(s32)c]=(s8)x->turn;s32 v;
   if(line_at(x->b,r,(s32)c))v=WIN;else v=-search(x->b,-x->turn,depth-1,1,-WIN-1,-alpha);
   x->b[r*COLS+(s32)c]=0;if(x->abort)break;if(v>alpha){alpha=v;at=j;}}
  if(x->abort)break;
  best=order[at];for(u32 j=at;j;j--)order[j]=order[j-1];order[0]=best;
  if(alpha>WIN-100||alpha<-WIN+100)break;
 }
 return best;
}
/* ---- Pixels ---- */
static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}
static u32 gpx(u32 x,u32 y){return px_get(x,y);}
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
static u32 isqrt(u64 v){u64 r=0,bit=1ull<<40;while(bit>v)bit>>=2;while(bit){if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}return (u32)r;}
static void put_px(s32 x,s32 y,u32 rgb,u32 a){
 struct Ctx *c=CTX;if(x<(s32)c->tx||y<(s32)c->ty||x>=(s32)(c->tx+c->tw)||y>=(s32)(c->ty+c->th)||!a)return;
 u32 *d=c->dst+(u64)((u32)y-c->ty)*c->tw+((u32)x-c->tx);*d=a>=255?rgb:mix(*d,rgb,a);
}
static s32 rr_dist(s32 px,s32 py,s32 x,s32 y,s32 w,s32 h,s32 r){
 s32 cx=x*16+w*8,cy=y*16+h*8,dx=px*16+8-cx,dy=py*16+8-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
 dx-=w*8-r*16;dy-=h*8-r*16;
 if(dx>0&&dy>0)return (s32)isqrt((u64)((s64)dx*dx+(s64)dy*dy))-r*16;
 return (dx>dy?dx:dy)-r*16;
}
static void rr_fill(s32 x,s32 y,s32 w,s32 h,s32 r,u32 top,u32 bottom,u32 alpha){
 for(s32 j=y;j<y+h;j++){u32 col=mix(top,bottom,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8)continue;u32 a=d<=-8?alpha:alpha*(u32)(8-d)/16;put_px(i,j,col,a);}}
}
static void rr_ring(s32 x,s32 y,s32 w,s32 h,s32 r,s32 thick,u32 c0,u32 c1,u32 alpha){
 s32 inner=thick*16;
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){if(j>=y+r+thick&&j<y+h-r-thick&&i>=x+thick+1&&i<x+w-thick-1)continue;s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8||d<=-inner-8)continue;
   u32 a=alpha;if(d>-8)a=a*(u32)(8-d)/16;else if(d<-inner+8)a=a*(u32)(d+inner+8)/16;put_px(i,j,col,a);}}
}
static void rect(s32 x,s32 y,s32 w,s32 h,u32 top,u32 bottom){for(s32 j=0;j<h;j++){u32 col=mix(top,bottom,(u32)(j*255/(h>1?h-1:1)));for(s32 i=0;i<w;i++)put_px(x+i,y+j,col,255);}}
static void line(s32 x0,s32 y0,s32 x1,s32 y1,s32 rad,u32 rgb){
 s32 lo_x=(x0<x1?x0:x1)-rad-1,hi_x=(x0>x1?x0:x1)+rad+1,lo_y=(y0<y1?y0:y1)-rad-1,hi_y=(y0>y1?y0:y1)+rad+1;
 s64 ax=x0*16,ay=y0*16,dx=(x1-x0)*16,dy=(y1-y0)*16,len=dx*dx+dy*dy;
 for(s32 y=lo_y;y<=hi_y;y++)for(s32 x=lo_x;x<=hi_x;x++){s64 rx=x*16+8-ax,ry=y*16+8-ay;
  if(len){s64 t=rx*dx+ry*dy;if(t<0)t=0;else if(t>len)t=len;rx-=dx*t/len;ry-=dy*t/len;}
  s32 d=(s32)isqrt((u64)(rx*rx+ry*ry))-rad*16;if(d>=8)continue;put_px(x,y,rgb,d<=-8?255:(u32)(8-d)*255/16);}
}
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
/* ---- Layout ---- */
#define S_ ((s32)CTX->s)
#define MARGIN 18
#define RADIUS 28
#define PAD 22
#define TITLE_H 60
#define STATUS_H 62
#define CLOSE_D 24
#define NEW_W 150
#define NEW_H 34
static s32 close_x(void){return (s32)(CTX->m+CTX->pw)-(CLOSE_D+14)*S_;}
static s32 close_y(void){return (s32)CTX->m+16*S_;}
static s32 new_x(void){return (s32)(CTX->bx+COLS*CTX->sq)-NEW_W*S_;}
static s32 new_y(void){return (s32)CTX->sy+(STATUS_H-NEW_H)*S_/2;}
/* ---- The pointer ---- */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))spx(x->px+i,x->py+j,x->under[j*PTR_W+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){x->under[j*PTR_W+i]=gpx(x->px+i,x->py+j);spx(x->px+i,x->py+j,k==1?0:0xffffff);}}x->under_on=1;}
/* ---- Glass ---- */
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
 struct Ctx *x=CTX;u32 w=x->rw,h=x->rh,*g=x->glass,s=x->s;s32 pw=(s32)x->pw,ph=(s32)x->ph,px=(s32)x->m,py=(s32)x->m,m16=(s32)x->m*16;
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)g[(u64)j*w+i]=saved_px(i,j);
 for(u32 j=0;j<h;j++)blur_line(g+(u64)j*w,w,1,7*s,x->canvas);
 for(u32 i=0;i<w;i++)blur_line(g+i,h,w,7*s,x->canvas);
 for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++){
  s32 d=rr_dist((s32)i,(s32)j,px,py,pw,ph,RADIUS*S_);u32 *o=g+(u64)j*w+i,orig=saved_px(i,j),out;
  s32 sd=rr_dist((s32)i,(s32)j-4*S_,px,py,pw,ph,RADIUS*S_);u32 sh=0;
  if(sd<m16){s32 f=m16-(sd>0?sd:0);sh=(u32)((s64)f*f*170/((s64)m16*m16));}
  u32 back=mix(orig,0,sh),glass=mix(*o,mix(0x18284au,0x0a1020u,(j*255)/h),190);
  if(d>=8)out=back;else{out=glass;if(d>-8)out=mix(back,glass,(u32)(8-d)*255/16);}
  *o=out;
 }
 target(g,0,0,w,h);
 rr_ring(px,py,pw,ph,RADIUS*S_,S_,0x67e8f9u,0xa78bfau,210);
 rr_ring(px+S_,py+S_,pw-2*S_,ph-2*S_,RADIUS*S_-S_,S_,0xffffffu,0xffffffu,26);
 s32 ox=px+20*S_,oy=py+20*S_,od=20*S_;
 rr_fill(ox,oy,od,od,od/2,0xf87171u,0xb91c1cu,255);rr_fill(ox+5*S_,oy+3*S_,7*S_,5*S_,2*S_,0xffffffu,0xffe4e4u,170);
 font_text(ox+od+12*S_+S_,oy-6*S_+S_,"Cuatro en raya",0x05080fu,2*s);
 font_text(ox+od+12*S_,oy-6*S_,"Cuatro en raya",0xe7f0ffu,2*s);
 s32 bx=(s32)x->bx,by=(s32)x->by,bw=(s32)(COLS*x->sq),bh=(s32)(ROWS*x->sq),e=6*S_;
 rr_fill(bx-e,by-e,bw+2*e,bh+2*e,10*S_,0x040816u,0x0a1226u,230);
 rr_ring(bx-e,by-e,bw+2*e,bh+2*e,10*S_,S_,0x67e8f9u,0xa78bfau,150);
}
static void tile_begin(u32 x,u32 y,u32 w,u32 h){
 struct Ctx *c=CTX;target(c->canvas,x,y,w,h);
 for(u32 j=0;j<h;j++){u32 *d=c->canvas+(u64)j*w;const u32 *q=c->glass+(u64)(y+j)*c->rw+x;for(u32 i=0;i<w;i++)d[i]=q[i];}
}
static void tile_end(void){
 struct Ctx *c=CTX;u32 x=c->tx,y=c->ty,w=c->tw,h=c->th;
 pointer_hide();
 for(u32 j=0;j<h;j++){const u32 *q=c->canvas+(u64)j*w;u32 fy=c->oy+y+j,fx=c->ox+x;
  volatile u32 *d=P.fb+(u64)fy*P.stride+fx;for(u32 i=0;i<w&&fx+i<P.width;i++)d[i]=q[i];}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
/* ---- Painting ---- */
static void paint_cell(u32 i){
 struct Ctx *x=CTX;u32 r=i/COLS,c=i%COLS,S=x->sq;s32 X=(s32)(x->bx+c*S),Y=(s32)(x->by+r*S),s=S_;u16 L=x->look[i];
 tile_begin((u32)X,(u32)Y,S,S);
 u32 top=0x2f5fe0u,bottom=0x1e3a8au;
 if(L&LK_COL){top=mix(top,0x93c5fdu,70);bottom=mix(bottom,0x93c5fdu,70);}
 rect(X,Y,(s32)S,(s32)S,top,bottom);
 s32 d=(s32)S*78/100,x0=X+((s32)S-d)/2,y0=Y+((s32)S-d)/2;
 u32 p=L&3;
 if(!p)rr_fill(x0,y0,d,d,d/2,0x050914u,0x141c33u,255);
 else{rr_fill(x0,y0+s,d,d,d/2,0,0,120);
  if(p==1){rr_fill(x0,y0,d,d,d/2,0xfca5a5u,0xb91c1cu,255);rr_ring(x0+d/6,y0+d/6,d-d/3,d-d/3,(d-d/3)/2,1,0x7f1d1du,0xfecacau,130);}
  else{rr_fill(x0,y0,d,d,d/2,0xfef08au,0xd97706u,255);rr_ring(x0+d/6,y0+d/6,d-d/3,d-d/3,(d-d/3)/2,1,0x92400eu,0xfffbebu,130);}
  rr_fill(x0+d/4,y0+d/9,d/2,d/5,d/10,0xffffffu,0xffffffu,90);}
 if(L&LK_WIN)rr_ring(x0-2*s,y0-2*s,d+4*s,d+4*s,d/2+2*s,3*s,0x86efacu,0x22c55eu,255);
 else if(L&LK_LAST)rr_ring(x0-s,y0-s,d+2*s,d+2*s,d/2+s,2*s,0xffffffu,0xe0e7ffu,220);
 tile_end();
}
static u16 look_of(u32 i){
 struct Ctx *x=CTX;s8 p=x->b[i];u16 L=(u16)(p>0?1:p<0?2:0);
 if(i==x->last)L|=LK_LAST;
 if(x->winmask>>i&1)L|=LK_WIN;
 if(!x->over&&x->turn>0&&i%COLS==x->cur)L|=LK_COL;
 return L;
}
static void paint_changed(void){struct Ctx *x=CTX;for(u32 i=0;i<CELLS;i++){u16 L=look_of(i);if(L!=x->look[i]){x->look[i]=L;paint_cell(i);}}}
static void paint_status(void){
 struct Ctx *x=CTX;s32 s=S_,X=(s32)x->bx,Y=(s32)x->sy,W=(s32)(COLS*x->sq),H=STATUS_H*s;
 tile_begin((u32)X,(u32)Y,(u32)W,(u32)H);
 const char *t;u32 col=0xe7f0ffu;
 if(x->over==RED_WON){t="\xadHas ganado!";col=0x86efacu;}
 else if(x->over==YELLOW_WON){t="Gana el ordenador";col=0xffb48au;}
 else if(x->over==DRAWN)t="Tablas: tablero lleno";
 else if(x->turn<0)t="Pensando...";
 else t="Tu turno (rojas)";
 font_text(X+2*s,Y+10*s,t,col,(u32)s);
 font_text(X+2*s,Y+34*s,"Flechas e Intro, 1-7 o clic",0x8ea6ccu,(u32)s);
 s32 nx=new_x(),ny=new_y(),nw=NEW_W*s,nh=NEW_H*s;int hov=x->hover==HOVER_NEW;
 rr_fill(nx,ny,nw,nh,nh/2,hov?0x6f95ffu:0x4f7cffu,hov?0x3b5ae8u:0x2746d8u,235);
 rr_ring(nx,ny,nw,nh,nh/2,1,0xbfd0ffu,0x1e3a8au,90);
 const char *n="Nueva partida";font_text(nx+(nw-(s32)tlen(n)*8*s)/2,ny+(nh-16*s)/2,n,0xffffffu,(u32)s);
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
 s32 a=d*3/10,b=d-a;u32 col=on?0xffffffu:0xc8d6eeu;line(x+a,y+a,x+b-1,y+b-1,S_,col);line(x+b-1,y+a,x+a,y+b-1,S_,col);
 tile_end();
 paint_min();
}
/* ---- The game ---- */
static void new_game(void){
 struct Ctx *x=CTX;
 for(u32 i=0;i<CELLS;i++)x->b[i]=0;
 x->turn=1;x->over=PLAYING;x->cur=3;x->last=CELLS;x->winmask=0;
}
static void make(u32 c){
 struct Ctx *x=CTX;s32 r=drop_row(x->b,c);if(r<0)return;
 x->b[r*COLS+(s32)c]=(s8)x->turn;x->last=(u32)(r*COLS+(s32)c);
 u64 w=line_at(x->b,r,(s32)c);
 if(w){x->winmask=w;x->over=x->turn>0?RED_WON:YELLOW_WON;}
 else if(full(x->b))x->over=DRAWN;
 x->turn=-x->turn;x->think_at=CLOCK+40;
 paint_changed();paint_status();
}
static void choose(u32 c){struct Ctx *x=CTX;if(x->over||x->turn<0||c>=COLS||drop_row(x->b,c)<0)return;x->cur=c;make(c);}
static void restart(void){new_game();paint_changed();paint_status();}
static void move_cur(s32 d){struct Ctx *x=CTX;s32 c=(s32)x->cur+d;if(c<0||c>=COLS)return;x->cur=(u32)c;paint_changed();}
/* ---- Input ---- */
static u32 keys(void){
 struct Ctx *x=CTX;int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;
  if(k>=0x80)continue;
  if(k==0x01)return 1;
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)return k;
  if(k>=0x02&&k<=0x08){choose((u32)(k-0x02));continue;}
  switch(k){
   case 0x4b:move_cur(-1);break;
   case 0x4d:move_cur(1);break;
   case 0x1c:case 0x39:case 0x50:choose(x->cur);break;
   case 0x31:restart();break;
   default:break;
  }
 }
 return 0;
}
static u32 hit(u32 fx,u32 fy){
 struct Ctx *c=CTX;if(fx<c->ox||fy<c->oy)return NO_HIT;s32 x=(s32)(fx-c->ox),y=(s32)(fy-c->oy),d=CLOSE_D*S_;
 if(x>=close_x()&&x<close_x()+d&&y>=close_y()&&y<close_y()+d)return HOVER_CLOSE;
 if(x>=min_x()&&x<min_x()+d&&y>=close_y()&&y<close_y()+d&&ventana_puede())return HOVER_MIN;
 if(x>=new_x()&&x<new_x()+NEW_W*S_&&y>=new_y()&&y<new_y()+NEW_H*S_)return HOVER_NEW;
 s32 bx=(s32)c->bx,by=(s32)c->by,bw=(s32)(COLS*c->sq),bh=(s32)(ROWS*c->sq);
 if(x>=bx&&y>=by&&x<bx+bw&&y<by+bh)return (u32)((x-bx)/(s32)c->sq);
 return NO_HIT;
}
static int mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){
  pointer_hide();x->px=nx;x->py=ny;pointer_show();
  u32 h=hit(x->px,x->py);
  if(h<COLS&&h!=x->cur){x->cur=h;paint_changed();}
  if(h<COLS)h=NO_HIT;
  if(h!=x->hover){u32 was=x->hover;x->hover=h;if(was==HOVER_CLOSE||h==HOVER_CLOSE||was==HOVER_MIN||h==HOVER_MIN)paint_close();if(was==HOVER_NEW||h==HOVER_NEW)paint_status();}
 }
 u32 b=raton->buttons,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 h=hit(x->px,x->py);
 if(h==HOVER_CLOSE){x->closing=1;return 1;}
 if(h==HOVER_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h==HOVER_NEW)restart();
 else if(h<COLS)choose(h);
 return 0;
}
static u32 loop(void){
 struct Ctx *x=CTX;
 for(;;){
  if(x->turn<0&&!x->over&&CLOCK>=x->think_at){paint_status();make(think());continue;}
  u32 k=keys();if(k)return k;
  if(mouse())return 1;
  __asm__ volatile("hlt");
 }
}
static void region_copy(int restore){
 struct Ctx *x=CTX;
 for(u32 j=0;j<x->rh;j++){volatile u32 *fb=P.fb+(u64)(x->oy+j)*P.stride+x->ox;u32 *m=(u32 *)x->saved+(u64)j*x->rw;
  for(u32 i=0;i<x->rw;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}
}
static int layout(void){
 struct Ctx *x=CTX;u32 s=x->s,fixed=(TITLE_H+STATUS_H+PAD)*s;
 u32 sq=(P.height*86/100>fixed?P.height*86/100-fixed:0)/ROWS;if(sq>96*s)sq=96*s;
 for(;sq>=32;sq--){
  u32 pw=COLS*sq+2*PAD*s,ph=fixed+ROWS*sq,m=MARGIN*s,rw=pw+2*m,rh=ph+2*m;
  u64 region=(u64)rw*rh*4,tile=(u64)sq*sq;if((u64)COLS*sq*STATUS_H*s>tile)tile=(u64)COLS*sq*STATUS_H*s;if((u64)(rw>rh?rw:rh)>tile)tile=rw>rh?rw:rh;
  if(rw>P.width||rh>P.height||region*2+tile*4>SINK_BYTES)continue;
  x->sq=sq;x->pw=pw;x->ph=ph;x->m=m;x->rw=rw;x->rh=rh;
  x->saved=SINK;x->glass=(u32 *)(SINK+region);x->canvas=(u32 *)(SINK+region*2);
  x->bx=m+PAD*s;x->by=m+TITLE_H*s;x->sy=x->by+ROWS*sq+4*s;
  return 1;
 }
 return 0;
}
static void cuatro(void){
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=P.height>=1440?2:1;
 if(!layout()){text("Cuatro en raya: pantalla demasiado pequena o grande\n");return;}
 x->ox=(P.width-x->rw)/2;x->oy=(P.height-x->rh)/2;
 x->hover=NO_HIT;x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;
 for(u32 i=0;i<CELLS;i++)x->look[i]=0xffff;
 teclas_vaciar();
 region_copy(0);build_glass();new_game();
 {u32 w=x->rw,*g=x->glass;for(u32 j=0;j<x->rh;j++){const u32 *q=g+(u64)j*w;u32 fy=x->oy+j;for(u32 i=0;i<w;i++)spx(x->ox+i,fy,q[i]);}}
 paint_changed();paint_status();paint_close();pointer_show();
 u32 out=loop();
 pointer_hide();region_copy(1);teclas_vaciar();
 /* F1 goes on to Inicio, as in the other pages of the lamas. */
 if(out==0x3b)K->publish("lamas.f1",1);
}
/* The lamas call it ("cuatro lama"); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){
 (void)args;
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=SINK_BYTES/4096;
 ctx_mem=k->alloc(cp);sink_mem=k->alloc(sp);
 if(!ctx_mem||!sink_mem){text("Cuatro en raya: sin memoria\n");if(ctx_mem)k->free(ctx_mem,cp);if(sink_mem)k->free(sink_mem,sp);return 1;}
 cuatro();
 k->free(ctx_mem,cp);k->free(sink_mem,sp);return 0;
}
