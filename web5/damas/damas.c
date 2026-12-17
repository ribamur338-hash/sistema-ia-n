/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* DAMAS.MOD: Spanish draughts against the computer, started with the console word "damas" or from
 * Juegos > Damas. The same window as the calculator: frosted glass over the screen, given back on
 * closing. Rules (damas españolas): men move and capture forward only; kings fly; capturing is
 * compulsory, the move that takes most pieces must be played and, among equals, the one that takes
 * most kings; taken pieces leave the board at the end of the move and cannot be jumped twice. A man
 * is crowned only where its move ends. A side with no move loses. Thirty moves each with no capture
 * and no man moved is a draw. The player has white and starts. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#include "../frame/include/frame68.h"
#include "../disco/estado.h"
typedef int32_t s32;typedef int64_t s64;typedef signed char s8;typedef uint16_t u16;
#define V ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)
#define CTX ((struct Ctx *)(BIG_KVA+0xf0000ull))
#define STACK_TOP (BIG_KVA+0x100000ull)
_Static_assert(STACK_TOP==0x60100000ull,"entry stack");
#define SINK ((u8 *)(BIG_KVA+BIG_SINK))
#define SINK_KEEP 0x10000u /* The end of the sink holds the Asistente's conversation. */
#define CLOCK (*(volatile u64 *)0x8f020)
#define MOUSE_X (*(volatile u64 *)0x61448)
#define MOUSE_Y (*(volatile u64 *)0x61450)
#define MOUSE_B (*(volatile u32 *)0x6141c)
#define PTR_W 12u
#define PTR_H 18u
#define NONE 64u
#define HOVER_CLOSE 100u
#define HOVER_NEW 101u
#define NO_HIT 255u
#define MAXMV 64u
#define MAXPLY 28u
#define MAXDEPTH 12u
#define BUDGET 700000u
#define DRAW_PLIES 60u
#define WIN 30000
enum {PLAYING,WHITE_WON,BLACK_WON,DRAWN};
/* What a square shows: the piece (+2) and these marks. Only squares whose look changed are painted. */
enum {LK_SEL=8,LK_DEST=16,LK_LAST=32,LK_CUR=64,LK_MUST=128};
struct Mv {u64 cap;u8 from,to,n,kings;u32 spare;};
_Static_assert(sizeof(struct Mv)==16,"move");
struct Ctx {
 u32 s,ox,oy,rw,rh,m,pw,ph,sq,bx,by,sy;
 u32 *glass,*canvas;u8 *saved;struct Mv *arena;
 u32 *dst;u32 tx,ty,tw,th;
 u32 px,py,under_on,buttons;u64 mx,my;u32 under[PTR_W*PTR_H];
 u32 hover,shift,kb,closing;
 /* From here on: the game, kept in its slot while it is put away (disco/estado.h). */
 s8 b[64];u16 look[64];
 s32 turn;u32 quiet,over,sel,cur,last_from,last_to;
 struct Mv legal[MAXMV];u32 nlegal;
 u64 think_at,nodes,rng;u32 abort;
};
#define KEPT_BYTES ((u32)(sizeof(struct Ctx)-__builtin_offsetof(struct Ctx,b)))
_Static_assert(sizeof(struct Ctx)<=SLOT_BYTES-SLOT_HEAD,"KEPT_BYTES fits its slot");
_Static_assert(sizeof(struct Ctx)<0x6000,"context leaves room for the stack");
/* ---- Rules ---- */
static const s32 DR[4]={-1,-1,1,1},DC[4]={-1,1,-1,1};
static int on(s32 r,s32 c){return r>=0&&r<8&&c>=0&&c<8;}
static s32 sabs(s32 v){return v<0?-v:v;}
struct Gen {struct Mv *out;u32 n,best,bestk;};
static void add(struct Gen *g,u32 from,u32 to,u64 cap,u32 n,u32 k){
 if(n<g->best||(n==g->best&&k<g->bestk))return;
 if(n>g->best||k>g->bestk){g->n=0;g->best=n;g->bestk=k;}
 for(u32 i=0;i<g->n;i++)if(g->out[i].from==from&&g->out[i].to==to&&g->out[i].cap==cap)return;
 if(g->n<MAXMV){struct Mv *m=&g->out[g->n++];m->cap=cap;m->from=(u8)from;m->to=(u8)to;m->n=(u8)n;m->kings=(u8)k;m->spare=0;}
}
/* Every way on from (r,c) for a piece that has taken cap so far. b has the mover's square empty;
 * taken pieces stay on it until the end, so they block and cannot be taken twice. */
static void jumps(const s8 *b,struct Gen *g,u32 from,s32 r,s32 c,s32 side,int king,u64 cap,u32 n,u32 k){
 int more=0;
 for(u32 d=0;d<4;d++){
  s32 dr=DR[d],dc=DC[d];
  if(!king){
   if(dr!=(side>0?-1:1))continue;
   s32 r2=r+2*dr,c2=c+2*dc;if(!on(r2,c2))continue;
   u32 a=(u32)((r+dr)*8+c+dc),l=(u32)(r2*8+c2);
   if(b[a]*side>=0||(cap>>a&1)||b[l])continue;
   more=1;jumps(b,g,from,r2,c2,side,0,cap|1ull<<a,n+1,k+(sabs(b[a])==2));
  }else{
   s32 r1=r+dr,c1=c+dc;while(on(r1,c1)&&!b[r1*8+c1]){r1+=dr;c1+=dc;}
   if(!on(r1,c1))continue;u32 a=(u32)(r1*8+c1);if(b[a]*side>=0||(cap>>a&1))continue;
   for(s32 r2=r1+dr,c2=c1+dc;on(r2,c2)&&!b[r2*8+c2];r2+=dr,c2+=dc){more=1;jumps(b,g,from,r2,c2,side,1,cap|1ull<<a,n+1,k+(sabs(b[a])==2));}
  }
 }
 if(!more&&n)add(g,from,(u32)(r*8+c),cap,n,k);
}
static u32 gen(const s8 *b,s32 side,struct Mv *out){
 struct Gen g={out,0,1,0};s8 t[64];
 for(u32 i=0;i<64;i++)if(b[i]*side>0){for(u32 j=0;j<64;j++)t[j]=b[j];t[i]=0;jumps(t,&g,i,(s32)(i/8),(s32)(i%8),side,sabs(b[i])==2,0,0,0);}
 if(g.n)return g.n;
 u32 n=0;
 for(u32 i=0;i<64;i++){if(b[i]*side<=0)continue;int king=sabs(b[i])==2;s32 r=(s32)(i/8),c=(s32)(i%8);
  for(u32 d=0;d<4;d++){s32 dr=DR[d],dc=DC[d];if(!king&&dr!=(side>0?-1:1))continue;
   for(s32 r1=r+dr,c1=c+dc;on(r1,c1)&&!b[r1*8+c1]&&n<MAXMV;r1+=dr,c1+=dc){struct Mv *m=&out[n++];m->cap=0;m->from=(u8)i;m->to=(u8)(r1*8+c1);m->n=m->kings=0;m->spare=0;if(!king)break;}}}
 return n;
}
static void play(s8 *b,const struct Mv *m){
 s8 p=b[m->from];b[m->from]=0;for(u32 i=0;i<64;i++)if(m->cap>>i&1)b[i]=0;
 u32 r=m->to/8;if(p==1&&r==0)p=2;if(p==-1&&r==7)p=-2;b[m->to]=p;
}
/* ---- The computer: alpha-beta, deeper while the node budget lasts ---- */
static s32 eval(const s8 *b){
 s32 v=0;
 for(u32 i=0;i<64;i++){s8 p=b[i];if(!p)continue;s32 r=(s32)(i/8),c=(s32)(i%8),centre=(c>=2&&c<=5)?3:0;
  if(p==1)v+=100+(7-r)*4+centre+(r==7?6:0);else if(p==-1)v-=100+r*4+centre+(r==0?6:0);
  else if(p==2)v+=330;else v-=330;}
 return v;
}
static s32 search(const s8 *b,s32 side,u32 depth,u32 ply,s32 alpha,s32 beta){
 struct Ctx *x=CTX;if(++x->nodes>BUDGET)x->abort=1;if(x->abort)return 0;
 struct Mv *ms=x->arena+(u64)ply*MAXMV;u32 n=gen(b,side,ms);
 if(!n)return -WIN+(s32)ply;
 /* At the horizon a capture still pending is played out, so no exchange is cut in half. */
 if((!depth&&!ms[0].n)||ply+1>=MAXPLY)return side*eval(b);
 for(u32 i=0;i<n;i++){s8 t[64];for(u32 j=0;j<64;j++)t[j]=b[j];play(t,&ms[i]);
  s32 v=-search(t,-side,depth?depth-1:0,ply+1,-beta,-alpha);if(x->abort)return 0;
  if(v>alpha)alpha=v;if(alpha>=beta)break;}
 return alpha;
}
static u64 rnd(void){struct Ctx *x=CTX;u64 v=x->rng;v^=v<<13;v^=v>>7;v^=v<<17;x->rng=v;return v;}
static u32 think(void){
 struct Ctx *x=CTX;u32 n=x->nlegal;if(n<2)return 0;
 u32 order[MAXMV];for(u32 i=0;i<n;i++)order[i]=i;
 for(u32 i=n-1;i;i--){u32 j=(u32)(rnd()%(i+1)),t=order[i];order[i]=order[j];order[j]=t;}
 u32 best=order[0];x->nodes=0;x->abort=0;
 for(u32 depth=1;depth<=MAXDEPTH;depth++){
  s32 alpha=-WIN-1;u32 at=0;
  for(u32 j=0;j<n;j++){s8 t[64];for(u32 k=0;k<64;k++)t[k]=x->b[k];play(t,&x->legal[order[j]]);
   s32 v=-search(t,-x->turn,depth-1,1,-WIN-1,-alpha);if(x->abort)break;if(v>alpha){alpha=v;at=j;}}
  if(x->abort)break;
  best=order[at];for(u32 j=at;j;j--)order[j]=order[j-1];order[0]=best;
  if(alpha>WIN-100||alpha<-WIN+100)break;
 }
 return best;
}
/* ---- Pixels: the canvas holds 0xRRGGBB and only the blit knows the screen's format ---- */
static u32 pack_rgb(u32 c){return (((c>>16)&255)*((1u<<V->rs)-1)/255)<<V->rp|(((c>>8)&255)*((1u<<V->gs)-1)/255)<<V->gp|((c&255)*((1u<<V->bs)-1)/255)<<V->bp;}
static u32 unpack_rgb(u32 c){u32 rm=(1u<<V->rs)-1,gm=(1u<<V->gs)-1,bm=(1u<<V->bs)-1;return (((c>>V->rp)&rm)*255/rm)<<16|(((c>>V->gp)&gm)*255/gm)<<8|((c>>V->bp)&bm)*255/bm;}
static void spx(u32 x,u32 y,u32 c){if(x>=V->width||y>=V->height)return;volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));for(u32 i=0;i<V->bpp/8;i++)p[i]=(u8)(c>>(i*8));}
static u32 gpx(u32 x,u32 y){if(x>=V->width||y>=V->height)return 0;const volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));u32 c=0;for(u32 i=0;i<V->bpp/8;i++)c|=(u32)p[i]<<(i*8);return c;}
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
/* A smooth line with round ends, radius in pixels. */
static void line(s32 x0,s32 y0,s32 x1,s32 y1,s32 rad,u32 rgb){
 s32 lo_x=(x0<x1?x0:x1)-rad-1,hi_x=(x0>x1?x0:x1)+rad+1,lo_y=(y0<y1?y0:y1)-rad-1,hi_y=(y0>y1?y0:y1)+rad+1;
 s64 ax=x0*16,ay=y0*16,dx=(x1-x0)*16,dy=(y1-y0)*16,len=dx*dx+dy*dy;
 for(s32 y=lo_y;y<=hi_y;y++)for(s32 x=lo_x;x<=hi_x;x++){s64 rx=x*16+8-ax,ry=y*16+8-ay;
  if(len){s64 t=rx*dx+ry*dy;if(t<0)t=0;else if(t>len)t=len;rx-=dx*t/len;ry-=dy*t/len;}
  s32 d=(s32)isqrt((u64)(rx*rx+ry*ry))-rad*16;if(d>=8)continue;put_px(x,y,rgb,d<=-8?255:(u32)(8-d)*255/16);}
}
/* The system's font, k times its size. */
static void font_text(s32 x,s32 y,const char *t,u32 rgb,u32 k){
 const volatile u8 *font=(const void *)0xb000;
 for(;*t;t++,x+=(s32)(8*k))for(u32 r=0;r<16;r++){u8 bits=font[(u32)(u8)*t*16+r];if(!bits)continue;
  for(u32 b=0;b<8;b++)if(bits&(128>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)put_px(x+(s32)(b*k+e),y+(s32)(r*k+a),rgb,255);}
}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* ---- Layout, in design pixels times s; squares in screen pixels ---- */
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
static s32 new_x(void){return (s32)(CTX->bx+8*CTX->sq)-NEW_W*S_;}
static s32 new_y(void){return (s32)CTX->sy+(STATUS_H-NEW_H)*S_/2;}
/* ---- The pointer ---- */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))spx(x->px+i,x->py+j,x->under[j*PTR_W+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;u32 black=pack_rgb(0),white=pack_rgb(0xffffff);for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){x->under[j*PTR_W+i]=gpx(x->px+i,x->py+j);spx(x->px+i,x->py+j,k==1?black:white);}}x->under_on=1;}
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
static u32 saved_px(u32 i,u32 j){struct Ctx *x=CTX;const u8 *p=x->saved+(u64)j*x->rw*(V->bpp/8)+(u64)i*(V->bpp/8);u32 c=0;for(u32 k=0;k<V->bpp/8;k++)c|=(u32)p[k]<<(k*8);return unpack_rgb(c);}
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
 rr_fill(ox,oy,od,od,od/2,0x22d3eeu,0x6d28d9u,255);rr_fill(ox+5*S_,oy+3*S_,7*S_,5*S_,2*S_,0xffffffu,0xbfe9ffu,170);
 font_text(ox+od+12*S_+S_,oy-6*S_+S_,"Damas",0x05080fu,2*s);
 font_text(ox+od+12*S_,oy-6*S_,"Damas",0xe7f0ffu,2*s);
 /* The board sits in a dark well with a lit rim. */
 s32 bx=(s32)x->bx,by=(s32)x->by,bs=(s32)(8*x->sq),e=6*S_;
 rr_fill(bx-e,by-e,bs+2*e,bs+2*e,10*S_,0x040816u,0x0a1226u,230);
 rr_ring(bx-e,by-e,bs+2*e,bs+2*e,10*S_,S_,0x67e8f9u,0xa78bfau,150);
}
static void tile_begin(u32 x,u32 y,u32 w,u32 h){
 struct Ctx *c=CTX;target(c->canvas,x,y,w,h);
 for(u32 j=0;j<h;j++){u32 *d=c->canvas+(u64)j*w;const u32 *q=c->glass+(u64)(y+j)*c->rw+x;u64 n=w;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(n)::"memory");}
}
static void tile_end(void){
 struct Ctx *c=CTX;u32 x=c->tx,y=c->ty,w=c->tw,h=c->th;
 int plain=V->bpp==32&&V->rp==16&&V->gp==8&&V->bp==0&&V->rs==8&&V->gs==8&&V->bs==8;
 pointer_hide();
 for(u32 j=0;j<h;j++){const u32 *q=c->canvas+(u64)j*w;u32 fy=c->oy+y+j,fx=c->ox+x;
  if(plain){u32 *d=(void *)(V->virt+(u64)fy*V->pitch+(u64)fx*4);u64 n=w;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(n)::"memory");}
  else for(u32 i=0;i<w;i++)spx(fx+i,fy,pack_rgb(q[i]));}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
/* ---- Painting ---- */
static void piece(s32 X,s32 Y,s32 sq,s8 p){
 s32 d=sq*78/100,x0=X+(sq-d)/2,y0=Y+(sq-d)/2,sh=sq/24+1;int white=p>0;
 rr_fill(x0+sh/2,y0+sh,d,d,d/2,0,0,110);
 if(white){rr_fill(x0,y0,d,d,d/2,0xffffffu,0xc9d3e4u,255);rr_ring(x0,y0,d,d,d/2,sh>2?2:1,0x9aa8c0u,0x6e7d98u,230);rr_ring(x0+d/6,y0+d/6,d-d/3,d-d/3,(d-d/3)/2,1,0x8794adu,0xffffffu,120);}
 else{rr_fill(x0,y0,d,d,d/2,0x4b5366u,0x12151cu,255);rr_ring(x0,y0,d,d,d/2,sh>2?2:1,0x000000u,0x000000u,200);rr_ring(x0+d/6,y0+d/6,d-d/3,d-d/3,(d-d/3)/2,1,0x000000u,0x6b7489u,140);}
 rr_fill(x0+d/4,y0+d/9,d/2,d/5,d/10,0xffffffu,0xffffffu,white?90:50);
 if(p==2||p==-2){s32 k=d/2,kx=x0+(d-k)/2,ky=y0+(d-k)/2;
  rr_ring(kx,ky,k,k,k/2,sh>2?sh-1:2,0xfde68au,0xd99a1eu,255);rr_fill(kx+k/3,ky+k/3,k-2*(k/3),k-2*(k/3),(k-2*(k/3))/2,0xfde68au,0xd99a1eu,255);}
}
static void paint_square(u32 i){
 struct Ctx *x=CTX;u32 r=i/8,c=i%8,S=x->sq;s32 X=(s32)(x->bx+c*S),Y=(s32)(x->by+r*S),s=S_;u16 L=x->look[i];int dark=(r+c)&1;
 tile_begin((u32)X,(u32)Y,S,S);
 u32 top=dark?0x3d5f93u:0xe8eef8u,bottom=dark?0x2b4672u:0xd3dcebu;
 if(L&LK_LAST){top=mix(top,0x8b5cf6u,110);bottom=mix(bottom,0x8b5cf6u,110);}
 rect(X,Y,(s32)S,(s32)S,top,bottom);
 s8 p=(s8)((s32)(L&7)-2);if(p)piece(X,Y,(s32)S,p);
 if(L&LK_MUST)rr_ring(X+2*s,Y+2*s,(s32)S-4*s,(s32)S-4*s,6*s,2*s,0xfbbf24u,0xf59e0bu,230);
 if(L&LK_SEL)rr_ring(X+2*s,Y+2*s,(s32)S-4*s,(s32)S-4*s,6*s,3*s,0x67e8f9u,0x22d3eeu,255);
 if(L&LK_DEST){s32 d=(s32)S/4;rr_fill(X+((s32)S-d)/2,Y+((s32)S-d)/2,d,d,d/2,0x67e8f9u,0x22d3eeu,220);rr_ring(X+((s32)S-d)/2-s,Y+((s32)S-d)/2-s,d+2*s,d+2*s,d/2+s,s,0xffffffu,0xffffffu,120);}
 if(L&LK_CUR)rr_ring(X+s,Y+s,(s32)S-2*s,(s32)S-2*s,4*s,2*s,0xffffffu,0xe0e7ffu,235);
 tile_end();
}
static u16 look_of(u32 i){
 struct Ctx *x=CTX;u16 L=(u16)(x->b[i]+2);
 if(i==x->last_from||i==x->last_to)L|=LK_LAST;
 if(x->kb&&i==x->cur&&!x->over&&x->turn>0)L|=LK_CUR;
 if(!x->over&&x->turn>0){
  if(i==x->sel)L|=LK_SEL;
  for(u32 k=0;k<x->nlegal;k++){const struct Mv *m=&x->legal[k];
   if(x->sel!=NONE&&m->from==x->sel&&m->to==i)L|=LK_DEST;
   if(x->sel==NONE&&m->n&&m->from==i)L|=LK_MUST;}
 }
 return L;
}
static void paint_changed(void){struct Ctx *x=CTX;for(u32 i=0;i<64;i++){u16 L=look_of(i);if(L!=x->look[i]){x->look[i]=L;paint_square(i);}}}
static void put_num(char *o,u32 *k,u32 v){if(v>=10)o[(*k)++]=(char)('0'+v/10);o[(*k)++]=(char)('0'+v%10);}
static void paint_status(void){
 struct Ctx *x=CTX;s32 s=S_,X=(s32)x->bx,Y=(s32)x->sy,W=(s32)(8*x->sq),H=STATUS_H*s;
 tile_begin((u32)X,(u32)Y,(u32)W,(u32)H);
 const char *t;u32 col=0xe7f0ffu;
 if(x->over==WHITE_WON){t="\xadHas ganado!";col=0x86efacu;}
 else if(x->over==BLACK_WON){t="Gana el ordenador";col=0xffb48au;}
 else if(x->over==DRAWN)t="Tablas: 30 jugadas sin capturas";
 else if(x->turn<0)t="Pensando...";
 else if(x->nlegal&&x->legal[0].n)t="Tu turno: captura obligatoria";
 else t="Tu turno (blancas)";
 font_text(X+2*s,Y+10*s,t,col,(u32)s);
 u32 w=0,bl=0;for(u32 i=0;i<64;i++){if(x->b[i]>0)w++;else if(x->b[i]<0)bl++;}
 char c[40];u32 k=0;const char *a="Blancas ",*b="   Negras ";while(*a)c[k++]=*a++;put_num(c,&k,w);while(*b)c[k++]=*b++;put_num(c,&k,bl);c[k]=0;
 font_text(X+2*s,Y+34*s,c,0x8ea6ccu,(u32)s);
 s32 nx=new_x()-X+X,ny=new_y(),nw=NEW_W*s,nh=NEW_H*s;int hov=x->hover==HOVER_NEW;
 rr_fill(nx,ny,nw,nh,nh/2,hov?0x6f95ffu:0x4f7cffu,hov?0x3b5ae8u:0x2746d8u,235);
 rr_ring(nx,ny,nw,nh,nh/2,1,0xbfd0ffu,0x1e3a8au,90);
 const char *n="Nueva partida";font_text(nx+(nw-(s32)slen(n)*8*s)/2,ny+(nh-16*s)/2,n,0xffffffu,(u32)s);
 tile_end();
}
static void paint_close(void){
 struct Ctx *c=CTX;s32 x=close_x(),y=close_y(),d=CLOSE_D*S_;
 tile_begin((u32)x,(u32)y,(u32)d,(u32)d);
 int on=c->hover==HOVER_CLOSE;
 if(on)rr_fill(x,y,d,d,d/2,0xf0524bu,0xc42b1cu,255);else rr_fill(x,y,d,d,d/2,0xffffffu,0xffffffu,20);
 s32 a=d*3/10,b=d-a;u32 col=on?0xffffffu:0xc8d6eeu;line(x+a,y+a,x+b-1,y+b-1,S_,col);line(x+b-1,y+a,x+a,y+b-1,S_,col);
 tile_end();
}
/* ---- The game ---- */
static void new_game(void){
 struct Ctx *x=CTX;
 for(u32 i=0;i<64;i++){u32 r=i/8,c=i%8;x->b[i]=(r+c)&1?(r<3?-1:r>4?1:0):0;}
 x->turn=1;x->quiet=0;x->over=PLAYING;x->sel=NONE;x->last_from=x->last_to=NONE;
 x->nlegal=gen(x->b,1,x->legal);x->cur=x->legal[0].from;
}
static void make(const struct Mv *m){
 struct Ctx *x=CTX;s8 p=x->b[m->from];
 x->quiet=(m->n||p==1||p==-1)?0:x->quiet+1;
 play(x->b,m);x->last_from=m->from;x->last_to=m->to;x->sel=NONE;
 x->turn=-x->turn;x->nlegal=gen(x->b,x->turn,x->legal);
 if(!x->nlegal)x->over=x->turn>0?BLACK_WON:WHITE_WON;else if(x->quiet>=DRAW_PLIES)x->over=DRAWN;
 if(x->turn>0&&x->nlegal){int keep=0;for(u32 k=0;k<x->nlegal;k++)if(x->legal[k].from==x->cur)keep=1;if(!keep)x->cur=x->legal[0].from;}
 x->think_at=CLOCK+40;
 paint_changed();paint_status();
}
/* A square chosen by click or by Enter: a piece to move, or where the chosen piece goes. */
static void choose(u32 i){
 struct Ctx *x=CTX;if(x->over||x->turn<0||i>=64)return;
 if(x->sel!=NONE)for(u32 k=0;k<x->nlegal;k++)if(x->legal[k].from==x->sel&&x->legal[k].to==i){make(&x->legal[k]);return;}
 u32 was=x->sel;x->sel=NONE;
 if(i!=was)for(u32 k=0;k<x->nlegal;k++)if(x->legal[k].from==i){x->sel=i;break;}
 paint_changed();
}
static void restart(void){new_game();paint_changed();paint_status();}
/* ---- Input ---- */
static void cursor(s32 dr,s32 dc){
 struct Ctx *x=CTX;s32 r=(s32)(x->cur/8)+dr,c=(s32)(x->cur%8)+dc;if(!on(r,c))return;
 x->kb=1;x->cur=(u32)(r*8+c);paint_changed();
}
/* Returns 0 to go on, 1 to leave, or the function key that must go on to the system. */
static u32 keys(void){
 struct Ctx *x=CTX;volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;
 while(*tail!=*head){
  u8 k=ring[*tail];*tail=(*tail+1)&63;
  if(k>=0x80)continue;
  if(k==0x01)return 1;
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)return k;
  switch(k){
   case 0x48:cursor(-1,0);break;
   case 0x50:cursor(1,0);break;
   case 0x4b:cursor(0,-1);break;
   case 0x4d:cursor(0,1);break;
   case 0x1c:case 0x39:if(!x->kb){x->kb=1;paint_changed();}else choose(x->cur);break;
   case 0x31:restart();break;
   default:break;
  }
 }
 return 0;
}
static u32 hit(u32 fx,u32 fy){
 struct Ctx *c=CTX;if(fx<c->ox||fy<c->oy)return NO_HIT;s32 x=(s32)(fx-c->ox),y=(s32)(fy-c->oy),d=CLOSE_D*S_;
 if(x>=close_x()&&x<close_x()+d&&y>=close_y()&&y<close_y()+d)return HOVER_CLOSE;
 if(x>=new_x()&&x<new_x()+NEW_W*S_&&y>=new_y()&&y<new_y()+NEW_H*S_)return HOVER_NEW;
 s32 bx=(s32)c->bx,by=(s32)c->by,bs=(s32)(8*c->sq);
 if(x>=bx&&y>=by&&x<bx+bs&&y<by+bs)return (u32)((y-by)/(s32)c->sq*8+(x-bx)/(s32)c->sq);
 return NO_HIT;
}
static int mouse(void){
 struct Ctx *x=CTX;u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=(int64_t)(mx-x->mx),dy=(int64_t)(my-x->my);x->mx=mx;x->my=my;
 if(dx||dy){
  int64_t nx=(int64_t)x->px+dx,ny=(int64_t)x->py-dy;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=V->width)nx=V->width-1;if(ny>=V->height)ny=V->height-1;
  pointer_hide();x->px=(u32)nx;x->py=(u32)ny;pointer_show();
  u32 h=hit(x->px,x->py);if(h<64)h=NO_HIT;
  if(h!=x->hover){u32 was=x->hover;x->hover=h;if(was==HOVER_CLOSE||h==HOVER_CLOSE)paint_close();if(was==HOVER_NEW||h==HOVER_NEW)paint_status();}
 }
 u32 b=MOUSE_B,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 h=hit(x->px,x->py);
 if(h==HOVER_CLOSE){x->closing=1;return 1;}
 if(h==HOVER_NEW)restart();
 else if(h<64){x->kb=0;x->cur=h;choose(h);paint_changed();}
 return 0;
}
static u32 loop(void){
 struct Ctx *x=CTX;u64 serviced=0;
 for(;;){
  u64 now=CLOCK;
  /* The USB keyboard and mouse are polled by the frame service, as in SERVICIO.MOD. */
  if(now!=serviced){serviced=now;((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
  if(x->turn<0&&!x->over&&now>=x->think_at){paint_status();make(&x->legal[think()]);x->mx=MOUSE_X;x->my=MOUSE_Y;continue;}
  u32 k=keys();if(k)return k;
  if(mouse())return 1;
  __asm__ volatile("hlt");
 }
}
static void region_copy(int restore){
 struct Ctx *x=CTX;u32 bytes=x->rw*(V->bpp/8);
 for(u32 j=0;j<x->rh;j++){u8 *fb=(void *)(V->virt+(u64)(x->oy+j)*V->pitch+(u64)x->ox*(V->bpp/8)),*m=x->saved+(u64)j*bytes;u64 n=bytes;
  if(restore){__asm__ volatile("rep movsb":"+D"(fb),"+S"(m),"+c"(n)::"memory");}else{__asm__ volatile("rep movsb":"+D"(m),"+S"(fb),"+c"(n)::"memory");}}
}
static void key_push(u8 k){volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;ring[*head]=k;*head=(*head+1)&63;}
/* Opened from the lamas (monitor/lama_link.h): back on Juegos > Damas, with F4. */
static void back_to_lamas(void){
 u64 ui=*(volatile u64 *)0x95f8ull;if(!ui)return;volatile u32 *m=(void *)(ui+3840);if(m[0]!=0x31414d4cu)return;
 m[2]=8;m[8]=0;key_push(0x3e);key_push(0xbe);
}
/* Squares as large as the screen allows, while the window and its buffers fit in the sink. */
static int layout(void){
 struct Ctx *x=CTX;u32 s=x->s,fixed=(TITLE_H+STATUS_H+PAD)*s;
 u32 sq=(V->height*86/100>fixed?V->height*86/100-fixed:0)/8;if(sq>96*s)sq=96*s;
 u64 room=BIG_SINK_BYTES-SINK_KEEP;
 for(;sq>=24;sq--){
  u32 pw=8*sq+2*PAD*s,ph=fixed+8*sq,m=MARGIN*s,rw=pw+2*m,rh=ph+2*m;
  u64 region=(u64)rw*rh*4,tile=(u64)sq*sq;if((u64)8*sq*STATUS_H*s>tile)tile=(u64)8*sq*STATUS_H*s;if((u64)(rw>rh?rw:rh)>tile)tile=rw>rh?rw:rh;
  u64 arena=(u64)MAXPLY*MAXMV*sizeof(struct Mv);
  if(rw>V->width||rh>V->height||region*2+tile*4+arena+64>room)continue;
  x->sq=sq;x->pw=pw;x->ph=ph;x->m=m;x->rw=rw;x->rh=rh;
  x->saved=SINK;x->glass=(u32 *)(SINK+region);x->canvas=(u32 *)(SINK+region*2);
  x->arena=(struct Mv *)(SINK+((region*2+tile*4+63)&~63ull));
  x->bx=m+PAD*s;x->by=m+TITLE_H*s;x->sy=x->by+8*sq+4*s;
  return 1;
 }
 return 0;
}
__attribute__((used,noinline)) static u64 damas_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"damas");int from_lama=word(&arg,"lama");
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Damas: no disponible desde aqui\n");return 1;}
 if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC||V->bpp<16){text("Damas: sin pantalla grafica\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=V->height>=1440?2:1;
 if(!layout()){text("Damas: pantalla demasiado pequena o grande\n");return 1;}
 x->ox=(V->width-x->rw)/2;x->oy=(V->height-x->rh)/2;
 {u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));x->rng=((u64)hi<<32|lo)^CLOCK^0x9e3779b97f4a7c15ull;if(!x->rng)x->rng=1;}
 x->hover=NO_HIT;x->px=V->width/2;x->py=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=MOUSE_B;
 for(u32 i=0;i<64;i++)x->look[i]=0xffff;
 *(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 region_copy(0);build_glass();if(!slot_get(SLOT_DAMAS,&x->b,KEPT_BYTES))new_game();
 /* Back from its slot: every square is painted again and no search was left half done. */
 else{for(u32 i=0;i<64;i++)x->look[i]=0xffff;x->abort=0;}
 {u32 w=x->rw,*g=x->glass;for(u32 j=0;j<x->rh;j++){const u32 *q=g+(u64)j*w;u32 fy=x->oy+j;for(u32 i=0;i<w;i++)spx(x->ox+i,fy,pack_rgb(q[i]));}}
 paint_changed();paint_status();paint_close();pointer_show();
 __asm__ volatile("sti");u32 out=loop();__asm__ volatile("cli");
 pointer_hide();region_copy(1);*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 /* Put away, it keeps the game; its X ends it. */
 if(x->closing)slot_drop(SLOT_DAMAS);else slot_put(SLOT_DAMAS,"Damas","damas",&x->b,KEPT_BYTES);
 if(out>1){key_push((u8)out);key_push((u8)(out|0x80));}
 else if(from_lama)back_to_lamas();
 return 1;
}
/* Own stack, as SERVICIO.MOD: the frame service called from the loop uses the protocol stack. */
__attribute__((naked,section(".text.entry"))) u64 damas_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall damas_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
