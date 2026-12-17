/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* TRAZA.MOD: trace router with a map (user, 2026-11-09: "trace router grafico y de texto: a un lado la lista
 * en texto y al otro un mapa con el recorrido"; 2026-11-28: "haz un trace router con mapa geografico").
 * ICMP echo with TTL 1, 2, 3... through RED.MOD (version 2: enviar_ip and the icmp receiver); each router
 * that drops it answers "time exceeded" and is one hop. Then ip-api.com (HTTP, no key; the user agreed)
 * places the public addresses and this PC's own public one; the private ones (the router at home...) go
 * where this PC is. The land comes from mapa.h (Natural Earth, public domain). The map zooms to the route;
 * F5 shows the whole world. Console: traza [DESTINO]; lamas: Red > Traza de red. Nothing in the kernel. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/red.h"
#include "mapa.h"
__attribute__((used)) const char mod_ayuda[] = "traza [DESTINO]  Traza de red con mapa (lamas: Red > Traza de red)";
typedef int32_t s32;typedef int64_t s64;typedef uint16_t u16;
#define PTR_W 12u
#define PTR_H 18u
#define MAXHOPS 30u
#define OUR_ID 0x5341u
#define PANEL 0x0e1729u
#define HTTP_BYTES 0x10000u

struct Hop {u32 ip,ms,has;s32 lat,lon;char place[48];};
static struct Red *RR;
static u32 W_,H_,S,ox,oy,rw,rh,lx,ly,lw,mx,my,mw,mh;
static u32 *saved,*cv,*mapbuf;static char *httpbuf;
static u32 *dst_;static u32 tx_,ty_,tw_,th_;
static u32 px_,py_,under_on,buttons,hover;u32 under[PTR_W*PTR_H];
static char target[64];static u32 tlen;
static struct Hop hops[MAXHOPS+1];static u32 nhops;     /* hops[0] = this PC */
static u32 dst_ip,state,ttl,probe,world;static u64 sent_at;
static s32 vcx,vcy,vslon;                              /* the view: centre and width in millidegrees */
static char status[120];
enum {T_IDLE,T_PROBE,T_GEO,T_DONE};
enum {H_NONE=255,H_CLOSE=1,H_GO=2,H_INPUT=3,H_WORLD=4};
/* ---- ICMP, from the clock interrupt ---- */
static volatile u32 got_ip[128],got_kind[128];static volatile u64 got_ms[128];
static u32 be16(const u8 *p){return (u32)p[0]<<8|p[1];}
static void icmp_in(u32 src,const u8 *d,u32 n){
 u32 seq,kind;
 if(d[0]==0){if(be16(d+4)!=OUR_ID)return;seq=be16(d+6);kind=2;}
 else if(d[0]==11||d[0]==3){if(n<8+20+8)return;const u8 *ip=d+8;u32 ihl=(u32)(ip[0]&15)*4;if(ihl<20||ip[9]!=1||n<8+ihl+8)return;
  const u8 *e=ip+ihl;if(e[0]!=8||be16(e+4)!=OUR_ID)return;seq=be16(e+6);kind=d[0]==11?1:3;}
 else return;
 if(seq>=128||got_kind[seq])return;got_ip[seq]=src;got_ms[seq]=K->ticks();got_kind[seq]=kind;
}
static int send_probe(u32 seq,u32 t){
 u8 p[32];for(u32 i=0;i<32;i++)p[i]=(u8)("Sistema IA traza de red........."[i]);
 p[0]=8;p[1]=0;p[2]=p[3]=0;p[4]=(u8)(OUR_ID>>8);p[5]=(u8)OUR_ID;p[6]=(u8)(seq>>8);p[7]=(u8)seq;
 u64 s=0;for(u32 i=0;i<32;i+=2)s+=(u32)p[i]<<8|p[i+1];while(s>>16)s=(s&0xffff)+(s>>16);s=~s&0xffff;p[2]=(u8)(s>>8);p[3]=(u8)s;
 got_kind[seq]=0;
 return RR->enviar_ip(dst_ip,1,t,p,32);
}
/* ---- Text ---- */
static void put_s(char *o,u32 *k,u32 max,const char *t){t=idioma_tr(K,t);while(*t&&*k<max-1){if(*t>=1&&*t<=8&&*k+2>=max)break;o[(*k)++]=*t++;}o[*k]=0;}   /* each piece translated (include/idioma.h) */
static void put_u(char *o,u32 *k,u32 max,u64 v){char d[24];u32 n=0;do d[n++]=(char)('0'+v%10);while(v/=10);while(n&&*k<max-1)o[(*k)++]=d[--n];o[*k]=0;}
static void put_ip(char *o,u32 *k,u32 max,u32 ip){for(int i=3;i>=0;i--){put_u(o,k,max,(ip>>(i*8))&255);if(i)put_s(o,k,max,".");}}
static void set_status(const char *a,const char *b){u32 k=0;put_s(status,&k,sizeof status,a);if(b)put_s(status,&k,sizeof status,b);}
/* UTF-8 from ip-api to the screen font (code page 437). */
static u8 cp437(u32 u){
 static const u16 from[]={0xe1,0xe9,0xed,0xf3,0xfa,0xf1,0xd1,0xfc,0xdc,0xc9,0xe7,0xc7,0xe0,0xe8,0xf2,0xf9,0xe2,0xea,0xee,0xf4,0xfb,0xe4,0xeb,0xef,0xf6,0xc4,0xd6,0xc5,0xe5,0xc1,0xcd,0xd3,0xda};
 static const u8 to[]={0xa0,0x82,0xa1,0xa2,0xa3,0xa4,0xa5,0x81,0x9a,0x90,0x87,0x80,0x85,0x8a,0x95,0x97,0x83,0x88,0x8c,0x93,0x96,0x84,0x89,0x8b,0x94,0x8e,0x99,0x8f,0x86,'A','I','O','U'};
 for(u32 i=0;i<sizeof from/sizeof from[0];i++)if(from[i]==u)return to[i];
 return u<128?(u8)u:'?';
}
/* ---- Pixels ---- */
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
static u32 isqrt(u64 v){u64 r=0,bit=1ull<<40;while(bit>v)bit>>=2;while(bit){if(v>=r+bit){v-=r+bit;r=(r>>1)+bit;}else r>>=1;bit>>=2;}return (u32)r;}
/* Drawing goes to a buffer (the window's canvas, rw wide, or the map's, mw wide) in its own coordinates,
 * clipped to the rectangle x,y,w,h. */
static u32 sd_;
static void target_set(u32 *d,u32 x,u32 y,u32 w,u32 h){dst_=d;tx_=x;ty_=y;tw_=w;th_=h;sd_=d==mapbuf?mw:rw;}
static void put_px(s32 x,s32 y,u32 rgb,u32 a){
 if(x<(s32)tx_||y<(s32)ty_||x>=(s32)(tx_+tw_)||y>=(s32)(ty_+th_)||!a)return;
 u32 *d=dst_+(u64)(u32)y*sd_+(u32)x;*d=a>=255?rgb:mix(*d,rgb,a);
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
static void fill(s32 x,s32 y,s32 w,s32 h,u32 c){for(s32 j=0;j<h;j++)for(s32 i=0;i<w;i++)put_px(x+i,y+j,c,255);}
static void line(s32 x0,s32 y0,s32 x1,s32 y1,s32 rad,u32 rgb,u32 alpha){
 s32 lo_x=(x0<x1?x0:x1)-rad-1,hi_x=(x0>x1?x0:x1)+rad+1,lo_y=(y0<y1?y0:y1)-rad-1,hi_y=(y0>y1?y0:y1)+rad+1;
 s64 ax=x0*16,ay=y0*16,dx=(x1-x0)*16,dy=(y1-y0)*16,len=dx*dx+dy*dy;
 for(s32 y=lo_y;y<=hi_y;y++)for(s32 x=lo_x;x<=hi_x;x++){s64 rx=x*16+8-ax,ry=y*16+8-ay;
  if(len){s64 t=rx*dx+ry*dy;if(t<0)t=0;else if(t>len)t=len;rx-=dx*t/len;ry-=dy*t/len;}
  s32 d=(s32)isqrt((u64)(rx*rx+ry*ry))-rad*16;if(d>=8)continue;put_px(x,y,rgb,d<=-8?alpha:(u32)(8-d)*alpha/16);}
}
static void font_text(s32 x,s32 y,const char *t,u32 rgb,u32 k,s32 right){
 t=idioma_tr(K,t);
 while(*t){u16 rows[16];const char *at=t;u32 w=idioma_letra16(K,&t,rows);if(right&&x+(s32)(w*k)>right){t=at;break;}
  for(u32 r=0;r<16;r++){u32 bits=rows[r];if(!bits)continue;
   for(u32 b=0;b<w;b++)if(bits&(0x8000u>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)put_px(x+(s32)(b*k+e),y+(s32)(r*k+a),rgb,255);}
  x+=(s32)(w*k);}
}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* A drawn text's width in 8-pixel cells, translated (include/idioma.h). */
static u32 trlen(const char *t){return idioma_ancho16(K,idioma_tr(K,t))/8;}
/* ---- The pointer and the screen ---- */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){if(!under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))px_set(px_+i,py_+j,under[j*PTR_W+i]);under_on=0;}
static void pointer_show(void){if(under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){under[j*PTR_W+i]=px_get(px_+i,py_+j);px_set(px_+i,py_+j,k==1?0:0xffffff);}}under_on=1;}
static void blit(u32 x,u32 y,u32 w,u32 h){
 pointer_hide();
 for(u32 j=y;j<y+h&&j<rh;j++){volatile u32 *d=P.fb+(u64)(oy+j)*P.stride+ox;const u32 *q=cv+(u64)j*rw;for(u32 i=x;i<x+w&&i<rw;i++)d[i]=q[i];}
 pointer_show();__asm__ volatile("sfence":::"memory");
}
static void on_canvas(void){target_set(cv,0,0,rw,rh);}
/* ---- Layout ---- */
static u32 close_x(void){return rw-38*S;}
static u32 input_x(void){return lx+80*S;}
static u32 input_w(void){return lw-80*S-110*S;}
static u32 go_x(void){return lx+lw-100*S;}
static u32 row_h(void){return 20*S;}
static u32 list_y(void){return ly+48*S;}
static u32 status_y(void){return rh-40*S;}
static u32 world_x(void){return mx+mw-130*S;}
/* ---- The map ---- */
static u32 bit(s32 r,s32 c){if(r<0)r=0;if(r>359)r=359;c%=720;if(c<0)c+=720;return MAPA[r][c>>3]>>(7-(c&7))&1;}
static u32 land(s32 lon,s32 lat){
 s64 fx=((s64)lon+180000)*512/1000-128,fy=((s64)90000-lat)*512/1000-128;
 s32 ix=(s32)(fx>>8),iy=(s32)(fy>>8);u32 tx=(u32)(fx&255),ty=(u32)(fy&255);
 u32 a=bit(iy,ix)*(256-tx)+bit(iy,ix+1)*tx,b=bit(iy+1,ix)*(256-tx)+bit(iy+1,ix+1)*tx;
 return (a*(256-ty)+b*ty)>>8;   /* 0..256 */
}
static s32 vslat(void){return (s32)((s64)vslon*mh/mw);}
static s32 map_x(s32 lon){s32 d=lon-vcx;while(d<-180000)d+=360000;while(d>=180000)d-=360000;return (s32)(mw/2)+(s32)((s64)d*mw/vslon);}
static s32 map_y(s32 lat){return (s32)(mh/2)-(s32)((s64)(lat-vcy)*mh/vslat());}
static void view(void){
 s32 lo_x=0,hi_x=0,lo_y=0,hi_y=0;u32 n=0;
 if(!world)for(u32 i=0;i<=nhops;i++)if(hops[i].has){s32 a=hops[i].lon,b=hops[i].lat;if(!n){lo_x=hi_x=a;lo_y=hi_y=b;}else{if(a<lo_x)lo_x=a;if(a>hi_x)hi_x=a;if(b<lo_y)lo_y=b;if(b>hi_y)hi_y=b;}n++;}
 if(!n||hi_x-lo_x>200000){vcx=0;vcy=12000;vslon=360000;s32 need=(s32)((s64)144000*mw/mh);if(need>vslon)vslon=need;return;}
 vcx=(lo_x+hi_x)/2;vcy=(lo_y+hi_y)/2;
 s32 w=(hi_x-lo_x)*14/10,h=(hi_y-lo_y)*14/10,hw=(s32)((s64)h*mw/mh);
 vslon=w>hw?w:hw;if(vslon<16000)vslon=16000;
}
static void render_land(void){
 s32 slat=vslat();
 for(u32 y=0;y<mh;y++){s32 lat=vcy+slat/2-(s32)((s64)(2*y+1)*slat/(2*mh));
  for(u32 x=0;x<mw;x++){s32 lon=vcx-vslon/2+(s32)((s64)(2*x+1)*vslon/(2*mw));
   u32 sea=mix(0x0a2342u,0x061629u,y*255/mh),earth=mix(0x2e6b57u,0x1f4d40u,y*255/mh);
   u32 c=(lat>90000||lat<-90000)?0x050b16u:mix(sea,earth,land(lon,lat)*255/256);
   mapbuf[(u64)y*mw+x]=c;}}
 /* Meridians and parallels. */
 target_set(mapbuf,0,0,mw,mh);
 s32 step=vslon>120000?30000:vslon>40000?10000:vslon>16000?5000:2000;
 for(s32 g=-180000;g<180000;g+=step){s32 x=map_x(g);if(x>=0&&x<(s32)mw)for(u32 y=0;y<mh;y++)put_px(x,(s32)y,0x7fb3d5,28);}
 for(s32 g=-90000+step;g<90000;g+=step){s32 y=map_y(g);if(y>=0&&y<(s32)mh)for(u32 x=0;x<mw;x++)put_px((s32)x,y,0x7fb3d5,28);}
}
static void paint_map(void){
 on_canvas();
 for(u32 y=0;y<mh;y++)for(u32 x=0;x<mw;x++)cv[(u64)(my+y)*rw+mx+x]=mapbuf[(u64)y*mw+x];
 target_set(cv,mx,my,mw,mh);
 /* The route: from this PC through each hop that has a place; the same place twice is one stop. */
 s32 lxp=0,lyp=0;int have=0;
 for(u32 i=0;i<=nhops;i++){if(!hops[i].has)continue;s32 x=(s32)mx+map_x(hops[i].lon),y=(s32)my+map_y(hops[i].lat);
  if(have&&(x!=lxp||y!=lyp)){line(lxp,lyp,x,y,3*(s32)S,0x000000,90);line(lxp,lyp,x,y,(s32)S+1,0xfbbf24,240);}
  lxp=x;lyp=y;have=1;}
 s32 lastx=-9999,lasty=-9999;
 for(u32 i=0;i<=nhops;i++){if(!hops[i].has)continue;s32 x=(s32)mx+map_x(hops[i].lon),y=(s32)my+map_y(hops[i].lat),r=6*(s32)S;
  u32 c0=i==0?0x86efac:(i==nhops&&state==T_DONE&&hops[i].ip==dst_ip)?0xfca5a5:0xfde68a,c1=i==0?0x16a34a:(i==nhops&&hops[i].ip==dst_ip)?0xb91c1c:0xd97706;
  rr_fill(x-r,y-r,2*r,2*r,r,c0,c1,255);rr_ring(x-r,y-r,2*r,2*r,r,1,0x000000,0x000000,200);
  if(x!=lastx||y!=lasty){char n[8];u32 k=0;if(i==0)put_s(n,&k,8,"PC");else put_u(n,&k,8,i);
   font_text(x+r+2*(s32)S+1,y-8*(s32)S+1,n,0x000000,S,0);font_text(x+r+2*(s32)S,y-8*(s32)S,n,0xffffff,S,0);}
  lastx=x;lasty=y;}
 /* The world button. */
 s32 bx=(s32)world_x(),by=(s32)my+8*(s32)S,bw=120*(s32)S,bh=28*(s32)S;
 rr_fill(bx,by,bw,bh,bh/2,hover==H_WORLD?0x6f95ff:0x4f7cff,hover==H_WORLD?0x3b5ae8:0x2746d8,230);
 const char *t=world?"Ruta (F5)":"Mundo (F5)";font_text(bx+(bw-(s32)trlen(t)*8*(s32)S)/2,by+(bh-16*(s32)S)/2,t,0xffffff,S,0);
 on_canvas();rr_ring((s32)mx,(s32)my,(s32)mw,(s32)mh,8*(s32)S,(s32)S,0x67e8f9,0xa78bfa,160);
 blit(mx-S,my-S,mw+2*S,mh+2*S);
}
/* ---- The left side ---- */
static void paint_input(void){
 on_canvas();s32 x=(s32)lx,y=(s32)ly,h=30*(s32)S;
 fill(x,y,(s32)lw,h+4*(s32)S,PANEL);
 font_text(x,y+7*(s32)S,"Destino:",0xc2dce9,S,0);
 s32 ix=(s32)input_x(),iw=(s32)input_w();
 rr_fill(ix,y,iw,h,6*(s32)S,0x050a14,0x0a1222,255);rr_ring(ix,y,iw,h,6*(s32)S,1,state==T_IDLE||state==T_DONE?0x67e8f9:0x3b4a66,0x3b4a66,200);
 char t[70];u32 k=0;put_s(t,&k,sizeof t,target);if(state==T_IDLE||state==T_DONE)put_s(t,&k,sizeof t,"_");
 font_text(ix+8*(s32)S,y+7*(s32)S,t,0xffffff,S,ix+iw-4*(s32)S);
 s32 gx=(s32)go_x();int busy=state==T_PROBE||state==T_GEO;
 rr_fill(gx,y,100*(s32)S,h,h/2,busy?0x475569:hover==H_GO?0x6f95ff:0x4f7cff,busy?0x334155:hover==H_GO?0x3b5ae8:0x2746d8,235);
 const char *g=busy?"...":"Trazar";font_text(gx+(100*(s32)S-(s32)trlen(g)*8*(s32)S)/2,y+7*(s32)S,g,0xffffff,S,0);
 blit(lx,ly,lw,(u32)h+4*S);
}
static void hop_line(u32 i,char *o,u32 max){
 u32 k=0;struct Hop *h=&hops[i];
 if(i==0){put_s(o,&k,max,"PC ");}else{if(i<10)put_s(o,&k,max," ");put_u(o,&k,max,i);put_s(o,&k,max," ");}
 if(!h->ip&&i){put_s(o,&k,max,"*  (no contesta)");return;}
 char ip[20];u32 n=0;put_ip(ip,&n,sizeof ip,h->ip);if(i==0&&!h->ip){n=0;put_s(ip,&n,sizeof ip,"este PC");}
 put_s(o,&k,max,ip);while(k<19&&k<max-1)o[k++]=' ';o[k]=0;
 if(i){char ms[12];u32 m=0;put_u(ms,&m,sizeof ms,h->ms);put_s(ms,&m,sizeof ms," ms");for(u32 p=m;p<8;p++)put_s(o,&k,max," ");put_s(o,&k,max,ms);}
 put_s(o,&k,max,"  ");put_s(o,&k,max,h->place);
}
static void paint_row(u32 i){
 on_canvas();u32 y=list_y()+i*row_h();if(y+row_h()>status_y()-4*S)return;
 fill((s32)lx,(s32)y,(s32)lw,(s32)row_h(),PANEL);
 char t[120];hop_line(i,t,sizeof t);
 u32 c=i==0?0x86efac:(hops[i].ip&&hops[i].ip==dst_ip)?0xfca5a5:hops[i].ip?0xe7f0ff:0x6b7a94;
 font_text((s32)lx,(s32)y+2*(s32)S,t,c,S,(s32)(lx+lw));
 blit(lx,y,lw,row_h());
}
static void paint_list(void){
 on_canvas();u32 y0=list_y(),h=status_y()-4*S-y0;fill((s32)lx,(s32)y0,(s32)lw,(s32)h,PANEL);blit(lx,y0,lw,h);
 if(state==T_IDLE&&!nhops)return;
 for(u32 i=0;i<=nhops;i++)paint_row(i);
}
static void paint_status(void){
 on_canvas();u32 y=status_y();fill(24*(s32)S,(s32)y,(s32)(rw-48*S),20*(s32)S,PANEL);
 font_text(24*(s32)S,(s32)y,status,0xb9deef,S,(s32)(rw-24*S));
 blit(24*S,y,rw-48*S,20*S);
}
static void paint_close(void){
 on_canvas();s32 x=(s32)close_x(),y=16*(s32)S,d=24*(s32)S;fill(x,y,d,d,PANEL);
 int on=hover==H_CLOSE;if(on)rr_fill(x,y,d,d,d/2,0xf0524b,0xc42b1c,255);else rr_fill(x,y,d,d,d/2,0xffffff,0xffffff,20);
 s32 a=d*3/10,b=d-a;u32 col=on?0xffffff:0xc8d6ee;line(x+a,y+a,x+b-1,y+b-1,(s32)S,col,255);line(x+b-1,y+a,x+a,y+b-1,(s32)S,col,255);
 blit((u32)x,(u32)y,(u32)d,(u32)d);
}
static void paint_all(void){
 for(u32 j=0;j<rh;j++)for(u32 i=0;i<rw;i++)cv[(u64)j*rw+i]=mix(saved[(u64)j*rw+i],0,150);
 on_canvas();
 rr_fill(0,0,(s32)rw,(s32)rh,20*(s32)S,PANEL,PANEL,250);
 rr_ring(0,0,(s32)rw,(s32)rh,20*(s32)S,(s32)S,0x67e8f9,0xa78bfa,210);
 font_text(24*(s32)S,16*(s32)S,"Traza de red",0xe7f0ff,2*S,0);
 font_text(24*(s32)S+13*16*(s32)S,24*(s32)S,"(traceroute con mapa)",0x8ea6cc,S,0);
 font_text((s32)lx,(s32)list_y()-16*(s32)S,"Salto  Direcci\xa2n        Tiempo  Lugar",0x8ea6cc,S,(s32)(lx+lw));
 blit(0,0,rw,rh);
 paint_close();paint_input();paint_list();paint_map();paint_status();
}
/* ---- ip-api.com ---- */
static int http(const char *req,u32 n){
 int s=RR->conectar("ip-api.com",80);if(s<0)return -1;
 u32 at=0;u64 t=K->ticks();while(at<n){int k=RR->enviar(s,(const u8 *)req+at,n-at);if(k<0)break;at+=(u32)k;if(!k){if(K->ticks()-t>5000)break;__asm__ volatile("hlt");}}
 u32 got=0;t=K->ticks();
 for(;;){int k=RR->recibir(s,(u8 *)httpbuf+got,HTTP_BYTES-1-got);if(k<0)break;if(k>0){got+=(u32)k;t=K->ticks();if(got>=HTTP_BYTES-1)break;}else{if(K->ticks()-t>8000)break;__asm__ volatile("hlt");}}
 RR->cerrar(s);httpbuf[got]=0;
 for(u32 i=0;i+3<got;i++)if(httpbuf[i]=='\r'&&httpbuf[i+1]=='\n'&&httpbuf[i+2]=='\r'&&httpbuf[i+3]=='\n')return (int)(i+4);
 return -1;
}
/* "key":value inside [p,end): the string (UTF-8 to the font) or the number in thousandths. */
static const char *field(const char *p,const char *end,const char *key){
 u32 n=slen(key);
 for(;p+n+3<end;p++)if(*p=='"'){u32 i=0;while(i<n&&p[1+i]==key[i])i++;if(i==n&&p[1+n]=='"'&&p[2+n]==':')return p+3+n;}
 return 0;
}
static void field_text(const char *v,const char *end,char *o,u32 max){
 u32 k=0;o[0]=0;if(!v||*v!='"')return;v++;
 while(v<end&&*v!='"'&&k<max-1){u8 c=(u8)*v++;if(c<0x80)o[k++]=(char)c;else if((c&0xe0)==0xc0&&v<end){u32 u=((u32)(c&31)<<6)|((u8)*v++&63);o[k++]=(char)cp437(u);}else{while(v<end&&((u8)*v&0xc0)==0x80)v++;o[k++]='?';}}
 o[k]=0;
}
static s32 field_num(const char *v){
 if(!v)return 0;int neg=0;if(*v=='-'){neg=1;v++;}s64 a=0;u32 dec=0,seen=0;
 while((*v>='0'&&*v<='9')||*v=='.'){if(*v=='.'){seen=1;v++;continue;}if(seen){if(dec<3){a=a*10+(*v-'0');dec++;}}else a=a*10+(*v-'0');v++;}
 while(dec<3){a*=10;dec++;}return (s32)(neg?-a:a);
}
static void take(struct Hop *h,const char *p,const char *end){
 const char *st=field(p,end,"status");if(!st||st[1]!='s')return;
 h->lat=field_num(field(p,end,"lat"));h->lon=field_num(field(p,end,"lon"));h->has=1;
 char city[40],country[40];field_text(field(p,end,"city"),end,city,sizeof city);field_text(field(p,end,"country"),end,country,sizeof country);
 u32 k=0;put_s(h->place,&k,sizeof h->place,city);if(city[0]&&country[0])put_s(h->place,&k,sizeof h->place,", ");put_s(h->place,&k,sizeof h->place,country);
}
static int private_ip(u32 ip){u32 a=ip>>24,b=(ip>>16)&255;return a==10||a==127||(a==172&&b>=16&&b<32)||(a==192&&b==168)||(a==100&&b>=64&&b<128)||(a==169&&b==254)||!ip;}
static void geo(void){
 static const char H1[]="GET /json/?fields=status,country,city,lat,lon,query&lang=es HTTP/1.0\r\nHost: ip-api.com\r\nUser-Agent: SYSTEM-AI\r\nConnection: close\r\n\r\n";
 int b=http(H1,sizeof H1-1);
 if(b>0){const char *p=httpbuf+b;take(&hops[0],p,p+slen(p));const char *q=field(p,p+slen(p),"query");if(q&&*q=='"'){u32 v=0,part=0,d=0;q++;while(*q&&*q!='"'){if(*q=='.'){v=v<<8|d;d=0;part++;}else d=d*10+(u32)(*q-'0');q++;}if(part==3)hops[0].ip=v<<8|d;}}
 else{set_status("ip-api.com no contesta: ",RR->error);return;}
 static char body[800];u32 k=0,count=0;put_s(body,&k,sizeof body,"[");
 for(u32 i=1;i<=nhops;i++)if(hops[i].ip&&!private_ip(hops[i].ip)){if(count++)put_s(body,&k,sizeof body,",");put_s(body,&k,sizeof body,"\"");put_ip(body,&k,sizeof body,hops[i].ip);put_s(body,&k,sizeof body,"\"");}
 put_s(body,&k,sizeof body,"]");
 if(count){
  static char req[1200];u32 r=0;
  put_s(req,&r,sizeof req,"POST /batch?fields=status,country,city,lat,lon,query&lang=es HTTP/1.0\r\nHost: ip-api.com\r\nUser-Agent: SYSTEM-AI\r\nContent-Type: application/json\r\nConnection: close\r\nContent-Length: ");
  put_u(req,&r,sizeof req,k);put_s(req,&r,sizeof req,"\r\n\r\n");put_s(req,&r,sizeof req,body);
  b=http(req,r);
  if(b>0){const char *p=httpbuf+b;
   while(*p){while(*p&&*p!='{')p++;if(!*p)break;const char *e=p;while(*e&&*e!='}')e++;
    const char *q=field(p,e,"query");if(q&&*q=='"'){u32 v=0,d=0,part=0;q++;while(q<e&&*q!='"'){if(*q=='.'){v=v<<8|d;d=0;part++;}else d=d*10+(u32)(*q-'0');q++;}v=v<<8|d;
     if(part==3)for(u32 i=1;i<=nhops;i++)if(hops[i].ip==v&&!hops[i].has)take(&hops[i],p,e);}
    p=*e?e+1:e;}}
 }
 /* The private ones, and those it did not place, where the one before them is (at home, the router...). */
 for(u32 i=1;i<=nhops;i++)if(!hops[i].has&&hops[i].ip&&private_ip(hops[i].ip)&&hops[i-1].has){hops[i].lat=hops[i-1].lat;hops[i].lon=hops[i-1].lon;hops[i].has=1;u32 q=0;put_s(hops[i].place,&q,sizeof hops[i].place,"(red local)");}
 set_status("Hecho. Lugares de ip-api.com; F5 cambia entre la ruta y el mundo.",0);
}
/* ---- The trace ---- */
static void start(void){
 if(!tlen||state==T_PROBE||state==T_GEO)return;
 for(u32 i=0;i<=MAXHOPS;i++)zero(&hops[i],sizeof hops[i]);nhops=0;world=0;
 { u32 q=0;put_s(hops[0].place,&q,sizeof hops[0].place,"");}
 set_status("Buscando ",target);paint_status();state=T_PROBE;paint_input();paint_list();
 dst_ip=RR->resolver(target);
 if(!dst_ip){set_status("No encuentro ese destino: ",RR->error);state=T_IDLE;paint_input();paint_status();return;}
 char t[80];u32 k=0;put_s(t,&k,sizeof t,"Trazando hasta ");put_ip(t,&k,sizeof t,dst_ip);put_s(t,&k,sizeof t,"...");set_status(t,0);paint_status();
 RR->icmp=icmp_in;ttl=1;probe=0;sent_at=0;
}
static void step(void){
 u64 now=K->ticks();u32 seq=ttl*2+probe;
 if(!sent_at){if(!send_probe(seq,ttl)){set_status("No sale: ",RR->error);state=T_DONE;paint_input();paint_status();return;}sent_at=now?now:1;return;}
 u32 kind=got_kind[seq];
 if(!kind&&probe==0&&now-sent_at>=1500){probe=1;sent_at=0;return;}
 if(!kind&&now-sent_at<1500)return;
 struct Hop *h=&hops[++nhops];
 if(kind){h->ip=got_ip[seq];u64 d=got_ms[seq]>sent_at?got_ms[seq]-sent_at:0;h->ms=(u32)d;}
 paint_row(nhops);
 int done=kind==2||(kind==3&&h->ip==dst_ip)||(kind&&h->ip==dst_ip);
 if(done||ttl>=MAXHOPS){state=T_GEO;set_status("Situando los saltos en el mapa (ip-api.com)...",0);paint_status();paint_input();return;}
 ttl++;probe=0;sent_at=0;
}
/* ---- Input ---- */
static u32 hit(u32 fx,u32 fy){
 if(fx<ox||fy<oy)return H_NONE;u32 x=fx-ox,y=fy-oy,d=24*S;
 if(x>=close_x()&&x<close_x()+d&&y>=16*S&&y<16*S+d)return H_CLOSE;
 if(y>=ly&&y<ly+30*S){if(x>=go_x()&&x<go_x()+100*S)return H_GO;if(x>=input_x()&&x<input_x()+input_w())return H_INPUT;}
 if(x>=world_x()&&x<world_x()+120*S&&y>=my+8*S&&y<my+36*S)return H_WORLD;
 return H_NONE;
}
static void toggle_world(void){world=!world;view();render_land();paint_map();}
static char key_char(u8 k){
 static const char row1[]="1234567890",row2[]="qwertyuiop",row3[]="asdfghjkl",row4[]="zxcvbnm";
 if(k>=0x02&&k<=0x0b)return row1[k-0x02];if(k>=0x10&&k<=0x19)return row2[k-0x10];if(k>=0x1e&&k<=0x26)return row3[k-0x1e];if(k>=0x2c&&k<=0x32)return row4[k-0x2c];
 if(k==0x34||k==0x53)return '.';if(k==0x35||k==0x4a)return '-';return 0;
}
static u32 keys(void){
 int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;if(k>=0x80||k==0xe0)continue;
  if(k==0x01)return 1;
  if(k==0x3b){K->publish("lamas.f1",1);return 1;}
  if(state==T_PROBE||state==T_GEO)continue;
  if(k==0x3f){toggle_world();continue;}   /* F5: the world or the route */
  if(k==0x1c){start();continue;}
  if(k==0x0e){if(tlen){target[--tlen]=0;paint_input();}continue;}
  char c=key_char(k);
  if(c&&tlen<sizeof target-1){target[tlen++]=c;target[tlen]=0;paint_input();}
 }
 return 0;
}
static int mouse(void){
 u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=px_||ny!=py_){pointer_hide();px_=nx;py_=ny;pointer_show();
  u32 h=hit(px_,py_);if(h==H_INPUT)h=H_NONE;
  if(h!=hover){u32 was=hover;hover=h;if(was==H_CLOSE||h==H_CLOSE)paint_close();if(was==H_GO||h==H_GO)paint_input();if(was==H_WORLD||h==H_WORLD)paint_map();}}
 u32 b=raton->buttons,pressed=b&~buttons&1;buttons=b;if(!pressed)return 0;
 u32 h=hit(px_,py_);
 if(h==H_CLOSE)return 1;
 if(h==H_GO)start();
 if(h==H_WORLD)toggle_world();
 return 0;
}
static void run(void){
 for(;;){
  if(state==T_PROBE)step();
  else if(state==T_GEO){RR->icmp=0;geo();state=T_DONE;view();render_land();paint_list();paint_map();paint_input();paint_status();}
  u32 k=keys();if(k)return;
  if(mouse())return;
  __asm__ volatile("hlt");
 }
}
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 RR=(struct Red *)k->find("red");
 if(!RR){k->run("red","");RR=(struct Red *)k->find("red");}
 if(!RR||RR->magic!=RED_MAGIC||RR->version<2||!RR->enviar_ip){k->print("TRAZA necesita RED.MOD con ICMP (version 2).\n");return 1;}
 const char *a=args?args:"";while(*a==' ')a++;word(&a,"lama");
 tlen=0;while(a[tlen]&&a[tlen]!=' '&&tlen<sizeof target-1){target[tlen]=a[tlen];tlen++;}target[tlen]=0;
 u32 given=tlen;
 if(!tlen){const char *d="google.es";while(d[tlen]){target[tlen]=d[tlen];tlen++;}target[tlen]=0;}
 W_=P.width;H_=P.height;S=H_>=1440?2:1;
 rw=W_*94/100;rh=H_*90/100;ox=(W_-rw)/2;oy=(H_-rh)/2;
 lx=24*S;ly=64*S;lw=470*S;if(lw>rw/2)lw=rw/2;mx=lx+lw+20*S;my=ly;mw=rw-mx-24*S;mh=status_y()-12*S-my;
 u64 rp=((u64)rw*rh*4+4095)/4096,mp=((u64)mw*mh*4+4095)/4096,hp=HTTP_BYTES/4096;
 saved=k->alloc(rp);cv=k->alloc(rp);mapbuf=k->alloc(mp);httpbuf=k->alloc(hp);
 if(!saved||!cv||!mapbuf||!httpbuf){k->print("TRAZA: sin memoria\n");if(saved)k->free(saved,rp);if(cv)k->free(cv,rp);if(mapbuf)k->free(mapbuf,mp);if(httpbuf)k->free(httpbuf,hp);return 1;}
 for(u32 j=0;j<rh;j++)for(u32 i=0;i<rw;i++)saved[(u64)j*rw+i]=P.fb[(u64)(oy+j)*P.stride+ox+i]&0xffffff;
 state=T_IDLE;nhops=0;world=1;hover=H_NONE;zero(hops,sizeof hops);
 set_status("Escribe el destino y pulsa Intro (o Trazar). Esc cierra.",0);
 px_=(u32)raton->x;py_=(u32)raton->y;buttons=raton->buttons;under_on=0;
 teclas_vaciar();
 view();render_land();paint_all();pointer_show();
 if(given)start();     /* "traza DESTINO" from the console starts at once */
 run();
 RR->icmp=0;
 pointer_hide();
 for(u32 j=0;j<rh;j++){volatile u32 *d=P.fb+(u64)(oy+j)*P.stride+ox;for(u32 i=0;i<rw;i++)d[i]=saved[(u64)j*rw+i];}
 teclas_vaciar();
 k->free(saved,rp);k->free(cv,rp);k->free(mapbuf,mp);k->free(httpbuf,hp);
 return 0;
}
