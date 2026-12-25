/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* HERRAM.MOD: the tools of the lamas in one application (user, 2026-12-08: "excepto consola las demas
 * opciones tiene agruparse en una aplicacion"). Lamas > Herramientas > Herramientas del sistema, or the console
 * word "herram". The same window as CUATRO.MOD (frosted glass over the screen, given back on closing),
 * with one button per tool; each button runs the module that already did it from the lama, with the same
 * arguments. Arrows and Enter, or a click; Esc closes; F1 goes on to Inicio. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
__attribute__((used)) const char mod_ayuda[] = "Ventanas que agrupan opciones de las lamas: herram [lama|sonido|voz|iaestado|wifi|tarjeta|controles|almacen]";
typedef int32_t s32;typedef int64_t s64;typedef uint16_t u16;
/* 2026-12-11 (user: "agrupar las opciones de cada lama"): the same window also gathers the loose options of the
 * other lamas, one group per argument ("herram sonido", "herram wifi"...). Each button calls the module and arguments
 * the lama option called; an argument starting with '!' is a module that only writes on the console, as in lamas.c. */
#define MAX_TOOLS 12u
struct Grupo{const char *key,*title;u32 color,n;const char *name[MAX_TOOLS],*mod[MAX_TOOLS],*arg[MAX_TOOLS];};
static const struct Grupo GRUPOS[]={
 {"lama","Herramientas",0xfbbf24u,12,
  {"Monitor CPU/RAM","Diagn\242stico","Grabar pantalla","Servicio (Lenovo)","Captura de pantalla","Registros","Tareas en marcha","Disco","Copias de seguridad","Prueba de red","Procesos (CPU y RAM)","Temperatura"},
  {"sistema","sistema","grabar","util","util","util","util","util","util","util","procesos","termico"},
  {"monitor","diagnostico","lama","servicio","captura","registros","tareas","disco","copias","red","lama","ventana"}},
 {"sonido","Sonido",0x34d399u,4,{"Volumen alto","Volumen medio","Volumen bajo","Silencio"},{"audio","audio","audio","audio"},
  {"!volumen 100","!volumen 60","!volumen 25","!volumen 0"}},
 {"voz","Voz",0xf472b6u,4,{"Voz de hombre","Voz de mujer","Probar la voz","Callar la voz"},{"voz","voz","voz","voz"},
  {"!hombre","!mujer","!decir Hola, soy la voz de Sistema I A e\303\261e.","!callar"}},
 {"iaestado","Estado de la IA",0xa78bfau,2,{"Lo que sabe la IA","Hardware para la IA"},{"ia","ia"},{"!saber","!hardware"}},
 {"wifi","Wi-Fi",0x38bdf8u,4,{"Wi-Fi","Redes Wi-Fi","Registro Wi-Fi","Olvidar la red Wi-Fi"},{"wifi","wifi","wifi","wifi"},
  {"!","!redes","!registro","!olvidar"}},
 {"tarjeta","Tarjeta y estado",0x60a5fau,3,{"Reiniciar tarjeta","Prueba de la tarjeta","Estado de la red"},{"tarjeta","tarjeta","red"},
  {"!reiniciar","!prueba","!"}},
 {"controles","Controles",0xfb923cu,5,{"Prueba de sonido","Parar el sonido","Parar el v\241deo","Parar la grabaci\242n","Salvapantallas ahora"},
  {"audio","audio","video","grabar","pantalla"},{"!prueba","!parar","!parar","!parar","!ahora"}},
 {"almacen","Almacenamiento",0x2dd4bfu,3,{"Memoria USB","Disco de datos","Copias de seguridad"},{"pen","util","util"},{"!","disco","copias"}}};
static const struct Grupo *G;
#define N_TOOLS (G->n)
#define T_NAME (G->name)
#define T_MOD (G->mod)
#define T_ARG (G->arg)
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
 u32 s,ox,oy,rw,rh,m,pw,ph,bw,bh,gap,bx,by,sy;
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
#define PAD 22
#define TITLE_H 64
#define STATUS_H 44
#define CLOSE_D 24
#define BTN_W 300
#define BTN_H 44
#define GAP 10
#define ROWS ((N_TOOLS+1)/2)
static s32 close_x(void){return (s32)(CTX->m+CTX->pw)-(CLOSE_D+14)*S_;}
static s32 close_y(void){return (s32)CTX->m+16*S_;}
static s32 btn_x(u32 i){return (s32)(CTX->bx+(i%2)*(CTX->bw+CTX->gap));}
static s32 btn_y(u32 i){return (s32)(CTX->by+(i/2)*(CTX->bh+CTX->gap));}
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
 /* A wrench as the title's sign (a handle and a ring with its mouth); the other groups, a round badge. */
 s32 ox=px+20*S_,oy=py+18*S_,od=24*S_;
 if(G==GRUPOS){
  line(ox+6*S_,oy+od-4*S_,ox+od-9*S_,oy+9*S_,3*S_,0xfbbf24u);
  rr_fill(ox+od-15*S_,oy,15*S_,15*S_,7*S_,0xfde68au,0xd97706u,255);
  rr_fill(ox+od-9*S_,oy-2*S_,7*S_,7*S_,3*S_,0x18284au,0x18284au,255);
 }else{rr_fill(ox,oy,od,od,od/2,mix(G->color,0xffffffu,90),mix(G->color,0,70),255);rr_fill(ox+od/3,oy+od/3,od/3,od/3,od/6,0xffffffu,0xffffffu,200);}
 font_text(ox+od+14*S_+S_,oy-4*S_+S_,G->title,0x05080fu,2*s);
 font_text(ox+od+14*S_,oy-4*S_,G->title,0xe7f0ffu,2*s);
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
static void paint_button(u32 i){
 struct Ctx *x=CTX;s32 X=btn_x(i),Y=btn_y(i),w=(s32)x->bw,h=(s32)x->bh,s=S_;
 tile_begin((u32)X,(u32)Y,(u32)w,(u32)h);
 int sel=i==x->cur,hov=i==x->hover;
 if(sel)rr_fill(X,Y,w,h,12*s,0x4f7cffu,0x2746d8u,240);
 else rr_fill(X,Y,w,h,12*s,hov?0x24365cu:0x16223du,hov?0x1a2848u:0x0e1730u,225);
 rr_ring(X,Y,w,h,12*s,1,sel?0xbfd0ffu:0x67e8f9u,sel?0x1e3a8au:0xa78bfau,sel?140:(hov?150:70));
 font_text(X+16*s,Y+(h-16*s)/2,T_NAME[i],0xffffffu,(u32)s);
 tile_end();
}
static void paint_status(void){
 struct Ctx *x=CTX;s32 s=S_,X=(s32)x->bx,Y=(s32)x->sy,W=(s32)(2*x->bw+x->gap),H=STATUS_H*s;
 tile_begin((u32)X,(u32)Y,(u32)W,(u32)H);
 if(x->msg)font_text(X+2*s,Y+14*s,x->msg,0xffb48au,(u32)s);
 else font_text(X+2*s,Y+14*s,"Flechas e Intro o clic. Esc cierra, F1 vuelve a Inicio.",0x8ea6ccu,(u32)s);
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
 for(u32 i=0;i<N_TOOLS;i++)paint_button(i);
 paint_status();paint_close();
}
/* ---- Running a tool ---- */
/* Whether NAME.MOD is in the pack (as LAMAS.MOD asks before calling one). */
static int has_module(const char *word){
 const struct BootInfo *b=K->boot_info();
 if(!b->pack||!b->pack_bytes)return 0;
 const u8 *p=(const u8 *)b->pack;u32 count=*(const u32 *)(p+16);
 char want[13];u32 n=0;
 while(word[n]&&n<8){char c=word[n];want[n++]=c>='a'&&c<='z'?(char)(c-32):c;}
 want[n++]='.';want[n++]='M';want[n++]='O';want[n++]='D';
 for(u32 i=0;i<count;i++){
  const char *name=(const char *)(p+64+i*20);u32 k=0;
  while(k<n&&name[k]==want[k])k++;
  if(k==n&&(n==12||!name[n]))return 1;
 }
 return 0;
}
/* A module that only writes on the console: its text on a clear screen until a key or a click (as lamas.c). */
static void run_text(u32 i){
 K->cls();K->print(idioma_tr_consola(K,T_NAME[i]));K->print("\n\n");
 K->run(T_MOD[i],T_ARG[i]+1);
 K->print("\n");K->print(idioma_tr_consola(K,"Hecho."));K->print("\n\n");K->print(idioma_tr_consola(K,"Pulsa una tecla o haz clic para volver."));K->print("\n");
 while(K->trykey()>=0){}
 teclas_vaciar();
 void (*scan)(void)=(void (*)(void))K->find("usb.buscar");
 u32 b=raton->buttons;u64 last=K->ticks();
 for(;;){
  if(K->trykey()>=0)break;
  int r=tecla_cruda();if(r>=0&&r<0x80)break;
  u32 nb=raton->buttons;if((nb&1)&&!(b&1))break;b=nb;
  if(K->ticks()-last>=1000){last=K->ticks();if(scan)scan();}
  __asm__ volatile("hlt");
 }
 while(raton->buttons&1)__asm__ volatile("hlt");   /* the click that closed the text does not press a button */
}
/* 0 = stay; 0x3b = a page of the tool was closed with F1: on to Inicio. */
static u32 run_tool(u32 i){
 struct Ctx *x=CTX;
 if(!has_module(T_MOD[i])){x->msg="M\242dulo pendiente: no est\240 en este sistema.";paint_status();return 0;}
 pointer_hide();
 K->publish("lamas.f1",0);
 if(T_ARG[i][0]=='!')run_text(i);else K->run(T_MOD[i],T_ARG[i]);
 teclas_vaciar();
 if(K->find("lamas.f1"))return 0x3b;   /* the flag stays for the lamas */
 x->msg=0;
 screen_copy(1);
 x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;x->under_on=0;
 show_window();pointer_show();
 return 0;
}
static void select_btn(u32 i){struct Ctx *x=CTX;if(i>=N_TOOLS||i==x->cur)return;u32 was=x->cur;x->cur=i;paint_button(was);paint_button(i);}
/* ---- Input ---- */
static u32 keys(void){
 struct Ctx *x=CTX;int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;
  if(k>=0x80)continue;
  if(k==0x01)return 1;
  if(k==0x3b)return k;
  switch(k){
   case 0x48:if(x->cur>=2)select_btn(x->cur-2);break;
   case 0x50:if(x->cur+2<N_TOOLS)select_btn(x->cur+2);break;
   case 0x4b:if(x->cur%2)select_btn(x->cur-1);break;
   case 0x4d:if(!(x->cur%2)&&x->cur+1<N_TOOLS)select_btn(x->cur+1);break;
   case 0x1c:case 0x39:{u32 o=run_tool(x->cur);if(o)return o;break;}
   default:break;
  }
 }
 return 0;
}
static u32 hit(u32 fx,u32 fy){
 struct Ctx *c=CTX;if(fx<c->ox||fy<c->oy)return NO_HIT;s32 x=(s32)(fx-c->ox),y=(s32)(fy-c->oy),d=CLOSE_D*S_;
 if(x>=close_x()&&x<close_x()+d&&y>=close_y()&&y<close_y()+d)return HOVER_CLOSE;
 if(x>=min_x()&&x<min_x()+d&&y>=close_y()&&y<close_y()+d&&ventana_puede())return HOVER_MIN;
 for(u32 i=0;i<N_TOOLS;i++)if(x>=btn_x(i)&&x<btn_x(i)+(s32)c->bw&&y>=btn_y(i)&&y<btn_y(i)+(s32)c->bh)return i;
 return NO_HIT;
}
static u32 mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){
  pointer_hide();x->px=nx;x->py=ny;pointer_show();
  u32 h=hit(x->px,x->py);
  if(h!=x->hover){u32 was=x->hover;x->hover=h;
   if(was==HOVER_CLOSE||h==HOVER_CLOSE||was==HOVER_MIN||h==HOVER_MIN)paint_close();
   if(was<N_TOOLS)paint_button(was);if(h<N_TOOLS)paint_button(h);}
 }
 u32 b=raton->buttons,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 h=hit(x->px,x->py);
 if(h==HOVER_CLOSE)return 1;
 if(h==HOVER_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h<N_TOOLS){select_btn(h);return run_tool(h);}
 return 0;
}
static u32 loop(void){
 for(;;){
  u32 k=keys();if(k)return k;
  k=mouse();if(k)return k;
  __asm__ volatile("hlt");
 }
}
static int layout(void){
 struct Ctx *x=CTX;u32 s=x->s;
 x->bw=BTN_W*s;x->bh=BTN_H*s;x->gap=GAP*s;
 u32 pw=2*x->bw+x->gap+2*PAD*s,ph=TITLE_H*s+ROWS*(x->bh+x->gap)+STATUS_H*s+PAD*s,m=MARGIN*s,rw=pw+2*m,rh=ph+2*m;
 u64 region=(u64)rw*rh*4,tile=(u64)(2*x->bw+x->gap)*STATUS_H*s;if((u64)(rw>rh?rw:rh)>tile)tile=rw>rh?rw:rh;
 if(rw>P.width||rh>P.height||region+tile*4>SINK_BYTES)return 0;
 x->pw=pw;x->ph=ph;x->m=m;x->rw=rw;x->rh=rh;
 x->glass=(u32 *)SINK;x->canvas=(u32 *)(SINK+region);
 x->bx=m+PAD*s;x->by=m+TITLE_H*s;x->sy=x->by+ROWS*(x->bh+x->gap);
 return 1;
}
static void herramientas(void){
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=P.height>=1440?2:1;
 if(!layout()){text("Ventana: pantalla demasiado pequena\n");return;}
 x->ox=(P.width-x->rw)/2;x->oy=(P.height-x->rh)/2;
 x->hover=NO_HIT;x->cur=0;x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;
 teclas_vaciar();
 screen_copy(0);build_glass();
 show_window();pointer_show();
 u32 out=loop();
 pointer_hide();screen_copy(1);teclas_vaciar();
 /* F1 goes on to Inicio, as in the other pages of the lamas. */
 if(out==0x3b)K->publish("lamas.f1",1);
}
/* The lamas call it ("herram lama", "herram sonido"...); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){
 G=GRUPOS;
 if(args)for(u32 i=0;i<sizeof(GRUPOS)/sizeof(GRUPOS[0]);i++)if(same(GRUPOS[i].key,args)){G=&GRUPOS[i];break;}
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=SINK_BYTES/4096,fp=((u64)P.width*P.height*4+4095)/4096;
 ctx_mem=k->alloc(cp);sink_mem=k->alloc(sp);screen_mem=k->alloc(fp);
 if(!ctx_mem||!sink_mem||!screen_mem){text("Herramientas: sin memoria\n");
  if(ctx_mem)k->free(ctx_mem,cp);if(sink_mem)k->free(sink_mem,sp);if(screen_mem)k->free(screen_mem,fp);return 1;}
 herramientas();
 k->free(ctx_mem,cp);k->free(sink_mem,sp);k->free(screen_mem,fp);return 0;
}
