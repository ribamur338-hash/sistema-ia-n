/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* BLOQUES.MOD: falling pieces (user, 2026-11-28: "juego de piezas que caen y giran", with its own name and
 * look), started with the console word "bloques" or from Juegos > Bloques. The same window as CUATRO.MOD:
 * frosted glass over the screen, given back on closing. A well ten wide and twenty deep; pieces of four
 * blocks fall, the player moves and turns them; a full row goes away; every ten rows the pieces fall faster.
 * Arrows: left/right move (held, they repeat), up turns, down drops faster; space drops at once; Z turns the
 * other way; P pauses; N, a new game; Esc closes. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
__attribute__((used)) const char mod_ayuda[] = "Bloques: piezas que caen y giran (lamas: Juegos > Bloques)";
typedef int32_t s32;typedef int64_t s64;typedef signed char s8;typedef uint16_t u16;
static struct Ctx *ctx_mem;
static u8 *sink_mem;
#define CTX ctx_mem
#define SINK sink_mem
#define SINK_BYTES 0x1000000u
#define CLOCK (reloj_ms()/10)
#define PTR_W 12u
#define PTR_H 18u
#define COLS 10
#define ROWS 20
#define CELLS 200u
#define HOVER_CLOSE 100u
#define HOVER_MIN 101u
#define HOVER_NEW 101u
#define NO_HIT 255u
/* What a cell shows: its colour (0 empty, 1-7) and these marks. Only changed cells are painted. */
enum {LK_GHOST=16,LK_FLASH=32};
struct Ctx {
 u32 s,ox,oy,rw,rh,m,pw,ph,sq,bx,by,sx,sw;
 u32 *glass,*canvas;u8 *saved;
 u32 *dst;u32 tx,ty,tw,th;
 u32 px,py,under_on,buttons;u32 under[PTR_W*PTR_H];
 u32 hover,closing;
 u8 b[CELLS];u16 look[CELLS];
 u32 type,rot,next;s32 cx,cy;
 u32 over,paused,clearing,grounded,resets,full_rows;
 u64 fall_at,lock_at,clear_at,rep_l,rep_r,rep_d;
 u32 held_l,held_r,held_d;
 u32 score,lines,level;
 u8 bag[7];u32 bag_n;u64 seed;
};
/* ---- Pieces: four blocks in an n x n box, turned clockwise by (x,y) -> (n-1-y, x) ---- */
static const u8 SIZE[8]={0,4,2,3,3,3,3,3};
static const u8 BASE[8][4][2]={{{0}},
 {{0,1},{1,1},{2,1},{3,1}},{{0,0},{1,0},{0,1},{1,1}},{{1,0},{0,1},{1,1},{2,1}},
 {{1,0},{2,0},{0,1},{1,1}},{{0,0},{1,0},{1,1},{2,1}},{{0,0},{0,1},{1,1},{2,1}},{{2,0},{0,1},{1,1},{2,1}}};
static const u32 TOP[8]={0,0x5eead4u,0xfde68au,0xc4b5fdu,0xbef264u,0xfda4afu,0x93c5fdu,0xfdba74u};
static const u32 BOT[8]={0,0x0d9488u,0xd97706u,0x7c3aedu,0x4d7c0fu,0xbe123cu,0x1d4ed8u,0xc2410cu};
static void cells(u32 t,u32 r,s32 o[4][2]){
 s32 n=SIZE[t];for(u32 i=0;i<4;i++){s32 x=BASE[t][i][0],y=BASE[t][i][1];for(u32 k=0;k<(r&3);k++){s32 nx=n-1-y;y=x;x=nx;}o[i][0]=x;o[i][1]=y;}
}
static int fits(u32 t,u32 r,s32 px,s32 py){
 struct Ctx *x=CTX;s32 c[4][2];cells(t,r,c);
 for(u32 i=0;i<4;i++){s32 X=px+c[i][0],Y=py+c[i][1];if(X<0||X>=COLS||Y>=ROWS)return 0;if(Y>=0&&x->b[Y*COLS+X])return 0;}
 return 1;
}
static u64 rnd(void){struct Ctx *x=CTX;u64 v=x->seed;v^=v<<13;v^=v>>7;v^=v<<17;x->seed=v;return v;}
static u32 from_bag(void){
 struct Ctx *x=CTX;
 if(!x->bag_n){for(u32 i=0;i<7;i++)x->bag[i]=(u8)(i+1);for(u32 i=6;i;i--){u32 j=(u32)(rnd()%(i+1));u8 t=x->bag[i];x->bag[i]=x->bag[j];x->bag[j]=t;}x->bag_n=7;}
 return x->bag[--x->bag_n];
}
static u32 interval(void){s32 v=80-7*((s32)CTX->level-1);return v<8?8u:(u32)v;}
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
#define GAP 20
#define TITLE_H 60
#define SIDE_W 210
#define CLOSE_D 24
#define NEW_W 170
#define NEW_H 34
static s32 close_x(void){return (s32)(CTX->m+CTX->pw)-(CLOSE_D+14)*S_;}
static s32 close_y(void){return (s32)CTX->m+16*S_;}
static u32 next_sq(void){return CTX->sq*3/4;}
static s32 new_x(void){return (s32)CTX->sx+((s32)CTX->sw-NEW_W*S_)/2;}
static s32 new_y(void){return (s32)CTX->by+22*S_+3*(s32)next_sq()+16*S_+3*56*S_+30*S_;}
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
  u32 back=mix(orig,0,sh),glass=mix(*o,mix(0x1a1f4au,0x0b0d22u,(j*255)/h),190);
  if(d>=8)out=back;else{out=glass;if(d>-8)out=mix(back,glass,(u32)(8-d)*255/16);}
  *o=out;
 }
 target(g,0,0,w,h);
 rr_ring(px,py,pw,ph,RADIUS*S_,S_,0xa78bfau,0x5eead4u,210);
 rr_ring(px+S_,py+S_,pw-2*S_,ph-2*S_,RADIUS*S_-S_,S_,0xffffffu,0xffffffu,26);
 /* The emblem: four small blocks in a step. */
 s32 ox=px+20*S_,oy=py+20*S_,e=10*S_;
 static const u8 EMB[4][2]={{0,0},{1,0},{1,1},{2,1}};
 for(u32 i=0;i<4;i++)rr_fill(ox+EMB[i][0]*e,oy+EMB[i][1]*e,e-S_,e-S_,3*S_,TOP[3+i%2*2],BOT[3+i%2*2],255);
 font_text(ox+3*e+12*S_+S_,oy-6*S_+S_,"Bloques",0x05080fu,2*s);
 font_text(ox+3*e+12*S_,oy-6*S_,"Bloques",0xeef0ffu,2*s);
 s32 bx=(s32)x->bx,by=(s32)x->by,bw=(s32)(COLS*x->sq),bh=(s32)(ROWS*x->sq),q=5*S_;
 rr_fill(bx-q,by-q,bw+2*q,bh+2*q,9*S_,0x05060fu,0x0a0c1cu,235);
 rr_ring(bx-q,by-q,bw+2*q,bh+2*q,9*S_,S_,0xa78bfau,0x5eead4u,150);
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
static void block(s32 X,s32 Y,s32 S,u32 t){
 s32 s=S_,g=S/14>0?S/14:1,d=S-2*g,r=S/5;
 rr_fill(X+g,Y+g+s,d,d,r,0,0,110);
 rr_fill(X+g,Y+g,d,d,r,TOP[t],BOT[t],255);
 rr_fill(X+g+d/5,Y+g+d/8,d*3/5,d/5,d/10,0xffffffu,0xffffffu,80);
 rr_ring(X+g,Y+g,d,d,r,1,0xffffffu,BOT[t],70);
}
static void paint_cell(u32 i){
 struct Ctx *x=CTX;u32 r=i/COLS,c=i%COLS,S=x->sq;s32 X=(s32)(x->bx+c*S),Y=(s32)(x->by+r*S);u16 L=x->look[i];u32 t=L&7;
 tile_begin((u32)X,(u32)Y,S,S);
 rect(X,Y,(s32)S,(s32)S,0x080a18u,0x0c0f22u);
 rr_ring(X,Y,(s32)S,(s32)S,(s32)S/6,1,0x2a2f55u,0x1c2040u,120);
 if(L&LK_FLASH)rr_fill(X+1,Y+1,(s32)S-2,(s32)S-2,(s32)S/5,0xffffffu,0xe0f2feu,255);
 else if(L&LK_GHOST){s32 g=(s32)S/14>0?(s32)S/14:1;rr_ring(X+g,Y+g,(s32)S-2*g,(s32)S-2*g,(s32)S/5,2,TOP[t],BOT[t],150);}
 else if(t)block(X,Y,(s32)S,t);
 tile_end();
}
static u16 look_of_cell(u32 i,const u8 *cover){
 struct Ctx *x=CTX;u16 L=x->b[i];
 if(x->clearing&&(x->full_rows>>(i/COLS)&1))return (u16)(L|LK_FLASH);
 if(cover[i])L=cover[i];
 return L;
}
static void paint_changed(void){
 struct Ctx *x=CTX;u8 cover[CELLS];zero(cover,CELLS);
 if(!x->clearing&&x->type){
  s32 c[4][2];cells(x->type,x->rot,c);s32 gy=x->cy;while(fits(x->type,x->rot,x->cx,gy+1))gy++;
  if(!x->over)for(u32 k=0;k<4;k++){s32 X=x->cx+c[k][0],Y=gy+c[k][1];if(Y>=0)cover[Y*COLS+X]=(u8)(x->type|LK_GHOST);}
  for(u32 k=0;k<4;k++){s32 X=x->cx+c[k][0],Y=x->cy+c[k][1];if(Y>=0&&Y<ROWS)cover[Y*COLS+X]=(u8)x->type;}
 }
 for(u32 i=0;i<CELLS;i++){u16 L=look_of_cell(i,cover);if(L!=x->look[i]){x->look[i]=L;paint_cell(i);}}
}
static void num(char *o,u32 v){char t[12];u32 n=0;do{t[n++]=(char)('0'+v%10);v/=10;}while(v);for(u32 i=0;i<n;i++)o[i]=t[n-1-i];o[n]=0;}
static void paint_side(void){
 struct Ctx *x=CTX;s32 s=S_,X=(s32)x->sx,Y=(s32)x->by,W=(s32)x->sw,H=(s32)(ROWS*x->sq),ns=(s32)next_sq();
 tile_begin((u32)X,(u32)Y,(u32)W,(u32)H);
 font_text(X+4*s,Y,"Siguiente",0x9aa3d6u,(u32)s);
 s32 by=Y+22*s,bh=3*ns;
 rr_fill(X,by,W,bh,10*s,0x05060fu,0x0a0c1cu,230);rr_ring(X,by,W,bh,10*s,1,0x4c4f8au,0x262a52u,160);
 if(x->next){s32 c[4][2];cells(x->next,0,c);s32 lx=9,hx=-9,ly=9,hy=-9;
  for(u32 k=0;k<4;k++){if(c[k][0]<lx)lx=c[k][0];if(c[k][0]>hx)hx=c[k][0];if(c[k][1]<ly)ly=c[k][1];if(c[k][1]>hy)hy=c[k][1];}
  s32 ox=X+(W-(hx-lx+1)*ns)/2,oy=by+(bh-(hy-ly+1)*ns)/2;
  for(u32 k=0;k<4;k++)block(ox+(c[k][0]-lx)*ns,oy+(c[k][1]-ly)*ns,ns,x->next);}
 s32 y=by+bh+16*s;char v[12];
 static const char *const LABEL[3]={"Puntos","Filas","Nivel"};u32 val[3]={x->score,x->lines,x->level};
 for(u32 k=0;k<3;k++){font_text(X+4*s,y,LABEL[k],0x9aa3d6u,(u32)s);num(v,val[k]);font_text(X+4*s,y+18*s,v,0xeef0ffu,2*(u32)s);y+=56*s;}
 const char *st=x->over?"Fin de la partida":x->paused?"En pausa (P sigue)":"";
 font_text(X+4*s,y+4*s,st,x->over?0xffb48au:0xfde68au,(u32)s);
 s32 nx=new_x(),ny=new_y(),nw=NEW_W*s,nh=NEW_H*s;int hov=x->hover==HOVER_NEW;
 rr_fill(nx,ny,nw,nh,nh/2,hov?0x9f8bffu:0x8b6cf6u,hov?0x6d3ff0u:0x5b2fd6u,235);
 rr_ring(nx,ny,nw,nh,nh/2,1,0xddd6feu,0x3b1d9au,90);
 const char *n="Nueva partida";font_text(nx+(nw-(s32)tlen(n)*8*s)/2,ny+(nh-16*s)/2,n,0xffffffu,(u32)s);
 static const char *const HELP[6]={"Flechas: mover","Arriba / Z: girar","Abajo: bajar","Espacio: soltar","P: pausa  N: nueva","Esc: cerrar"};
 s32 hy=ny+nh+18*s;
 for(u32 k=0;k<6&&hy+16*s<=Y+H;k++,hy+=18*s)font_text(X+4*s,hy,HELP[k],0x7d86b8u,(u32)s);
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
static void spawn(void){
 struct Ctx *x=CTX;
 x->type=x->next?x->next:from_bag();x->next=from_bag();x->rot=0;
 x->cx=(COLS-SIZE[x->type])/2;x->cy=x->type==1?-1:0;
 x->grounded=0;x->resets=0;x->fall_at=CLOCK+interval();
 if(!fits(x->type,x->rot,x->cx,x->cy))x->over=1;
}
static void new_game(void){
 struct Ctx *x=CTX;
 zero(x->b,CELLS);x->score=0;x->lines=0;x->level=1;x->over=0;x->paused=0;x->clearing=0;x->full_rows=0;
 x->held_l=x->held_r=x->held_d=0;x->bag_n=0;x->next=0;spawn();
}
static void lock(void){
 struct Ctx *x=CTX;s32 c[4][2];cells(x->type,x->rot,c);int out=0;
 for(u32 k=0;k<4;k++){s32 X=x->cx+c[k][0],Y=x->cy+c[k][1];if(Y<0)out=1;else x->b[Y*COLS+X]=(u8)x->type;}
 x->full_rows=0;
 for(u32 r=0;r<ROWS;r++){u32 n=0;for(u32 i=0;i<COLS;i++)n+=x->b[r*COLS+i]!=0;if(n==COLS)x->full_rows|=1u<<r;}
 if(out&&!x->full_rows){x->over=1;paint_changed();paint_side();return;}
 if(x->full_rows){x->clearing=1;x->clear_at=CLOCK+18;paint_changed();return;}
 spawn();paint_changed();paint_side();
}
static void collapse(void){
 struct Ctx *x=CTX;u32 n=0;s32 to=ROWS-1;
 for(s32 r=ROWS-1;r>=0;r--){if(x->full_rows>>r&1){n++;continue;}if(to!=r)for(u32 i=0;i<COLS;i++)x->b[to*COLS+(s32)i]=x->b[r*COLS+(s32)i];to--;}
 for(;to>=0;to--)for(u32 i=0;i<COLS;i++)x->b[to*COLS+(s32)i]=0;
 static const u32 GAIN[5]={0,100,300,500,800};
 x->score+=GAIN[n>4?4:n]*x->level;x->lines+=n;x->level=1+x->lines/10;
 x->clearing=0;x->full_rows=0;spawn();paint_changed();paint_side();
}
/* A move that works while the piece rests on something gives it a little more time (at most 15 times). */
static void moved(void){struct Ctx *x=CTX;if(x->grounded&&x->resets<15){x->resets++;x->lock_at=CLOCK+50;}if(fits(x->type,x->rot,x->cx,x->cy+1))x->grounded=0;paint_changed();}
static int playing(void){struct Ctx *x=CTX;return !x->over&&!x->paused&&!x->clearing;}
static void shift(s32 d){struct Ctx *x=CTX;if(!playing()||!fits(x->type,x->rot,x->cx+d,x->cy))return;x->cx+=d;moved();}
static void turn(s32 dir){
 struct Ctx *x=CTX;if(!playing()||x->type==2)return;u32 r=(x->rot+(dir>0?1u:3u))&3;
 static const s8 KICK[10][2]={{0,0},{-1,0},{1,0},{-2,0},{2,0},{0,-1},{-1,-1},{1,-1},{0,1},{0,-2}};
 for(u32 k=0;k<10;k++)if(fits(x->type,r,x->cx+KICK[k][0],x->cy+KICK[k][1])){x->rot=r;x->cx+=KICK[k][0];x->cy+=KICK[k][1];moved();return;}
}
/* One row down; at the bottom the piece stays half a second before it sets (lock_at). */
static void fall(int by_player){
 struct Ctx *x=CTX;
 if(fits(x->type,x->rot,x->cx,x->cy+1)){x->cy++;x->grounded=0;if(by_player){x->score++;paint_side();}x->fall_at=CLOCK+interval();paint_changed();return;}
 if(!x->grounded){x->grounded=1;x->lock_at=CLOCK+50;}
 x->fall_at=CLOCK+interval();
}
static void drop(void){
 struct Ctx *x=CTX;if(!playing())return;u32 n=0;
 while(fits(x->type,x->rot,x->cx,x->cy+1)){x->cy++;n++;}
 x->score+=2*n;lock();if(x->clearing)paint_side();
}
static void restart(void){new_game();paint_changed();paint_side();}
static void pause(void){struct Ctx *x=CTX;if(x->over)return;x->paused=!x->paused;if(!x->paused)x->fall_at=CLOCK+interval();x->held_l=x->held_r=x->held_d=0;paint_side();}
/* ---- Input ---- */
static u32 keys(void){
 struct Ctx *x=CTX;int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;
  if(k==0xe0)continue;
  if(k>=0x80){k&=0x7f;if(k==0x4b)x->held_l=0;else if(k==0x4d)x->held_r=0;else if(k==0x50)x->held_d=0;continue;}
  if(k==0x01)return 1;
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)return k;
  u64 now=CLOCK;
  switch(k){
   case 0x4b:if(!x->held_l){x->held_l=1;x->held_r=0;x->rep_l=now+17;shift(-1);}break;
   case 0x4d:if(!x->held_r){x->held_r=1;x->held_l=0;x->rep_r=now+17;shift(1);}break;
   case 0x50:if(!x->held_d){x->held_d=1;x->rep_d=now+4;if(playing())fall(1);}break;
   case 0x48:case 0x2d:turn(1);break;
   case 0x2c:turn(-1);break;
   case 0x39:case 0x1c:drop();break;
   case 0x19:pause();break;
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
 return NO_HIT;
}
static int mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){
  pointer_hide();x->px=nx;x->py=ny;pointer_show();
  u32 h=hit(x->px,x->py);
  if(h!=x->hover){u32 was=x->hover;x->hover=h;if(was==HOVER_CLOSE||h==HOVER_CLOSE||was==HOVER_MIN||h==HOVER_MIN)paint_close();if(was==HOVER_NEW||h==HOVER_NEW)paint_side();}
 }
 u32 b=raton->buttons,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 h=hit(x->px,x->py);
 if(h==HOVER_CLOSE){x->closing=1;return 1;}
 if(h==HOVER_MIN){if(!x->paused)pause();pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h==HOVER_NEW)restart();
 return 0;
}
static u32 loop(void){
 struct Ctx *x=CTX;
 for(;;){
  u32 k=keys();if(k)return k;
  if(mouse())return 1;
  u64 now=CLOCK;
  if(x->clearing&&now>=x->clear_at)collapse();
  else if(playing()){
   if(x->held_l&&now>=x->rep_l){x->rep_l=now+4;shift(-1);}
   if(x->held_r&&now>=x->rep_r){x->rep_r=now+4;shift(1);}
   if(x->held_d&&now>=x->rep_d){x->rep_d=now+4;fall(1);}
   if(playing()&&now>=x->fall_at)fall(0);
   if(playing()&&x->grounded&&now>=x->lock_at){if(fits(x->type,x->rot,x->cx,x->cy+1))x->grounded=0;else lock();}
  }
  __asm__ volatile("hlt");
 }
}
static void region_copy(int restore){
 struct Ctx *x=CTX;
 for(u32 j=0;j<x->rh;j++){volatile u32 *fb=P.fb+(u64)(x->oy+j)*P.stride+x->ox;u32 *m=(u32 *)x->saved+(u64)j*x->rw;
  for(u32 i=0;i<x->rw;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}
}
static int layout(void){
 struct Ctx *x=CTX;u32 s=x->s,fixed=(TITLE_H+PAD)*s;
 u32 sq=(P.height*88/100>fixed?P.height*88/100-fixed:0)/ROWS;if(sq>44*s)sq=44*s;
 for(;sq>=14;sq--){
  u32 sw=SIDE_W*s;if(sw<4*sq+8*s)sw=4*sq+8*s;
  u32 pw=2*PAD*s+COLS*sq+GAP*s+sw,ph=fixed+ROWS*sq,m=MARGIN*s,rw=pw+2*m,rh=ph+2*m;
  u64 region=(u64)rw*rh*4,tile=(u64)sw*ROWS*sq;if((u64)(rw>rh?rw:rh)>tile)tile=rw>rh?rw:rh;
  if(rw>P.width||rh>P.height||region*2+tile*4>SINK_BYTES)continue;
  x->sq=sq;x->sw=sw;x->pw=pw;x->ph=ph;x->m=m;x->rw=rw;x->rh=rh;
  x->saved=SINK;x->glass=(u32 *)(SINK+region);x->canvas=(u32 *)(SINK+region*2);
  x->bx=m+PAD*s;x->by=m+TITLE_H*s;x->sx=x->bx+COLS*sq+GAP*s;
  return 1;
 }
 return 0;
}
static void bloques(void){
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=P.height>=1440?2:1;
 if(!layout()){text("Bloques: pantalla demasiado pequena o grande\n");return;}
 x->ox=(P.width-x->rw)/2;x->oy=(P.height-x->rh)/2;
 x->hover=NO_HIT;x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;
 {u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));x->seed=(((u64)hi<<32|lo)^(reloj_ms()*0x9e3779b97f4a7c15ull))|1;}
 for(u32 i=0;i<CELLS;i++)x->look[i]=0xffff;
 teclas_vaciar();
 region_copy(0);build_glass();new_game();
 {u32 w=x->rw,*g=x->glass;for(u32 j=0;j<x->rh;j++){const u32 *q=g+(u64)j*w;u32 fy=x->oy+j;for(u32 i=0;i<w;i++)spx(x->ox+i,fy,q[i]);}}
 paint_changed();paint_side();paint_close();pointer_show();
 u32 out=loop();
 pointer_hide();region_copy(1);teclas_vaciar();
 /* F1 goes on to Inicio, as in the other pages of the lamas. */
 if(out==0x3b)K->publish("lamas.f1",1);
}
/* The lamas call it ("bloques lama"); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){
 (void)args;
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=SINK_BYTES/4096;
 ctx_mem=k->alloc(cp);sink_mem=k->alloc(sp);
 if(!ctx_mem||!sink_mem){text("Bloques: sin memoria\n");if(ctx_mem)k->free(ctx_mem,cp);if(sink_mem)k->free(sink_mem,sp);return 1;}
 bloques();
 k->free(ctx_mem,cp);k->free(sink_mem,sp);return 0;
}
