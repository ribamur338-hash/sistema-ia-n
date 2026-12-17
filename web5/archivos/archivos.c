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
#include "../disco/core.h"
#include "../disco/estado.h"
#include "../frame/include/frame68.h"
#include "../ia/ia.h"
#define V ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)
#define CTX ((struct Ctx *)(BIG_KVA+0xf0000ull))
#define STACK_TOP (BIG_KVA+0x100000ull)
#define SAVED ((u8 *)(BIG_KVA+BIG_SINK))
#define CLOCK (*(volatile u64 *)0x8f020)
#define FONT ((const volatile u8 *)0xb000)
#define MOUSE_X (*(volatile u64 *)0x61448)
#define MOUSE_Y (*(volatile u64 *)0x61450)
#define MOUSE_B (*(volatile u32 *)0x6141c)
#define PW 12u
#define PH 18u
enum {ROOT,DATOS,MODULOS,NUCLEO,SISTEMA,VIEWS};
enum {DATA_OK,DATA_NO_DISK,DATA_NO_FORMAT};
/* menu: the right button's menu is open at menu_x, menu_y; open_name: the file to give to the editor. */
struct Ctx {u32 closing,view,sel,top,count,px,py,under_on,s,data,dirty,buttons,click_row,ask,menu,menu_x,menu_y,menu_sel;u64 mx,my,click_at;char nm[100],ty[24],sz[24],msg[80],path[96],open_name[100];u32 under[PW*PH];u16 order[MAX_FILES];};
enum {XI_OPEN,XI_COPY,XI_DEL,XMENU};
_Static_assert(sizeof(struct Ctx)<0x6000,"context leaves room for the stack");
_Static_assert(STACK_TOP==0x60100000ull,"entry stack");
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
static u32 pk(u32 c){return (((c>>16)&255)*((1u<<V->rs)-1)/255)<<V->rp|(((c>>8)&255)*((1u<<V->gs)-1)/255)<<V->gp|((c&255)*((1u<<V->bs)-1)/255)<<V->bp;}
static void spx(u32 x,u32 y,u32 c){if(x>=V->width||y>=V->height)return;volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));for(u32 i=0;i<V->bpp/8;i++)p[i]=(u8)(c>>(i*8));}
static u32 gpx(u32 x,u32 y){if(x>=V->width||y>=V->height)return 0;const volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));u32 c=0;for(u32 i=0;i<V->bpp/8;i++)c|=(u32)p[i]<<(i*8);return c;}
static void rect(u32 x,u32 y,u32 w,u32 h,u32 rgb){
 if(x>=V->width||y>=V->height)return;if(w>V->width-x)w=V->width-x;if(h>V->height-y)h=V->height-y;u32 c=pk(rgb);
 for(u32 j=0;j<h;j++){if(V->bpp==32){u32 *d=(void *)(V->virt+(u64)(y+j)*V->pitch+(u64)x*4);u64 n=w;__asm__ volatile("rep stosl":"+D"(d),"+c"(n):"a"(c):"memory");}else for(u32 i=0;i<w;i++)spx(x+i,y+j,c);}
}
static void glyph8(u32 x,u32 y,u8 ch,u32 c){u32 s=CTX->s;for(u32 r=0;r<16;r++){u8 bits=FONT[(u32)ch*16+r];for(u32 k=0;k<8;k++)if(bits&(128>>k))for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)spx(x+k*s+b,y+r*s+a,c);}}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
/* Text with a limit in characters: what does not fit ends in two dots. */
static void str(u32 x,u32 y,const char *t,u32 rgb,u32 max){u32 c=pk(rgb),n=slen(t),s=CTX->s;for(u32 i=0;i<n&&i<max;i++){u8 ch=(u8)t[i];if(n>max&&i+2>=max)ch='.';glyph8(x+i*8*s,y,ch,c);}}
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
#define BTN_OPEN (V->width-3*BTN_W-20*S_)
#define BTN_COPY (V->width-2*BTN_W-14*S_)
#define BTN_DEL (V->width-BTN_W-8*S_)
#define ASK_W (480*S_)
#define ASK_H (136*S_)
#define ASK_X ((V->width-ASK_W)/2)
#define ASK_Y ((V->height-ASK_H)/2)
#define ASK_BY (ASK_Y+ASK_H-38*S_)
#define ASK_YES (ASK_X+ASK_W-2*BTN_W-24*S_)
#define ASK_NO (ASK_X+ASK_W-BTN_W-14*S_)
static u32 visible(void){return (V->height-LIST_Y-SH)/RH;}
/* ---- The folders' contents ---- */
static char low(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static int ends(const char *n,const char *e){u32 a=slen(n),b=slen(e);if(a<b)return 0;for(u32 i=0;i<b;i++)if(low(n[a-b+i])!=e[i])return 0;return 1;}
static void copy(char *d,const char *s,u32 max){u32 i=0;while(s[i]&&i<max-1){d[i]=s[i];i++;}d[i]=0;}
static void kilobytes(char *out,u64 bytes){u64 k=(bytes+1023)/1024;char b[32];u32 n=0,dig=0;do{if(dig&&dig%3==0)b[n++]='.';b[n++]=(char)('0'+k%10);k/=10;dig++;}while(k);u32 o=0;while(n)out[o++]=b[--n];out[o++]=' ';out[o++]='K';out[o++]='B';out[o]=0;}
static const volatile struct PackHeader *pack(void){return (const void *)(BIG_KVA+BIG_PACK);}
static const volatile struct PackEntry *entries(void){return (const void *)(BIG_KVA+BIG_PACK+64);}
static void pack_name(char *out,u32 i){const volatile struct PackEntry *e=entries()+i;u32 k=0;for(;k<12&&e->name[k];k++)out[k]=e->name[k];out[k]=0;}
/* Names on the disk are shown in ASCII: the screen font is not UTF-8. */
static void disk_name(char *out,u32 i){const char *n=DIR[i].name;u32 o=0;for(u32 k=0;k<95&&n[k];k++){u8 c=(u8)n[k];if(c>=0x80&&c<0xc0)continue;out[o++]=c<32||c>=0x80?'?':(char)c;}out[o]=0;}
/* Inside Datos, names with '/' make folders: "IA/Investigado/tema.txt" shows IA, then Investigado.
 * order[] keeps DIR indexes; FOLDER_BIT marks a row that stands for the folder of that entry. */
#define FOLDER_BIT 0x8000u
static u32 plen(void){return slen(CTX->path);}
static int in_path(u32 i){const char *n=DIR[i].name,*p=CTX->path;while(*p)if(*n++!=*p++)return 0;return 1;}
/* The piece of entry i shown at this level, and whether it is a folder. */
static int piece(char *out,u32 i){char full[100];disk_name(full,i);u32 k=plen(),o=0;while(full[k]&&full[k]!='/'&&o<99)out[o++]=full[k++];out[o]=0;return full[k]=='/';}
static void data_type(char *t,const char *n){
 copy(t,ends(n,".gguf")?"Modelo de IA":ends(n,".espera")?"M\xa2" "dulos firmados":ends(n,".cfg")?"Configuraci\xa2n":ends(n,".txt")?"Texto":ends(n,".png")||ends(n,".jpg")||ends(n,".gif")?"Imagen":ends(n,".bin")?"Binario":"Archivo",24);
}
/* Fills the context's name, type and size for one row; 1 when the row is a folder. */
static int row(u32 i){
 struct Ctx *x=CTX;x->ty[0]=x->sz[0]=0;
 switch(x->view){
  case ROOT:copy(x->nm,FOLDERS[i],100);copy(x->ty,"Carpeta de archivos",24);return 1;
  case DATOS:{u32 k=x->order[i]&~FOLDER_BIT;if(x->order[i]&FOLDER_BIT){piece(x->nm,k);copy(x->ty,"Carpeta de archivos",24);return 1;}piece(x->nm,k);data_type(x->ty,x->nm);kilobytes(x->sz,DIR[k].bytes);return 0;}
  case MODULOS:{u32 k=x->order[i];pack_name(x->nm,k);copy(x->ty,ends(x->nm,".mod")?"M\xa2" "dulo":ends(x->nm,".app")?"Aplicaci\xa2n":"Binario",24);kilobytes(x->sz,entries()[k].bytes);return 0;}
  case NUCLEO:copy(x->nm,CORE[i].n,100);copy(x->ty,CORE[i].t,24);copy(x->sz,CORE[i].z,24);return 0;
  default:copy(x->nm,SYSTEM[i].n,100);copy(x->ty,SYSTEM[i].t,24);copy(x->sz,SYSTEM[i].z,24);return 0;
 }
}
static int before(const char *a,const char *b){for(;;a++,b++){char p=low(*a),q=low(*b);if(p!=q)return (u8)p<(u8)q;if(!p)return 0;}}
static void row_name(char *o,u16 v){if(CTX->view==DATOS)piece(o,v&~FOLDER_BIT);else pack_name(o,v);}
/* Folders first, then by name. */
static int goes_before(u16 a,u16 b,const char *na,const char *nb){if((a^b)&FOLDER_BIT)return (a&FOLDER_BIT)!=0;return before(na,nb);}
static void sort_names(void){
 struct Ctx *x=CTX;char a[100],b[100];
 for(u32 i=1;i<x->count;i++){u16 v=x->order[i];row_name(a,v);u32 j=i;
  while(j){row_name(b,x->order[j-1]);if(!goes_before(v,x->order[j-1],a,b))break;x->order[j]=x->order[j-1];j--;}
  x->order[j]=v;}
}
static void list_datos(void){
 struct Ctx *x=CTX;if(x->data!=DATA_OK)return;char a[100],b[100];
 for(u32 i=0;i<MAX_FILES;i++){if(!DIR[i].used||!in_path(i))continue;
  if(!piece(a,i)){x->order[x->count++]=(u16)i;continue;}
  /* One row per folder, however many files it holds. */
  int seen=0;for(u32 r=0;r<x->count&&!seen;r++)if(x->order[r]&FOLDER_BIT){piece(b,x->order[r]&~FOLDER_BIT);seen=same(a,b);}
  if(!seen)x->order[x->count++]=(u16)(i|FOLDER_BIT);}
 sort_names();
}
static void open_view(u32 v){
 struct Ctx *x=CTX;u32 from=x->view;x->view=v;x->sel=0;x->top=0;x->count=0;
 if(v==ROOT){x->count=4;if(from!=ROOT)x->sel=from-1;}
 else if(v==DATOS)list_datos();
 else if(v==MODULOS){u32 n=pack()->count;for(u32 i=0;i<n&&i<32;i++)x->order[x->count++]=(u16)i;sort_names();}
 else x->count=v==NUCLEO?5:3;
 x->click_row=~0u;x->dirty=2;
}
/* ---- Painting ---- */
static void num_str(char *o,u32 v){char b[12];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)*o++=b[--n];*o=0;}
static void paint_list(void){
 struct Ctx *x=CTX;u32 s=S_,W=V->width,vis=visible(),bar=x->count>vis?BAR_W:0;
 rect(NW,LIST_Y,W-NW,V->height-LIST_Y-SH,C_WIN);
 u32 right=W-14*s-bar,tx=right-(14+20)*8*s,nx=NW+34*s,max=tx>nx+16*s?(tx-nx)/(8*s)-1:1;
 for(u32 r=0;r<vis&&x->top+r<x->count;r++){
  u32 i=x->top+r,y=LIST_Y+r*RH;int dir=row(i);
  if(i==x->sel)rect(NW+4*s,y,W-NW-8*s-bar,RH-s,C_SEL);
  u32 ty=y+(RH-16*s)/2;if(dir)folder(NW+12*s,ty);else file(NW+12*s,ty);
  str(nx,ty,x->nm,C_TEXT,max);str(tx,ty,x->ty,C_SOFT,20);
  u32 n=slen(x->sz);if(n)str(right-n*8*s,ty,x->sz,C_SOFT,14);
 }
 if(!x->count&&x->view==DATOS)str(nx,LIST_Y+8*s,x->data==DATA_NO_DISK?"No hay partici\xa2n de datos en este disco":x->data==DATA_NO_FORMAT?"Disco de datos sin formato":"Esta carpeta est\xa0 vac\xa1" "a",C_SOFT,50);
 if(bar){u32 h=vis*RH,thumb=h*vis/x->count,y=LIST_Y+(u32)((u64)h*x->top/x->count);rect(W-bar,LIST_Y,bar,h,C_NAV);rect(W-bar+2*s,y,bar-4*s,thumb<20*s?20*s:thumb,C_LINE);}
 /* Status bar */
 u32 sy=V->height-SH;rect(0,sy,W,SH,C_BAR);char c[24];num_str(c,x->count);u32 n=slen(c);c[n]=' ';copy(c+n+1,x->count==1?"elemento":"elementos",16);
 str(10*s,sy+(SH-16*s)/2,c,C_SOFT,20);
 if(x->msg[0])str(150*s,sy+(SH-16*s)/2,x->msg,C_TEXT,70);
 const char *help=x->view==DATOS?"Intro abre, C copia, B borra, clic derecho: men\xa3":"Flechas, Intro abre, Retroceso sube, Esc sale";u32 hl=slen(help);if(W>(hl+24)*8*s)str(W-(hl+1)*8*s,sy+(SH-16*s)/2,help,C_SOFT,hl);
}
static void button(u32 bx,u32 by,const char *t,u32 back,u32 fore){u32 s=S_,h=BTN_H;rect(bx,by,BTN_W,h,C_LINE);rect(bx+s,by+s,BTN_W-2*s,h-2*s,back);str(bx+(BTN_W-slen(t)*8*s)/2,by+(h-16*s)/2,t,fore,12);}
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
 struct Ctx *x=CTX;u32 s=S_,W=V->width;
 /* Title bar */
 rect(0,0,W,TH,C_BAR);folder(10*s,(TH-16*s)/2);str(34*s,(TH-16*s)/2,"Explorador de archivos",C_TEXT,40);
 rect(W-44*s,0,44*s,TH,C_CLOSE);glyph8(W-26*s,(TH-16*s)/2,'X',pk(0xffffff));
 /* Address */
 rect(0,TH,W,AH,C_WIN);rect(0,TH+AH-s,W,s,C_LINE);drive(10*s,TH+(AH-16*s)/2);
 u32 ay=TH+(AH-16*s)/2,ax=34*s;str(ax,ay,"SYSTEM AI (C:)",C_TEXT,20);ax+=15*8*s;
 if(x->view!=ROOT){str(ax,ay,">",C_SOFT,1);ax+=2*8*s;str(ax,ay,FOLDERS[x->view-1],C_TEXT,10);ax+=(slen(FOLDERS[x->view-1])+1)*8*s;
  /* The folders opened inside Datos. */
  if(x->view==DATOS){const char *p=x->path;while(*p){char seg[40];u32 k=0;while(*p&&*p!='/'&&k<39)seg[k++]=*p++;seg[k]=0;if(*p=='/')p++;str(ax,ay,">",C_SOFT,1);ax+=2*8*s;str(ax,ay,seg,C_TEXT,39);ax+=(k+1)*8*s;}}}
 /* Navigation pane */
 rect(0,TH+AH,NW,V->height-TH-AH-SH,C_NAV);rect(NW-s,TH+AH,s,V->height-TH-AH-SH,C_LINE);
 for(u32 i=0;i<6;i++){
  u32 y=NAV_Y+i*RH,ty=y+(RH-16*s)/2;
  if(i==0){rect(10*s,ty+3*s,16*s,10*s,C_SOFT);rect(12*s,ty+5*s,12*s,6*s,C_HEAD);str(34*s,ty,"Este equipo",C_TEXT,20);continue;}
  if(i-1==x->view)rect(4*s,y,NW-9*s,RH-s,C_SEL);
  if(i==1){drive(18*s,ty);str(42*s,ty,"SYSTEM AI (C:)",C_TEXT,18);}
  else{folder(26*s,ty);str(50*s,ty,FOLDERS[i-2],C_TEXT,16);}
 }
 /* Column heads: the disk's directory keeps no dates, so there is no date column. */
 u32 bar=x->count>visible()?BAR_W:0,right=W-14*s-bar,tx=right-(14+20)*8*s,hy=TH+AH;
 rect(NW,hy,W-NW,HH,C_WIN);rect(NW,hy+HH-s,W-NW,s,C_LINE);u32 ty=hy+(HH-16*s)/2;
 str(NW+34*s,ty,"Nombre",C_SOFT,10);str(tx,ty,"Tipo",C_SOFT,10);str(right-6*8*s,ty,"Tama\xa4o",C_SOFT,10);
 if(x->view==DATOS&&x->data==DATA_OK){button(BTN_OPEN,BTN_Y,"Abrir",C_NAV,C_TEXT);button(BTN_COPY,BTN_Y,"Copiar",C_NAV,C_TEXT);button(BTN_DEL,BTN_Y,"Borrar",C_NAV,C_TEXT);}
 paint_list();
 if(x->ask)paint_ask();
}
/* ---- The right button's menu ---- */
#define MRH (22*S_)
#define MW (28*8*S_+24*S_)
static int is_file_row(void){struct Ctx *x=CTX;return x->view==DATOS&&x->data==DATA_OK&&x->count&&!(x->order[x->sel]&FOLDER_BIT);}
static int xmenu_ok(u32 i){struct Ctx *x=CTX;if(i==XI_OPEN)return x->count!=0;return is_file_row();}
static const char *xmenu_text(u32 i){return i==XI_OPEN?(is_file_row()?"Abrir con el editor":"Abrir"):i==XI_COPY?"Copiar":"Borrar";}
static void paint_menu(void){
 struct Ctx *x=CTX;u32 s=S_,mx=x->menu_x,my=x->menu_y,h=XMENU*MRH+8*s;
 rect(mx+3*s,my+3*s,MW,h,C_LINE);rect(mx,my,MW,h,C_SOFT);rect(mx+s,my+s,MW-2*s,h-2*s,C_WIN);
 for(u32 i=0;i<XMENU;i++){u32 y=my+4*s+i*MRH;int ok=xmenu_ok(i);if(i==x->menu_sel&&ok)rect(mx+3*s,y,MW-6*s,MRH,C_HEAD);
  str(mx+12*s,y+3*s,xmenu_text(i),ok?C_TEXT:0xa8a8a8u,22);
  const char *key=i==XI_OPEN?"Intro":i==XI_COPY?"C":"B";str(mx+MW-12*s-slen(key)*8*s,y+3*s,key,C_SOFT,6);}
}
static u32 menu_item(u32 px,u32 py){struct Ctx *x=CTX;u32 s=S_;if(px<x->menu_x||px>=x->menu_x+MW||py<x->menu_y+4*s)return ~0u;u32 i=(py-x->menu_y-4*s)/MRH;return i<XMENU?i:~0u;}
static void menu_open(u32 px,u32 py){struct Ctx *x=CTX;u32 h=XMENU*MRH+8*S_;x->menu_x=px+MW+8<V->width?px:V->width-MW-8;x->menu_y=py+h+8<V->height?py:V->height-h-8;x->menu=1;x->menu_sel=~0u;x->dirty=2;}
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
  for(u32 i=dot;i<len&&k<95;i++)o[k++]=n[i];o[k]=0;if(dir_find(o)==MAX_FILES)return 1;}
 return 0;
}
static int esc_pressed(void){
 ((void(*)(u32,u64))FRAME_ENTRY)(13,0);volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;int esc=0;
 while(*tail!=*head){if(ring[*tail]==0x01)esc=1;*tail=(*tail+1)&63;}return esc;
}
static void copy_file(u32 k,u32 at){
 struct Disk d;if(!disk_open(&d)){say("No se puede abrir el disco");return;}
 if(!super_ok(&d)||!dir_load(&d)||!DIR[k].used){disk_close(&d);say("Disco de datos no disponible");return;}
 char name[96];u64 bytes=DIR[k].bytes,from=DIR[k].lba,sectors=(bytes+511)/512;if(!sectors)sectors=1;
 const char *fail=0;u32 slot=MAX_FILES;for(u32 i=0;i<MAX_FILES;i++)if(!DIR[i].used){slot=i;break;}
 u64 to=0;
 if(slot==MAX_FILES||!copy_name(name,DIR[k].name))fail="El directorio est\xa0 lleno";
 else{to=alloc(&d,sectors);if(!to)fail="No hay sitio en el disco para la copia";}
 const u32 per=BUF_BYTES/512;
 for(u64 i=0;!fail&&i<sectors;i+=per){
  u32 c=sectors-i>per?per:(u32)(sectors-i);
  if(!blk(&d,BUF,from+i,c,0))fail="Error de lectura: no se ha copiado";
  else if(!blk(&d,BUF,to+i,c,1))fail="Error de escritura: no se ha copiado";
  else if(esc_pressed())fail="Copia cancelada";
  else{char m[40];num_str(m,(u32)((i+c)*100/sectors));copy(m+slen(m)," % copiado (Esc cancela)",30);say(m);repaint();}
 }
 /* The directory last: until here nothing shows, and a power cut leaves no half copy. */
 if(!fail){struct Entry *e=&DIR[slot];zero(e,sizeof(*e));move(e->name,name,slen(name));e->lba=to;e->bytes=bytes;e->used=1;if(!dir_put(&d,slot))fail="Error escribiendo el directorio";}
 disk_close(&d);reopen_datos(at);say(fail?fail:"Copia hecha");
}
static void delete_file(u32 k,u32 at){
 struct Disk d;if(!disk_open(&d)){say("No se puede abrir el disco");return;}
 const char *fail="Disco de datos no disponible";
 if(super_ok(&d)&&dir_load(&d)&&DIR[k].used){DIR[k].used=0;fail=dir_put(&d,k)?0:"Error de escritura: no se ha borrado";}
 disk_close(&d);reopen_datos(at);say(fail?fail:"Archivo borrado");
}
static int can_edit(void){struct Ctx *x=CTX;if(x->view!=DATOS||x->data!=DATA_OK||!x->count)return 0;if(x->order[x->sel]&FOLDER_BIT){say("Copiar y borrar solo van con archivos, no con carpetas");return 0;}return 1;}
static void ask_delete(void){struct Ctx *x=CTX;if(!can_edit())return;x->ask=(u32)x->order[x->sel]+1;x->dirty=2;}
static void ask_end(int yes){struct Ctx *x=CTX;u32 k=x->ask-1;x->ask=0;x->dirty=2;if(yes)delete_file(k,x->sel);}
static void do_copy(void){struct Ctx *x=CTX;if(can_edit())copy_file(x->order[x->sel],x->sel);}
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
 if(x->view==MODULOS||x->view==NUCLEO||x->view==SISTEMA)say("Es parte del sistema: no se abre con el editor");
}
static void menu_do(u32 i){struct Ctx *x=CTX;x->menu=0;x->dirty=2;if(i>=XMENU||!xmenu_ok(i))return;if(i==XI_OPEN)activate();else if(i==XI_COPY)do_copy();else ask_delete();}
/* Returns 1 to leave. */
static int keys(void){
 struct Ctx *x=CTX;volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;
 while(*tail!=*head){u8 k=ring[*tail];*tail=(*tail+1)&63;u32 vis=visible();
  if(x->ask){if(k==0x1f)ask_end(1);else if(k==0x01||k==0x31)ask_end(0);continue;}
  if(x->menu&&k<0x80){
   if(k==0x01){x->menu=0;x->dirty=2;}
   else if(k==0x48||k==0x50){u32 s=x->menu_sel,n=0;do{s=k==0x50?(s>=XMENU-1?0:s+1):(s==0||s>=XMENU?XMENU-1:s-1);n++;}while(!xmenu_ok(s)&&n<XMENU);x->menu_sel=s;x->dirty=x->dirty?x->dirty:1;}
   else if(k==0x1c)menu_do(x->menu_sel);
   if(x->open_name[0])return 1;continue;}
  if(k<0x80&&x->msg[0]){x->msg[0]=0;x->dirty=x->dirty?x->dirty:1;}
  switch(k){
   case 0x2e:do_copy();break;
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
 struct Ctx *x=CTX;u32 s=S_,W=V->width,H=V->height;
 if(x->ask){if(my>=ASK_BY&&my<ASK_BY+BTN_H){if(mx>=ASK_YES&&mx<ASK_YES+BTN_W)ask_end(1);else if(mx>=ASK_NO&&mx<ASK_NO+BTN_W)ask_end(0);}return 0;}
 x->msg[0]=0;x->dirty=x->dirty?x->dirty:1;
 if(my<TH){if(mx>=W-44*s){CTX->closing=1;return 1;}return 0;}
 if(x->view==DATOS&&x->data==DATA_OK&&my>=BTN_Y&&my<BTN_Y+BTN_H){if(mx>=BTN_OPEN&&mx<BTN_OPEN+BTN_W){activate();return x->open_name[0]!=0;}if(mx>=BTN_COPY&&mx<BTN_COPY+BTN_W){do_copy();return 0;}if(mx>=BTN_DEL&&mx<BTN_DEL+BTN_W){ask_delete();return 0;}}
 if(my<TH+AH){go_up();return 0;}
 if(my>=H-SH)return 0;
 if(mx<NW){if(my>=NAV_Y){u32 i=(my-NAV_Y)/RH;if(i>=1&&i<=VIEWS&&(i-1!=x->view||x->path[0])){x->path[0]=0;open_view(i-1);}}return 0;}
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
 if(mx>=NW&&my>=LIST_Y&&my<V->height-SH){u32 r=(my-LIST_Y)/RH,i=x->top+r;if(r<visible()&&i<x->count)select(i);}
 if(mx>=NW&&my>=TH+AH)menu_open(mx,my);
}
static int mouse(void){
 struct Ctx *x=CTX;u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=(int64_t)(mx-x->mx),dy=(int64_t)(my-x->my);x->mx=mx;x->my=my;
 if(dx||dy){int64_t nx=(int64_t)x->px+dx,ny=(int64_t)x->py-dy;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=V->width)nx=V->width-1;if(ny>=V->height)ny=V->height-1;pointer_hide();x->px=(u32)nx;x->py=(u32)ny;pointer_show();
  if(x->menu){u32 s=menu_item(x->px,x->py);if(s!=x->menu_sel){x->menu_sel=s;x->dirty=x->dirty?x->dirty:1;}}}
 /* Bit 0 the left button, bit 1 the right one. */
 u32 b=MOUSE_B,pressed=b&~x->buttons&1,right=b&~x->buttons&2;x->buttons=b;
 if(x->menu){if(pressed||right){u32 s=menu_item(x->px,x->py);x->menu=0;x->dirty=2;if(pressed)menu_do(s);}return x->open_name[0]!=0;}
 if(right){right_click(x->px,x->py);return 0;}
 return pressed?click(x->px,x->py):0;
}
static void loop(void){
 u64 serviced=0;
 for(;;){
  u64 now=CLOCK;
  /* The USB keyboard and mouse are polled by the frame service, as in SERVICIO.MOD. */
  if(now!=serviced){serviced=now;((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
  if(keys()||mouse())return;
  repaint();__asm__ volatile("hlt");
 }
}
static void screen_copy(int restore){
 u32 pitch=V->pitch,h=V->height;
 for(u32 j=0;j<h;j++){u8 *fb=(void *)(V->virt+(u64)j*pitch),*m=SAVED+(u64)j*pitch;u64 n=pitch;if(restore){__asm__ volatile("rep movsb":"+D"(fb),"+S"(m),"+c"(n)::"memory");}else{__asm__ volatile("rep movsb":"+D"(m),"+S"(fb),"+c"(n)::"memory");}}
}
/* Opened from the lamas (monitor/lama_link.h): back on Archivos, pressing F4 as a person would. */
static void back_to_lamas(void){
 u64 ui=*(volatile u64 *)0x95f8ull;if(!ui)return;volatile u32 *m=(void *)(ui+3840);if(m[0]!=0x31414d4cu)return;
 m[2]=1;m[8]=0;volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;
 ring[*head]=0x3e;*head=(*head+1)&63;ring[*head]=0xbe;*head=(*head+1)&63;
}
/* Put away, the explorer keeps the folder it was on (disco/estado.h); its X closes it for good. */
struct XKept {u32 view,sel,top;char path[96];};
static void x_keep(void){struct Ctx *x=CTX;if(x->closing||x->open_name[0]){if(x->closing)slot_drop(SLOT_ARCHIVOS);return;}
 struct XKept k;zero(&k,sizeof(k));k.view=x->view;k.sel=x->sel;k.top=x->top;move(k.path,x->path,96);slot_put(SLOT_ARCHIVOS,"Explorador","archivos",&k,sizeof(k));}
static void x_resume(void){struct Ctx *x=CTX;struct XKept k;if(!slot_get(SLOT_ARCHIVOS,&k,sizeof(k)))return;
 if(k.view==DATOS&&x->data!=DATA_OK)return;move(x->path,k.path,96);x->path[95]=0;open_view(k.view);x->top=k.top;select(k.sel);}
__attribute__((used,noinline)) static u64 archivos_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"archivos");int from_lama=word(&arg,"lama");
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Archivos: no disponible desde aqui\n");return 1;}
 if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC){text("Archivos: sin pantalla grafica\n");return 1;}
 if((u64)V->pitch*V->height>BIG_SINK_BYTES){text("Archivos: pantalla demasiado grande\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=V->width>=1600?2:1;x->data=DATA_NO_DISK;
 struct Disk d;if(disk_open(&d)){x->data=DATA_NO_FORMAT;if(super_ok(&d)&&dir_load(&d))x->data=DATA_OK;disk_close(&d);}
 x->px=V->width/2;x->py=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=MOUSE_B;
 *(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 screen_copy(0);x->view=ROOT;open_view(ROOT);
 /* "archivos CARPETA/": back from the editor, on the folder of Datos it came from. */
 if(arg[0]=='.'&&!arg[1]&&x->data==DATA_OK){x->path[0]=0;open_view(DATOS);}
 else if(!*arg)x_resume();
 else if(*arg&&x->data==DATA_OK){u32 n=0;while(arg[n]&&n<sizeof(x->path)-2){x->path[n]=arg[n];n++;}if(n&&x->path[n-1]!='/')x->path[n++]='/';x->path[n]=0;open_view(DATOS);if(!x->count&&x->path[0]){x->path[0]=0;open_view(DATOS);}}
 __asm__ volatile("sti");loop();__asm__ volatile("cli");
 screen_copy(1);*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 x_keep();
 /* A file to open: "editor archivos NAME", typed at the console by MONDAT.BIN (ia/ia.h, RUN_LINE_VA). */
 if(x->open_name[0]){volatile struct RunLine *r=(void *)RUN_LINE_VA;u32 k=0;const char *p=from_lama?"editor archivos lama ":"editor archivos ";while(*p)r->line[k++]=*p++;
  for(u32 i=0;x->open_name[i]&&k<RUN_LINE_BYTES-1;i++)r->line[k++]=x->open_name[i];r->line[k]=0;r->magic=RUN_LINE_MAGIC;}
 else if(from_lama)back_to_lamas();
 return 1;
}
/* Own stack, as SERVICIO.MOD: the frame service called from the loop uses the protocol stack. */
__attribute__((naked,section(".text.entry"))) u64 archivos_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall archivos_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
