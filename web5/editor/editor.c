/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* EDITOR.MOD: the text editor, started with the console word "editor" [NAME] or from
 * Aplicaciones > Editor de texto. Phase 1 of the user's plan: plain text with the Spanish keyboard
 * (dead keys for accents, ñ, ç, ¡¿), selection by keyboard and mouse, copy, cut, paste, undo, and
 * documents opened from and saved to the data disk ("Documentos/NAME.txt", Latin-1). Fonts, colours,
 * spelling, pictures, shapes and charts come in later phases. It takes the whole screen and gives it
 * back as it was. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
static void edit_capture(unsigned c);
#define PUT_HOOK(c) edit_capture(c)
/* While the editor is on screen the kernel console must not draw over it: disk messages go to the
 * status bar instead. The flag is the first field of the context. */
#define PUT_ALLOWED (!*(volatile unsigned *)0x600f0000ull)
#include "../disco/core.h"
#include "../disco/estado.h"
#include "../frame/include/frame68.h"
#include "../ia/ia.h"
typedef int32_t s32;typedef int64_t s64;
#define V ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)
#define CTX ((struct Ctx *)(BIG_KVA+0xf0000ull))
#define STACK_TOP (BIG_KVA+0x100000ull)
_Static_assert(STACK_TOP==0x60100000ull,"entry stack");
#define SAVED ((u8 *)(BIG_KVA+BIG_SINK))
#define SINK_KEEP 0x10000u
#define CLOCK (*(volatile u64 *)0x8f020)
#define FONT ((const volatile u8 *)0xb000)
#define MOUSE_X (*(volatile u64 *)0x61448)
#define MOUSE_Y (*(volatile u64 *)0x61450)
#define MOUSE_B (*(volatile u32 *)0x6141c)
#define PW 12u
#define PH 18u
/* The browser's arena is free while the browser is closed (it clears its own state at every start). */
#define EB (BIG_KVA+0x4000000ull)
#define TEXT ((u8 *)EB)
#define TEXT_CAP 0x1ff000u
#define CLIP ((u8 *)(EB+0x200000ull))
#define CLIP_CAP 0x100000u
#define UTXT ((u8 *)(EB+0x300000ull))
#define UTXT_CAP 0x100000u
#define LINES ((u32 *)(EB+0x400000ull))
#define LINES_CAP 0x80000u
#define ROWBUF ((u32 *)(EB+0x600000ull))
#define ROWBUF_PX 0x80000u
#define LIST ((u16 *)(EB+0x800000ull))
#define OPS ((struct Op *)(EB+0x810000ull))
#define OPS_CAP 8192u
_Static_assert(0x4000000ull+0x810000ull+OPS_CAP*16<0x7800000ull,"below the AI's picture");
/* The folders seen inside the folder the Open dialog shows (the disk keeps "A/B/name" names). */
#define FNAMES ((char (*)[64])(EB+0x840000ull))
#define FNAMES_CAP 512u
_Static_assert(0x4000000ull+0x840000ull+FNAMES_CAP*64<0x7800000ull,"below the AI's picture");
#define LIST_VIS 14u
#define UP_ROW 0xffffu
#define FOLDER_ROW 0x8000u
#define FOLDER "Documentos/"
enum {M_EDIT,M_OPEN,M_SAVEAS,M_ASK,M_OVERWRITE};
enum {A_NONE,A_NEW,A_OPEN,A_QUIT};
#define NBUTTONS 8u
enum {H_NONE=1000,H_CLOSE,H_NEW,H_OPEN,H_SAVE,H_SAVEAS,H_UNDO,H_CUT,H_COPY,H_PASTE};
/* The menu of the right button: what the buttons and the keys do. */
enum {MI_UNDO,MI_CUT,MI_COPY,MI_PASTE,MI_ALL,MI_OPEN,MI_SAVE,MI_SAVEAS,MI_NEW,MENU_ITEMS};
struct Op {u32 pos,len,at,ins;};
struct Ctx {
 u32 ui;
 u32 k,W,H,bar,stat,top_y,bot_y,px0,pw,pad,tx,ty,cols,rows,cw,ch,sbx,sbw;
 u32 len,cur,anc,top,nl,goal,dirty,words;
 u32 shift,ctrl,altgr,caps,e0,dead;
 u32 mode,next,lsel,ltop,lcount,ilen,fkey,quit,keep;
 u32 nops,utop,clen,merge;
 u32 ppx,ppy,under_on,buttons,drag,hover;u64 mx,my,click_at;u32 click_pos;
 u32 bx[NBUTTONS],bw[NBUTTONS];
 u32 cap_on,cap_len;char cap[96];
 char name[96],input[96],msg[96];
 /* Open dialog: the folder shown; right-button menu: open, where, which item; back to the explorer. */
 char dir[96];u32 nfold,menu,menu_x,menu_y,menu_sel,to_files,lclick_row;u64 lclick_at;
 u32 under[PW*PH];
};
_Static_assert(sizeof(struct Ctx)<0x6000,"context leaves room for the stack");
static void edit_capture(unsigned c){struct Ctx *x=CTX;if(!x->ui)return;if(c=='\n'){if(x->cap_len){x->cap[x->cap_len]=0;for(u32 i=0;i<=x->cap_len;i++)x->msg[i]=x->cap[i];x->cap_len=0;}return;}if(x->cap_len<94)x->cap[x->cap_len++]=(char)c;}
/* ---- Text: Latin-1 inside; on screen the system font, code page 437 ----
 * Code page 437 lacks most capitals with accents (Á, Í, Ó, Ú, À...): those are the plain letter with the
 * accent drawn above it. Each entry: low byte the glyph, high byte the accent (1 acute, 2 grave,
 * 3 circumflex, 4 diaeresis, 5 tilde). */
static const u16 LATIN[96]={
 ' ',0xad,0x9b,0x9c,'*',0x9d,'|',0x15,0x400|' ','c',0xa6,0xae,0xaa,'-','R','-',
 0xf8,0xf1,0xfd,'3',0x100|' ',0xe6,0x14,0xfa,',','1',0xa7,0xaf,0xac,0xab,'3',0xa8,
 0x200|'A',0x100|'A',0x300|'A',0x500|'A',0x8e,0x8f,0x92,0x80,0x200|'E',0x90,0x300|'E',0x400|'E',0x200|'I',0x100|'I',0x300|'I',0x400|'I',
 'D',0xa5,0x200|'O',0x100|'O',0x300|'O',0x500|'O',0x99,'x','O',0x200|'U',0x100|'U',0x300|'U',0x9a,0x100|'Y','P',0xe1,
 0x85,0xa0,0x83,0x500|'a',0x84,0x86,0x91,0x87,0x8a,0x82,0x88,0x89,0x8d,0xa1,0x8c,0x8b,
 'd',0xa4,0x95,0xa2,0x93,0x500|'o',0x94,0xf6,'o',0x97,0xa3,0x96,0x81,0x100|'y','p',0x98};
static const u8 ACCENT[6][2]={{0,0},{0x0c,0x18},{0x30,0x18},{0x18,0x24},{0x66,0x00},{0x32,0x4c}};
static u16 glyph_of(u8 c){return c>=0xa0?LATIN[c-0xa0]:c<0x20||c==0x7f?' ':c>=0x80?'?':c;}
static u8 glyph_code(u8 c){return (u8)glyph_of(c);}
static int is_word(u8 c){return (c>='0'&&c<='9')||(c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>=0xc0&&c!=0xd7&&c!=0xf7);}
/* ---- Pixels ---- */
static int plain(void){return V->bpp==32&&V->rp==16&&V->gp==8&&V->bp==0&&V->rs==8&&V->gs==8&&V->bs==8;}
static u32 pack_rgb(u32 c){return (((c>>16)&255)*((1u<<V->rs)-1)/255)<<V->rp|(((c>>8)&255)*((1u<<V->gs)-1)/255)<<V->gp|((c&255)*((1u<<V->bs)-1)/255)<<V->bp;}
static void spx(u32 x,u32 y,u32 c){if(x>=V->width||y>=V->height)return;volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));for(u32 i=0;i<V->bpp/8;i++)p[i]=(u8)(c>>(i*8));}
static u32 gpx(u32 x,u32 y){if(x>=V->width||y>=V->height)return 0;const volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));u32 c=0;for(u32 i=0;i<V->bpp/8;i++)c|=(u32)p[i]<<(i*8);return c;}
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
/* The pointer is lifted before anything is drawn and put back after. */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PH&&x>=3&&x<=6)return (x==3||x==6||y==PH-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++)if(shape(i,j))spx(x->ppx+i,x->ppy+j,x->under[j*PW+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;u32 b=pack_rgb(0),w=pack_rgb(0xffffff);for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++){u32 k=shape(i,j);if(k){x->under[j*PW+i]=gpx(x->ppx+i,x->ppy+j);spx(x->ppx+i,x->ppy+j,k==1?b:w);}}x->under_on=1;}
static void rect(u32 x0,u32 y0,u32 w,u32 h,u32 rgb){
 if(x0>=V->width||y0>=V->height)return;if(x0+w>V->width)w=V->width-x0;if(y0+h>V->height)h=V->height-y0;
 if(plain()){for(u32 j=0;j<h;j++){u32 *d=(void *)(V->virt+(u64)(y0+j)*V->pitch+(u64)x0*4);u64 n=w;__asm__ volatile("rep stosl":"+D"(d),"+c"(n):"a"(rgb):"memory");}return;}
 u32 c=pack_rgb(rgb);for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)spx(x0+i,y0+j,c);
}
/* System font, k times its size, straight on the screen; the string is already code page 850. */
static void fb_text(u32 x,u32 y,const char *t,u32 rgb,u32 k){
 u32 c=plain()?rgb:pack_rgb(rgb);
 for(;*t;t++,x+=8*k)for(u32 r=0;r<16;r++){u8 bits=FONT[(u32)(u8)*t*16+r];if(!bits)continue;for(u32 b=0;b<8;b++)if(bits&(128>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)spx(x+b*k+e,y+r*k+a,c);}
}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
static u32 scat(char *o,u32 k,const char *t){while(*t&&k<94)o[k++]=*t++;o[k]=0;return k;}
static u32 snum(char *o,u32 k,u32 v){char t[12];u32 n=0;do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n&&k<94)o[k++]=t[--n];o[k]=0;return k;}
/* A name in Latin-1 shown with the system font (accents on capitals are dropped there). */
static void to850(char *o,const char *t,u32 max){u32 i=0;for(;t[i]&&i+1<max;i++)o[i]=(char)glyph_code((u8)t[i]);o[i]=0;}
/* ---- Layout: line starts, with words wrapped at the page's width ---- */
static void layout(void){
 struct Ctx *x=CTX;u32 n=0,i=0,ls=0,cols=x->cols,len=x->len,words=0;int in=0;
 LINES[n++]=0;
 while(i<len){
  u8 c=TEXT[i];
  if(c=='\n'){i++;ls=i;if(n<LINES_CAP)LINES[n++]=i;continue;}
  if(i-ls>=cols){
   if(c==' '){i++;ls=i;if(n<LINES_CAP)LINES[n++]=i;continue;}
   u32 b=i;while(b>ls&&TEXT[b-1]!=' ')b--;if(b==ls)b=i;ls=b;if(n<LINES_CAP)LINES[n++]=b;continue;
  }
  i++;
 }
 for(u32 j=0;j<len;j++){int w=is_word(TEXT[j]);if(w&&!in)words++;in=w;}
 x->nl=n;x->words=words;
}
static u32 line_of(u32 pos){struct Ctx *x=CTX;u32 lo=0,hi=x->nl-1;while(lo<hi){u32 m=(lo+hi+1)/2;if(LINES[m]<=pos)lo=m;else hi=m-1;}return lo;}
static u32 line_end(u32 l){struct Ctx *x=CTX;return l+1<x->nl?LINES[l+1]:x->len;}
/* The last place the caret may stand on line l. */
static u32 line_last(u32 l){struct Ctx *x=CTX;u32 e=line_end(l);if(e>LINES[l]&&(TEXT[e-1]=='\n'||l+1<x->nl))return e-1;return e;}
static u32 pos_at(u32 l,u32 col){u32 p=LINES[l]+col,m=line_last(l);return p>m?m:p;}
/* ---- Undo: a log of insertions and deletions with their text ---- */
static void undo_reset(void){struct Ctx *x=CTX;x->nops=0;x->utop=0;x->merge=0;}
static void undo_log(u32 pos,const u8 *t,u32 n,u32 ins){
 struct Ctx *x=CTX;if(!n)return;
 if(n>UTXT_CAP){undo_reset();return;}
 if(ins&&x->merge&&x->nops){struct Op *o=&OPS[x->nops-1];if(o->ins&&o->pos+o->len==pos&&x->utop+n<=UTXT_CAP&&o->at+o->len==x->utop){move(UTXT+x->utop,t,n);x->utop+=n;o->len+=n;return;}}
 if(x->nops>=OPS_CAP||x->utop+n>UTXT_CAP)undo_reset();
 struct Op *o=&OPS[x->nops++];o->pos=pos;o->len=n;o->at=x->utop;o->ins=ins;move(UTXT+x->utop,t,n);x->utop+=n;
}
/* ---- Editing ---- */
static int ins_raw(u32 pos,const u8 *t,u32 n){
 struct Ctx *x=CTX;if(!n)return 1;if(x->len+n>TEXT_CAP){x->msg[0]=0;scat(x->msg,0,"Documento demasiado grande");return 0;}
 for(u32 i=x->len;i>pos;i--)TEXT[i-1+n]=TEXT[i-1];
 for(u32 i=0;i<n;i++)TEXT[pos+i]=t[i];x->len+=n;x->dirty=1;return 1;
}
static void del_raw(u32 pos,u32 n){struct Ctx *x=CTX;if(!n)return;move(TEXT+pos,TEXT+pos+n,x->len-pos-n);x->len-=n;x->dirty=1;}
static void insert(const u8 *t,u32 n,u32 typed){
 struct Ctx *x=CTX;u32 pos=x->cur;
 if(!ins_raw(pos,t,n))return;
 x->merge=typed;undo_log(pos,t,n,1);x->merge=typed;
 x->cur=x->anc=pos+n;
}
static void erase(u32 pos,u32 n){
 struct Ctx *x=CTX;if(!n)return;x->merge=0;undo_log(pos,TEXT+pos,n,0);del_raw(pos,n);x->cur=x->anc=pos;
}
static int has_sel(void){return CTX->cur!=CTX->anc;}
static u32 sel_a(void){return CTX->cur<CTX->anc?CTX->cur:CTX->anc;}
static u32 sel_b(void){return CTX->cur<CTX->anc?CTX->anc:CTX->cur;}
static void erase_sel(void){if(has_sel())erase(sel_a(),sel_b()-sel_a());}
static void type_text(const u8 *t,u32 n){erase_sel();insert(t,n,n==1&&t[0]!=' '&&t[0]!='\n');}
static void undo(void){
 struct Ctx *x=CTX;if(!x->nops){scat(x->msg,0,"Nada que deshacer");return;}
 struct Op *o=&OPS[--x->nops];
 if(o->ins){del_raw(o->pos,o->len);x->cur=x->anc=o->pos;}
 else{ins_raw(o->pos,UTXT+o->at,o->len);x->cur=o->pos+o->len;x->anc=o->pos;}
 x->utop=o->at;x->merge=0;
}
static void copy_sel(void){struct Ctx *x=CTX;if(!has_sel())return;u32 n=sel_b()-sel_a();if(n>CLIP_CAP)n=CLIP_CAP;move(CLIP,TEXT+sel_a(),n);x->clen=n;}
/* ---- Painting ---- */
#define C_DESK 0xdfe5eeu
#define C_PAGE 0xffffffu
#define C_INK 0x1b2333u
#define C_SEL 0xbfdbfeu
#define C_BAR 0x0f172au
#define C_BAR2 0x1e293bu
#define C_ACCENT 0x22d3eeu
static void paint_row(u32 r){
 struct Ctx *x=CTX;u32 k=x->k,w=x->pw,h=x->ch,l=x->top+r,y=x->ty+r*h;
 if(w*h>ROWBUF_PX)return;
 for(u32 i=0;i<w*h;i++)ROWBUF[i]=C_PAGE;
 if(l<x->nl){
  u32 s=LINES[l],e=line_end(l),a=sel_a(),b=sel_b(),cl=line_of(x->cur);
  for(u32 p=s;p<e;p++){
   u8 c=TEXT[p];u32 X=x->pad+(p-s)*x->cw;
   if(p>=a&&p<b){u32 ww=x->cw;for(u32 j=0;j<h;j++)for(u32 i=0;i<ww&&X+i<w;i++)ROWBUF[j*w+X+i]=C_SEL;}
   if(c=='\n')break;
   u16 gg=glyph_of(c);u8 g=(u8)gg;u32 acc=gg>>8,arow=(g>='A'&&g<='Z')||g==' '?0:3;
   for(u32 rr=0;rr<16;rr++){u8 bits=FONT[(u32)g*16+rr];if(acc&&rr>=arow&&rr<arow+2)bits|=ACCENT[acc][rr-arow];if(!bits)continue;for(u32 bb=0;bb<8;bb++)if(bits&(128>>bb))for(u32 aa=0;aa<k;aa++)for(u32 ee=0;ee<k;ee++){u32 px=X+bb*k+ee,py=2*k+rr*k+aa;if(px<w&&py<h)ROWBUF[py*w+px]=C_INK;}}
  }
  if(cl==l&&x->mode==M_EDIT){u32 X=x->pad+(x->cur-s)*x->cw;for(u32 j=k;j<h-k;j++)for(u32 i=0;i<2*k;i++)if(X+i<w)ROWBUF[j*w+X+i]=C_INK;}
 }
 pointer_hide();
 if(plain())for(u32 j=0;j<h;j++){u32 *d=(void *)(V->virt+(u64)(y+j)*V->pitch+(u64)x->px0*4);const u32 *q=ROWBUF+j*w;u64 n=w;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(n)::"memory");}
 else for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)spx(x->px0+i,y+j,pack_rgb(ROWBUF[j*w+i]));
 pointer_show();
}
static void paint_scroll(void){
 struct Ctx *x=CTX;u32 y0=x->ty,hh=x->rows*x->ch;
 pointer_hide();rect(x->sbx,y0,x->sbw,hh,0xcbd5e1u);
 u32 total=x->nl>x->rows?x->nl:x->rows,th=hh*x->rows/total;if(th<12*x->k)th=12*x->k;if(th>hh)th=hh;
 u32 ty=total>x->rows?y0+(hh-th)*x->top/(total-x->rows):y0;rect(x->sbx,ty,x->sbw,th,0x64748bu);
 pointer_show();
}
static void paint_text(void){struct Ctx *x=CTX;for(u32 r=0;r<x->rows;r++)paint_row(r);paint_scroll();}
static void paint_status(void){
 struct Ctx *x=CTX;u32 k=x->k,y=x->H-x->stat;char t[96];
 pointer_hide();rect(0,y,x->W,x->stat,C_BAR2);
 u32 l=line_of(x->cur),n=scat(t,0,"L\xa1nea ");n=snum(t,n,l+1);n=scat(t,n,", columna ");n=snum(t,n,x->cur-LINES[l]+1);n=scat(t,n,"     ");n=snum(t,n,x->words);scat(t,n," palabras");
 fb_text(12*k,y+(x->stat-16*k)/2,t,0xcbd5e1u,k);
 const char *r=x->msg[0]?x->msg:x->dirty?"Sin guardar":"Guardado";char m[96];to850(m,r,96);
 fb_text(x->W-12*k-slen(m)*8*k,y+(x->stat-16*k)/2,m,x->msg[0]?0xfde68au:x->dirty?0xfca5a5u:0x86efacu,k);
 pointer_show();
}
static const char BUTTONS_TXT[]="Nuevo\0Abrir\0Guardar\0Guardar como\0Deshacer\0Cortar\0Copiar\0Pegar\0";
static const char *button_text(u32 i){const char *t=BUTTONS_TXT;while(i--)t+=slen(t)+1;return t;}
static void paint_bar(void){
 struct Ctx *x=CTX;u32 k=x->k,bh=x->bar;
 pointer_hide();rect(0,0,x->W,bh,C_BAR);rect(0,bh-k,x->W,k,0x334155u);
 u32 bx=12*k;
 for(u32 i=0;i<NBUTTONS;i++){const char *t=button_text(i);u32 w=(slen(t)*8+16)*k,h=28*k,y=(bh-h)/2;
  /* A small gap between the file buttons and the editing ones. */
  if(i==4)bx+=10*k;x->bx[i]=bx;x->bw[i]=w;
  u32 hov=x->hover==H_NEW+i;rect(bx,y,w,h,hov?0x334155u:0x1e293bu);rect(bx,y+h-k,w,k,hov?C_ACCENT:0x475569u);
  fb_text(bx+8*k,y+(h-16*k)/2,t,0xe2e8f0u,k);bx+=w+6*k;}
 /* The title only where it fits, between the buttons and the close box. */
 char t[120],m[120];to850(m,x->name[0]?x->name:"Sin t\xa1tulo",120);u32 n=scat(t,0,"Editor de texto - ");scat(t,n,m);
 u32 room=x->W-bh>bx+24*k?x->W-bh-bx-24*k:0;const char *show=slen(t)*8*k<=room?t:slen(m)*8*k<=room?m:0;
 if(show){u32 tw=slen(show)*8*k,tx=x->W/2>tw/2?x->W/2-tw/2:0;if(tx<bx+16*k)tx=bx+16*k;fb_text(tx,(bh-16*k)/2,show,0xf8fafcu,k);}
 u32 cx=x->W-bh;rect(cx,0,bh,bh-k,x->hover==H_CLOSE?0xdc2626u:C_BAR);
 u32 c=x->hover==H_CLOSE?0xffffffu:0xcbd5e1u,m0=bh/3,m1=bh-bh/3;
 for(u32 i=m0;i<m1;i++)for(u32 t2=0;t2<2*k;t2++){u32 o=cx+i+t2;spx(o,i,pack_rgb(c));spx(cx+bh-1-i-t2,i,pack_rgb(c));}
 pointer_show();
}
static void paint_desk(void){
 struct Ctx *x=CTX;u32 k=x->k;
 pointer_hide();
 rect(0,x->bar,x->W,x->H-x->bar-x->stat,C_DESK);
 rect(x->px0+3*k,x->top_y+3*k,x->pw,x->bot_y-x->top_y,0xc3cad6u);
 rect(x->px0,x->top_y,x->pw,x->bot_y-x->top_y,C_PAGE);
 pointer_show();
}
/* ---- Dialogs, drawn over the page ---- */
static u32 dlg_lines(void){return CTX->mode==M_OPEN?LIST_VIS+1:3;}
static void dlg_geom(u32 *bx,u32 *by,u32 *bw,u32 *bh){
 struct Ctx *x=CTX;u32 k=x->k;*bw=x->pw*9/10;if(*bw>560*k)*bw=560*k;*bh=(dlg_lines()*20+76)*k;*bx=(x->W-*bw)/2;*by=x->top_y+40*k;
}
static void box(u32 *bx,u32 *by,u32 *bw,u32 *bh,u32 lines){
 struct Ctx *x=CTX;u32 k=x->k;(void)lines;dlg_geom(bx,by,bw,bh);
 pointer_hide();rect(*bx+4*k,*by+4*k,*bw,*bh,0x94a3b8u);rect(*bx,*by,*bw,*bh,0xf8fafcu);rect(*bx,*by,*bw,30*k,C_BAR);rect(*bx,*by+30*k,*bw,k,C_ACCENT);
}
/* Every dialog has buttons for the mouse; each one is the key that does the same. */
#define DLG_BTN_W(k) (100*(k))
static u32 dlg_buttons(const char **lab,u8 *key){
 switch(CTX->mode){
  case M_OPEN:lab[0]="Abrir";key[0]=0x1c;lab[1]="Subir";key[1]=0x0e;lab[2]="Cancelar";key[2]=0x01;return 3;
  case M_SAVEAS:lab[0]="Guardar";key[0]=0x1c;lab[1]="Cancelar";key[1]=0x01;return 2;
  case M_ASK:lab[0]="Guardar";key[0]=0x1f;lab[1]="No guardar";key[1]=0x31;lab[2]="Cancelar";key[2]=0x01;return 3;
  case M_OVERWRITE:lab[0]="Reemplazar";key[0]=0x1f;lab[1]="Cancelar";key[1]=0x01;return 2;
  default:return 0;
 }
}
/* Button i of n, from the right edge of the dialog. */
static void dlg_button_at(u32 i,u32 n,u32 *x0,u32 *y0,u32 *h){
 struct Ctx *x=CTX;u32 k=x->k,bx,by,bw,bh;dlg_geom(&bx,&by,&bw,&bh);
 *h=26*k;*y0=by+bh-*h-8*k;*x0=bx+bw-12*k-(n-i)*DLG_BTN_W(k)-(n-1-i)*8*k;
}
static void paint_dlg_buttons(const char *hint){
 struct Ctx *x=CTX;u32 k=x->k,bx,by,bw,bh;dlg_geom(&bx,&by,&bw,&bh);const char *lab[3];u8 key[3];u32 n=dlg_buttons(lab,key),left=bx+bw;
 for(u32 i=0;i<n;i++){u32 x0,y0,h;dlg_button_at(i,n,&x0,&y0,&h);if(x0<left)left=x0;
  rect(x0,y0,DLG_BTN_W(k),h,i?0xe2e8f0u:C_BAR2);rect(x0,y0+h-k,DLG_BTN_W(k),k,i?0x94a3b8u:C_ACCENT);
  char m[40];to850(m,lab[i],40);fb_text(x0+(DLG_BTN_W(k)-slen(m)*8*k)/2,y0+(h-16*k)/2,m,i?C_INK:0xffffffu,k);}
 if(hint&&bx+12*k+slen(hint)*8*k+8*k<=left)fb_text(bx+12*k,by+bh-27*k,hint,0x64748bu,k);
}
static void paint_dialog(void){
 struct Ctx *x=CTX;u32 k=x->k,bx,by,bw,bh;char t[120],m[120];
 if(x->mode==M_OPEN){
  box(&bx,&by,&bw,&bh,LIST_VIS+1);
  {u32 n=scat(t,0,"Abrir: Datos/");to850(m,x->dir,80);scat(t,n,m);fb_text(bx+12*k,by+7*k,t,0xffffffu,k);}
  if(!x->lcount)fb_text(bx+12*k,by+44*k,"Esta carpeta est\xa0 vac\xa1" "a",0x475569u,k);
  u32 chars=bw>140*k?(bw-140*k)/(8*k):1;
  for(u32 i=0;i<LIST_VIS&&x->ltop+i<x->lcount;i++){u32 r=x->ltop+i,e=LIST[r],yy=by+40*k+i*20*k;
   if(r==x->lsel)rect(bx+6*k,yy-2*k,bw-12*k,20*k,C_SEL);
   /* A folder is a yellow tab; a file a white sheet; ".." goes up. */
   if(e==UP_ROW||(e&FOLDER_ROW)){rect(bx+12*k,yy+3*k,6*k,2*k,0xdba32au);rect(bx+12*k,yy+4*k,14*k,10*k,0xf6c445u);}
   else{rect(bx+14*k,yy+1*k,10*k,14*k,0x64748bu);rect(bx+15*k,yy+2*k,8*k,12*k,0xffffffu);}
   u32 n;if(e==UP_ROW)n=scat(t,0,".. (subir una carpeta)");else if(e&FOLDER_ROW){to850(m,FNAMES[e&~FOLDER_ROW],64);n=scat(t,0,m);n=scat(t,n,"/");}
   else{to850(m,DIR[e].name+slen(x->dir),90);n=scat(t,0,m);}
   if(n>chars){t[chars]=0;if(chars>2){t[chars-1]='.';t[chars-2]='.';}}
   fb_text(bx+32*k,yy,t,C_INK,k);
   if(e!=UP_ROW&&!(e&FOLDER_ROW)){u64 kb=(DIR[e].bytes+1023)/1024;u32 j=snum(m,0,(u32)kb);scat(m,j," KB");fb_text(bx+bw-12*k-slen(m)*8*k,yy,m,0x64748bu,k);}}
  if(x->lcount>LIST_VIS){u32 h=LIST_VIS*20*k,th=h*LIST_VIS/x->lcount,ty=by+38*k+(u32)((u64)(h-th)*x->ltop/(x->lcount-LIST_VIS));rect(bx+bw-5*k,ty,3*k,th,0x94a3b8u);}
  paint_dlg_buttons("Doble clic o Intro abre");
 }else if(x->mode==M_SAVEAS){
  box(&bx,&by,&bw,&bh,3);fb_text(bx+12*k,by+7*k,"Guardar como",0xffffffu,k);
  fb_text(bx+12*k,by+44*k,"Nombre (se guarda en " FOLDER "):",0x334155u,k);
  rect(bx+12*k,by+66*k,bw-24*k,24*k,0xffffffu);rect(bx+12*k,by+89*k,bw-24*k,k,C_ACCENT);
  to850(m,x->input,90);u32 n=scat(t,0,m);scat(t,n,"_");fb_text(bx+16*k,by+70*k,t,C_INK,k);
  paint_dlg_buttons("Intro guarda, Esc cancela");
 }else{
  box(&bx,&by,&bw,&bh,3);
  to850(m,x->mode==M_OVERWRITE?x->input:x->name[0]?x->name:"Sin t\xedtulo",90);
  if(x->mode==M_ASK){fb_text(bx+12*k,by+7*k,"Cambios sin guardar",0xffffffu,k);u32 n=scat(t,0,"\xa8Guardar los cambios de ");n=scat(t,n,m);scat(t,n,"?");}
  else{fb_text(bx+12*k,by+7*k,"El archivo ya existe",0xffffffu,k);u32 n=scat(t,0,"\xa8Reemplazar ");n=scat(t,n,m);scat(t,n,"?");}
  fb_text(bx+12*k,by+48*k,t,C_INK,k);
  paint_dlg_buttons(x->mode==M_ASK?"S, N o Esc":"S, N o Esc");
 }
 pointer_show();
}
static void paint_all(void){paint_bar();paint_desk();paint_text();paint_status();if(CTX->mode!=M_EDIT)paint_dialog();}
/* Keeps the caret in view; returns 1 when the view moved. */
static int follow(void){
 struct Ctx *x=CTX;u32 l=line_of(x->cur),t=x->top;
 if(l<x->top)x->top=l;else if(l>=x->top+x->rows)x->top=l-x->rows+1;
 if(x->top+x->rows>x->nl&&x->nl>x->rows)x->top=x->nl-x->rows;if(x->nl<=x->rows)x->top=0;
 return t!=x->top;
}
static void refresh(void){layout();follow();paint_text();paint_status();}
/* ---- Disk ---- */
static int name_ok(const char *n){u32 l=slen(n);return l&&l<96;}
static void set_name(const char *n){struct Ctx *x=CTX;u32 i=0;for(;n[i]&&i<95;i++)x->name[i]=n[i];x->name[i]=0;}
static int ends_txt(const char *n){u32 l=slen(n);if(l<4)return 0;const char *e=n+l-4;return e[0]=='.'&&(e[1]|32)=='t'&&(e[2]|32)=='x'&&(e[3]|32)=='t';}
/* UTF-8 written elsewhere becomes Latin-1, but only when every byte above 127 is valid UTF-8: a Latin-1
 * text with accents stays as it is. CR LF becomes LF; a tab becomes a space. */
static u32 utf8_len(u32 i){u8 c=TEXT[i];u32 n=c>=0xf0&&c<0xf5?3:c>=0xe0?2:c>=0xc2&&c<0xe0?1:0;if(c>=0xf5||(c>=0x80&&c<0xc2))return 0;if(i+n>=CTX->len)return 0;for(u32 j=1;j<=n;j++)if((TEXT[i+j]&0xc0)!=0x80)return 0;return n;}
static void normalise(void){
 struct Ctx *x=CTX;u32 n=x->len,o=0;int utf=0;
 for(u32 i=0;i<n;i++){if(TEXT[i]<0x80)continue;u32 m=utf8_len(i);if(!m){utf=0;break;}utf=1;i+=m;}
 for(u32 i=0;i<n;i++){u8 c=TEXT[i];
  if(utf&&c>=0x80){u32 m=utf8_len(i);if(m==1)TEXT[o++]=(u8)(((c&0x1f)<<6)|(TEXT[i+1]&0x3f));else TEXT[o++]='?';i+=m;continue;}
  if(c=='\r'){if(i+1<n&&TEXT[i+1]=='\n')continue;c='\n';}
  if(c=='\t')c=' ';
  TEXT[o++]=c;}
 x->len=o;
}
static void doc_new(void){struct Ctx *x=CTX;x->len=0;x->cur=x->anc=0;x->top=0;x->name[0]=0;x->dirty=0;undo_reset();x->msg[0]=0;layout();}
static int doc_load(const char *name){
 struct Ctx *x=CTX;struct Disk d;x->msg[0]=0;
 if(!disk_open(&d))return -1;
 if(!super_ok(&d)||!dir_load(&d)){disk_close(&d);scat(x->msg,0,"Disco de datos sin formato");return -1;}
 u32 i=dir_find(name);if(i==MAX_FILES){disk_close(&d);scat(x->msg,0,"No existe ese documento");return 0;}
 u64 bytes=DIR[i].bytes;if(bytes>TEXT_CAP){disk_close(&d);scat(x->msg,0,"Documento demasiado grande (2 MB como mucho)");return -1;}
 u64 sec=(bytes+511)/512;int ok=1;
 /* A model, a module or a picture is not text: its first 32 KB are looked at before the page is
  * replaced, and a zero byte means it is not. The open document stays as it was. */
 {u32 look=bytes<32768?(u32)bytes:32768u,ls=(look+511)/512;u8 *probe=(u8 *)ROWBUF;
  if(ls&&!blk(&d,probe,DIR[i].lba,ls,0)){disk_close(&d);scat(x->msg,0,"Error de lectura");return -1;}
  for(u32 j=0;j<look;j++)if(!probe[j]){disk_close(&d);scat(x->msg,0,"No es un archivo de texto: el editor no puede abrirlo");return -1;}}
 for(u64 s=0;s<sec&&ok;s+=2048){u32 c=sec-s>2048?2048:(u32)(sec-s);ok=blk(&d,TEXT+s*512,DIR[i].lba+s,c,0);}
 disk_close(&d);
 if(!ok){x->len=0;scat(x->msg,0,"Error de lectura");layout();return -1;}
 x->len=(u32)bytes;normalise();x->cur=x->anc=0;x->top=0;set_name(name);x->dirty=0;undo_reset();layout();
 scat(x->msg,0,"Documento abierto");return 1;
}
static int doc_save(const char *name){
 struct Ctx *x=CTX;struct Disk d;x->msg[0]=0;
 if(!disk_open(&d))return 0;
 if(!super_ok(&d)||!dir_load(&d)){disk_close(&d);scat(x->msg,0,"Disco de datos sin formato");return 0;}
 u32 pad=(512-x->len%512)%512;for(u32 i=0;i<pad;i++)TEXT[x->len+i]=0;
 int ok=fs_write(&d,name,TEXT,x->len);disk_close(&d);
 if(!ok){if(!x->msg[0])scat(x->msg,0,"No se ha podido guardar");return 0;}
 set_name(name);x->dirty=0;scat(x->msg,0,"Guardado en el disco de datos");return 1;
}
/* Every file of the folder x->dir of the data disk, and its folders: ".." first, then the folders,
 * then the files, each by name. */
static char lowc(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static const char *row_text(u16 e){return e&FOLDER_ROW?FNAMES[e&~FOLDER_ROW]:DIR[e].name+slen(CTX->dir);}
static int row_before(u16 a,u16 b){
 if(a==UP_ROW||b==UP_ROW)return a==UP_ROW&&b!=UP_ROW;
 if((a^b)&FOLDER_ROW)return (a&FOLDER_ROW)!=0;
 const char *p=row_text(a),*q=row_text(b);for(;;p++,q++){char c=lowc(*p),e=lowc(*q);if(c!=e)return (u8)c<(u8)e;if(!c)return 0;}
}
static void list_docs(void){
 struct Ctx *x=CTX;struct Disk d;x->lcount=0;x->lsel=0;x->ltop=0;x->nfold=0;x->lclick_row=~0u;
 if(x->dir[0])LIST[x->lcount++]=UP_ROW;
 if(!disk_open(&d))return;
 u32 dl=slen(x->dir);
 if(super_ok(&d)&&dir_load(&d))for(u32 i=0;i<MAX_FILES;i++){
  if(!DIR[i].used)continue;const char *n=DIR[i].name;u32 j=0;while(j<dl&&n[j]==x->dir[j])j++;if(j<dl)continue;
  const char *r=n+dl;u32 s=0;while(r[s]&&r[s]!='/')s++;
  if(!r[s]){LIST[x->lcount++]=(u16)i;continue;}
  /* One row per folder, however many files it holds. */
  u32 f=0;for(;f<x->nfold;f++){u32 c=0;while(c<s&&FNAMES[f][c]==r[c])c++;if(c==s&&!FNAMES[f][s])break;}
  if(f==x->nfold&&f<FNAMES_CAP&&s<63){for(u32 c=0;c<s;c++)FNAMES[f][c]=r[c];FNAMES[f][s]=0;x->nfold++;LIST[x->lcount++]=(u16)(FOLDER_ROW|f);}
 }
 disk_close(&d);
 for(u32 i=1;i<x->lcount;i++){u16 v=LIST[i];u32 j=i;while(j&&row_before(v,LIST[j-1])){LIST[j]=LIST[j-1];j--;}LIST[j]=v;}
}
static void open_select(u32 r){struct Ctx *x=CTX;if(!x->lcount)return;if(r>=x->lcount)r=x->lcount-1;x->lsel=r;if(r<x->ltop)x->ltop=r;else if(r>=x->ltop+LIST_VIS)x->ltop=r-LIST_VIS+1;paint_dialog();}
static void open_up(void){struct Ctx *x=CTX;u32 n=slen(x->dir);if(!n)return;n--;while(n&&x->dir[n-1]!='/')n--;x->dir[n]=0;list_docs();paint_all();}
static void leave_dialog(void);
/* Enter on a row: into the folder, up, or the file into the page. */
static void open_row(void){
 struct Ctx *x=CTX;if(!x->lcount)return;u16 e=LIST[x->lsel];
 if(e==UP_ROW){open_up();return;}
 if(e&FOLDER_ROW){const char *f=FNAMES[e&~FOLDER_ROW];u32 n=slen(x->dir),m=slen(f);if(n+m+2>sizeof(x->dir)){scat(x->msg,0,"Ruta demasiado larga");paint_status();return;}
  for(u32 i=0;i<m;i++)x->dir[n+i]=f[i];x->dir[n+m]='/';x->dir[n+m+1]=0;list_docs();paint_all();return;}
 char n[96];u32 i=0;for(;DIR[e].name[i]&&i<95;i++)n[i]=DIR[e].name[i];n[i]=0;
 if(doc_load(n)==1){x->mode=M_EDIT;paint_all();}else paint_status();
}
/* ---- Modes ---- */
static void enter(u32 mode){struct Ctx *x=CTX;x->mode=mode;paint_all();}
static void leave_dialog(void){CTX->mode=M_EDIT;paint_all();}
/* It opens on the folder of the document on the page, or on Documentos. */
static void start_open(void){
 struct Ctx *x=CTX;const char *n=x->name[0]?x->name:FOLDER;u32 cut=0;for(u32 i=0;n[i]&&i<95;i++)if(n[i]=='/')cut=i+1;
 for(u32 i=0;i<cut;i++)x->dir[i]=n[i];x->dir[cut]=0;list_docs();
 /* An empty Documentos (nothing saved yet): the top of the disk instead. */
 if(!x->lcount||(x->lcount==1&&LIST[0]==UP_ROW)){x->dir[0]=0;list_docs();}
 enter(M_OPEN);
}
static void start_saveas(void){
 struct Ctx *x=CTX;x->input[0]=0;x->ilen=0;
 if(x->name[0]){const char *n=x->name;u32 f=slen(FOLDER),i=0;if(slen(n)>f){u32 j=0;for(;j<f&&n[j]==FOLDER[j];j++){}if(j==f)n+=f;}for(;n[i]&&i<80;i++)x->input[i]=n[i];x->input[i]=0;x->ilen=i;}
 enter(M_SAVEAS);
}
static void run_next(void){
 struct Ctx *x=CTX;u32 a=x->next;x->next=A_NONE;
 if(a==A_NEW){doc_new();x->mode=M_EDIT;paint_all();}
 else if(a==A_OPEN)start_open();
 else if(a==A_QUIT)x->quit=1;
 else leave_dialog();
}
static void save(void){struct Ctx *x=CTX;if(!x->name[0]){start_saveas();return;}doc_save(x->name);if(x->mode!=M_EDIT)x->mode=M_EDIT;paint_status();paint_bar();}
/* Asks first when there are changes; then does a. */
static void guarded(u32 a){struct Ctx *x=CTX;x->next=a;if(x->dirty)enter(M_ASK);else run_next();}
static void saveas_confirm(int replace){
 struct Ctx *x=CTX;char full[100];u32 n=scat(full,0,FOLDER);n=scat(full,n,x->input);if(!ends_txt(full))scat(full,n,".txt");
 if(!name_ok(full)||!x->ilen){scat(x->msg,0,"Escribe un nombre");paint_status();return;}
 if(!replace&&!(x->name[0]&&same(full,x->name))){struct Disk d;int exists=0;if(disk_open(&d)){if(super_ok(&d)&&dir_load(&d))exists=dir_find(full)!=MAX_FILES;disk_close(&d);}
  if(exists){u32 i=0;for(;full[i];i++)x->input[i]=full[i];x->input[i]=0;enter(M_OVERWRITE);return;}}
 if(doc_save(full)){if(x->next!=A_NONE){run_next();return;}}
 x->mode=M_EDIT;paint_all();
}
/* ---- Keyboard: Spanish layout ---- */
static const char ROW_Q[]="qwertyuiop",ROW_A[]="asdfghjkl",ROW_Z[]="zxcvbnm";
static u8 letter(u8 k){if(k>=0x10&&k<=0x19)return (u8)ROW_Q[k-0x10];if(k>=0x1e&&k<=0x26)return (u8)ROW_A[k-0x1e];if(k>=0x2c&&k<=0x32)return (u8)ROW_Z[k-0x2c];return 0;}
/* Dead keys: 1 acute, 2 diaeresis, 3 grave, 4 circumflex. */
static u8 compose(u32 dead,u8 c){
 static const char base[]="aeiouAEIOU";static const u8 tab[4][10]={{0xe1,0xe9,0xed,0xf3,0xfa,0xc1,0xc9,0xcd,0xd3,0xda},{0xe4,0xeb,0xef,0xf6,0xfc,0xc4,0xcb,0xcf,0xd6,0xdc},{0xe0,0xe8,0xec,0xf2,0xf9,0xc0,0xc8,0xcc,0xd2,0xd9},{0xe2,0xea,0xee,0xf4,0xfb,0xc2,0xca,0xce,0xd4,0xdb}};
 for(u32 i=0;i<10;i++)if((u8)base[i]==c)return tab[dead-1][i];return 0;
}
static const u8 DEAD_ALONE[5]={0,0xb4,0xa8,'`','^'};
/* The character of a key, or 0; dead keys are kept aside. */
static u8 key_char(u8 k){
 struct Ctx *x=CTX;int sh=x->shift,ag=x->altgr;
 u8 l=letter(k);if(l){if(ag)return 0;int up=sh^x->caps;return up?(u8)(l-32):l;}
 if(ag){switch(k){case 0x02:return '|';case 0x03:return '@';case 0x04:return '#';case 0x05:return '~';case 0x07:return 0xac;case 0x1a:return '[';case 0x1b:return ']';case 0x28:return '{';case 0x2b:return '}';case 0x29:return '\\';default:return 0;}}
 static const char digits[]="1234567890",shifted[]="!\"\xb7$%&/()=";
 if(k>=0x02&&k<=0x0b)return (u8)(sh?shifted[k-2]:digits[k-2]);
 switch(k){
  case 0x0c:return sh?'?':'\'';
  case 0x0d:return sh?0xbf:0xa1;
  case 0x1b:return sh?'*':'+';
  case 0x27:return (sh^x->caps)?0xd1:0xf1;
  case 0x29:return sh?0xaa:0xba;
  case 0x2b:return (sh^x->caps)?0xc7:0xe7;
  case 0x33:return sh?';':',';
  case 0x34:return sh?':':'.';
  case 0x35:return sh?'_':'-';
  case 0x56:return sh?'>':'<';
  case 0x39:return ' ';
  default:return 0;
 }
}
static void type_char(u8 c){
 struct Ctx *x=CTX;
 if(x->dead){u32 d=x->dead;x->dead=0;u8 m=compose(d,c);
  if(m)c=m;else if(c==' ')c=DEAD_ALONE[d];else{u8 a=DEAD_ALONE[d];type_text(&a,1);}}
 type_text(&c,1);refresh();
}
static void move_to(u32 pos,int extend){struct Ctx *x=CTX;x->cur=pos;if(!extend)x->anc=pos;x->merge=0;follow();paint_text();paint_status();}
/* ---- What the buttons, the keys and the right-button menu do ---- */
static int action_ok(u32 a){struct Ctx *x=CTX;if(a==MI_CUT||a==MI_COPY)return has_sel();if(a==MI_PASTE)return x->clen!=0;if(a==MI_UNDO)return x->nops!=0;if(a==MI_ALL)return x->len!=0;return 1;}
static void do_action(u32 a){
 struct Ctx *x=CTX;
 switch(a){
  case MI_UNDO:if(!x->nops){scat(x->msg,0,"Nada que deshacer");paint_status();return;}undo();refresh();return;
  case MI_CUT:if(!has_sel()){scat(x->msg,0,"Selecciona antes el texto");paint_status();return;}copy_sel();erase_sel();refresh();scat(x->msg,0,"Cortado");paint_status();return;
  case MI_COPY:if(!has_sel()){scat(x->msg,0,"Selecciona antes el texto");paint_status();return;}copy_sel();scat(x->msg,0,"Copiado");paint_status();return;
  case MI_PASTE:if(!x->clen){scat(x->msg,0,"No hay nada copiado");paint_status();return;}erase_sel();insert(CLIP,x->clen,0);refresh();return;
  case MI_ALL:x->anc=0;x->cur=x->len;paint_text();paint_status();return;
  case MI_OPEN:guarded(A_OPEN);return;
  case MI_SAVE:save();return;
  case MI_SAVEAS:start_saveas();return;
  case MI_NEW:guarded(A_NEW);return;
  default:return;
 }
}
static const char MENU_TXT[MENU_ITEMS][2][20]={{"Deshacer","Ctrl+Z"},{"Cortar","Ctrl+X"},{"Copiar","Ctrl+C"},{"Pegar","Ctrl+V"},{"Seleccionar todo","Ctrl+A"},
 {"Abrir...","Ctrl+O"},{"Guardar","Ctrl+S"},{"Guardar como...","May+Ctrl+S"},{"Nuevo","Ctrl+N"}};
#define MENU_RH(k) (22*(k))
static u32 menu_w(void){return (28*8+24)*CTX->k;}
static u32 menu_h(void){return MENU_ITEMS*MENU_RH(CTX->k)+8*CTX->k;}
static void paint_menu(void){
 struct Ctx *x=CTX;u32 k=x->k,mx=x->menu_x,my=x->menu_y,w=menu_w(),h=menu_h();
 pointer_hide();rect(mx+3*k,my+3*k,w,h,0x94a3b8u);rect(mx,my,w,h,0x475569u);rect(mx+k,my+k,w-2*k,h-2*k,0xffffffu);
 for(u32 i=0;i<MENU_ITEMS;i++){u32 y=my+4*k+i*MENU_RH(k);int ok=action_ok(i);
  if(i==x->menu_sel&&ok)rect(mx+3*k,y,w-6*k,MENU_RH(k),C_SEL);
  if(i==MI_OPEN)rect(mx+8*k,y,w-16*k,k,0xcbd5e1u);
  char m[24];to850(m,MENU_TXT[i][0],24);fb_text(mx+12*k,y+3*k,m,ok?C_INK:0xa0aab8u,k);
  fb_text(mx+w-12*k-slen(MENU_TXT[i][1])*8*k,y+3*k,MENU_TXT[i][1],0x94a3b8u,k);}
 pointer_show();
}
static void menu_open(u32 px,u32 py){
 struct Ctx *x=CTX;u32 w=menu_w(),h=menu_h();
 x->menu_x=px+w+8<x->W?px:(x->W>w+8?x->W-w-8:0);x->menu_y=py+h+8<x->H?py:(x->H>h+8?x->H-h-8:0);
 x->menu=1;x->menu_sel=~0u;paint_menu();
}
static void menu_close(void){CTX->menu=0;paint_all();}
static u32 menu_item(u32 px,u32 py){
 struct Ctx *x=CTX;u32 k=x->k;if(px<x->menu_x||px>=x->menu_x+menu_w()||py<x->menu_y+4*k)return ~0u;
 u32 i=(py-x->menu_y-4*k)/MENU_RH(k);return i<MENU_ITEMS?i:~0u;
}
static u32 word_left(u32 p){while(p&&!is_word(TEXT[p-1]))p--;while(p&&is_word(TEXT[p-1]))p--;return p;}
static u32 word_right(u32 p){u32 n=CTX->len;while(p<n&&is_word(TEXT[p]))p++;while(p<n&&!is_word(TEXT[p]))p++;return p;}
static void vertical(s32 d,int extend){
 struct Ctx *x=CTX;u32 l=line_of(x->cur);if(!x->goal)x->goal=x->cur-LINES[l]+1;
 s32 nl=(s32)l+d;if(nl<0)nl=0;if(nl>=(s32)x->nl)nl=(s32)x->nl-1;
 u32 g=x->goal;move_to(pos_at((u32)nl,g-1),extend);x->goal=g;
}
static void edit_key(u8 k,int e0){
 struct Ctx *x=CTX;int ext=x->shift;
 if(k!=0x48&&k!=0x50&&k!=0x49&&k!=0x51)x->goal=0;
 if(x->ctrl){
  switch(k){
   case 0x1f:if(x->shift)start_saveas();else save();return;
   case 0x18:guarded(A_OPEN);return;
   case 0x31:guarded(A_NEW);return;
   case 0x1e:x->anc=0;x->cur=x->len;paint_text();paint_status();return;
   case 0x2e:copy_sel();if(has_sel())scat(x->msg,0,"Copiado");paint_status();return;
   case 0x2d:if(has_sel()){copy_sel();erase_sel();refresh();}return;
   case 0x2f:if(x->clen){erase_sel();insert(CLIP,x->clen,0);refresh();}return;
   case 0x2c:undo();refresh();return;
   case 0x4b:move_to(word_left(x->cur),ext);return;
   case 0x4d:move_to(word_right(x->cur),ext);return;
   case 0x47:move_to(0,ext);return;
   case 0x4f:move_to(x->len,ext);return;
   default:return;
  }
 }
 switch(k){
  case 0x4b:if(has_sel()&&!ext)move_to(sel_a(),0);else if(x->cur)move_to(x->cur-1,ext);return;
  case 0x4d:if(has_sel()&&!ext)move_to(sel_b(),0);else if(x->cur<x->len)move_to(x->cur+1,ext);return;
  case 0x48:vertical(-1,ext);return;
  case 0x50:vertical(1,ext);return;
  case 0x49:vertical(-(s32)x->rows,ext);return;
  case 0x51:vertical((s32)x->rows,ext);return;
  case 0x47:move_to(LINES[line_of(x->cur)],ext);return;
  case 0x4f:move_to(line_last(line_of(x->cur)),ext);return;
  case 0x0e:if(has_sel())erase_sel();else if(x->cur)erase(x->cur-1,1);x->dead=0;refresh();return;
  case 0x53:(void)e0;if(has_sel())erase_sel();else if(x->cur<x->len)erase(x->cur,1);refresh();return;
  case 0x1c:{u8 c='\n';type_text(&c,1);refresh();return;}
  case 0x0f:{u8 t[4]={' ',' ',' ',' '};type_text(t,4);refresh();return;}
  case 0x3a:x->caps=!x->caps;scat(x->msg,0,x->caps?"May\xfasculas fijas":"May\xfasculas normales");paint_status();return;
  case 0x28:x->dead=x->shift?2:1;return;
  case 0x1a:x->dead=x->shift?4:3;return;
  default:{u8 c=key_char(k);if(c)type_char(c);return;}
 }
}
static void dialog_key(u8 k){
 struct Ctx *x=CTX;
 if(x->mode==M_OPEN){
  if(k==0x01){x->next=A_NONE;leave_dialog();return;}
  if(k==0x48){if(x->lsel)open_select(x->lsel-1);return;}
  if(k==0x50){open_select(x->lsel+1);return;}
  if(k==0x49){open_select(x->lsel>LIST_VIS?x->lsel-LIST_VIS:0);return;}
  if(k==0x51){open_select(x->lsel+LIST_VIS);return;}
  if(k==0x47){open_select(0);return;}
  if(k==0x4f){open_select(x->lcount?x->lcount-1:0);return;}
  if(k==0x0e||k==0x4b){open_up();return;}
  if(k==0x1c||k==0x4d){open_row();return;}
  return;
 }
 if(x->mode==M_SAVEAS){
  if(k==0x01){x->next=A_NONE;leave_dialog();return;}
  if(k==0x1c){saveas_confirm(0);return;}
  if(k==0x0e){if(x->ilen)x->input[--x->ilen]=0;paint_dialog();return;}
  u8 c=key_char(k);
  if(c&&c!='/'&&c!='\\'&&c!=':'&&c!='*'&&c!='?'&&c!='"'&&c!='<'&&c!='>'&&c!='|'&&x->ilen<80){x->input[x->ilen++]=(char)c;x->input[x->ilen]=0;paint_dialog();}
  return;
 }
 if(x->mode==M_ASK){
  if(k==0x1f){if(x->name[0]){if(doc_save(x->name))run_next();else leave_dialog();}else start_saveas();return;}
  if(k==0x31){x->dirty=0;run_next();return;}
  if(k==0x01){x->next=A_NONE;leave_dialog();}
  return;
 }
 if(x->mode==M_OVERWRITE){
  if(k==0x1f){char n[96];u32 f=slen(FOLDER),i=0;const char *s=x->input+f;for(;s[i]&&i<80;i++)n[i]=s[i];n[i]=0;for(i=0;n[i];i++)x->input[i]=n[i];x->input[i]=0;x->ilen=i;x->mode=M_SAVEAS;saveas_confirm(1);return;}
  if(k==0x31||k==0x01){x->input[0]=0;x->ilen=0;x->mode=M_SAVEAS;paint_all();}
 }
}
/* Returns 0 to go on, 1 to leave, or the function key that must go on to the system. */
static u32 keys(void){
 struct Ctx *x=CTX;volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;
 while(*tail!=*head){
  u8 k=ring[*tail];*tail=(*tail+1)&63;
  if(k==0xe0){x->e0=1;continue;}
  int e0=x->e0;x->e0=0;
  if(k==0x2a||k==0x36){x->shift=1;continue;}
  if(k==0xaa||k==0xb6){x->shift=0;continue;}
  if(k==0x1d){x->ctrl=1;continue;}
  if(k==0x9d){x->ctrl=0;continue;}
  if(k==0x38){if(e0)x->altgr=1;continue;}
  if(k==0xb8){x->altgr=0;continue;}
  if(k>=0x80)continue;
  int fk=(k>=0x3b&&k<=0x44)||k==0x57||k==0x58;
  /* The right-button menu takes the keys while it is open: arrows, Intro and Esc. */
  if(x->menu){
   if(fk||k==0x01){menu_close();if(!fk)continue;}
   else{u32 s=x->menu_sel;
    if(k==0x48||k==0x50){u32 n=0;do{s=k==0x50?(s>=MENU_ITEMS-1?0:s+1):(s==0||s>=MENU_ITEMS?MENU_ITEMS-1:s-1);n++;}while(!action_ok(s)&&n<MENU_ITEMS);x->menu_sel=s;paint_menu();}
    else if(k==0x1c&&s<MENU_ITEMS&&action_ok(s)){menu_close();do_action(s);if(x->quit)return x->fkey?x->fkey:1;}
    continue;}
  }
  /* Esc and the function keys put the editor away with its document, saved or not (disco/estado.h);
   * its X and the menu close it, asking first. */
  if(fk){if(x->mode==M_EDIT){x->fkey=k;x->keep=1;x->quit=1;return k;}continue;}
  if(x->mode!=M_EDIT){dialog_key(k);if(x->quit)return x->fkey?x->fkey:1;continue;}
  if(k==0x01){x->keep=1;x->quit=1;return 1;}
  x->msg[0]=0;edit_key(k,e0);if(x->quit)return x->fkey?x->fkey:1;
 }
 return 0;
}
/* ---- Mouse ---- */
static u32 text_pos(u32 px,u32 py){
 struct Ctx *x=CTX;s32 r=((s32)py-(s32)x->ty)/(s32)x->ch;if((s32)py<(s32)x->ty)r=-1;
 s32 l=(s32)x->top+r;if(l<0)l=0;if(l>=(s32)x->nl)l=(s32)x->nl-1;
 s32 c=((s32)px-(s32)(x->px0+x->pad)+(s32)x->cw/2)/(s32)x->cw;if(c<0)c=0;
 return pos_at((u32)l,(u32)c);
}
static u32 hit(u32 px,u32 py){
 struct Ctx *x=CTX;
 if(py<x->bar){if(px>=x->W-x->bar)return H_CLOSE;for(u32 i=0;i<NBUTTONS;i++)if(px>=x->bx[i]&&px<x->bx[i]+x->bw[i])return H_NEW+i;return H_NONE;}
 return H_NONE;
}
static void click_button(u32 h){
 if(h==H_NEW)guarded(A_NEW);else if(h==H_OPEN)guarded(A_OPEN);else if(h==H_SAVE)save();else if(h==H_SAVEAS)start_saveas();
 else if(h>=H_UNDO&&h<=H_PASTE)do_action(MI_UNDO+(h-H_UNDO));
}
/* A click in a dialog: its buttons, and in Abrir the list (one click chooses, two open) and its bar. */
static void dialog_click(u32 px,u32 py){
 struct Ctx *x=CTX;u32 k=x->k,bx,by,bw,bh;dlg_geom(&bx,&by,&bw,&bh);const char *lab[3];u8 key[3];u32 n=dlg_buttons(lab,key);
 for(u32 i=0;i<n;i++){u32 x0,y0,h;dlg_button_at(i,n,&x0,&y0,&h);if(px>=x0&&px<x0+DLG_BTN_W(k)&&py>=y0&&py<y0+h){dialog_key(key[i]);return;}}
 if(x->mode!=M_OPEN||px<bx||px>=bx+bw||py<by+38*k||py>=by+38*k+LIST_VIS*20*k)return;
 if(x->lcount>LIST_VIS&&px>=bx+bw-14*k){u32 mid=by+38*k+LIST_VIS*10*k;if(py<mid){x->ltop=x->ltop>LIST_VIS?x->ltop-LIST_VIS:0;}else{x->ltop+=LIST_VIS;if(x->ltop>x->lcount-LIST_VIS)x->ltop=x->lcount-LIST_VIS;}
  if(x->lsel<x->ltop)x->lsel=x->ltop;if(x->lsel>=x->ltop+LIST_VIS)x->lsel=x->ltop+LIST_VIS-1;paint_dialog();return;}
 u32 r=x->ltop+(py-by-38*k)/(20*k);if(r>=x->lcount)return;
 u64 now=CLOCK;int twice=x->lclick_row==r&&now-x->lclick_at<50;x->lclick_row=twice?~0u:r;x->lclick_at=now;
 x->lsel=r;paint_dialog();if(twice)open_row();
}
static int mouse(void){
 struct Ctx *x=CTX;u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=(int64_t)(mx-x->mx),dy=(int64_t)(my-x->my);x->mx=mx;x->my=my;
 /* Bit 0 the left button, bit 1 the right one (USB and PS/2 alike). */
 u32 b=MOUSE_B,pressed=b&~x->buttons&1,right=b&~x->buttons&2,held=b&1;x->buttons=b;
 if(dx||dy){
  int64_t nx=(int64_t)x->ppx+dx,ny=(int64_t)x->ppy-dy;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=V->width)nx=V->width-1;if(ny>=V->height)ny=V->height-1;
  pointer_hide();x->ppx=(u32)nx;x->ppy=(u32)ny;pointer_show();
  if(x->menu){u32 s=menu_item(x->ppx,x->ppy);if(s!=x->menu_sel){x->menu_sel=s;paint_menu();}}
  else{u32 h=hit(x->ppx,x->ppy);if(h!=x->hover){x->hover=h;paint_bar();}}
  if(x->drag&&held&&x->mode==M_EDIT&&!x->menu){u32 p=text_pos(x->ppx,x->ppy);if(p!=x->cur){x->cur=p;follow();paint_text();paint_status();}}
 }
 if(!held)x->drag=0;
 /* Menu open: a click on an item does it; anywhere else only closes the menu. */
 if(x->menu){if(!pressed&&!right)return 0;u32 s=menu_item(x->ppx,x->ppy);menu_close();if(pressed&&s<MENU_ITEMS&&action_ok(s))do_action(s);return x->quit;}
 if(right&&x->mode==M_EDIT&&x->ppy>=x->bar&&x->ppy<x->H-x->stat){
  /* On the page and outside the selection, the caret goes there first, as in other editors. */
  if(x->ppy>=x->top_y&&x->ppy<x->bot_y&&x->ppx>=x->px0&&x->ppx<x->px0+x->pw){u32 p=text_pos(x->ppx,x->ppy);if(!has_sel()||p<sel_a()||p>sel_b()){x->cur=x->anc=p;x->goal=0;x->merge=0;paint_text();paint_status();}}
  menu_open(x->ppx,x->ppy);return 0;}
 if(!pressed)return 0;
 u32 h=hit(x->ppx,x->ppy);
 if(h==H_CLOSE){if(x->mode!=M_EDIT)return 0;guarded(A_QUIT);return x->quit;}
 if(x->mode!=M_EDIT){dialog_click(x->ppx,x->ppy);return x->quit;}
 if(h>=H_NEW&&h<=H_PASTE){click_button(h);return x->quit;}
 if(x->ppx>=x->sbx&&x->ppx<x->sbx+x->sbw&&x->ppy>=x->ty){u32 mid=x->ty+x->rows*x->ch/2;s32 d=x->ppy<mid?-(s32)x->rows:(s32)x->rows;s32 t=(s32)x->top+d;if(t<0)t=0;if(x->nl>x->rows&&t>(s32)(x->nl-x->rows))t=(s32)(x->nl-x->rows);if(x->nl<=x->rows)t=0;x->top=(u32)t;paint_text();return 0;}
 if(x->ppy>=x->top_y&&x->ppy<x->bot_y&&x->ppx>=x->px0&&x->ppx<x->px0+x->pw){
  u32 p=text_pos(x->ppx,x->ppy);u64 now=CLOCK;
  if(now-x->click_at<50&&p==x->click_pos){u32 a=p,e=p;while(a&&is_word(TEXT[a-1]))a--;while(e<x->len&&is_word(TEXT[e]))e++;x->anc=a;x->cur=e;}
  else{x->cur=p;if(!x->shift)x->anc=p;x->drag=1;}
  x->click_at=now;x->click_pos=p;x->goal=0;x->merge=0;paint_text();paint_status();
 }
 return 0;
}
static u32 loop(void){
 struct Ctx *x=CTX;u64 serviced=0;
 for(;;){
  u64 now=CLOCK;if(now!=serviced){serviced=now;((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
  u32 k=keys();if(k)return k;
  if(mouse())return x->fkey?x->fkey:1;
  __asm__ volatile("hlt");
 }
}
static void screen_copy(int restore){
 u64 n=(u64)V->pitch*V->height;u8 *fb=(u8 *)V->virt,*m=SAVED;
 if(restore){__asm__ volatile("rep movsb":"+D"(fb),"+S"(m),"+c"(n)::"memory");}else{__asm__ volatile("rep movsb":"+D"(m),"+S"(fb),"+c"(n)::"memory");}
}
static void key_push(u8 k){volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;ring[*head]=k;*head=(*head+1)&63;}
/* Opened from the lamas (monitor/lama_link.h): back on Aplicaciones > Editor de texto, with F4. */
static void back_to_lamas(void){
 u64 ui=*(volatile u64 *)0x95f8ull;if(!ui)return;volatile u32 *m=(void *)(ui+3840);if(m[0]!=0x31414d4cu)return;
 m[2]=3;m[8]=2;key_push(0x3e);key_push(0xbe);
}
static int geometry(void){
 struct Ctx *x=CTX;u32 k=V->width>=1600?2:1;x->k=k;x->W=V->width;x->H=V->height;x->bar=40*k;x->stat=28*k;
 x->cw=8*k;x->ch=20*k;x->pad=24*k;x->sbw=10*k;
 u32 room=x->W>2*(24*k)+x->sbw+16*k?x->W-2*(24*k)-x->sbw-16*k:0;u32 cols=(room>2*x->pad?room-2*x->pad:0)/x->cw;if(cols>80)cols=80;if(cols<20)return 0;
 x->cols=cols;x->pw=cols*x->cw+2*x->pad;x->px0=(x->W-x->pw-x->sbw-16*k)/2;x->sbx=x->px0+x->pw+12*k;
 x->top_y=x->bar+16*k;x->bot_y=x->H-x->stat-12*k;x->ty=x->top_y+16*k;
 if(x->bot_y<x->ty+4*x->ch)return 0;
 x->rows=(x->bot_y-x->ty-8*k)/x->ch;
 return x->pw*x->ch<=ROWBUF_PX;
}
/* What the slot keeps: the document stays in TEXT (EB), which is shared with the browser's pictures until the
 * kernel hands out memory, so its checksum says whether it is still whole. */
struct EdKept {u32 len,cur,anc,top,dirty,sum;char name[96];};
static void ed_keep(void){struct Ctx *x=CTX;
 if(!x->keep||(!x->len&&!x->dirty)){slot_drop(SLOT_EDITOR);return;}
 struct EdKept e;zero(&e,sizeof(e));e.len=x->len;e.cur=x->cur;e.anc=x->anc;e.top=x->top;e.dirty=x->dirty;e.sum=slot_sum(TEXT,x->len);for(u32 i=0;i<95&&x->name[i];i++)e.name[i]=x->name[i];
 slot_put(SLOT_EDITOR,x->dirty?"Editor *":"Editor","editor",&e,sizeof(e));
}
static void ed_resume(void){struct Ctx *x=CTX;struct EdKept e;
 if(!slot_get(SLOT_EDITOR,&e,sizeof(e)))return;
 if(e.len>TEXT_CAP||slot_sum(TEXT,e.len)!=e.sum){slot_drop(SLOT_EDITOR);scat(x->msg,0,"El documento que dejaste abierto se ha perdido");return;}
 x->len=e.len;x->cur=e.cur<=e.len?e.cur:e.len;x->anc=e.anc<=e.len?e.anc:x->cur;x->top=e.top;x->dirty=e.dirty;
 for(u32 i=0;i<96;i++)x->name[i]=e.name[i];x->name[95]=0;layout();scat(x->msg,0,e.dirty?"Documento recuperado, sin guardar":"Documento recuperado");
}
__attribute__((used,noinline)) static u64 editor_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"editor");int from_lama=word(&arg,"lama");int from_files=!from_lama&&word(&arg,"archivos"),files_lama=from_files&&word(&arg,"lama");
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Editor: no disponible desde aqui\n");return 1;}
 if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC||V->bpp<16){text("Editor: sin pantalla grafica\n");return 1;}
 if((u64)V->pitch*V->height>BIG_SINK_BYTES-SINK_KEEP){text("Editor: pantalla demasiado grande\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));
 if(!geometry()){text("Editor: pantalla demasiado pequena\n");return 1;}
 x->ppx=V->width/2;x->ppy=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=MOUSE_B;x->hover=H_NONE;
 *(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 screen_copy(0);x->ui=1;doc_new();
 /* Put away before: it comes back as it was, unless a file is asked for by name. */
 if(!*arg)ed_resume();
 /* A bare name is a document of Documentos; a name with a folder ("IA/ia.cfg") is that file. Only a
  * name without a dot gets ".txt". A file that cannot be opened is not taken as the page's name, so
  * saving never writes over it. */
 if(*arg){char n[100];u32 k=0,slash=0,dot=0;for(u32 i=0;arg[i];i++){if(arg[i]=='/')slash=1,dot=0;else if(arg[i]=='.')dot=1;}
  /* From the explorer the name is the whole name on the disk, as it is. */
  if(!slash&&!from_files)k=scat(n,0,FOLDER);for(u32 i=0;arg[i]&&k<94;i++)n[k++]=arg[i];n[k]=0;if(!dot&&!from_files&&k<90)scat(n,k,".txt");
  int r=doc_load(n);if(!r){set_name(n);x->msg[0]=0;scat(x->msg,0,"Documento nuevo");}}
 paint_all();pointer_show();
 __asm__ volatile("sti");u32 out=loop();__asm__ volatile("cli");
 pointer_hide();x->ui=0;screen_copy(1);*(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 ed_keep();
 if(out>1){key_push((u8)out);key_push((u8)(out|0x80));}
 else if(from_lama)back_to_lamas();
 /* Opened from the explorer: back to it, on the folder of the document. */
 else if(from_files){char l[128];u32 k=scat(l,0,files_lama?"archivos lama ":"archivos ");const char *n=x->name;u32 cut=0;for(u32 i=0;n[i]&&i<95;i++)if(n[i]=='/')cut=i+1;
  if(!cut)l[k++]='.';for(u32 i=0;i<cut&&k<RUN_LINE_BYTES-1;i++)l[k++]=n[i];l[k]=0;
  /* Typed at the console by MONDAT.BIN (ia/ia.h, RUN_LINE_VA): the console clears its line after us. */
  volatile struct RunLine *r=(void *)RUN_LINE_VA;for(u32 i=0;i<=k;i++)r->line[i]=l[i];r->magic=RUN_LINE_MAGIC;}
 return 1;
}
/* Own stack, as SERVICIO.MOD: the frame service called from the loop uses the protocol stack. */
__attribute__((naked,section(".text.entry"))) u64 editor_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall editor_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
