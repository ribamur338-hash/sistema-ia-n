/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AJEDREZ.MOD: chess against the computer, started with the console word "ajedrez" or from
 * Juegos > Ajedrez. The same window as the calculator and the draughts: frosted glass over the
 * screen, given back on closing. Full rules: castling, en passant, promotion (the player's pawn
 * becomes a queen), check, mate, stalemate, fifty moves, threefold repetition and insufficient
 * material. The player has white and starts. Pieces are drawn from smooth vector shapes, as the
 * system's font has no chess signs. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#include "../frame/include/frame68.h"
#include "../disco/estado.h"
typedef int32_t s32;typedef int64_t s64;typedef signed char s8;typedef uint16_t u16;typedef int16_t s16;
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
#define MAXMV 128u
#define MAXPLY 48u
#define BUDGET 3000000u
#define THINK_TICKS 300u /* About three seconds at most. */
#define HIST_MAX 600u
#define WIN 30000
/* Struct copies may become memcpy calls: the module brings its own. */
__attribute__((used)) void *memcpy(void *d,const void *s,unsigned long n){void *r=d;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");return r;}
__attribute__((used)) void *memset(void *d,int v,unsigned long n){void *r=d;__asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(v):"memory");return r;}
enum {PLAYING,WHITE_WON,BLACK_WON,STALEMATE,DRAW50,DRAWREP,DRAWMAT};
enum {EMPTY,PAWN,KNIGHT,BISHOP,ROOK,QUEEN,KING};
enum {F_CAP=1,F_EP=2,F_CASTLE=4,F_DOUBLE=8};
/* What a square shows: the piece (+6) and these marks. Only squares whose look changed are painted. */
enum {LK_SEL=16,LK_DEST=32,LK_LAST=64,LK_CUR=128,LK_CHECK=256,LK_TAKE=512};
struct Mv {u8 from,to,promo,flags;s32 score;};
/* Square 0 is a8, top left; white plays up the board. */
struct Pos {s8 b[64];s8 side;u8 castle,ep,half;};
struct Ctx {
 u32 s,ox,oy,rw,rh,m,pw,ph,sq,bx,by,sy;
 u32 *glass,*canvas;u8 *saved,*masks;struct Mv *arena;
 u32 *dst;u32 tx,ty,tw,th;
 u32 px,py,under_on,buttons;u64 mx,my;u32 under[PTR_W*PTR_H];
 u32 hover,kb,closing;
 /* From here on: the game, kept in its slot while it is put away (disco/estado.h). */
 struct Pos pos;u16 look[64];
 u32 over,sel,cur,last_from,last_to,moves;
 struct Mv legal[MAXMV];u32 nlegal;
 u32 hist[HIST_MAX];u32 nhist;
 u64 think_at,deadline,nodes;u32 abort;
 char last[24];
};
#define KEPT_BYTES ((u32)(sizeof(struct Ctx)-__builtin_offsetof(struct Ctx,pos)))
_Static_assert(sizeof(struct Ctx)<=SLOT_BYTES-SLOT_HEAD,"KEPT_BYTES fits its slot");
_Static_assert(sizeof(struct Ctx)<0x6000,"context leaves room for the stack");
static int on(s32 r,s32 c){return r>=0&&r<8&&c>=0&&c<8;}
static s32 sabs(s32 v){return v<0?-v:v;}
/* ---- Rules ---- */
static const s8 KN[8][2]={{-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}};
static const s8 KG[8][2]={{-1,-1},{-1,0},{-1,1},{0,-1},{0,1},{1,-1},{1,0},{1,1}};
static int attacked(const struct Pos *p,s32 sq,s32 by){
 s32 r=sq/8,c=sq%8,pr=r+(by>0?1:-1);
 for(s32 dc=-1;dc<=1;dc+=2)if(on(pr,c+dc)&&p->b[pr*8+c+dc]==by*PAWN)return 1;
 for(u32 k=0;k<8;k++){s32 r1=r+KN[k][0],c1=c+KN[k][1];if(on(r1,c1)&&p->b[r1*8+c1]==by*KNIGHT)return 1;}
 for(u32 k=0;k<8;k++){s32 r1=r+KG[k][0],c1=c+KG[k][1];if(on(r1,c1)&&p->b[r1*8+c1]==by*KING)return 1;}
 for(u32 k=0;k<8;k++){s32 dr=KG[k][0],dc=KG[k][1],r1=r+dr,c1=c+dc;
  while(on(r1,c1)&&!p->b[r1*8+c1]){r1+=dr;c1+=dc;}
  if(!on(r1,c1))continue;s8 q=p->b[r1*8+c1];if(q*by<=0)continue;s32 t=sabs(q);
  if(dr&&dc){if(t==BISHOP||t==QUEEN)return 1;}else if(t==ROOK||t==QUEEN)return 1;}
 return 0;
}
static int in_check(const struct Pos *p,s32 side){for(s32 i=0;i<64;i++)if(p->b[i]==side*KING)return attacked(p,i,-side);return 1;}
struct Out {struct Mv *m;u32 n;};
static void add_mv(struct Out *o,u32 f,u32 t,u32 promo,u32 fl){if(o->n<MAXMV){struct Mv *m=&o->m[o->n++];m->from=(u8)f;m->to=(u8)t;m->promo=(u8)promo;m->flags=(u8)fl;m->score=0;}}
static void gen_pseudo(const struct Pos *p,struct Out *o,int caps){
 s32 s=p->side;const s8 *b=p->b;
 for(s32 sq=0;sq<64;sq++){
  s8 q=b[sq];if(q*s<=0)continue;s32 t=sabs(q),r=sq/8,c=sq%8;
  if(t==PAWN){
   s32 dr=s>0?-1:1,r1=r+dr,last=s>0?0:7,start=s>0?6:1;
   if(on(r1,c)&&!b[r1*8+c]){
    if(r1==last){add_mv(o,(u32)sq,(u32)(r1*8+c),QUEEN,0);add_mv(o,(u32)sq,(u32)(r1*8+c),KNIGHT,0);}
    else if(!caps){add_mv(o,(u32)sq,(u32)(r1*8+c),0,0);if(r==start&&!b[(r1+dr)*8+c])add_mv(o,(u32)sq,(u32)((r1+dr)*8+c),0,F_DOUBLE);}
   }
   for(s32 dc=-1;dc<=1;dc+=2){s32 c1=c+dc;if(!on(r1,c1))continue;u32 to=(u32)(r1*8+c1);
    if(b[to]*s<0){if(r1==last){add_mv(o,(u32)sq,to,QUEEN,F_CAP);add_mv(o,(u32)sq,to,KNIGHT,F_CAP);}else add_mv(o,(u32)sq,to,0,F_CAP);}
    else if(to==p->ep)add_mv(o,(u32)sq,to,0,F_CAP|F_EP);}
  }else if(t==KNIGHT||t==KING){
   const s8 (*tb)[2]=t==KNIGHT?KN:KG;
   for(u32 k=0;k<8;k++){s32 r1=r+tb[k][0],c1=c+tb[k][1];if(!on(r1,c1))continue;s8 q2=b[r1*8+c1];if(q2*s>0)continue;
    if(q2)add_mv(o,(u32)sq,(u32)(r1*8+c1),0,F_CAP);else if(!caps)add_mv(o,(u32)sq,(u32)(r1*8+c1),0,0);}
  }else{
   for(u32 k=0;k<8;k++){s32 dr=KG[k][0],dc=KG[k][1];if(t==BISHOP&&!(dr&&dc))continue;if(t==ROOK&&dr&&dc)continue;
    for(s32 r1=r+dr,c1=c+dc;on(r1,c1);r1+=dr,c1+=dc){s8 q2=b[r1*8+c1];if(q2*s>0)break;
     if(q2){add_mv(o,(u32)sq,(u32)(r1*8+c1),0,F_CAP);break;}if(!caps)add_mv(o,(u32)sq,(u32)(r1*8+c1),0,0);}}
  }
 }
 if(caps)return;
 if(s>0){
  if((p->castle&1)&&b[60]==KING&&b[63]==ROOK&&!b[61]&&!b[62]&&!attacked(p,60,-1)&&!attacked(p,61,-1)&&!attacked(p,62,-1))add_mv(o,60,62,0,F_CASTLE);
  if((p->castle&2)&&b[60]==KING&&b[56]==ROOK&&!b[57]&&!b[58]&&!b[59]&&!attacked(p,60,-1)&&!attacked(p,59,-1)&&!attacked(p,58,-1))add_mv(o,60,58,0,F_CASTLE);
 }else{
  if((p->castle&4)&&b[4]==-KING&&b[7]==-ROOK&&!b[5]&&!b[6]&&!attacked(p,4,1)&&!attacked(p,5,1)&&!attacked(p,6,1))add_mv(o,4,6,0,F_CASTLE);
  if((p->castle&8)&&b[4]==-KING&&b[0]==-ROOK&&!b[1]&&!b[2]&&!b[3]&&!attacked(p,4,1)&&!attacked(p,3,1)&&!attacked(p,2,1))add_mv(o,4,2,0,F_CASTLE);
 }
}
static void make(struct Pos *p,const struct Mv *m){
 s8 *b=p->b,pc=b[m->from];u32 from=m->from,to=m->to;
 p->half=(u8)((sabs(pc)==PAWN||b[to])?0:p->half+1);
 b[to]=pc;b[from]=0;
 if(m->flags&F_EP)b[to+(pc>0?8:-8)]=0;
 if(m->promo)b[to]=(s8)(pc>0?m->promo:-m->promo);
 if(m->flags&F_CASTLE){if(to==62){b[61]=b[63];b[63]=0;}else if(to==58){b[59]=b[56];b[56]=0;}else if(to==6){b[5]=b[7];b[7]=0;}else if(to==2){b[3]=b[0];b[0]=0;}}
 p->ep=(u8)((sabs(pc)==PAWN&&(to>from?to-from:from-to)==16)?(from+to)/2:NONE);
 static const u8 keep[64]={7,15,15,15,3,15,15,11,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,15,13,15,15,15,12,15,15,14};
 p->castle&=keep[from]&keep[to];
 p->side=(s8)-p->side;
}
static u32 gen(const struct Pos *p,struct Mv *out,int caps){
 struct Out o={out,0};gen_pseudo(p,&o,caps);u32 n=0;
 for(u32 i=0;i<o.n;i++){struct Pos q=*p;make(&q,&out[i]);if(!in_check(&q,p->side))out[n++]=out[i];}
 return n;
}
/* ---- The computer ---- */
static const s16 VAL[7]={0,100,320,330,500,900,0};
static const s8 PST[7][64]={
 {0},
 {0,0,0,0,0,0,0,0,50,50,50,50,50,50,50,50,10,10,20,30,30,20,10,10,5,5,10,25,25,10,5,5,0,0,0,20,20,0,0,0,5,-5,-10,0,0,-10,-5,5,5,10,10,-20,-20,10,10,5,0,0,0,0,0,0,0,0},
 {-50,-40,-30,-30,-30,-30,-40,-50,-40,-20,0,0,0,0,-20,-40,-30,0,10,15,15,10,0,-30,-30,5,15,20,20,15,5,-30,-30,0,15,20,20,15,0,-30,-30,5,10,15,15,10,5,-30,-40,-20,0,5,5,0,-20,-40,-50,-40,-30,-30,-30,-30,-40,-50},
 {-20,-10,-10,-10,-10,-10,-10,-20,-10,0,0,0,0,0,0,-10,-10,0,5,10,10,5,0,-10,-10,5,5,10,10,5,5,-10,-10,0,10,10,10,10,0,-10,-10,10,10,10,10,10,10,-10,-10,5,0,0,0,0,5,-10,-20,-10,-10,-10,-10,-10,-10,-20},
 {0,0,0,0,0,0,0,0,5,10,10,10,10,10,10,5,-5,0,0,0,0,0,0,-5,-5,0,0,0,0,0,0,-5,-5,0,0,0,0,0,0,-5,-5,0,0,0,0,0,0,-5,-5,0,0,0,0,0,0,-5,0,0,0,5,5,0,0,0},
 {-20,-10,-10,-5,-5,-10,-10,-20,-10,0,0,0,0,0,0,-10,-10,0,5,5,5,5,0,-10,-5,0,5,5,5,5,0,-5,0,0,5,5,5,5,0,-5,-10,5,5,5,5,5,0,-10,-10,0,5,0,0,0,0,-10,-20,-10,-10,-5,-5,-10,-10,-20},
 {-30,-40,-40,-50,-50,-40,-40,-30,-30,-40,-40,-50,-50,-40,-40,-30,-30,-40,-40,-50,-50,-40,-40,-30,-30,-40,-40,-50,-50,-40,-40,-30,-20,-30,-30,-40,-40,-30,-30,-20,-10,-20,-20,-20,-20,-20,-20,-10,20,20,0,0,0,0,20,20,20,30,10,0,0,10,30,20},
};
/* From white's side. In the endgame the king walks to the centre instead of hiding. */
static s32 eval(const struct Pos *p){
 s32 v=0,heavy=0,bish[2]={0,0};
 for(u32 i=0;i<64;i++){s32 t=sabs(p->b[i]);if(t==QUEEN)heavy+=2;else if(t==ROOK||t==BISHOP||t==KNIGHT)heavy++;}
 int end=heavy<=4;
 for(u32 i=0;i<64;i++){
  s8 q=p->b[i];if(!q)continue;s32 t=sabs(q),r=(s32)(i/8),c=(s32)(i%8),mi=q>0?(s32)i:(7-r)*8+c,w;
  if(t==KING&&end){s32 d=sabs(2*r-7)+sabs(2*c-7);w=28-4*d;}else w=PST[t][mi];
  w+=VAL[t];if(t==BISHOP)bish[q>0?0:1]++;
  v+=q>0?w:-w;
 }
 if(bish[0]>=2)v+=30;if(bish[1]>=2)v-=30;
 return v;
}
static int tick(void){
 struct Ctx *x=CTX;if(x->abort)return 1;
 if((++x->nodes&1023)==0&&(x->nodes>BUDGET||CLOCK>=x->deadline))x->abort=1;
 return x->abort;
}
static void order(const struct Pos *p,struct Mv *ms,u32 n){
 for(u32 i=0;i<n;i++){struct Mv *m=&ms[i];s32 sc=0;
  if(m->flags&F_CAP){s32 victim=m->flags&F_EP?PAWN:sabs(p->b[m->to]);sc=10000+VAL[victim]*10-VAL[sabs(p->b[m->from])]/10;}
  if(m->promo==QUEEN)sc+=9000;m->score+=sc;}
}
/* The best of what is left goes next: cheap, and the first moves cut most of the tree. */
static void pick(struct Mv *ms,u32 i,u32 n){u32 b=i;for(u32 j=i+1;j<n;j++)if(ms[j].score>ms[b].score)b=j;if(b!=i){struct Mv t=ms[i];ms[i]=ms[b];ms[b]=t;}}
static s32 quiet(const struct Pos *p,s32 alpha,s32 beta,u32 ply){
 struct Ctx *x=CTX;if(tick())return 0;
 s32 stand=eval(p)*p->side;if(stand>=beta)return stand;if(stand>alpha)alpha=stand;
 if(ply+1>=MAXPLY)return alpha;
 struct Mv *ms=x->arena+(u64)ply*MAXMV;u32 n=gen(p,ms,1);order(p,ms,n);
 for(u32 i=0;i<n;i++){pick(ms,i,n);struct Pos q=*p;make(&q,&ms[i]);s32 v=-quiet(&q,-beta,-alpha,ply+1);if(x->abort)return 0;if(v>=beta)return v;if(v>alpha)alpha=v;}
 return alpha;
}
static s32 search(const struct Pos *p,s32 depth,s32 alpha,s32 beta,u32 ply){
 struct Ctx *x=CTX;if(tick())return 0;
 int chk=in_check(p,p->side);if(chk)depth++;
 if(depth<=0)return quiet(p,alpha,beta,ply);
 if(ply+1>=MAXPLY)return eval(p)*p->side;
 if(p->half>=100)return 0;
 struct Mv *ms=x->arena+(u64)ply*MAXMV;u32 n=gen(p,ms,0);
 if(!n)return chk?-WIN+(s32)ply:0;
 order(p,ms,n);
 for(u32 i=0;i<n;i++){pick(ms,i,n);struct Pos q=*p;make(&q,&ms[i]);s32 v=-search(&q,depth-1,-beta,-alpha,ply+1);if(x->abort)return 0;if(v>=beta)return v;if(v>alpha)alpha=v;}
 return alpha;
}
static u32 think(void){
 struct Ctx *x=CTX;u32 n=x->nlegal;if(n<2)return 0;
 struct Mv ms[MAXMV];for(u32 i=0;i<n;i++){ms[i]=x->legal[i];ms[i].score=0;}order(&x->pos,ms,n);
 for(u32 i=0;i<n;i++)pick(ms,i,n);
 /* A little noise among equal moves, so games differ. */
 {u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));u32 r=lo^hi;for(u32 i=0;i<n;i++){ms[i].score=(s32)(r%5);r=r*1103515245u+12345u;}}
 x->nodes=0;x->abort=0;x->deadline=CLOCK+THINK_TICKS;
 struct Mv best=ms[0];
 for(s32 depth=1;depth<=40;depth++){
  s32 alpha=-WIN-1;u32 at=0;
  for(u32 j=0;j<n;j++){struct Pos q=x->pos;make(&q,&ms[j]);s32 v=-search(&q,depth-1,-WIN-1,-alpha,1)+(depth==1?ms[j].score:0);
   if(x->abort)break;if(v>alpha){alpha=v;at=j;}}
  if(x->abort&&depth>1)break;
  best=ms[at];for(u32 j=at;j;j--)ms[j]=ms[j-1];ms[0]=best;
  if(x->abort||alpha>WIN-100||alpha<-WIN+100)break;
 }
 for(u32 i=0;i<n;i++)if(x->legal[i].from==best.from&&x->legal[i].to==best.to&&x->legal[i].promo==best.promo)return i;
 return 0;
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
 const volatile u8 *font=(const void *)0xb000;
 for(;*t;t++,x+=(s32)(8*k))for(u32 r=0;r<16;r++){u8 bits=font[(u32)(u8)*t*16+r];if(!bits)continue;
  for(u32 b=0;b<8;b++)if(bits&(128>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)put_px(x+(s32)(b*k+e),y+(s32)(r*k+a),rgb,255);}
}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* ---- Pieces: shapes on a 64x64 grid, measured once per opening at the square's size ----
 * 'R' x0 y0 x1 y1, 'C' cx cy r, 'P' n points, 'D' and 'Q' cut a circle or polygon out; 0 ends. */
static const u8 SHAPE_PAWN[]={'R',17,51,47,57,'P',4,21,51,43,51,36,33,28,33,'R',24,30,40,35,'C',32,22,8,0};
static const u8 SHAPE_KNIGHT[]={'R',15,51,49,57,'P',15,19,51,47,51,47,38,45,25,40,15,33,10,31,4,27,10,20,16,13,27,14,33,19,35,25,30,30,29,24,40,'D',27,18,2,0};
static const u8 SHAPE_BISHOP[]={'R',15,51,49,57,'P',4,21,51,43,51,37,36,27,36,'R',22,32,42,37,'C',32,24,9,'P',3,24,22,40,22,32,9,'C',32,8,3,'Q',4,33,14,36,16,31,27,28,25,0};
static const u8 SHAPE_ROOK[]={'R',15,51,49,57,'P',4,19,51,45,51,42,26,22,26,'R',18,19,46,27,'R',18,10,25,20,'R',28,10,36,20,'R',39,10,46,20,0};
static const u8 SHAPE_QUEEN[]={'R',15,51,49,57,'P',4,20,51,44,51,38,32,26,32,'R',21,31,43,35,'P',11,19,33,14,13,23,25,25,9,30,24,32,7,34,24,39,9,41,25,50,13,45,33,'C',14,12,3,'C',25,8,3,'C',32,6,3,'C',39,8,3,'C',50,12,3,0};
static const u8 SHAPE_KING[]={'R',15,51,49,57,'P',4,20,51,44,51,39,30,25,30,'R',22,27,42,32,'C',32,21,9,'R',30,2,34,15,'R',26,6,38,10,0};
/* A switch and not a table of pointers: the module must load at any address with no relocations. */
static const u8 *shape_of(u32 t){switch(t){case PAWN:return SHAPE_PAWN;case KNIGHT:return SHAPE_KNIGHT;case BISHOP:return SHAPE_BISHOP;case ROOK:return SHAPE_ROOK;case QUEEN:return SHAPE_QUEEN;default:return SHAPE_KING;}}
/* Point in grid units times 256. */
static int in_poly(const u8 *pt,u32 n,s64 x,s64 y){
 int in=0;for(u32 i=0,j=n-1;i<n;j=i++){s64 xi=pt[2*i]*256,yi=pt[2*i+1]*256,xj=pt[2*j]*256,yj=pt[2*j+1]*256;
  if((yi>y)!=(yj>y)&&x<(xj-xi)*(y-yi)/(yj-yi)+xi)in=!in;}
 return in;
}
static int in_shape(const u8 *s,s64 x,s64 y){
 int add=0,cut=0;
 while(*s){u8 k=*s++;
  if(k=='R'){if(x>=s[0]*256&&x<s[2]*256&&y>=s[1]*256&&y<s[3]*256)add=1;s+=4;}
  else if(k=='C'||k=='D'){s64 dx=x-s[0]*256,dy=y-s[1]*256,r=s[2]*256;if(dx*dx+dy*dy<=r*r){if(k=='C')add=1;else cut=1;}s+=3;}
  else{u32 n=s[0];if(in_poly(s+1,n,x,y)){if(k=='P')add=1;else cut=1;}s+=1+2*n;}
 }
 return add&&!cut;
}
static u8 *mask(u32 t,int outline){struct Ctx *x=CTX;return x->masks+(u64)((outline?6:0)+t-1)*x->sq*x->sq;}
static void build_masks(void){
 struct Ctx *x=CTX;u32 S=x->sq;s32 ro=(s32)S/34+1;
 for(u32 t=1;t<=6;t++){
  u8 *cv=mask(t,0),*ol=mask(t,1);
  for(u32 j=0;j<S;j++)for(u32 i=0;i<S;i++){u32 n=0;
   for(u32 a=0;a<4;a++)for(u32 b=0;b<4;b++){s64 ux=(s64)((i*4+b)*2+1)*64*256/(S*8),uy=(s64)((j*4+a)*2+1)*64*256/(S*8);n+=(u32)in_shape(shape_of(t),ux,uy);}
   cv[j*S+i]=(u8)(n*255/16);}
  for(s32 j=0;j<(s32)S;j++)for(s32 i=0;i<(s32)S;i++){u32 m=0;
   for(s32 dy=-ro;dy<=ro;dy++)for(s32 dx=-ro;dx<=ro;dx++){if(dx*dx+dy*dy>ro*ro+ro)continue;s32 yy=j+dy,xx=i+dx;if(yy<0||xx<0||yy>=(s32)S||xx>=(s32)S)continue;u32 v=cv[yy*(s32)S+xx];if(v>m)m=v;}
   ol[j*(s32)S+i]=(u8)m;}
 }
}
static void piece(s32 X,s32 Y,s8 p){
 struct Ctx *x=CTX;u32 S=x->sq,t=(u32)sabs(p);const u8 *cv=mask(t,0),*ol=mask(t,1);int white=p>0;
 u32 edge=white?0x1a2232u:0xdfe6f2u,top=white?0xffffffu:0x4a5368u,bottom=white?0xc9d2e2u:0x101319u,ea=white?255:190;s32 sh=(s32)S/30+1;
 for(u32 j=0;j<S;j++)for(u32 i=0;i<S;i++){u32 a=ol[j*S+i];if(a&&i+(u32)sh<S&&j+(u32)sh<S)put_px(X+(s32)i+sh,Y+(s32)j+sh,0,a*70/255);}
 for(u32 j=0;j<S;j++){u32 col=mix(top,bottom,j*255/S);for(u32 i=0;i<S;i++){u32 a=ol[j*S+i];if(a)put_px(X+(s32)i,Y+(s32)j,edge,a*ea/255);a=cv[j*S+i];if(a)put_px(X+(s32)i,Y+(s32)j,col,a);}}
}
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
 font_text(ox+od+12*S_+S_,oy-6*S_+S_,"Ajedrez",0x05080fu,2*s);
 font_text(ox+od+12*S_,oy-6*S_,"Ajedrez",0xe7f0ffu,2*s);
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
static void paint_square(u32 i){
 struct Ctx *x=CTX;u32 r=i/8,c=i%8,S=x->sq;s32 X=(s32)(x->bx+c*S),Y=(s32)(x->by+r*S),s=S_;u16 L=x->look[i];int dark=(r+c)&1;
 tile_begin((u32)X,(u32)Y,S,S);
 u32 top=dark?0x3d5f93u:0xe8eef8u,bottom=dark?0x2b4672u:0xd3dcebu;
 if(L&LK_LAST){top=mix(top,0x8b5cf6u,110);bottom=mix(bottom,0x8b5cf6u,110);}
 if(L&LK_CHECK){top=mix(top,0xef4444u,150);bottom=mix(bottom,0xb91c1cu,150);}
 rect(X,Y,(s32)S,(s32)S,top,bottom);
 u32 label=dark?0xc2d3ee:0x3d5f93;
 if(c==0){char t[2]={(char)('8'-r),0};font_text(X+2*s,Y+s,t,label,(u32)s);}
 if(r==7){char t[2]={(char)('a'+c),0};font_text(X+(s32)S-10*s,Y+(s32)S-17*s,t,label,(u32)s);}
 s8 p=(s8)((s32)(L&15)-6);if(p)piece(X,Y,p);
 if(L&LK_SEL)rr_ring(X+2*s,Y+2*s,(s32)S-4*s,(s32)S-4*s,6*s,3*s,0x67e8f9u,0x22d3eeu,255);
 if(L&LK_DEST){if(L&LK_TAKE)rr_ring(X+3*s,Y+3*s,(s32)S-6*s,(s32)S-6*s,((s32)S-6*s)/2,3*s,0x67e8f9u,0x22d3eeu,220);
  else{s32 d=(s32)S/4;rr_fill(X+((s32)S-d)/2,Y+((s32)S-d)/2,d,d,d/2,0x67e8f9u,0x22d3eeu,220);}}
 if(L&LK_CUR)rr_ring(X+s,Y+s,(s32)S-2*s,(s32)S-2*s,4*s,2*s,0xffffffu,0xe0e7ffu,235);
 tile_end();
}
static u16 look_of(u32 i){
 struct Ctx *x=CTX;const struct Pos *p=&x->pos;u16 L=(u16)(p->b[i]+6);
 if(i==x->last_from||i==x->last_to)L|=LK_LAST;
 if(p->b[i]==p->side*KING&&in_check(p,p->side))L|=LK_CHECK;
 if(!x->over&&p->side>0){
  if(x->kb&&i==x->cur)L|=LK_CUR;
  if(i==x->sel)L|=LK_SEL;
  if(x->sel!=NONE)for(u32 k=0;k<x->nlegal;k++){const struct Mv *m=&x->legal[k];if(m->from==x->sel&&m->to==i){L|=LK_DEST;if(m->flags&F_CAP)L|=LK_TAKE;}}
 }
 return L;
}
static void paint_changed(void){struct Ctx *x=CTX;for(u32 i=0;i<64;i++){u16 L=look_of(i);if(L!=x->look[i]){x->look[i]=L;paint_square(i);}}}
static u32 put_num(char *o,u32 k,u32 v){char t[8];u32 n=0;do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)o[k++]=t[--n];return k;}
static u32 put_str(char *o,u32 k,const char *t){while(*t)o[k++]=*t++;return k;}
static void paint_status(void){
 struct Ctx *x=CTX;s32 s=S_,X=(s32)x->bx,Y=(s32)x->sy,W=(s32)(8*x->sq),H=STATUS_H*s;
 tile_begin((u32)X,(u32)Y,(u32)W,(u32)H);
 const char *t;u32 col=0xe7f0ffu;int chk=in_check(&x->pos,x->pos.side);
 switch(x->over){
  case WHITE_WON:t="Jaque mate: \xadhas ganado!";col=0x86efacu;break;
  case BLACK_WON:t="Jaque mate: gana el ordenador";col=0xffb48au;break;
  case STALEMATE:t="Tablas: rey ahogado";break;
  case DRAW50:t="Tablas: 50 jugadas sin capturas";break;
  case DRAWREP:t="Tablas: posici\xa2n repetida";break;
  case DRAWMAT:t="Tablas: material insuficiente";break;
  default:t=x->pos.side<0?"Pensando...":chk?"\xadJaque! Tu turno":"Tu turno (blancas)";if(chk&&x->pos.side>0)col=0xfca5a5u;break;
 }
 font_text(X+2*s,Y+10*s,t,col,(u32)s);
 char c[48];u32 k=put_str(c,0,"Jugada ");k=put_num(c,k,x->moves/2+1);if(x->last[0]){k=put_str(c,k,"   ");k=put_str(c,k,x->last);}c[k]=0;
 font_text(X+2*s,Y+34*s,c,0x8ea6ccu,(u32)s);
 s32 nx=new_x(),ny=new_y(),nw=NEW_W*s,nh=NEW_H*s;int hov=x->hover==HOVER_NEW;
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
static u32 pos_hash(const struct Pos *p){const u8 *b=(const u8 *)p;u32 h=2166136261u;for(u32 i=0;i<67;i++){h^=b[i];h*=16777619u;}return h;}
static int no_mating_material(const struct Pos *p){
 u32 minors=0;for(u32 i=0;i<64;i++){s32 t=sabs(p->b[i]);if(t==PAWN||t==ROOK||t==QUEEN)return 0;if(t==KNIGHT||t==BISHOP)minors++;}
 return minors<=1;
}
static void settle(void){
 struct Ctx *x=CTX;struct Pos *p=&x->pos;
 x->nlegal=gen(p,x->legal,0);
 u32 h=pos_hash(p),same=0;for(u32 i=0;i<x->nhist;i++)if(x->hist[i]==h)same++;
 if(x->nhist<HIST_MAX)x->hist[x->nhist++]=h;
 if(!x->nlegal)x->over=in_check(p,p->side)?(p->side>0?BLACK_WON:WHITE_WON):STALEMATE;
 else if(p->half>=100)x->over=DRAW50;
 else if(same>=2)x->over=DRAWREP;
 else if(no_mating_material(p))x->over=DRAWMAT;
}
static void new_game(void){
 struct Ctx *x=CTX;struct Pos *p=&x->pos;
 static const s8 back[8]={ROOK,KNIGHT,BISHOP,QUEEN,KING,BISHOP,KNIGHT,ROOK};
 for(u32 i=0;i<64;i++)p->b[i]=0;
 for(u32 c=0;c<8;c++){p->b[c]=(s8)-back[c];p->b[8+c]=-PAWN;p->b[48+c]=PAWN;p->b[56+c]=back[c];}
 p->side=1;p->castle=15;p->ep=NONE;p->half=0;
 x->over=PLAYING;x->sel=NONE;x->last_from=x->last_to=NONE;x->moves=0;x->nhist=0;x->last[0]=0;x->cur=52;
 settle();
}
static void play_move(const struct Mv *m){
 struct Ctx *x=CTX;int white=x->pos.side>0;
 u32 k=put_str(x->last,0,white?"T\xa3: ":"Ordenador: ");
 x->last[k++]=(char)('a'+m->from%8);x->last[k++]=(char)('8'-m->from/8);x->last[k++]=m->flags&F_CAP?'x':'-';
 x->last[k++]=(char)('a'+m->to%8);x->last[k++]=(char)('8'-m->to/8);
 if(m->promo)x->last[k++]=m->promo==QUEEN?'D':'C';x->last[k]=0;
 make(&x->pos,m);x->moves++;x->last_from=m->from;x->last_to=m->to;x->sel=NONE;
 settle();
 x->think_at=CLOCK+40;
 paint_changed();paint_status();
}
static void choose(u32 i){
 struct Ctx *x=CTX;if(x->over||x->pos.side<0||i>=64)return;
 if(x->sel!=NONE)for(u32 k=0;k<x->nlegal;k++){const struct Mv *m=&x->legal[k];
  if(m->from==x->sel&&m->to==i&&(!m->promo||m->promo==QUEEN)){play_move(m);return;}}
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
  if(now!=serviced){serviced=now;((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
  if(x->pos.side<0&&!x->over&&now>=x->think_at){paint_status();play_move(&x->legal[think()]);x->mx=MOUSE_X;x->my=MOUSE_Y;continue;}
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
/* Opened from the lamas (monitor/lama_link.h): back on Juegos > Ajedrez, with F4. */
static void back_to_lamas(void){
 u64 ui=*(volatile u64 *)0x95f8ull;if(!ui)return;volatile u32 *m=(void *)(ui+3840);if(m[0]!=0x31414d4cu)return;
 m[2]=8;m[8]=1;key_push(0x3e);key_push(0xbe);
}
static int layout(void){
 struct Ctx *x=CTX;u32 s=x->s,fixed=(TITLE_H+STATUS_H+PAD)*s;
 u32 sq=(V->height*86/100>fixed?V->height*86/100-fixed:0)/8;if(sq>96*s)sq=96*s;
 u64 room=BIG_SINK_BYTES-SINK_KEEP;
 for(;sq>=24;sq--){
  u32 pw=8*sq+2*PAD*s,ph=fixed+8*sq,m=MARGIN*s,rw=pw+2*m,rh=ph+2*m;
  u64 region=(u64)rw*rh*4,tile=(u64)sq*sq;if((u64)8*sq*STATUS_H*s>tile)tile=(u64)8*sq*STATUS_H*s;if((u64)(rw>rh?rw:rh)>tile)tile=rw>rh?rw:rh;
  u64 masks=(12ull*sq*sq+63)&~63ull,arena=(u64)MAXPLY*MAXMV*sizeof(struct Mv),at=(region*2+tile*4+63)&~63ull;
  if(rw>V->width||rh>V->height||at+masks+arena>room)continue;
  x->sq=sq;x->pw=pw;x->ph=ph;x->m=m;x->rw=rw;x->rh=rh;
  x->saved=SINK;x->glass=(u32 *)(SINK+region);x->canvas=(u32 *)(SINK+region*2);
  x->masks=SINK+at;x->arena=(struct Mv *)(SINK+at+masks);
  x->bx=m+PAD*s;x->by=m+TITLE_H*s;x->sy=x->by+8*sq+4*s;
  return 1;
 }
 return 0;
}
__attribute__((used,noinline)) static u64 ajedrez_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"ajedrez");int from_lama=word(&arg,"lama");
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Ajedrez: no disponible desde aqui\n");return 1;}
 if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC||V->bpp<16){text("Ajedrez: sin pantalla grafica\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=V->height>=1440?2:1;
 if(!layout()){text("Ajedrez: pantalla demasiado pequena o grande\n");return 1;}
 x->ox=(V->width-x->rw)/2;x->oy=(V->height-x->rh)/2;
 x->hover=NO_HIT;x->px=V->width/2;x->py=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=MOUSE_B;
 for(u32 i=0;i<64;i++)x->look[i]=0xffff;
 *(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 region_copy(0);build_glass();build_masks();if(!slot_get(SLOT_AJEDREZ,&x->pos,KEPT_BYTES))new_game();
 /* Back from its slot: every square is painted again and no search was left half done. */
 else{for(u32 i=0;i<64;i++)x->look[i]=0xffff;x->abort=0;}
 {u32 w=x->rw,*g=x->glass;for(u32 j=0;j<x->rh;j++){const u32 *q=g+(u64)j*w;u32 fy=x->oy+j;for(u32 i=0;i<w;i++)spx(x->ox+i,fy,pack_rgb(q[i]));}}
 paint_changed();paint_status();paint_close();pointer_show();
 __asm__ volatile("sti");u32 out=loop();__asm__ volatile("cli");
 pointer_hide();region_copy(1);*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 /* Put away, it keeps the game; its X ends it. */
 if(x->closing)slot_drop(SLOT_AJEDREZ);else slot_put(SLOT_AJEDREZ,"Ajedrez","ajedrez",&x->pos,KEPT_BYTES);
 if(out>1){key_push((u8)out);key_push((u8)(out|0x80));}
 else if(from_lama)back_to_lamas();
 return 1;
}
__attribute__((naked,section(".text.entry"))) u64 ajedrez_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall ajedrez_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
