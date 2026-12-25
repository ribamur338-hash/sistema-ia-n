/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* TERMICO.MOD: the processor's temperature (user, 2026-12-24: "en herramientas un controlador termico que mida la temperatura de la
 * cpu"). A task reads the processor's own sensor every 2 s and keeps the lowest, the highest and the last ten minutes; it only
 * reads. Intel: the package's sensor (or the core's), below the limit the processor itself tells. AMD Zen: Tctl, through the
 * root complex's index and data registers. The window is Herramientas' glass one; it goes on while it is open.
 * Console: termico. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/termico.h"
__attribute__((used)) const char mod_ayuda[] = "termico [ventana]  La temperatura del procesador: ahora, minima, maxima y los ultimos diez minutos";
typedef int32_t s32;typedef int64_t s64;typedef uint16_t u16;
/* ---- The sensor ---- */
static struct Termico T;static u32 kind,tjmax,pkg;   /* kind: 0 not known, 1 Intel, 2 AMD */
static void cpuid(u32 a,u32 *r){__asm__ volatile("cpuid":"=a"(r[0]),"=b"(r[1]),"=c"(r[2]),"=d"(r[3]):"a"(a),"c"(0));}
static u64 rdmsr(u32 m){u32 lo,hi;__asm__ volatile("rdmsr":"=a"(lo),"=d"(hi):"c"(m));return (u64)hi<<32|lo;}
static u32 pci_in(u32 reg){u32 v;__asm__ volatile("outl %0,%w1"::"a"(0x80000000u|reg),"d"(0xcf8));__asm__ volatile("inl %w1,%0":"=a"(v):"d"(0xcfc));return v;}
static void pci_out(u32 reg,u32 v){__asm__ volatile("outl %0,%w1"::"a"(0x80000000u|reg),"d"(0xcf8));__asm__ volatile("outl %0,%w1"::"a"(v),"d"(0xcfc));}
static u32 smn(u32 a){u64 f;__asm__ volatile("pushfq; popq %0; cli":"=r"(f)::"memory");u32 was=pci_in(0x60);pci_out(0x60,a);u32 v=pci_in(0x64);pci_out(0x60,was);__asm__ volatile("pushq %0; popfq"::"r"(f):"memory","cc");return v;}
static void busca(void){
 u32 r[4],v[4];cpuid(0,v);cpuid(1,r);if(r[2]>>31)return;   /* a virtual machine has no sensor */
 u32 fam=r[0]>>8&15,model=(r[0]>>4&15)|(r[0]>>16&15)<<4;if(fam==15)fam+=r[0]>>20&255;
 if(v[1]==0x756e6547&&fam==6&&v[0]>=6){   /* GenuineIntel */
  cpuid(6,r);if(!(r[0]&1))return;
  /* The ones known to tell their limit in 0x1A2 (Nehalem and later Core; as procesos/cpu.h, and newer ones). */
  static const u8 known[]={0x1A,0x1E,0x25,0x2A,0x2C,0x2D,0x3A,0x3C,0x3D,0x3E,0x3F,0x45,0x46,0x47,0x4E,0x4F,0x55,0x56,0x5E,0x6A,0x7D,0x7E,0x8C,0x8D,0x8E,0x97,0x9A,0x9E,0xA5,0xA6,0xA7,0xB7,0xBA,0xBF};
  for(u32 i=0;i<sizeof(known);i++)if(model==known[i])kind=1;
  if(!kind)return;pkg=r[0]>>6&1;tjmax=(u32)(rdmsr(0x1A2)>>16)&255;if(tjmax<60||tjmax>125){kind=0;return;}T.limite=tjmax;
 }else if(v[1]==0x68747541&&(fam==0x17||fam==0x19||fam==0x1a)&&(pci_in(0)&0xffff)==0x1022)kind=2;   /* AuthenticAMD, Zen */
}
/* The degrees now, 0 if this reading is not good. */
static u32 mide(void){
 if(kind==1){u64 v=rdmsr(pkg?0x1B1:0x19C);if(!pkg&&!(v>>31&1))return 0;u32 d=(u32)(v>>16)&127;return d<tjmax?tjmax-d:0;}
 if(kind==2){u32 v=smn(0x59800);if(v==0xffffffffu||!v)return 0;s32 t=(s32)(v>>21)*125/1000;if((v>>19&1)||(v>>16&3)==3)t-=49;return t>0&&t<130?(u32)t:0;}
 return 0;
}
static void vigila(void *arg){
 (void)arg;
 for(;;){
  u32 t=mide();
  if(t){T.ahora=t;if(!T.minima||t<T.minima)T.minima=t;if(t>T.maxima)T.maxima=t;T.hist[T.n%TERMICO_N]=(u8)t;__asm__ volatile("":::"memory");T.n++;}
  K->dormir(2000);
 }
}
static struct Termico *TT;
static struct Ctx *ctx_mem;
static u8 *sink_mem;
static u32 *screen_mem;
#define CTX ctx_mem
#define SINK sink_mem
#define SINK_BYTES 0x800000u
#define PTR_W 12u
#define PTR_H 18u
#define HOVER_CLOSE 100u
#define HOVER_MIN 101u
#define NO_HIT 255u
struct Ctx {
 u32 s,ox,oy,rw,rh,m,pw,ph;
 u32 *glass,*canvas;
 u32 *dst;u32 tx,ty,tw,th;
 u32 px,py,under_on,buttons;u32 under[PTR_W*PTR_H];
 u32 hover,cur;const char *msg;
};
/* ---- Pixels (as CUATRO.MOD) ---- */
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
static u32 tlen(const char *t){return idioma_ancho16(K,idioma_tr(K,t))/8;}
/* ---- Layout ---- */
#define S_ ((s32)CTX->s)
#define MARGIN 18
#define RADIUS 28
#define PAD 24
#define CLOSE_D 24
#define PAN_W 560
#define PAN_H 330
#define TITLE_H 64
static s32 close_x(void){return (s32)(CTX->m+CTX->pw)-(CLOSE_D+14)*S_;}
static s32 close_y(void){return (s32)CTX->m+16*S_;}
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
/* The whole screen as it was when the window opened: the glass is made from it, and it comes back after a tool. */
static u32 saved_px(u32 i,u32 j){struct Ctx *x=CTX;return screen_mem[(u64)(x->oy+j)*P.width+x->ox+i]&0xffffff;}
static void screen_copy(int restore){
 for(u32 j=0;j<P.height;j++){volatile u32 *fb=P.fb+(u64)j*P.stride;u32 *m=screen_mem+(u64)j*P.width;
  for(u32 i=0;i<P.width;i++){if(restore)fb[i]=m[i];else m[i]=fb[i]&0xffffff;}}
}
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
 /* A thermometer as the title's sign. */
 s32 ox=px+26*S_,oy=py+16*S_;
 rr_fill(ox,oy,10*S_,22*S_,5*S_,0xe7f0ffu,0xe7f0ffu,255);rr_fill(ox-3*S_,oy+15*S_,16*S_,16*S_,8*S_,0xff8a7au,0xe0382eu,255);rr_fill(ox+3*S_,oy+7*S_,4*S_,14*S_,2*S_,0xe0382eu,0xe0382eu,255);
 font_text(ox+27*S_,oy-1*S_,"Temperatura",0x05080fu,2*s);
 font_text(ox+26*S_,oy-2*S_,"Temperatura",0xe7f0ffu,2*s);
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
static u32 dec(char *o,u32 n,u32 v){char r[10];u32 k=0;do r[k++]=(char)('0'+v%10);while(v/=10);while(k)o[n++]=r[--k];o[n]=0;return n;}
static u32 tope(void){return TT->limite?TT->limite:95;}   /* AMD does not tell it: the usual one, only for the colours */
static u32 color(u32 t){u32 l=tope();return t*100>=l*90?0xff5a4au:t*100>=l*75?0xffb43cu:0x4be08au;}
static void dato(s32 x,s32 y,const char *name,u32 v){char b[16];u32 n=dec(b,0,v);b[n++]=' ';b[n++]=(char)0xf8;b[n++]='C';b[n]=0;font_text(x,y,name,0xc8d6eeu,(u32)S_);font_text(x+(s32)(tlen(name)+1)*8*S_,y,b,0xc8d6eeu,(u32)S_);}
static void panel(void){
 struct Ctx *c=CTX;s32 s=S_,X=(s32)c->m+PAD*s,Y=(s32)c->m+TITLE_H*s,W=PAN_W*s,H=PAN_H*s;
 tile_begin((u32)X,(u32)Y,(u32)W,(u32)H);
 if(!TT->n){font_text(X,Y+20*s,TT->lee?"Midiendo...":"No s\202 leer la temperatura de este procesador.",0xffb48au,(u32)s);goto end;}
 {u32 t=TT->ahora,col=color(t),n;char b[16];n=dec(b,0,t);
  font_text(X,Y,b,col,(u32)(5*s));font_text(X+(s32)(n*40+8)*s,Y+6*s,"\370C",col,(u32)(2*s));
  font_text(X+170*s,Y+6*s,t*100>=tope()*90?"Muy caliente":t*100>=tope()*75?"Caliente":"Normal",col,(u32)(2*s));
  dato(X+400*s,Y+2*s,"M\241nima:",TT->minima);dato(X+400*s,Y+24*s,"M\240xima:",TT->maxima);
  if(TT->limite)dato(X+400*s,Y+46*s,"L\241mite:",TT->limite);
  /* The bar, from 20 degrees to the limit. */
  s32 by=Y+88*s,w=W-2*s;u32 f=t<=20?0:t>=tope()?(u32)w:(u32)w*(t-20)/(tope()-20);
  rr_fill(X,by,w,14*s,7*s,0x16223du,0x0e1730u,230);if(f>=(u32)(14*s))rr_fill(X,by,(s32)f,14*s,7*s,mix(col,0xffffffu,60),col,255);
  /* The last ten minutes: 20 to 110 degrees. */
  s32 gy=Y+122*s,gh=180*s;rr_fill(X,gy,w,gh,10*s,0x101b34u,0x0a1226u,220);rr_ring(X,gy,w,gh,10*s,1,0x67e8f9u,0xa78bfau,70);
  for(u32 g=40;g<=100;g+=20){s32 y=gy+gh-(s32)(gh*(g-20)/90);for(s32 i=X+34*s;i<X+w-8*s;i++)put_px(i,y,0xffffffu,26);dec(b,0,g);font_text(X+(g==100?6:14)*s,y-8*s,b,0x8ea6ccu,(u32)s);}
  u32 have=TT->n<TERMICO_N?TT->n:TERMICO_N,end_=TT->n;s32 px=0,py=0,gw=w-46*s;
  for(u32 i=0;i<have;i++){u32 v=TT->hist[(end_-have+i)%TERMICO_N];if(v<20)v=20;if(v>108)v=108;
   s32 x=X+36*s+(s32)((TERMICO_N-have+i)*(u32)gw/TERMICO_N),y=gy+gh-(s32)(gh*(v-20)/90);
   if(i)line(px,py,x,y,s,color(v));px=x;py=y;}
  font_text(X,Y+(PAN_H-20)*s,"En los \243ltimos diez minutos. Esc cierra, F1 vuelve a Inicio.",0x8ea6ccu,(u32)s);}
end:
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
static void show_window(void){
 struct Ctx *x=CTX;u32 w=x->rw,*g=x->glass;
 for(u32 j=0;j<x->rh;j++){const u32 *q=g+(u64)j*w;u32 fy=x->oy+j;for(u32 i=0;i<w;i++)spx(x->ox+i,fy,q[i]);}
 panel();paint_close();
}
static u32 hit(u32 fx,u32 fy){
 struct Ctx *c=CTX;if(fx<c->ox||fy<c->oy)return NO_HIT;s32 x=(s32)(fx-c->ox),y=(s32)(fy-c->oy),d=CLOSE_D*S_;
 if(y<close_y()||y>=close_y()+d)return NO_HIT;
 if(x>=close_x()&&x<close_x()+d)return HOVER_CLOSE;
 if(x>=min_x()&&x<min_x()+d&&ventana_puede())return HOVER_MIN;
 return NO_HIT;
}
static u32 loop(void){
 struct Ctx *x=CTX;u32 seen=TT->n;u64 last=K->ticks();void (*scan)(void)=(void (*)(void))K->find("usb.buscar");
 for(;;){
  int r;while((r=tecla_cruda())>=0){if(r==0x01)return 1;if(r==0x3b)return 0x3b;}
  u32 nx=(u32)raton->x,ny=(u32)raton->y;
  if(nx!=x->px||ny!=x->py){pointer_hide();x->px=nx;x->py=ny;pointer_show();u32 h=hit(nx,ny);if(h!=x->hover){x->hover=h;paint_close();}}
  u32 b=raton->buttons,down=b&~x->buttons&1;x->buttons=b;
  if(down){u32 h=hit(nx,ny);if(h==HOVER_CLOSE)return 1;if(h==HOVER_MIN){pointer_hide();ventana_minimizar();x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;pointer_show();}}
  if(TT->n!=seen){seen=TT->n;panel();}
  if(K->ticks()-last>=1000){last=K->ticks();if(scan)scan();}
  __asm__ volatile("hlt");
 }
}
static void ventana(void){
 struct Ctx *x=CTX;zero(x,sizeof(*x));u32 s=x->s=P.height>=1440?2:1;
 x->pw=(PAN_W+2*PAD)*s;x->ph=(TITLE_H+PAN_H+14)*s;x->m=MARGIN*s;x->rw=x->pw+2*x->m;x->rh=x->ph+2*x->m;
 u64 region=(u64)x->rw*x->rh*4,tile=(u64)PAN_W*PAN_H*s*s*4;
 if(x->rw>P.width||x->rh>P.height||region+tile>SINK_BYTES){text("Temperatura: pantalla demasiado pequena\n");return;}
 x->glass=(u32 *)SINK;x->canvas=(u32 *)(SINK+region);x->ox=(P.width-x->rw)/2;x->oy=(P.height-x->rh)/2;
 x->hover=NO_HIT;x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;
 teclas_vaciar();screen_copy(0);build_glass();show_window();pointer_show();
 u32 out=loop();
 pointer_hide();screen_copy(1);teclas_vaciar();
 if(out==0x3b)K->publish("lamas.f1",1);
}
u64 mod_main(const struct Kapi *k,const char *args){
 K=k;TT=(struct Termico *)k->find("termico");const char *a=args?args:"";
 if(!TT||TT->magic!=TERMICO_MAGIC){
  if(!KAPI_HAS(k,tarea_fin))return 1;
  TT=&T;T.magic=TERMICO_MAGIC;T.version=1;busca();T.lee=kind!=0;
  if(kind&&k->tarea(vigila,0,4)<0)T.lee=0;
  k->publish("termico",(u64)&T);k->keep();
 }
 if(word(&a,"inicio"))return 0;
 if(!word(&a,"ventana")&&!word(&a,"lama")){
  if(TT->lee&&!TT->n)k->dormir(300);
  if(!TT->n){k->print("Temperatura: este procesador no la da\n");return 0;}
  k->print("Procesador: ");k->print_dec(TT->ahora);k->print(" C; minima ");k->print_dec(TT->minima);k->print(", maxima ");k->print_dec(TT->maxima);
  if(TT->limite){k->print(", limite ");k->print_dec(TT->limite);}k->print("\n");return 0;
 }
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=SINK_BYTES/4096,fp=((u64)P.width*P.height*4+4095)/4096;
 ctx_mem=k->alloc(cp);sink_mem=k->alloc(sp);screen_mem=k->alloc(fp);
 if(ctx_mem&&sink_mem&&screen_mem)ventana();else text("Temperatura: sin memoria\n");
 if(ctx_mem)k->free(ctx_mem,cp);if(sink_mem)k->free(sink_mem,sp);if(screen_mem)k->free(screen_mem,fp);return 0;
}
