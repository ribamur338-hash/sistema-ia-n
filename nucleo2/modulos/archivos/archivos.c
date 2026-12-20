/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ARCHIVOS.MOD: the file explorer window, started with the console word "archivos".
 * It takes the screen while it runs and gives it back as it was. It shows the data disk's directory
 * and the module pack. In the data folder it can copy and delete files; delete always asks first,
 * because the disk has no recycle bin. It runs nothing. The system area stays out of reach: every
 * write goes through blk(), which refuses it. The kernel is not touched: it draws on the framebuffer
 * and reads the shared input state. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
#include "../../include/pen.h"
#include "../../include/usbdisco.h"
/* Edited by hand since 2026-11-19 (USB (D:), copy and paste): adaptar/archivos.py must not be run again over it. */
__attribute__((used)) const char mod_ayuda[] = "Explorador de archivos (lamas: Archivos > Explorar)";
/* The module pack, as the boot info gives it (the old ext/big.h): 64-byte header, then 20-byte entries. */
struct PackHeader {unsigned long long magic;unsigned bytes,fnv,count,reserved[11];};
struct PackEntry {char name[12];unsigned offset,bytes;};
/* The data disk through DISCO.MOD ("disco"), started here if nobody has yet. */
static struct Disco *disco;
struct Disk {int unused;};
#define DIR (disco->dir)
static int disk_open(struct Disk *d){(void)d;disco=(struct Disco *)K->find("disco");
 if(!disco){K->run("disco","");disco=(struct Disco *)K->find("disco");}
 return disco&&disco->magic==DISCO_MAGIC&&disco->abrir();}
static int super_ok(struct Disk *d){(void)d;return 1;}
static int dir_load(struct Disk *d){(void)d;return 1;}
static void disk_close(struct Disk *d){(void)d;disco->cerrar();}
static u32 dir_find(const char *n){return disco->buscar(n);}
/* nucleo2: its state and the screen under it are its own pages (mod_main). */
static struct Ctx *ctx_mem;
static u8 *saved_mem;
#define CTX ctx_mem
#define SAVED saved_mem
#define CLOCK (reloj_ms()/10)
#define FONT ((const volatile u8 *)0xb000)
#define PW 12u
#define PH 18u
enum {ROOT,DATOS,MODULOS,NUCLEO,SISTEMA,USBV,VIEWS};
enum {DATA_OK,DATA_NO_DISK,DATA_NO_FORMAT};
/* menu: the right button's menu is open at menu_x, menu_y; open_name: the file to give to the editor. */
struct Ctx {u32 closing,view,sel,top,count,px,py,under_on,s,data,dirty,buttons,click_row,ask,menu,menu_x,menu_y,menu_sel;u64 mx,my,click_at;char nm[100],ty[24],sz[24],msg[80],path[96],open_name[100];u32 under[PW*PH];u32 *order,order_cap;
 /* The clipboard (1: a file of C:, 2: one of the USB stick) and the stick main folder (PEN.MOD). */
 u32 clip_from,usb_n,usb_seen;u64 scan_at;char clip[100],usbmsg[80];struct PenItem usb[256];};
enum {XI_OPEN,XI_COPY,XI_PASTE,XI_DEL,XMENU};
struct Fixed {char n[24],t[20],z[12];};
static const char FOLDERS[4][10]={"Datos","M\xa2" "dulos","N\xa3" "cleo","Sistema"};
static const struct Fixed CORE[5]={{"HTTPS","Parte del n\xa3" "cleo","17 KB"},{"Pantalla (frame)","Parte del n\xa3" "cleo","595 KB"},{"Protocolos (net5)","Parte del n\xa3" "cleo","28 KB"},{"Resto y driver de red","Parte del n\xa3" "cleo","170 KB"},{"TLS","Parte del n\xa3" "cleo","208 KB"}};
static const struct Fixed SYSTEM[3]={{"Arranque y stage2","Arranque",""},{"Clave de servicio","Clave","1 KB"},{"Extensi\xa2n de stage2","Arranque","8 KB"}};
/* ---- Pixels ---- */
#define C_WIN 0xffffffu
#define C_NAV 0xf3f3f3u
#define C_BAR 0xe6e6e6u
#define C_LINE 0xd0d0d0u
#define C_SEL 0xcfcfcfu
#define C_TEXT 0x1a1a1au
#define C_SOFT 0x5f5f5fu
#define C_HEAD 0xcfe4f7u
#define C_FOLD 0xf6c445u
#define C_FOLD2 0xdba32au
#define C_CLOSE 0xc42b1cu
static u32 pk(u32 c){return c&0xffffff;}
static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}
static u32 gpx(u32 x,u32 y){return px_get(x,y);}
static void rect(u32 x,u32 y,u32 w,u32 h,u32 rgb){
 if(x>=P.width||y>=P.height)return;if(w>P.width-x)w=P.width-x;if(h>P.height-y)h=P.height-y;u32 c=pk(rgb);
 for(u32 j=0;j<h;j++){if(1){u32 *d=(void *)(P.fb+(u64)(y+j)*P.stride+x);u64 n=w;__asm__ volatile("rep stosl":"+D"(d),"+c"(n):"a"(c):"memory");}else for(u32 i=0;i<w;i++)spx(x+i,y+j,c);}
}
static void glyph8r(u32 x,u32 y,const u16 *rows,u32 w,u32 c){u32 s=CTX->s;for(u32 r=0;r<16;r++){u32 bits=rows[r];for(u32 k=0;k<w;k++)if(bits&(0x8000u>>k))for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)spx(x+k*s+b,y+r*s+a,c);}}
static void glyph8(u32 x,u32 y,u8 ch,u32 c){char q[2]={(char)ch,0};const char *p=q;u16 rows[16];u32 w=idioma_letra16(K,&p,rows);glyph8r(x,y,rows,w,c);}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* Text with a limit in characters: what does not fit ends in two dots. */
static void str(u32 x,u32 y,const char *t,u32 rgb,u32 max){u32 c=pk(rgb),s=CTX->s;t=idioma_tr(K,t);u32 n=idioma_ancho16(K,t)/8,room=n>max&&max>2?max-2:max,i=0;
 while(*t){u16 rows[16];u32 w=idioma_letra16(K,&t,rows);if(i+w/8>room)break;glyph8r(x+i*8*s,y,rows,w,c);i+=w/8;}
 if(n>max)while(i<max){glyph8(x+i*8*s,y,'.',c);i++;}}
static void folder(u32 x,u32 y){u32 s=CTX->s;rect(x,y+2*s,7*s,3*s,C_FOLD2);rect(x,y+4*s,16*s,11*s,C_FOLD);}
static void file(u32 x,u32 y){u32 s=CTX->s;rect(x+2*s,y+s,12*s,14*s,C_SOFT);rect(x+3*s,y+2*s,10*s,12*s,C_WIN);rect(x+5*s,y+5*s,6*s,s,C_LINE);rect(x+5*s,y+8*s,6*s,s,C_LINE);}
static void drive(u32 x,u32 y){u32 s=CTX->s;rect(x,y+4*s,16*s,9*s,C_SOFT);rect(x+2*s,y+9*s,3*s,2*s,0x3bd16fu);}
/* ---- The pointer ---- */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PH&&x>=3&&x<=6)return (x==3||x==6||y==PH-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++)if(shape(i,j))spx(x->px+i,x->py+j,x->under[j*PW+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;u32 black=pk(0),white=pk(0xffffff);for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++){u32 k=shape(i,j);if(k){x->under[j*PW+i]=gpx(x->px+i,x->py+j);spx(x->px+i,x->py+j,k==1?black:white);}}x->under_on=1;}
/* ---- Layout ---- */
#define S_ (CTX->s)
#define TH (30*S_)
#define AH (28*S_)
#define HH (24*S_)
#define RH (24*S_)
#define SH (24*S_)
#define NW (190*S_)
#define LIST_Y (TH+AH+HH)
#define NAV_Y (TH+AH+8*S_)
#define BAR_W (12*S_)
#define BTN_W (76*S_)
#define BTN_Y (TH+3*S_)
#define BTN_H (AH-7*S_)
#define BTN_OPEN (P.width-4*BTN_W-26*S_)
#define BTN_COPY (P.width-3*BTN_W-20*S_)
#define BTN_PASTE (P.width-2*BTN_W-14*S_)
#define BTN_DEL (P.width-BTN_W-8*S_)
#define ASK_W (480*S_)
#define ASK_H (136*S_)
#define ASK_X ((P.width-ASK_W)/2)
#define ASK_Y ((P.height-ASK_H)/2)
#define ASK_BY (ASK_Y+ASK_H-38*S_)
#define ASK_YES (ASK_X+ASK_W-2*BTN_W-24*S_)
#define ASK_NO (ASK_X+ASK_W-BTN_W-14*S_)
static u32 visible(void){return (P.height-LIST_Y-SH)/RH;}
/* ---- The folders' contents ---- */
static char low(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static int ends(const char *n,const char *e){u32 a=slen(n),b=slen(e);if(a<b)return 0;for(u32 i=0;i<b;i++)if(low(n[a-b+i])!=e[i])return 0;return 1;}
static void copy(char *d,const char *s,u32 max){u32 i=0;while(s[i]&&i<max-1){d[i]=s[i];i++;}d[i]=0;}
static void kilobytes(char *out,u64 bytes){u64 k=(bytes+1023)/1024;char b[32];u32 n=0,dig=0;do{if(dig&&dig%3==0)b[n++]='.';b[n++]=(char)('0'+k%10);k/=10;dig++;}while(k);u32 o=0;while(n)out[o++]=b[--n];out[o++]=' ';out[o++]='K';out[o++]='B';out[o]=0;}
static const volatile struct PackHeader *pack(void){return (const void *)K->boot_info()->pack;}
static const volatile struct PackEntry *entries(void){return (const void *)(K->boot_info()->pack+64);}
static void pack_name(char *out,u32 i){const volatile struct PackEntry *e=entries()+i;u32 k=0;for(;k<12&&e->name[k];k++)out[k]=e->name[k];out[k]=0;}
/* Names on the disk are shown in ASCII: the screen font is not UTF-8. */
static void disk_name(char *out,u32 i){const char *n=DIR[i].name;u32 o=0;for(u32 k=0;k<95&&n[k];k++){u8 c=(u8)n[k];if(c>=0x80&&c<0xc0)continue;out[o++]=c<32||c>=0x80?'?':(char)c;}out[o]=0;}
/* Inside Datos, names with '/' make folders: "IA/Investigado/tema.txt" shows IA, then Investigado.
 * order[] keeps DIR indexes; FOLDER_BIT marks a row that stands for the folder of that entry. */
#define FOLDER_BIT 0x80000000u
static u32 plen(void){return slen(CTX->path);}
static int in_path(u32 i){const char *n=DIR[i].name,*p=CTX->path;while(*p)if(*n++!=*p++)return 0;return 1;}
/* The piece of entry i shown at this level, and whether it is a folder. */
static int piece(char *out,u32 i){char full[100];disk_name(full,i);u32 k=plen(),o=0;while(full[k]&&full[k]!='/'&&o<99)out[o++]=full[k++];out[o]=0;return full[k]=='/';}
static void data_type(char *t,const char *n){
 copy(t,ends(n,".gguf")?"Modelo de IA":ends(n,".espera")?"M\xa2" "dulos firmados":ends(n,".cfg")?"Configuraci\xa2n":ends(n,".txt")?"Texto":ends(n,".png")||ends(n,".jpg")||ends(n,".gif")?"Imagen":ends(n,".avi")||ends(n,".mp4")||ends(n,".mkv")||ends(n,".webm")?"V\xa1" "deo":ends(n,".bin")?"Binario":"Archivo",24);
}
/* Fills the context's name, type and size for one row; 1 when the row is a folder. */
static int row(u32 i){
 struct Ctx *x=CTX;x->ty[0]=x->sz[0]=0;
 switch(x->view){
  case ROOT:copy(x->nm,FOLDERS[i],100);copy(x->ty,"Carpeta de archivos",24);return 1;
  case DATOS:{u32 k=x->order[i]&~FOLDER_BIT;if(x->order[i]&FOLDER_BIT){piece(x->nm,k);copy(x->ty,"Carpeta de archivos",24);return 1;}piece(x->nm,k);data_type(x->ty,x->nm);kilobytes(x->sz,DIR[k].bytes);return 0;}
  case MODULOS:{u32 k=x->order[i];pack_name(x->nm,k);copy(x->ty,ends(x->nm,".mod")?"M\xa2" "dulo":ends(x->nm,".app")?"Aplicaci\xa2n":"Binario",24);kilobytes(x->sz,entries()[k].bytes);return 0;}
  case NUCLEO:copy(x->nm,CORE[i].n,100);copy(x->ty,CORE[i].t,24);copy(x->sz,CORE[i].z,24);return 0;
  case USBV:{struct PenItem *t=&x->usb[x->order[i]&~FOLDER_BIT];copy(x->nm,t->nombre,100);if(t->carpeta){copy(x->ty,"Carpeta de archivos",24);return 1;}data_type(x->ty,x->nm);kilobytes(x->sz,t->bytes);return 0;}
  default:copy(x->nm,SYSTEM[i].n,100);copy(x->ty,SYSTEM[i].t,24);copy(x->sz,SYSTEM[i].z,24);return 0;
 }
}
static int before(const char *a,const char *b){for(;;a++,b++){char p=low(*a),q=low(*b);if(p!=q)return (u8)p<(u8)q;if(!p)return 0;}}
static void row_name(char *o,u32 v){if(CTX->view==DATOS)piece(o,v&~FOLDER_BIT);else if(CTX->view==USBV)copy(o,CTX->usb[v&~FOLDER_BIT].nombre,100);else pack_name(o,v);}
/* Folders first, then by name. */
static int goes_before(u32 a,u32 b,const char *na,const char *nb){if((a^b)&FOLDER_BIT)return (a&FOLDER_BIT)!=0;return before(na,nb);}
static void sort_names(void){
 struct Ctx *x=CTX;char a[100],b[100];
 u32 gap=1;while(gap<x->count/3)gap=gap*3+1;
 for(;gap;gap/=3)for(u32 i=gap;i<x->count;i++){u32 v=x->order[i];row_name(a,v);u32 j=i;
  while(j>=gap){row_name(b,x->order[j-gap]);if(!goes_before(v,x->order[j-gap],a,b))break;x->order[j]=x->order[j-gap];j-=gap;}
  x->order[j]=v;}
}
static void say(const char *t);
/* Room for n rows (2026-12-20: the disk has no fixed number of files). */
static int order_room(u32 n){
 struct Ctx *x=CTX;if(n<=x->order_cap)return 1;
 u64 pages=((u64)n*4+4095)/4096;u32 *o=K->alloc(pages);if(!o)return 0;
 if(x->order)K->free(x->order,((u64)x->order_cap*4+4095)/4096);
 x->order=o;x->order_cap=(u32)(pages*1024);return 1;
}
static void list_datos(void){
 struct Ctx *x=CTX;if(x->data!=DATA_OK)return;char a[100],b[100];u32 total=disco->total;
 if(!order_room(total)){say("Sin memoria para la lista de archivos");return;}
 for(u32 i=0;i<total;i++){if(!DIR[i].used||!in_path(i))continue;
  if(!piece(a,i)){x->order[x->count++]=i;continue;}
  /* One row per folder, however many files it holds. */
  int seen=0;for(u32 r=0;r<x->count&&!seen;r++)if(x->order[r]&FOLDER_BIT){piece(b,x->order[r]&~FOLDER_BIT);seen=same(a,b);}
  if(!seen)x->order[x->count++]=i|FOLDER_BIT;}
 sort_names();
}
/* The USB stick (2026-11-19): read through PEN.MOD, started here if nobody has yet. */
/* A stick plugged in now (USB.MOD counts them): only then does USB (D:) show (user, 2026-11-19). */
static int usb_here(void){struct UsbDisco *u=(struct UsbDisco *)K->find("usb.disco");return u&&u->magic==USBDISCO_MAGIC&&u->conectadas;}
static struct Pen *pen_srv(void){struct Pen *p=(struct Pen *)K->find("pen");if(!p){K->run("pen","servicio");p=(struct Pen *)K->find("pen");}return p&&p->magic==PEN_MAGIC?p:0;}
static void list_usb(void){
 struct Ctx *x=CTX;x->usb_n=0;struct Pen *p=pen_srv();
 if(!p){copy(x->usbmsg,"Falta PEN.MOD: no se puede leer la memoria USB",80);return;}
 if(!p->abrir()){copy(x->usbmsg,p->error[0]?p->error:"No se puede leer la memoria USB",80);return;}
 x->usb_n=p->listar(x->usb,256);x->usbmsg[0]=0;
 for(u32 i=0;i<x->usb_n;i++)x->order[x->count++]=i|(x->usb[i].carpeta?FOLDER_BIT:0);
 sort_names();if(!x->usb_n)copy(x->usbmsg,"La memoria USB est\xa0 vac\xa1" "a",80);
}
static void open_view(u32 v){
 struct Ctx *x=CTX;u32 from=x->view;x->view=v;x->sel=0;x->top=0;x->count=0;if(!order_room(1024)){x->view=ROOT;x->count=4;say("Sin memoria para la lista de archivos");return;}
 if(v==ROOT){x->count=4;if(from!=ROOT)x->sel=from-1;}
 else if(v==DATOS)list_datos();
 else if(v==USBV)list_usb();
 else if(v==MODULOS){u32 n=pack()->count;for(u32 i=0;i<n&&i<32;i++)x->order[x->count++]=i;sort_names();}
 else x->count=v==NUCLEO?5:3;
 x->click_row=~0u;x->dirty=2;
}
/* ---- Painting ---- */
static void num_str(char *o,u32 v){char b[12];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*o++=b[--n];*o=0;}
static void paint_list(void){
 struct Ctx *x=CTX;u32 s=S_,W=P.width,vis=visible(),bar=x->count>vis?BAR_W:0;
 rect(NW,LIST_Y,W-NW,P.height-LIST_Y-SH,C_WIN);
 u32 right=W-14*s-bar,tx=right-(14+20)*8*s,nx=NW+34*s,max=tx>nx+16*s?(tx-nx)/(8*s)-1:1;
 for(u32 r=0;r<vis&&x->top+r<x->count;r++){
  u32 i=x->top+r,y=LIST_Y+r*RH;int dir=row(i);
  if(i==x->sel)rect(NW+4*s,y,W-NW-8*s-bar,RH-s,C_SEL);
  u32 ty=y+(RH-16*s)/2;if(dir)folder(NW+12*s,ty);else file(NW+12*s,ty);
  str(nx,ty,x->nm,C_TEXT,max);str(tx,ty,x->ty,C_SOFT,20);
  u32 n=slen(x->sz);if(n)str(right-n*8*s,ty,x->sz,C_SOFT,14);
 }
 if(!x->count&&x->view==USBV)str(nx,LIST_Y+8*s,x->usbmsg,C_SOFT,70);
 if(!x->count&&x->view==DATOS)str(nx,LIST_Y+8*s,x->data==DATA_NO_DISK?"No hay partici\xa2n de datos en este disco":x->data==DATA_NO_FORMAT?"Disco de datos sin formato":"Esta carpeta est\xa0 vac\xa1" "a",C_SOFT,50);
 if(bar){u32 h=vis*RH,thumb=h*vis/x->count,y=LIST_Y+(u32)((u64)h*x->top/x->count);rect(W-bar,LIST_Y,bar,h,C_NAV);rect(W-bar+2*s,y,bar-4*s,thumb<20*s?20*s:thumb,C_LINE);}
 /* Status bar */
 u32 sy=P.height-SH;rect(0,sy,W,SH,C_BAR);char c[24];num_str(c,x->count);u32 n=slen(c);c[n]=' ';copy(c+n+1,x->count==1?"elemento":"elementos",16);
 str(10*s,sy+(SH-16*s)/2,c,C_SOFT,20);
 if(x->msg[0])str(150*s,sy+(SH-16*s)/2,x->msg,C_TEXT,70);
 const char *help=x->view==DATOS?"Intro abre, C copia, V pega, B borra, clic derecho: men\xa3":x->view==USBV?"C copia, V pega aqu\xa1, Retroceso sube, Esc sale":"Flechas, Intro abre, Retroceso sube, Esc sale";u32 hl=slen(help);if(W>(hl+24)*8*s)str(W-(hl+1)*8*s,sy+(SH-16*s)/2,help,C_SOFT,hl);
}
static void button(u32 bx,u32 by,const char *t,u32 back,u32 fore){u32 s=S_,h=BTN_H;rect(bx,by,BTN_W,h,C_LINE);rect(bx+s,by+s,BTN_W-2*s,h-2*s,back);str(bx+(BTN_W-idioma_celdas(K,t)*8*s)/2,by+(h-16*s)/2,t,fore,12);}
/* What is lost with this file, when it is more than a file. */
static const char *ask_warning(const char *n){return ends(n,".gguf")?"Es un modelo de IA: sin \x82l la IA no se carga al encender.":same(n,"saber.txt")?"Es la biblioteca de la IA: perder\xa0 lo que ha aprendido.":ends(n,".cfg")?"Es un archivo de configuraci\xa2n del sistema.":"No hay papelera: no se podr\xa0 recuperar.";}
static void paint_ask(void){
 struct Ctx *x=CTX;u32 s=S_,ax=ASK_X,ay=ASK_Y;char n[100];disk_name(n,x->ask-1);
 rect(ax,ay,ASK_W,ASK_H,C_LINE);rect(ax+s,ay+s,ASK_W-2*s,ASK_H-2*s,C_WIN);
 str(ax+14*s,ay+12*s,"\xa8" "Borrar este archivo para siempre?",C_TEXT,50);
 str(ax+14*s,ay+36*s,n,C_TEXT,50);str(ax+14*s,ay+60*s,ask_warning(n),C_SOFT,56);
 button(ASK_YES,ASK_BY,"Borrar",C_CLOSE,0xffffffu);button(ASK_NO,ASK_BY,"Cancelar",C_NAV,C_TEXT);
 str(ax+14*s,ASK_BY+(BTN_H-16*s)/2,"S borra, N o Esc cancela",C_SOFT,26);
}
static void paint_all(void){
 struct Ctx *x=CTX;u32 s=S_,W=P.width;
 /* Title bar */
 rect(0,0,W,TH,C_BAR);folder(10*s,(TH-16*s)/2);str(34*s,(TH-16*s)/2,"Explorador de archivos",C_TEXT,40);
 rect(W-44*s,0,44*s,TH,C_CLOSE);glyph8(W-26*s,(TH-16*s)/2,'X',pk(0xffffff));
 if(ventana_puede())rect(W-72*s,TH/2,12*s,2*s,C_TEXT);   /* "-", to minimise (include/minimo.h) */
 /* Address */
 rect(0,TH,W,AH,C_WIN);rect(0,TH+AH-s,W,s,C_LINE);drive(10*s,TH+(AH-16*s)/2);
 u32 ay=TH+(AH-16*s)/2,ax=34*s;str(ax,ay,x->view==USBV?"USB (D:)":"Sistema IA \245 (C:)",C_TEXT,20);ax+=15*8*s;
 if(x->view!=ROOT&&x->view!=USBV){str(ax,ay,">",C_SOFT,1);ax+=2*8*s;str(ax,ay,FOLDERS[x->view-1],C_TEXT,10);ax+=(idioma_celdas(K,FOLDERS[x->view-1])+1)*8*s;
  /* The folders opened inside Datos. */
  if(x->view==DATOS){const char *p=x->path;while(*p){char seg[40];u32 k=0;while(*p&&*p!='/'&&k<39)seg[k++]=*p++;seg[k]=0;if(*p=='/')p++;str(ax,ay,">",C_SOFT,1);ax+=2*8*s;str(ax,ay,seg,C_TEXT,39);ax+=(k+1)*8*s;}}}
 /* Navigation pane */
 rect(0,TH+AH,NW,P.height-TH-AH-SH,C_NAV);rect(NW-s,TH+AH,s,P.height-TH-AH-SH,C_LINE);
 for(u32 i=0;i<7;i++){
  u32 y=NAV_Y+i*RH,ty=y+(RH-16*s)/2;
  if(i==0){rect(10*s,ty+3*s,16*s,10*s,C_SOFT);rect(12*s,ty+5*s,12*s,6*s,C_HEAD);str(34*s,ty,"Este equipo",C_TEXT,20);continue;}
  if(i-1==x->view)rect(4*s,y,NW-9*s,RH-s,C_SEL);
  if(i==1){drive(18*s,ty);str(42*s,ty,"Sistema IA \245 (C:)",C_TEXT,18);}
  else if(i==6){if(x->usb_seen){drive(18*s,ty);str(42*s,ty,"USB (D:)",C_TEXT,18);}}
  else{folder(26*s,ty);str(50*s,ty,FOLDERS[i-2],C_TEXT,16);}
 }
 /* Column heads: the disk's directory keeps no dates, so there is no date column. */
 u32 bar=x->count>visible()?BAR_W:0,right=W-14*s-bar,tx=right-(14+20)*8*s,hy=TH+AH;
 rect(NW,hy,W-NW,HH,C_WIN);rect(NW,hy+HH-s,W-NW,s,C_LINE);u32 ty=hy+(HH-16*s)/2;
 str(NW+34*s,ty,"Nombre",C_SOFT,10);str(tx,ty,"Tipo",C_SOFT,10);str(right-6*8*s,ty,"Tama\xa4o",C_SOFT,10);
 if(x->view==DATOS&&x->data==DATA_OK){button(BTN_OPEN,BTN_Y,"Abrir",C_NAV,C_TEXT);button(BTN_COPY,BTN_Y,"Copiar",C_NAV,C_TEXT);button(BTN_PASTE,BTN_Y,"Pegar",C_NAV,C_TEXT);button(BTN_DEL,BTN_Y,"Borrar",C_NAV,C_TEXT);}
 if(x->view==USBV){button(BTN_COPY,BTN_Y,"Copiar",C_NAV,C_TEXT);button(BTN_PASTE,BTN_Y,"Pegar",C_NAV,C_TEXT);}
 paint_list();
 if(x->ask)paint_ask();
}
/* ---- The right button's menu ---- */
#define MRH (22*S_)
#define MW (28*8*S_+24*S_)
static int is_file_row(void){struct Ctx *x=CTX;return x->view==DATOS&&x->data==DATA_OK&&x->count&&!(x->order[x->sel]&FOLDER_BIT);}
static int usb_file_row(void){struct Ctx *x=CTX;return x->view==USBV&&x->count&&!(x->order[x->sel]&FOLDER_BIT);}
static int xmenu_ok(u32 i){struct Ctx *x=CTX;if(i==XI_OPEN)return x->count!=0&&x->view!=USBV;if(i==XI_COPY)return is_file_row()||usb_file_row();if(i==XI_PASTE)return x->clip_from&&((x->view==DATOS&&x->data==DATA_OK)||x->view==USBV);return is_file_row();}
static const char *xmenu_text(u32 i){return i==XI_OPEN?(is_file_row()?"Abrir con el editor":"Abrir"):i==XI_COPY?"Copiar":i==XI_PASTE?"Pegar":"Borrar";}
static void paint_menu(void){
 struct Ctx *x=CTX;u32 s=S_,mx=x->menu_x,my=x->menu_y,h=XMENU*MRH+8*s;
 rect(mx+3*s,my+3*s,MW,h,C_LINE);rect(mx,my,MW,h,C_SOFT);rect(mx+s,my+s,MW-2*s,h-2*s,C_WIN);
 for(u32 i=0;i<XMENU;i++){u32 y=my+4*s+i*MRH;int ok=xmenu_ok(i);if(i==x->menu_sel&&ok)rect(mx+3*s,y,MW-6*s,MRH,C_HEAD);
  str(mx+12*s,y+3*s,xmenu_text(i),ok?C_TEXT:0xa8a8a8u,22);
  const char *key=i==XI_OPEN?"Intro":i==XI_COPY?"C":i==XI_PASTE?"V":"B";str(mx+MW-12*s-idioma_celdas(K,key)*8*s,y+3*s,key,C_SOFT,6);}
}
static u32 menu_item(u32 px,u32 py){struct Ctx *x=CTX;u32 s=S_;if(px<x->menu_x||px>=x->menu_x+MW||py<x->menu_y+4*s)return ~0u;u32 i=(py-x->menu_y-4*s)/MRH;return i<XMENU?i:~0u;}
static void menu_open(u32 px,u32 py){struct Ctx *x=CTX;u32 h=XMENU*MRH+8*S_;x->menu_x=px+MW+8<P.width?px:P.width-MW-8;x->menu_y=py+h+8<P.height?py:P.height-h-8;x->menu=1;x->menu_sel=~0u;x->dirty=2;}
static void repaint(void){struct Ctx *x=CTX;if(!x->dirty)return;pointer_hide();if(x->dirty==2)paint_all();else paint_list();if(x->menu)paint_menu();pointer_show();__asm__ volatile("sfence":::"memory");x->dirty=0;}
/* ---- Copying and deleting, in the data folder only ---- */
static void select(u32 i);
static void say(const char *t){struct Ctx *x=CTX;copy(x->msg,t,sizeof(x->msg));x->dirty=x->dirty?x->dirty:1;}
/* Keeps the same place in the list when the folder is read again. */
static void reopen_datos(u32 at){open_view(DATOS);select(at);}
/* name-copia.ext, name-copia2.ext... without spaces, so the console can name it too. */
static int copy_name(char *o,const char *n){
 u32 len=slen(n),dot=len;for(u32 i=len;i--;){if(n[i]=='/')break;if(n[i]=='.'){dot=i;break;}}if(!dot||n[dot-1]=='/')dot=len;
 for(u32 t=1;t<1000;t++){u32 k=0;for(;k<dot&&k<70;k++)o[k]=n[k];const char *c="-copia";while(*c)o[k++]=*c++;
  if(t>1){char b[12];num_str(b,t);for(u32 i=0;b[i];i++)o[k++]=b[i];}
  for(u32 i=dot;i<len&&k<95;i++)o[k++]=n[i];o[k]=0;if(dir_find(o)==DISCO_NADA)return 1;}
 return 0;
}
static int esc_pressed(void){
 int esc=0,r;
 while((r=tecla_cruda())>=0)if(r==0x01)esc=1;return esc;
}
/* nucleo2: copy and delete through DISCO.MOD, which writes the directory last as the old code did. A copy is read
 * whole into memory first (up to 1 GiB) and written under its new name. */
static void copy_file(u32 k,u32 at,const char *dest){
 struct Disk d;if(!disk_open(&d)){say("No se puede abrir el disco");return;}
 const char *fail=0;char name[96];u64 bytes=DIR[k].bytes,sectors=(bytes+511)/512;if(!sectors)sectors=1;
 if(!DIR[k].used)fail="Disco de datos no disponible";
 else if(dest)copy(name,dest,96);
 else if(!copy_name(name,DIR[k].name))fail="El directorio est\xa0 lleno";
 else if(bytes>(1ull<<30))fail="Demasiado grande para copiarlo (1 GiB como mucho)";
 u64 pages=(sectors*512+4095)/4096;u8 *buf=fail?0:K->alloc(pages);
 if(!fail&&!buf)fail="Sin memoria para la copia";
 const u32 per=2048;
 for(u64 i=0;!fail&&i<sectors;i+=per){
  u32 c=sectors-i>per?per:(u32)(sectors-i);
  if(!disco->leer(DIR[k].lba+i,buf+i*512,c))fail="Error de lectura: no se ha copiado";
  else if(esc_pressed())fail="Copia cancelada";
  else{char m[40];num_str(m,(u32)((i+c)*100/sectors));copy(m+slen(m)," % leido (Esc cancela)",30);say(m);repaint();}
 }
 if(!fail&&!disco->escribir(name,buf,bytes))fail=disco->error[0]?disco->error:"Error de escritura: no se ha copiado";
 if(buf)K->free(buf,pages);
 disk_close(&d);reopen_datos(at);say(fail?fail:"Copia hecha");
}
static void delete_file(u32 k,u32 at){
 struct Disk d;if(!disk_open(&d)){say("No se puede abrir el disco");return;}
 const char *fail="Disco de datos no disponible";
 if(DIR[k].used){char name[96];copy(name,DIR[k].name,96);fail=disco->borrar(name)?0:"Error de escritura: no se ha borrado";}
 disk_close(&d);reopen_datos(at);say(fail?fail:"Archivo borrado");
}
static int can_edit(void){struct Ctx *x=CTX;if(x->view!=DATOS||x->data!=DATA_OK||!x->count)return 0;if(x->order[x->sel]&FOLDER_BIT){say("Copiar y borrar solo van con archivos, no con carpetas");return 0;}return 1;}
static void ask_delete(void){struct Ctx *x=CTX;if(!can_edit())return;x->ask=(u32)x->order[x->sel]+1;x->dirty=2;}
static void ask_end(int yes){struct Ctx *x=CTX;u32 k=x->ask-1;x->ask=0;x->dirty=2;if(yes)delete_file(k,x->sel);}
/* Copy puts the file on the clipboard; paste copies it into the folder shown: Datos (or a folder in it), or the
 * USB stick (user, 2026-11-19: "ahi es donde yo tengo que poder copiar o pegar cosas"). */
static void do_copy(void){
 struct Ctx *x=CTX;
 if(usb_file_row()){x->clip_from=2;copy(x->clip,x->usb[x->order[x->sel]&~FOLDER_BIT].nombre,100);say("Copiado de USB (D:): p\xa1" "galo con V en Datos");return;}
 if(x->view==USBV&&x->count){say("Las carpetas de la memoria no se copian todav\xa1" "a");return;}
 if(!can_edit())return;
 x->clip_from=1;copy(x->clip,DIR[x->order[x->sel]].name,100);say("Copiado: p\xa1" "galo con V en otra carpeta o en USB (D:)");
}
static const char *base_name(const char *n){const char *b=n;for(;*n;n++)if(*n=='/')b=n+1;return b;}
/* The name it gets in the folder shown: that folder and the file's own name, or name-copia if it is taken. */
static int paste_name(char *o,const char *file){
 struct Ctx *x=CTX;u32 n=slen(x->path),b=slen(base_name(file));if(n+b>94)return 0;
 copy(o,x->path,96);copy(o+n,base_name(file),96-n);
 if(dir_find(o)==DISCO_NADA)return 1;
 char t[100];copy(t,o,100);return copy_name(o,t);
}
static void do_paste(void){
 struct Ctx *x=CTX;u32 at=x->sel;
 if(!x->clip_from){say("Primero copia un archivo (C)");return;}
 if(x->view==USBV){
  if(x->clip_from==2){say("Ese archivo ya est\xa0 en la memoria USB");return;}
  struct Pen *p=pen_srv();if(!p){say("Falta PEN.MOD");return;}
  say("Copiando a la memoria USB... espera");repaint();
  int ok=p->a_usb(x->clip);char err[80];copy(err,p->error,80);
  open_view(USBV);select(at);say(ok?"Pegado en USB (D:)":err[0]?err:"No se ha podido copiar a la memoria USB");return;
 }
 if(x->view!=DATOS||x->data!=DATA_OK){say("Aqu\xa1 no se puede pegar: abre Datos o USB (D:)");return;}
 char name[100];
 if(x->clip_from==1){
  u32 k=dir_find(x->clip);if(k==DISCO_NADA){say("El archivo copiado ya no est\xa0");return;}
  if(!paste_name(name,x->clip)){say("Nombre demasiado largo");return;}
  copy_file(k,at,name);return;
 }
 struct Pen *p=pen_srv();if(!p){say("Falta PEN.MOD");return;}
 if(!paste_name(name,x->clip)){say("Nombre demasiado largo");return;}
 say("Copiando desde la memoria USB... espera");repaint();
 int ok=p->al_hp(x->clip,name);char err[80];copy(err,p->error,80);
 reopen_datos(at);say(ok?"Pegado en Datos":err[0]?err:"No se ha podido copiar desde la memoria USB");
}
/* ---- Input ---- */
static void select(u32 i){struct Ctx *x=CTX;if(!x->count)return;if(i>=x->count)i=x->count-1;u32 vis=visible();x->sel=i;if(i<x->top)x->top=i;else if(i>=x->top+vis)x->top=i-vis+1;x->dirty=x->dirty?x->dirty:1;}
/* Up one folder inside Datos, or back to the root. */
static void go_up(void){struct Ctx *x=CTX;if(x->view==DATOS&&x->path[0]){u32 n=slen(x->path);if(n)n--;while(n&&x->path[n-1]!='/')n--;x->path[n]=0;open_view(DATOS);return;}if(x->view!=ROOT)open_view(ROOT);}
static void activate(void){
 struct Ctx *x=CTX;if(x->view==ROOT&&x->count){x->path[0]=0;open_view(x->sel+1);return;}
 if(x->view==DATOS&&x->count&&(x->order[x->sel]&FOLDER_BIT)){char seg[100];piece(seg,x->order[x->sel]&~FOLDER_BIT);u32 n=slen(x->path),k=slen(seg);if(n+k+2>sizeof(x->path))return;copy(x->path+n,seg,k+1);x->path[n+k]='/';x->path[n+k+1]=0;open_view(DATOS);return;}
 /* A file of Datos: to the text editor, which says so itself when the file is not text. The
  * explorer closes first; the editor brings it back on the same folder. */
 if(is_file_row()){const char *n=DIR[x->order[x->sel]].name;if(slen(n)+16>sizeof(x->open_name)-1){say("Nombre demasiado largo para abrirlo");return;}copy(x->open_name,n,sizeof(x->open_name));return;}
 if(x->view==USBV){say("Para abrirlo: C lo copia y V lo pega en Datos");return;}
 if(x->view==MODULOS||x->view==NUCLEO||x->view==SISTEMA)say("Es parte del sistema: no se abre con el editor");
}
static void menu_do(u32 i){struct Ctx *x=CTX;x->menu=0;x->dirty=2;if(i>=XMENU||!xmenu_ok(i))return;if(i==XI_OPEN)activate();else if(i==XI_COPY)do_copy();else if(i==XI_PASTE)do_paste();else ask_delete();}
/* Returns 1 to leave. */
static int keys(void){
 struct Ctx *x=CTX;int r;
 while((r=tecla_cruda())>=0){u8 k=(u8)r;u32 vis=visible();
  if(x->ask){if(k==0x1f)ask_end(1);else if(k==0x01||k==0x31)ask_end(0);continue;}
  if(x->menu&&k<0x80){
   if(k==0x01){x->menu=0;x->dirty=2;}
   else if(k==0x48||k==0x50){u32 s=x->menu_sel,n=0;do{s=k==0x50?(s>=XMENU-1?0:s+1):(s==0||s>=XMENU?XMENU-1:s-1);n++;}while(!xmenu_ok(s)&&n<XMENU);x->menu_sel=s;x->dirty=x->dirty?x->dirty:1;}
   else if(k==0x1c)menu_do(x->menu_sel);
   if(x->open_name[0])return 1;continue;}
  if(k<0x80&&x->msg[0]){x->msg[0]=0;x->dirty=x->dirty?x->dirty:1;}
  switch(k){
   case 0x2e:do_copy();break;
   case 0x2f:do_paste();break;
   case 0x30:case 0x53:ask_delete();break;
   case 0x01:return 1;
   case 0x48:if(x->sel)select(x->sel-1);break;
   case 0x50:select(x->sel+1);break;
   case 0x49:select(x->sel>vis?x->sel-vis:0);break;
   case 0x51:select(x->sel+vis);break;
   case 0x47:select(0);break;
   case 0x4f:select(x->count?x->count-1:0);break;
   case 0x1c:case 0x4d:activate();break;
   case 0x0e:case 0x4b:go_up();break;
   default:break;
  }
  if(x->open_name[0])return 1;
 }
 return 0;
}
static int click(u32 mx,u32 my){
 struct Ctx *x=CTX;u32 s=S_,W=P.width,H=P.height;
 if(x->ask){if(my>=ASK_BY&&my<ASK_BY+BTN_H){if(mx>=ASK_YES&&mx<ASK_YES+BTN_W)ask_end(1);else if(mx>=ASK_NO&&mx<ASK_NO+BTN_W)ask_end(0);}return 0;}
 x->msg[0]=0;x->dirty=x->dirty?x->dirty:1;
 if(my<TH){if(mx>=W-44*s){CTX->closing=1;return 1;}if(mx>=W-88*s&&ventana_puede()){pointer_hide();ventana_minimizar();pointer_show();}return 0;}
 if(((x->view==DATOS&&x->data==DATA_OK)||x->view==USBV)&&my>=BTN_Y&&my<BTN_Y+BTN_H){if(mx>=BTN_COPY&&mx<BTN_COPY+BTN_W){do_copy();return 0;}if(mx>=BTN_PASTE&&mx<BTN_PASTE+BTN_W){do_paste();return 0;}
  if(x->view==DATOS){if(mx>=BTN_OPEN&&mx<BTN_OPEN+BTN_W){activate();return x->open_name[0]!=0;}if(mx>=BTN_DEL&&mx<BTN_DEL+BTN_W){ask_delete();return 0;}}}
 if(my<TH+AH){go_up();return 0;}
 if(my>=H-SH)return 0;
 if(mx<NW){if(my>=NAV_Y){u32 i=(my-NAV_Y)/RH;if(i>=1&&i<=VIEWS&&(i!=6||x->usb_seen)&&(i-1!=x->view||x->path[0])){x->path[0]=0;open_view(i-1);}}return 0;}
 if(my<LIST_Y)return 0;
 u32 vis=visible();
 if(x->count>vis&&mx>=W-BAR_W){u32 thumb=LIST_Y+(u32)((u64)vis*RH*x->top/x->count);select(my<thumb?(x->top>vis?x->top-vis:0):x->top+vis*2-1);return 0;}
 u32 r=(my-LIST_Y)/RH;if(r>=vis)return 0;u32 i=x->top+r;if(i>=x->count)return 0;
 u64 now=CLOCK;int twice=x->click_row==i&&now-x->click_at<50;x->click_row=i;x->click_at=now;
 select(i);if(twice){x->click_row=~0u;activate();}
 return x->open_name[0]!=0;
}
/* The right button: the row under the pointer is chosen, and the menu opens on it. */
static void right_click(u32 mx,u32 my){
 struct Ctx *x=CTX;if(x->ask)return;
 if(mx>=NW&&my>=LIST_Y&&my<P.height-SH){u32 r=(my-LIST_Y)/RH,i=x->top+r;if(r<visible()&&i<x->count)select(i);}
 if(mx>=NW&&my>=TH+AH)menu_open(mx,my);
}
static int mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){pointer_hide();x->px=nx;x->py=ny;pointer_show();
  if(x->menu){u32 s=menu_item(x->px,x->py);if(s!=x->menu_sel){x->menu_sel=s;x->dirty=x->dirty?x->dirty:1;}}}
 /* Bit 0 the left button, bit 1 the right one. */
 u32 b=raton->buttons,pressed=b&~x->buttons&1,right=b&~x->buttons&2;x->buttons=b;
 if(x->menu){if(pressed||right){u32 s=menu_item(x->px,x->py);x->menu=0;x->dirty=2;if(pressed)menu_do(s);}return x->open_name[0]!=0;}
 if(right){right_click(x->px,x->py);return 0;}
 return pressed?click(x->px,x->py):0;
}
static void loop(void){
 u64 serviced=0;
 for(;;){
  u64 now=CLOCK;
  /* The USB keyboard and mouse are polled by the frame service, as in SERVICIO.MOD. */
  (void)serviced;
  /* Sticks plugged in or pulled out while the explorer is open: looked for once a second. */
  struct Ctx *x=CTX;
  if(now-x->scan_at>=100){x->scan_at=now;void (*scan)(void)=(void (*)(void))K->find("usb.buscar");if(scan)scan();
   u32 here=(u32)usb_here();if(here!=x->usb_seen){x->usb_seen=here;if(!here&&x->view==USBV){open_view(ROOT);say("Memoria USB quitada");}x->dirty=2;}}
  if(keys()||mouse())return;
  repaint();__asm__ volatile("hlt");
 }
}
static void screen_copy(int restore){
 for(u32 j=0;j<P.height;j++){volatile u32 *fb=P.fb+(u64)j*P.stride;u32 *m=(u32 *)SAVED+(u64)j*P.stride;for(u32 i=0;i<P.stride;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}
}
/* Put away, the explorer keeps the folder it was on (disco/estado.h); its X closes it for good. */
struct XKept {u32 view,sel,top;char path[96];};
static void x_keep(void){struct Ctx *x=CTX;if(x->closing||x->open_name[0]){if(x->closing)hueco_quitar(HUECO_ARCHIVOS);return;}
 struct XKept k;zero(&k,sizeof(k));k.view=x->view;k.sel=x->sel;k.top=x->top;move(k.path,x->path,96);hueco_guardar(HUECO_ARCHIVOS,"Explorador","archivos",&k,sizeof(k));}
static void x_resume(void){struct Ctx *x=CTX;struct XKept k;if(!hueco_leer(HUECO_ARCHIVOS,&k,sizeof(k)))return;
 if(k.view==DATOS&&x->data!=DATA_OK)return;move(x->path,k.path,96);x->path[95]=0;open_view(k.view);x->top=k.top;select(k.sel);}
__attribute__((used,noinline)) static u64 archivos_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"archivos");int from_lama=word(&arg,"lama");
 (void)caller;
 struct Ctx *x=CTX;u32 *keep=x->order,kcap=x->order_cap;zero(x,sizeof(*x));x->order=keep;x->order_cap=kcap;x->s=P.width>=1600?2:1;x->data=DATA_NO_DISK;
 struct Disk d;if(disk_open(&d)){x->data=DATA_NO_FORMAT;if(super_ok(&d)&&dir_load(&d))x->data=DATA_OK;disk_close(&d);}
 x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;x->usb_seen=(u32)usb_here();
 teclas_vaciar();
 screen_copy(0);x->view=ROOT;open_view(ROOT);
 /* "archivos CARPETA/": back from the editor, on the folder of Datos it came from. */
 if(arg[0]=='.'&&!arg[1]&&x->data==DATA_OK){x->path[0]=0;open_view(DATOS);}
 else if(!*arg)x_resume();
 else if(*arg&&x->data==DATA_OK){u32 n=0;while(arg[n]&&n<sizeof(x->path)-2){x->path[n]=arg[n];n++;}if(n&&x->path[n-1]!='/')x->path[n++]='/';x->path[n]=0;open_view(DATOS);if(!x->count&&x->path[0]){x->path[0]=0;open_view(DATOS);}}
 loop();
 screen_copy(1);teclas_vaciar();
 x_keep();
 (void)from_lama;   /* nucleo2: a file to open is taken by mod_main to the editor */
 return 1;
}
/* nucleo2: the lamas call it ("archivos lama"). A file opened goes to the editor ("editor archivos lama NAME");
 * when the editor closes, the explorer comes back on the folder of that file. */
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=((u64)P.stride*4*P.height+4095)/4096;
 ctx_mem=k->alloc(cp);saved_mem=k->alloc(sp);
 if(!ctx_mem||!saved_mem){k->print("Archivos: sin memoria\n");if(ctx_mem)k->free(ctx_mem,cp);if(saved_mem)k->free(saved_mem,sp);return 1;}
 char line[200]="archivos ";u32 n=9;for(u32 i=0;args[i]&&n<199;i++)line[n++]=args[i];line[n]=0;
 for(;;){
  archivos_impl(line,0);
  struct Ctx *x=CTX;if(!x->open_name[0])break;
  char ed[200]="archivos lama ";u32 m=14;for(u32 i=0;x->open_name[i]&&m<199;i++)ed[m++]=x->open_name[i];ed[m]=0;
  char folder[100];u32 cut=0;for(u32 i=0;x->open_name[i]&&i<95;i++)if(x->open_name[i]=='/')cut=i+1;
  for(u32 i=0;i<cut;i++)folder[i]=x->open_name[i];folder[cut]=0;
  /* Pictures, and the backgrounds (Fondos .bin), to the picture viewer; the rest to the editor (2026-11-24). */
  const char *o=x->open_name;
  if(ends(o,".png")||ends(o,".jpg")||ends(o,".jpeg")||ends(o,".gif")||ends(o,".bmp")||(ends(o,".bin")&&o[0]=='F'&&o[1]=='o'&&o[2]=='n'&&o[3]=='d'&&o[4]=='o'&&o[5]=='s'&&o[6]=='/'))k->run("imagenes",o);
  /* Videos (the recordings of GRABAR, 2026-11-27: they opened as hexadecimal) to the system's player; Esc ends. */
  else if(ends(o,".avi")||ends(o,".mp4")||ends(o,".mkv")||ends(o,".webm")||ends(o,".mov")||ends(o,".mpg")){char v[200]="tocar ";u32 j=6;for(u32 i=0;o[i]&&j<199;i++)v[j++]=o[i];v[j]=0;k->run("video",v);}
  else k->run("editor",ed);
  n=0;const char *p="archivos ";while(*p)line[n++]=*p++;
  if(!cut)line[n++]='.';for(u32 i=0;i<cut&&n<199;i++)line[n++]=folder[i];line[n]=0;
  teclas_vaciar();
 }
 if(CTX->order)k->free(CTX->order,((u64)CTX->order_cap*4+4095)/4096);
 k->free(ctx_mem,cp);k->free(saved_mem,sp);return 0;
}
