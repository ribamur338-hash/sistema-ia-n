/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* PUERTOS.MOD: who tries to come in (user, 2026-11-28: "un modulo que escuche los puertos y liste las ip que
 * quieren usar esos puertos"). RED.MOD (version 3) notes, from the moment the network starts, every TCP
 * connection attempt (SYN), every UDP datagram that is not an answer to our DNS and every ping that reaches
 * this PC: address, protocol, port, how many times and when. This window shows it, newest first, and
 * refreshes each second. Behind the home router only what the router lets through arrives (the local
 * network, or ports opened on it). Console: puertos; lamas: Red > Puertos (quien llama). */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/red.h"
__attribute__((used)) const char mod_ayuda[] = "puertos  Quien intenta entrar: IP, protocolo y puerto (lamas: Red > Puertos)";
typedef int32_t s32;typedef int64_t s64;typedef uint16_t u16;
#define PTR_W 12u
#define PTR_H 18u
#define PANEL 0x0e1729u
static struct Red *RR;
static u32 S,ox,oy,rw,rh,top,rows,count;static u32 *saved,*cv;
static u32 *dst_,tx_,ty_,tw_,th_;
static u32 px_,py_,under_on,buttons,hover;static u32 under[PTR_W*PTR_H];
static struct RedVisto list[RED_VISTOS];
enum {H_NONE,H_CLOSE,H_CLEAR,H_MIN=9};
/* ---- Text ---- */
static void put_s(char *o,u32 *k,u32 max,const char *t){t=idioma_tr(K,t);while(*t&&*k<max-1){if(*t>=1&&*t<=8&&*k+2>=max)break;o[(*k)++]=*t++;}o[*k]=0;}   /* each piece translated (include/idioma.h) */
static void put_u(char *o,u32 *k,u32 max,u64 v){char d[24];u32 n=0;do d[n++]=(char)('0'+v%10);while(v/=10);while(n&&*k<max-1)o[(*k)++]=d[--n];o[*k]=0;}
static void put_ip(char *o,u32 *k,u32 max,u32 ip){for(int i=3;i>=0;i--){put_u(o,k,max,(ip>>(i*8))&255);if(i)put_s(o,k,max,".");}}
static void pad(char *o,u32 *k,u32 max,u32 to){while(*k<to&&*k<max-1)o[(*k)++]=' ';o[*k]=0;}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* A drawn text's width in 8-pixel cells, translated (include/idioma.h). */
static u32 tlen(const char *t){return idioma_ancho16(K,idioma_tr(K,t))/8;}
static void put_ago(char *o,u32 *k,u32 max,u64 ms){
 u64 s=ms/1000;put_s(o,k,max,"hace ");
 if(s<60){put_u(o,k,max,s);put_s(o,k,max," s");}else if(s<3600){put_u(o,k,max,s/60);put_s(o,k,max," min");}
 else if(s<86400){put_u(o,k,max,s/3600);put_s(o,k,max," h");}else{put_u(o,k,max,s/86400);put_s(o,k,max," d");}
}
static const char *service(u32 proto,u32 port){
 if(proto==1)return "ping";
 static const struct {u16 p;const char *n;} N[]={{20,"ftp-datos"},{21,"ftp"},{22,"ssh"},{23,"telnet"},{25,"smtp"},{53,"dns"},{67,"dhcp"},{68,"dhcp"},{69,"tftp"},
  {80,"http"},{110,"pop3"},{123,"hora (ntp)"},{135,"rpc windows"},{137,"netbios"},{138,"netbios"},{139,"netbios"},{143,"imap"},{161,"snmp"},{389,"ldap"},
  {443,"https"},{445,"smb (windows)"},{465,"smtps"},{500,"vpn (ike)"},{587,"smtp"},{993,"imaps"},{995,"pop3s"},{1194,"openvpn"},{1433,"sql server"},
  {1723,"vpn (pptp)"},{1900,"upnp"},{3306,"mysql"},{3389,"escritorio rem."},{5060,"voip (sip)"},{5353,"mdns"},{5432,"postgresql"},{5900,"vnc"},
  {6881,"bittorrent"},{7547,"router (tr-069)"},{8080,"http"},{8443,"https"},{8765,"servicio"},{8888,"http"}};
 for(u32 i=0;i<sizeof N/sizeof N[0];i++)if(N[i].p==port)return N[i].n;
 return "";
}
/* ---- Pixels ---- */
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
static u32 isqrt(u64 v){u64 r=0,bit=1ull<<40;while(bit>v)bit>>=2;while(bit){if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}return (u32)r;}
static void clip(u32 x,u32 y,u32 w,u32 h){dst_=cv;tx_=x;ty_=y;tw_=w;th_=h;}
static void put_px(s32 x,s32 y,u32 rgb,u32 a){
 if(x<(s32)tx_||y<(s32)ty_||x>=(s32)(tx_+tw_)||y>=(s32)(ty_+th_)||!a)return;
 u32 *d=dst_+(u64)(u32)y*rw+(u32)x;*d=a>=255?rgb:mix(*d,rgb,a);
}
static s32 rr_dist(s32 px,s32 py,s32 x,s32 y,s32 w,s32 h,s32 r){
 s32 cx=x*16+w*8,cy=y*16+h*8,dx=px*16+8-cx,dy=py*16+8-cy;if(dx<0)dx=-dx;if(dy<0)dy=-dy;
 dx-=w*8-r*16;dy-=h*8-r*16;
 if(dx>0&&dy>0)return (s32)isqrt((u64)((s64)dx*dx+(s64)dy*dy))-r*16;
 return (dx>dy?dx:dy)-r*16;
}
static void rr_fill(s32 x,s32 y,s32 w,s32 h,s32 r,u32 c0,u32 c1,u32 alpha){
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8)continue;u32 a=d<=-8?alpha:alpha*(u32)(8-d)/16;put_px(i,j,col,a);}}
}
static void rr_ring(s32 x,s32 y,s32 w,s32 h,s32 r,s32 thick,u32 c0,u32 c1,u32 alpha){
 s32 inner=thick*16;
 for(s32 j=y;j<y+h;j++){u32 col=mix(c0,c1,(u32)((j-y)*255/(h>1?h-1:1)));
  for(s32 i=x;i<x+w;i++){if(j>=y+r+thick&&j<y+h-r-thick&&i>=x+thick+1&&i<x+w-thick-1)continue;s32 d=rr_dist(i,j,x,y,w,h,r);if(d>=8||d<=-inner-8)continue;
   u32 a=alpha;if(d>-8)a=a*(u32)(8-d)/16;else if(d<-inner+8)a=a*(u32)(d+inner+8)/16;put_px(i,j,col,a);}}
}
static void fill(s32 x,s32 y,s32 w,s32 h,u32 c){for(s32 j=0;j<h;j++)for(s32 i=0;i<w;i++)put_px(x+i,y+j,c,255);}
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
/* ---- Pointer and screen ---- */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){if(!under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))px_set(px_+i,py_+j,under[j*PTR_W+i]);under_on=0;}
static void pointer_show(void){if(under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){under[j*PTR_W+i]=px_get(px_+i,py_+j);px_set(px_+i,py_+j,k==1?0:0xffffff);}}under_on=1;}
static void blit(u32 x,u32 y,u32 w,u32 h){
 pointer_hide();
 for(u32 j=y;j<y+h&&j<rh;j++){volatile u32 *d=P.fb+(u64)(oy+j)*P.stride+ox;const u32 *q=cv+(u64)j*rw;for(u32 i=x;i<x+w&&i<rw;i++)d[i]=q[i];}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
/* ---- Layout ---- */
static u32 row_h(void){return 20*S;}
static u32 list_y(void){return 104*S;}
static u32 foot_y(void){return rh-52*S;}
static u32 close_x(void){return rw-38*S;}
static u32 clear_x(void){return rw-24*S-150*S;}
/* ---- The list ---- */
static void snapshot(void){
 count=0;
 for(u32 i=0;i<RED_VISTOS;i++){struct RedVisto v=RR->vistos[i];if(!v.ip)continue;
  u32 j=count++;while(j&&list[j-1].last<v.last){list[j]=list[j-1];j--;}list[j]=v;}
 if(top+rows>count)top=count>rows?count-rows:0;
}
static void paint_summary(void){
 clip(0,0,rw,rh);u32 y=56*S;fill(24*(s32)S,(s32)y,(s32)(rw-48*S),20*(s32)S,PANEL);
 char t[160];u32 k=0;u64 now=K->ticks();
 put_s(t,&k,sizeof t,"Escuchando todos los puertos desde ");put_ago(t,&k,sizeof t,now-RR->vistos_desde);
 put_s(t,&k,sizeof t,":  ");put_u(t,&k,sizeof t,RR->vistos_total);put_s(t,&k,sizeof t," intentos de ");put_u(t,&k,sizeof t,count);put_s(t,&k,sizeof t," origenes/puertos");
 font_text(24*(s32)S,(s32)y,t,0xb9deef,S);
 blit(24*S,y,rw-48*S,20*S);
}
static void paint_rows(void){
 clip(0,0,rw,rh);u32 y0=list_y(),h=rows*row_h();fill(24*(s32)S,(s32)y0,(s32)(rw-48*S),(s32)h,PANEL);
 u64 now=K->ticks();
 if(!count)font_text(24*(s32)S,(s32)y0+4*(s32)S,"Nadie ha intentado entrar todavia.",0x6b7a94,S);
 for(u32 r=0;r<rows&&top+r<count;r++){struct RedVisto *v=&list[top+r];char t[160];u32 k=0;
  put_ip(t,&k,sizeof t,v->ip);pad(t,&k,sizeof t,17);
  put_s(t,&k,sizeof t,v->proto==6?"TCP":v->proto==17?"UDP":"ICMP");pad(t,&k,sizeof t,24);
  if(v->proto!=1)put_u(t,&k,sizeof t,v->port);else put_s(t,&k,sizeof t,"-");pad(t,&k,sizeof t,32);
  put_s(t,&k,sizeof t,service(v->proto,v->port));pad(t,&k,sizeof t,49);
  put_u(t,&k,sizeof t,v->count);pad(t,&k,sizeof t,58);
  put_ago(t,&k,sizeof t,now-v->last);
  u32 c=now-v->last<10000?0xfde68a:0xe7f0ff;
  font_text(24*(s32)S,(s32)(y0+r*row_h())+2*(s32)S,t,c,S);}
 blit(24*S,y0,rw-48*S,h);
}
static void paint_foot(void){
 clip(0,0,rw,rh);u32 y=foot_y();fill(24*(s32)S,(s32)y,(s32)(rw-48*S),34*(s32)S,PANEL);
 char t[120];u32 k=0;
 if(count>rows){put_s(t,&k,sizeof t,"Filas ");put_u(t,&k,sizeof t,top+1);put_s(t,&k,sizeof t,"-");put_u(t,&k,sizeof t,top+rows<count?top+rows:count);put_s(t,&k,sizeof t," de ");put_u(t,&k,sizeof t,count);put_s(t,&k,sizeof t," (flechas, Re Pag, Av Pag)   ");}
 put_s(t,&k,sizeof t,"B borra la lista. Esc cierra.");
 font_text(24*(s32)S,(s32)y+9*(s32)S,t,0x8ea6cc,S);
 s32 bx=(s32)clear_x(),bw=150*(s32)S,bh=34*(s32)S;
 rr_fill(bx,(s32)y,bw,bh,bh/2,hover==H_CLEAR?0x6f95ff:0x4f7cff,hover==H_CLEAR?0x3b5ae8:0x2746d8,235);
 const char *b="Borrar lista";font_text(bx+(bw-(s32)tlen(b)*8*(s32)S)/2,(s32)y+9*(s32)S,b,0xffffff,S);
 blit(24*S,y,rw-48*S,34*S);
}
/* 2026-12-18: "-", to minimise (include/minimo.h). */
static u32 min_x(void){return close_x()-30*S;}
static void paint_min(void){
 if(!ventana_puede())return;
 clip(0,0,rw,rh);s32 x=(s32)min_x(),y=16*(s32)S,d=24*(s32)S;int on=hover==H_MIN;u32 col=on?0xffffff:0xc8d6ee;
 fill(x,y,d,d,PANEL);rr_fill(x,y,d,d,d/2,0xffffff,0xffffff,on?90:20);fill(x+d*3/10,y+d/2-(s32)S,d-2*(d*3/10),2*(s32)S,col);
 blit((u32)x,(u32)y,(u32)d,(u32)d);
}
static void paint_close(void){
 clip(0,0,rw,rh);s32 x=(s32)close_x(),y=16*(s32)S,d=24*(s32)S;fill(x,y,d,d,PANEL);
 int on=hover==H_CLOSE;if(on)rr_fill(x,y,d,d,d/2,0xf0524b,0xc42b1c,255);else rr_fill(x,y,d,d,d/2,0xffffff,0xffffff,20);
 s32 a=d*3/10,b=d-a;u32 col=on?0xffffff:0xc8d6ee;line(x+a,y+a,x+b-1,y+b-1,(s32)S,col);line(x+b-1,y+a,x+a,y+b-1,(s32)S,col);
 blit((u32)x,(u32)y,(u32)d,(u32)d);
 paint_min();
}
static void paint_all(void){
 for(u32 j=0;j<rh;j++)for(u32 i=0;i<rw;i++)cv[(u64)j*rw+i]=mix(saved[(u64)j*rw+i],0,150);
 clip(0,0,rw,rh);
 rr_fill(0,0,(s32)rw,(s32)rh,20*(s32)S,PANEL,PANEL,250);
 rr_ring(0,0,(s32)rw,(s32)rh,20*(s32)S,(s32)S,0x67e8f9,0xa78bfa,210);
 font_text(24*(s32)S,16*(s32)S,"Puertos: qui\x82n intenta entrar",0xe7f0ff,2*S);
 font_text(24*(s32)S,(s32)list_y()-22*(s32)S,"Direcci\xa2n IP      Proto  Puerto  Servicio         Veces    Ultima vez",0x8ea6cc,S);
 blit(0,0,rw,rh);
 paint_close();paint_summary();paint_rows();paint_foot();
}
/* ---- Input ---- */
static u32 hit(u32 fx,u32 fy){
 if(fx<ox||fy<oy)return H_NONE;u32 x=fx-ox,y=fy-oy,d=24*S;
 if(x>=close_x()&&x<close_x()+d&&y>=16*S&&y<16*S+d)return H_CLOSE;
 if(x>=min_x()&&x<min_x()+d&&y>=16*S&&y<16*S+d&&ventana_puede())return H_MIN;
 if(x>=clear_x()&&x<clear_x()+150*S&&y>=foot_y()&&y<foot_y()+34*S)return H_CLEAR;
 return H_NONE;
}
static void clear(void){
 u64 f;__asm__ volatile("pushfq;popq %0;cli":"=r"(f)::"memory");
 for(u32 i=0;i<RED_VISTOS;i++)RR->vistos[i].ip=0;RR->vistos_total=0;RR->vistos_desde=K->ticks();
 __asm__ volatile("pushq %0;popfq"::"r"(f):"memory","cc");
 top=0;snapshot();paint_summary();paint_rows();paint_foot();
}
static void scroll(s32 d){s32 t=(s32)top+d,max=count>rows?(s32)(count-rows):0;if(t<0)t=0;if(t>max)t=max;if((u32)t!=top){top=(u32)t;paint_rows();paint_foot();}}
static u32 keys(void){
 int r;
 while((r=tecla_cruda())>=0){u8 k=(u8)r;if(k>=0x80||k==0xe0)continue;
  if(k==0x01)return 1;
  if(k==0x3b){K->publish("lamas.f1",1);return 1;}
  if(k==0x30)clear();
  else if(k==0x48)scroll(-1);else if(k==0x50)scroll(1);
  else if(k==0x49)scroll(-(s32)rows);else if(k==0x51)scroll((s32)rows);}
 return 0;
}
static int mouse(void){
 u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=px_||ny!=py_){pointer_hide();px_=nx;py_=ny;pointer_show();
  u32 h=hit(px_,py_);if(h!=hover){u32 was=hover;hover=h;if(was==H_CLOSE||h==H_CLOSE||was==H_MIN||h==H_MIN)paint_close();if(was==H_CLEAR||h==H_CLEAR)paint_foot();}}
 u32 b=raton->buttons,pressed=b&~buttons&1;buttons=b;if(!pressed)return 0;
 u32 h=hit(px_,py_);if(h==H_CLOSE)return 1;if(h==H_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}if(h==H_CLEAR)clear();
 return 0;
}
u64 mod_main(const struct Kapi *k,const char *args){
 (void)args;
 if(!ventana_abrir(k))return 1;
 RR=(struct Red *)k->find("red");
 if(!RR){k->run("red","");RR=(struct Red *)k->find("red");}
 if(!RR||RR->magic!=RED_MAGIC||RR->version<3||!RR->vistos){k->print("PUERTOS necesita RED.MOD version 3.\n");return 1;}
 S=P.height>=1440?2:1;
 rw=P.width*80/100;if(rw>1100*S)rw=1100*S;if(rw<600*S)rw=P.width;rh=P.height*85/100;ox=(P.width-rw)/2;oy=(P.height-rh)/2;
 rows=(foot_y()-8*S-list_y())/row_h();
 u64 rp=((u64)rw*rh*4+4095)/4096;
 saved=k->alloc(rp);cv=k->alloc(rp);
 if(!saved||!cv){k->print("PUERTOS: sin memoria\n");if(saved)k->free(saved,rp);if(cv)k->free(cv,rp);return 1;}
 for(u32 j=0;j<rh;j++)for(u32 i=0;i<rw;i++)saved[(u64)j*rw+i]=P.fb[(u64)(oy+j)*P.stride+ox+i]&0xffffff;
 top=0;hover=H_NONE;px_=(u32)raton->x;py_=(u32)raton->y;buttons=raton->buttons;under_on=0;
 teclas_vaciar();snapshot();paint_all();pointer_show();
 u64 last=k->ticks();u64 seen=RR->vistos_total;
 for(;;){
  if(keys())break;
  if(mouse())break;
  if(k->ticks()-last>=1000){last=k->ticks();u32 was=count;snapshot();paint_summary();paint_rows();if(count!=was||RR->vistos_total!=seen)paint_foot();seen=RR->vistos_total;}
  __asm__ volatile("hlt");
 }
 pointer_hide();
 for(u32 j=0;j<rh;j++){volatile u32 *d=P.fb+(u64)(oy+j)*P.stride+ox;for(u32 i=0;i<rw;i++)d[i]=saved[(u64)j*rw+i];}
 teclas_vaciar();
 k->free(saved,rp);k->free(cv,rp);
 return 0;
}
