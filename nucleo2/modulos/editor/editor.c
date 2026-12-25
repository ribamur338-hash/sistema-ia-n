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
#define VENTANA_TEXT
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
#include "../../include/numerico.h"
#include "fuentes.h"
__attribute__((used)) const char mod_ayuda[] = "Editor de texto (lamas: Aplicaciones > Editor de texto)";
/* Messages (the disk's too) go to the status bar, never over the page. */
static void text(const char *s){while(*s)edit_capture((u8)*s++);}
/* The data disk through DISCO.MOD ("disco"), started here if nobody has yet. */
static struct Disco *disco;
struct Disk {int unused;};
#define DIR (disco->dir)
static int disk_open(struct Disk *d){(void)d;disco=(struct Disco *)K->find("disco");
 if(!disco){K->run("disco","");disco=(struct Disco *)K->find("disco");}
 if(!disco||disco->magic!=DISCO_MAGIC){text("Disco no disponible\n");return 0;}
 if(!disco->abrir()){text(disco->error);text("\n");return 0;}return 1;}
static int super_ok(struct Disk *d){(void)d;return 1;}
static int dir_load(struct Disk *d){(void)d;return 1;}
static void disk_close(struct Disk *d){(void)d;disco->cerrar();}
static u32 dir_find(const char *n){return disco->buscar(n);}
static int blk(struct Disk *d,void *data,u64 lba,u32 count,u32 write){(void)d;if(write)return 0;return disco->leer(lba,data,count);}
static int fs_write(struct Disk *d,const char *name,const u8 *data,u64 bytes){(void)d;int ok=disco->escribir(name,data,bytes);if(!ok){text(disco->error);text("\n");}return ok;}
typedef int32_t s32;typedef int64_t s64;typedef int16_t s16;
/* nucleo2: its state and the screen under it are its own pages; the document lives in a block it keeps
 * between runs ("editor.memoria"), so it comes back as it was. */
static struct Ctx *ctx_mem;
static u8 *saved_mem;
static u64 eb_mem;
#define CTX ctx_mem
#define SAVED saved_mem
#define SINK_KEEP 0x10000u
#define CLOCK (reloj_ms()/10)
#define FONT ((const volatile u8 *)0xb000)
#define PW 12u
#define PH 18u
/* The browser's arena is free while the browser is closed (it clears its own state at every start). */
#define EB eb_mem
/* 2026-11-27 (phase 2): every letter has a style (ATTR, an index into STY: font, size, colour, bold, italic,
 * underline); the lines have their own height (LINEY, LINEM). A bigger block, under a new name. */
#define EB_BYTES 0x1080000ull
#define EB_NAME "editor.memoria2"
#define ATTR ((u8 *)(EB+0x850000ull))
#define UATTR ((u8 *)(EB+0xA50000ull))
#define LINEY ((u32 *)(EB+0xB50000ull))
#define LINEM ((u32 *)(EB+0xD50000ull))
#define CLIPA ((u8 *)(EB+0xF50000ull))
#define STY ((struct Sty *)(EB+0x1050000ull))
#define ADVT ((u16 *)(EB+0x1054000ull))
_Static_assert(0x1054000ull+256*256*2<=0x1080000ull,"the editor's block");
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
/* The rows of the Open dialog and its folders: taken for as many files as the disk has (2026-12-20). */
static u32 *LIST,list_cap;static u64 list_pages;
#define OPS ((struct Op *)(EB+0x810000ull))
#define OPS_CAP 8192u
_Static_assert(0x4000000ull+0x810000ull+OPS_CAP*16<0x7800000ull,"below the AI's picture");
/* The folders seen inside the folder the Open dialog shows (the disk keeps "A/B/name" names). */
static char (*FNAMES)[96];
#define LIST_VIS 14u
#define UP_ROW 0xffffffffu
#define FOLDER_ROW 0x80000000u
#define FOLDER "Documentos/"
enum {M_EDIT,M_OPEN,M_SAVEAS,M_ASK,M_OVERWRITE};
enum {A_NONE,A_NEW,A_OPEN,A_QUIT};
#define NBUTTONS 8u
enum {H_MIN=999,H_NONE=1000,H_CLOSE,H_NEW,H_OPEN,H_SAVE,H_SAVEAS,H_UNDO,H_CUT,H_COPY,H_PASTE,
 H_FONT,H_SIZE,H_SMALLER,H_BIGGER,H_BOLD,H_ITAL,H_UNDER,H_COLOR};
#define NFBUTTONS 8u
/* The menu of the right button: what the buttons and the keys do. */
enum {MI_UNDO,MI_CUT,MI_COPY,MI_PASTE,MI_ALL,MI_OPEN,MI_SAVE,MI_SAVEAS,MI_NEW,MI_BOLD,MI_ITAL,MI_UNDER,MI_FONT,MI_SIZE,MI_COLOR,MENU_ITEMS};
/* ins: 1 inserted, 0 deleted, 2 a change of style (UATTR keeps the styles it had). */
struct Op {u32 pos,len,at,ins;};
/* A style: the font family by name (as in Fuentes/), its size in pixels at the normal scale, colour and
 * F_ bits. fam[0]==0: a free slot. Style 0 is the document's base one, the one plain text has. */
#define F_BOLD 1u
#define F_ITAL 2u
#define F_UNDER 4u
struct Sty {char fam[44];u8 flags,size,pad[2];u32 color;u32 pad2[3];};
_Static_assert(sizeof(struct Sty)==64,"style size");
/* Guardar como: the editor's own formats and the standard ones for other computers. */
enum {FMT_SAI,FMT_TXT,FMT_RTF,FMT_DOCX,FMT_HTML,NFMT};
static const char *const FMT_EXT[NFMT]={".sai",".txt",".rtf",".docx",".html"};
static const char *const FMT_LABEL[NFMT]={"SAI","TXT","RTF","DOCX","HTML"};
static const char *const FMT_INFO[NFMT]={"Con formato, para este editor","Solo el texto, sin formato","Word, WordPad, LibreOffice","Word, LibreOffice, Google Docs","Cualquier navegador"};
#define DEF_FAM "Noto Sans"
#define DEF_SIZE 16u
#define SIZE_MIN 6u
#define SIZE_MAX 96u
struct Ctx {
 u32 ui;
 u32 k,W,H,bar,stat,top_y,bot_y,px0,pw,pad,tx,ty,cols,rows,cw,ch,sbx,sbw;
 u32 len,cur,anc,top,nl,goal,dirty,words;
 u32 shift,ctrl,altgr,caps,e0,dead,numoff,npad;
 u32 mode,next,lsel,ltop,lcount,ilen,fkey,quit,keep;
 u32 nops,utop,clen,merge;
 u32 ppx,ppy,under_on,buttons,drag,hover;u64 mx,my,click_at;u32 click_pos;
 u32 bx[NBUTTONS],bw[NBUTTONS];
 u32 cap_on,cap_len;char cap[96];
 char name[96],input[96],msg[96];
 /* Open dialog: the folder shown; right-button menu: open, where, which item; back to the explorer. */
 char dir[96];u32 nfold,menu,menu_x,menu_y,menu_sel,to_files,lclick_row;u64 lclick_at;
 /* Phase 2: the format bar and its lists, the typing style, the page's height in pixels, and what each
  * style is on this run (family found, face, metrics; 0 in sok = not worked out yet). */
 u32 fbar,vh,tsty,pop,pop_sel,pop_top,pop_x,pop_y,pop_w,pop_h,sfmt;
 u32 fx[NFBUTTONS],fw[NFBUTTONS];
 u8 sok[256],sfake[256];u16 sfam[256],sasc[256],sh[256],spx[256];s16 sface[256];
 u32 under[PW*PH];
};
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
static int plain(void){return 1;}
static u32 pack_rgb(u32 c){return c&0xffffff;}
static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}
static u32 gpx(u32 x,u32 y){return px_get(x,y);}
static u32 mix(u32 a,u32 b,u32 t){u32 n=255-t;return ((((a>>16)&255)*n+((b>>16)&255)*t)/255)<<16|(((a>>8)&255)*n+((b>>8)&255)*t)/255<<8|((a&255)*n+(b&255)*t)/255;}
/* The pointer is lifted before anything is drawn and put back after. */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PH&&x>=3&&x<=6)return (x==3||x==6||y==PH-1)?1:2;return 0;}
/* The bars are drawn off the screen (in ROWBUF) and copied in one go (user, 2026-11-27: passing the mouse over
 * the buttons showed the whole bar being wiped and drawn again, top to bottom). */
static volatile u32 *off_real;static u32 off_on,off_y,off_h;
static void pointer_hide(void);static void pointer_show(void);
static int off_begin(u32 y0,u32 h){
 if(off_on||(u64)h*P.stride>ROWBUF_PX||y0+h>P.height)return 0;
 /* Each bar paints all of its rows, so nothing is read back from the screen (slow on the HP). */
 pointer_hide();off_real=P.fb;off_y=y0;off_h=h;
 P.fb=(volatile u32 *)(ROWBUF-(u64)y0*P.stride);off_on=1;return 1;
}
static void off_end(int on){
 if(!on)return;P.fb=off_real;off_on=0;
 for(u32 j=0;j<off_h;j++){u32 *d=(void *)(P.fb+(u64)(off_y+j)*P.stride);const u32 *q=ROWBUF+(u64)j*P.stride;u64 n=P.width;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(n)::"memory");}
 pointer_show();
}
static void pointer_hide(void){struct Ctx *x=CTX;if(off_on||!x->under_on)return;for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++)if(shape(i,j))spx(x->ppx+i,x->ppy+j,x->under[j*PW+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(off_on||x->under_on)return;u32 b=pack_rgb(0),w=pack_rgb(0xffffff);for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++){u32 k=shape(i,j);if(k){x->under[j*PW+i]=gpx(x->ppx+i,x->ppy+j);spx(x->ppx+i,x->ppy+j,k==1?b:w);}}x->under_on=1;}
static void rect(u32 x0,u32 y0,u32 w,u32 h,u32 rgb){
 if(x0>=P.width||y0>=P.height)return;if(x0+w>P.width)w=P.width-x0;if(y0+h>P.height)h=P.height-y0;
 if(plain()){for(u32 j=0;j<h;j++){u32 *d=(void *)(P.fb+(u64)(y0+j)*P.stride+x0);u64 n=w;__asm__ volatile("rep stosl":"+D"(d),"+c"(n):"a"(rgb):"memory");}return;}
 u32 c=pack_rgb(rgb);for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)spx(x0+i,y0+j,c);
}
/* System font, k times its size, straight on the screen; the string is already code page 850. */
static void fb_text(u32 x,u32 y,const char *t,u32 rgb,u32 k){
 u32 c=plain()?rgb:pack_rgb(rgb);t=idioma_tr(K,t);   /* translated (include/idioma.h) */
 while(*t){u16 g[16];u32 w=idioma_letra16(K,&t,g);for(u32 r=0;r<16;r++){u32 bits=g[r];if(!bits)continue;for(u32 b=0;b<w;b++)if(bits&(0x8000u>>b))for(u32 a=0;a<k;a++)for(u32 e=0;e<k;e++)spx(x+b*k+e,y+r*k+a,c);}x+=w*k;}
}
/* A drawn text's width in 8-pixel cells, translated. */
static u32 tcl(const char *t){return idioma_celdas(K,t);}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
static u32 scat(char *o,u32 k,const char *t){while(*t&&k<94)o[k++]=*t++;o[k]=0;return k;}
static u32 snum(char *o,u32 k,u32 v){char t[12];u32 n=0;do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n&&k<94)o[k++]=t[--n];o[k]=0;return k;}
/* A name in Latin-1 shown with the system font (accents on capitals are dropped there). */
static void to850(char *o,const char *t,u32 max){u32 i=0;for(;t[i]&&i+1<max;i++)o[i]=(char)glyph_code((u8)t[i]);o[i]=0;}
/* ---- Fonts (phase 2): the .ttf files of Fuentes/ on the data disk, "Familia-Estilo.ttf" with the style
 * Regular, Bold, Italic or BoldItalic and "_" for the spaces of the name. Family 0 is the system's letters,
 * which are always there. A face (family x 4 + variant) is read from the disk the first time it is drawn. ---- */
#define NFAM 128u
struct Fam {char name[44];u8 has[4];};
static struct Fam FAMS[NFAM];static u32 nfam,def_fam;
static u64 FLBA[FT_FACES];static u32 FBYTES[FT_FACES],FPAGES[FT_FACES];static u8 *FDATA[FT_FACES];static u8 FTRIED[FT_FACES];
/* The letters drawn so far, kept: their coverage in GARENA, found by face, size and letter. */
struct GEnt {u32 key;s16 x0,y0;u16 w,h;u32 off;};
#define GN 16384u
#define GCAP (6u<<20)
#define SCRATCH (1u<<20)
static struct GEnt *GTAB;static u8 *GARENA,*GSCR;static u32 GTOP,GCOUNT;
static char lowc(char c);
static int ends_with(const char *n,const char *e){u32 a=slen(n),b=slen(e);if(a<b)return 0;for(u32 i=0;i<b;i++)if(lowc(n[a-b+i])!=lowc(e[i]))return 0;return 1;}
static int same_ci(const char *a,const char *b){while(*a&&lowc(*a)==lowc(*b)){a++;b++;}return lowc(*a)==lowc(*b);}
static u32 fam_find(const char *n){for(u32 i=0;i<nfam;i++)if(same_ci(FAMS[i].name,n))return i;return ~0u;}
static int disk_open(struct Disk *d);static void disk_close(struct Disk *d);
static void fonts_scan(void){
 struct Disk d;nfam=1;zero(&FAMS[0],sizeof(FAMS[0]));scat(FAMS[0].name,0,"Sistema");def_fam=0;
 if(!GARENA||!disk_open(&d))return;
 for(u32 i=0;i<disco->total;i++){
  if(!DIR[i].used)continue;const char *n=DIR[i].name;
  if(!(n[0]=='F'&&n[1]=='u'&&n[2]=='e'&&n[3]=='n'&&n[4]=='t'&&n[5]=='e'&&n[6]=='s'&&n[7]=='/'))continue;
  if(!ends_with(n,".ttf")&&!ends_with(n,".otf"))continue;
  const char *b=n+8;u32 l=slen(b)-4,dash=l;for(u32 j=0;j<l;j++)if(b[j]=='-')dash=j;
  if(!l||b[0]=='/')continue;
  char st[24];u32 sl=0;if(dash<l)for(u32 j=dash+1;j<l&&sl<23;j++)st[sl++]=b[j];st[sl]=0;
  u32 v=!sl||same_ci(st,"Regular")?0:same_ci(st,"Bold")?1:same_ci(st,"Italic")||same_ci(st,"Oblique")?2:same_ci(st,"BoldItalic")||same_ci(st,"BoldOblique")?3:9;
  char fn[44];u32 fl=0,end=v==9?l:dash;for(u32 j=0;j<end&&fl<43;j++)fn[fl++]=b[j]=='_'||b[j]=='-'?' ':b[j];fn[fl]=0;if(v==9)v=0;
  u32 f=fam_find(fn);
  if(f==~0u){if(nfam>=NFAM)continue;f=nfam++;zero(&FAMS[f],sizeof(FAMS[f]));for(u32 j=0;j<=fl;j++)FAMS[f].name[j]=fn[j];}
  if(FAMS[f].has[v])continue;
  FAMS[f].has[v]=1;FLBA[f*4+v]=DIR[i].lba;FBYTES[f*4+v]=(u32)DIR[i].bytes;
 }
 disk_close(&d);
 /* By name, the system's letters first; the faces move with their families. */
 for(u32 i=2;i<nfam;i++)for(u32 j=i;j>1;j--){
  const char *p=FAMS[j-1].name,*q=FAMS[j].name;while(*p&&lowc(*p)==lowc(*q)){p++;q++;}if((u8)lowc(*p)<=(u8)lowc(*q))break;
  struct Fam t=FAMS[j];FAMS[j]=FAMS[j-1];FAMS[j-1]=t;
  for(u32 v=0;v<4;v++){u32 a=(j-1)*4+v,c=j*4+v;u64 tl=FLBA[a];FLBA[a]=FLBA[c];FLBA[c]=tl;u32 tb=FBYTES[a];FBYTES[a]=FBYTES[c];FBYTES[c]=tb;}
 }
 u32 f=fam_find(DEF_FAM);def_fam=f!=~0u?f:nfam>1?1:0;
}
/* A face in memory, read from the disk the first time; -1 if it cannot be. */
static int face_get(u32 face){
 if(face>=FT_FACES)return -1;if(ft_ready((int)face))return (int)face;if(FTRIED[face])return -1;FTRIED[face]=1;
 u32 bytes=FBYTES[face];if(!bytes||bytes>(32u<<20))return -1;
 u32 pages=(bytes+4095)/4096;u8 *buf=K->alloc(pages);if(!buf)return -1;
 struct Disk d;int ok=disk_open(&d);
 if(ok){u32 sec=(bytes+511)/512;for(u32 s=0;s<sec&&ok;s+=2048){u32 c=sec-s>2048?2048:sec-s;ok=disco->leer(FLBA[face]+s,buf+(u64)s*512,c);}disk_close(&d);}
 if(!ok||!ft_load((int)face,buf,bytes)){K->free(buf,pages);return -1;}
 FDATA[face]=buf;FPAGES[face]=pages;return (int)face;
}
static void fonts_free(void){for(u32 i=0;i<FT_FACES;i++)if(FDATA[i]){K->free(FDATA[i],FPAGES[i]);FDATA[i]=0;}}
/* The face a family and bold/italic come out as: the file of that variant, or a near one made bolder or
 * slanted here (fake bits 1 bold, 2 italic). -1: the system's letters. */
static int face_for(u32 fam,u32 flags,u8 *fake){
 *fake=0;if(!fam||fam>=nfam)return -1;u32 v=flags&3;
 static const u8 alt[4][4]={{0,1,2,3},{1,0,3,2},{2,0,3,1},{3,1,2,0}};
 for(u32 i=0;i<4;i++){u32 w=alt[v][i];if(!FAMS[fam].has[w])continue;int f=face_get(fam*4+w);if(f<0)continue;*fake=(u8)(v&~w);return f;}
 return -1;
}
static u32 latin_cp(u8 c){return c<0x20||c==0x7f?' ':c>=0x80&&c<0xa0?'?':c;}
/* Everything about style s on this run: its family, face, size in pixels, line metrics and advances. */
static void sty_work(u32 s){
 struct Ctx *x=CTX;struct Sty *t=&STY[s];if(!t->fam[0]){*t=STY[0];}
 u32 f=fam_find(t->fam);if(f==~0u)f=def_fam;x->sfam[s]=(u16)f;
 u32 sz=t->size<SIZE_MIN?SIZE_MIN:t->size>SIZE_MAX?SIZE_MAX:t->size,px=sz*x->k;if(px>250)px=250;x->spx[s]=(u16)px;
 u8 fake;int face=face_for(f,t->flags,&fake);x->sface[s]=(s16)face;x->sfake[s]=fake;
 u16 *a=ADVT+s*256;
 if(face<0){u32 sc=(px+8)/16;if(!sc)sc=1;x->sasc[s]=(u16)(14*sc);x->sh[s]=(u16)(20*sc);x->sfake[s]=(u8)(t->flags&3);
  for(u32 c=0;c<256;c++)a[c]=(u16)(8*sc*64+((t->flags&F_BOLD)?sc*64:0));}
 else{int as,ds,gp;ft_vmetrics(face,(int)px,&as,&ds,&gp);u32 h=(u32)(as+ds+gp);if(h<px)h=px;x->sasc[s]=(u16)(as+gp/2);x->sh[s]=(u16)h;
  u32 extra=(fake&F_BOLD)?(px/20?px/20:1)*64:0;
  for(u32 c=0;c<256;c++){int v=ft_adv64(face,(int)px,(int)latin_cp((u8)c));if(v<0)v=0;v+=(int)extra;a[c]=(u16)(v>65535?65535:v);}}
 a['\n']=0;x->sok[s]=1;
}
static u32 adv(u32 s,u8 c){if(!CTX->sok[s])sty_work(s);return ADVT[s*256+c];}
static u32 sty_asc(u32 s){if(!CTX->sok[s])sty_work(s);return CTX->sasc[s];}
static u32 sty_h(u32 s){if(!CTX->sok[s])sty_work(s);return CTX->sh[s];}
static void sty_forget(u32 s){CTX->sok[s]=0;}
/* One letter's coverage, from the store or drawn now. */
static struct GEnt *glyph(u32 face,u32 px,u8 c){
 if(!GTAB)return 0;u32 key=(face+1)<<16|px<<8|c,h=(key*2654435761u)>>18&(GN-1);
 for(;;){struct GEnt *e=&GTAB[h];if(e->key==key)return e;if(!e->key)break;h=(h+1)&(GN-1);}
 if(GCOUNT>=GN*3/4||GTOP+px*px*2+4096>GCAP){zero(GTAB,GN*sizeof(struct GEnt));GTOP=0;GCOUNT=0;h=(key*2654435761u)>>18&(GN-1);}
 int w,hh,x0,y0;if(!ft_glyph((int)face,(int)px,(int)latin_cp(c),GARENA+GTOP,(int)(GCAP-GTOP),&w,&hh,&x0,&y0))return 0;
 struct GEnt *e=&GTAB[h];e->key=key;e->w=(u16)w;e->h=(u16)hh;e->x0=(s16)x0;e->y0=(s16)y0;e->off=GTOP;GTOP+=(u32)(w*hh+15)&~15u;GCOUNT++;return e;
}
/* Letter c of style s, its pen at X (pixels) on the baseline asc of a buffer w x h (ROWBUF or the screen,
 * scr=1: blended into the screen at (bx, by)). */
static void put_px(u32 *buf,u32 w,u32 h,s32 X,s32 Y,u32 col,u32 a,int scr,u32 bx,u32 by){
 if(X<0||Y<0||(u32)X>=w||(u32)Y>=h||!a)return;
 if(scr){u32 px=bx+(u32)X,py=by+(u32)Y;if(px>=P.width||py>=P.height)return;spx(px,py,pack_rgb(mix(gpx(px,py)&0xffffff,col,a)));return;}
 u32 *d=&buf[(u32)Y*w+(u32)X];*d=mix(*d,col,a);
}
static void draw_letter(u32 s,u8 c,s32 X,s32 asc,u32 *buf,u32 w,u32 h,int scr,u32 bx,u32 by){
 struct Ctx *x=CTX;if(!x->sok[s])sty_work(s);u32 col=STY[s].color&0xffffff,px=x->spx[s];u8 fake=x->sfake[s];
 if(c<0x20||c==0x7f||c==' '||c==0xa0)return;
 if(x->sface[s]<0){
  u32 sc=(px+8)/16;if(!sc)sc=1;u16 gg=glyph_of(c);u8 g=(u8)gg;u32 acc=gg>>8,arow=(g>='A'&&g<='Z')||g==' '?0:3;s32 top=asc-(s32)(12*sc);
  for(u32 rr=0;rr<16;rr++){u8 bits=FONT[(u32)g*16+rr];if(acc&&rr>=arow&&rr<arow+2)bits|=ACCENT[acc][rr-arow];if(!bits)continue;
   s32 dx=(fake&F_ITAL)?(s32)((12-(s32)rr)*sc)/4:0;
   for(u32 bb=0;bb<8;bb++)if(bits&(128>>bb))for(u32 aa=0;aa<sc;aa++)for(u32 ee=0;ee<sc+((fake&F_BOLD)?sc:0);ee++)put_px(buf,w,h,X+dx+(s32)(bb*sc+ee),top+(s32)(rr*sc+aa),col,255,scr,bx,by);}
  return;
 }
 struct GEnt *e=glyph((u32)x->sface[s],px,c);if(!e||!e->w)return;
 const u8 *cov=GARENA+e->off;u32 bold=(fake&F_BOLD)?(px/20?px/20:1):0;
 for(u32 r=0;r<e->h;r++){s32 Y=asc+e->y0+(s32)r;if(Y<0||(u32)Y>=h)continue;s32 dx=(fake&F_ITAL)?((asc-Y)*13)>>6:0;
  for(u32 i=0;i<e->w;i++){u32 a=cov[r*e->w+i];if(!a)continue;s32 X0=X+e->x0+(s32)i+dx;for(u32 b=0;b<=bold;b++)put_px(buf,w,h,X0+(s32)b,Y,col,a,scr,bx,by);}}
}
/* A Latin-1 string straight on the screen in style s, its baseline at y. Returns its width. */
static u32 scr_text(u32 s,u32 x0,u32 y,const char *t,u32 maxw){
 u32 X=0;for(;*t;t++){u32 a=adv(s,(u8)*t);if((X+a)/64>maxw)break;draw_letter(s,(u8)*t,(s32)(X/64),(s32)sty_asc(s),0,P.width,P.height,1,x0,y-sty_asc(s));X+=a;}return X/64;
}
/* ---- Styles: found or made; a slot no letter, undo step, copied text or the typing style uses is free ---- */
static int sty_same(const struct Sty *a,const struct Sty *b){return same(a->fam,b->fam)&&a->flags==b->flags&&a->size==b->size&&(a->color&0xffffff)==(b->color&0xffffff);}
static void sty_default(struct Sty *t){zero(t,sizeof(*t));const char *n=FAMS[def_fam].name;for(u32 i=0;n[i]&&i<43;i++)t->fam[i]=n[i];t->size=DEF_SIZE;t->color=0x1b2333u;}
static void sty_reset(void){struct Ctx *x=CTX;zero(STY,256*sizeof(struct Sty));sty_default(&STY[0]);for(u32 i=0;i<256;i++)x->sok[i]=0;x->tsty=0;x->clen=0;}
static u32 sty_find(const struct Sty *t){
 struct Ctx *x=CTX;for(u32 i=0;i<256;i++)if(STY[i].fam[0]&&sty_same(&STY[i],t))return i;
 static u8 used[256];zero(used,256);used[0]=1;used[x->tsty]=1;
 for(u32 i=0;i<x->len;i++)used[ATTR[i]]=1;for(u32 i=0;i<x->utop;i++)used[UATTR[i]]=1;for(u32 i=0;i<x->clen;i++)used[CLIPA[i]]=1;
 for(u32 i=1;i<256;i++)if(!used[i]){STY[i]=*t;sty_forget(i);return i;}
 return 256;
}
/* ---- Layout: line starts, with words wrapped at the page's width in pixels; each line as high as its
 * biggest letters ---- */
static u32 line_done(u32 n,u32 a,u32 b,u32 y){
 struct Ctx *x=CTX;u32 asc=0,dsc=0,last=~0u;
 if(a==b){u32 s=a<x->len?ATTR[a]:a?ATTR[a-1]:x->tsty;asc=sty_asc(s);dsc=sty_h(s)-asc;}
 for(u32 p=a;p<b;p++){u32 s=ATTR[p];if(s==last)continue;last=s;u32 as=sty_asc(s),ds=sty_h(s)-as;if(as>asc)asc=as;if(ds>dsc)dsc=ds;}
 u32 h=asc+dsc,maxh=ROWBUF_PX/x->pw;if(h>maxh)h=maxh;if(asc>h)asc=h;
 LINEY[n]=y;LINEM[n]=asc|h<<16;return y+h;
}
static void layout(void){
 struct Ctx *x=CTX;u32 n=0,i=0,ls=0,len=x->len,words=0,tw=(x->pw-2*x->pad)*64,X=0,sp=~0u,y=0;int in=0;
 LINES[0]=0;
 while(i<len){
  u8 c=TEXT[i];
  if(c=='\n'){i++;y=line_done(n,ls,i,y);n++;LINES[n]=i;ls=i;X=0;sp=~0u;if(n>=LINES_CAP-2)break;continue;}
  u32 w=adv(ATTR[i],c);
  if(X+w>tw&&i>ls){
   u32 b=c==' '?i+1:sp!=~0u?sp+1:i;
   y=line_done(n,ls,b,y);n++;LINES[n]=b;ls=b;i=b;X=0;sp=~0u;if(n>=LINES_CAP-2)break;continue;
  }
  if(c==' ')sp=i;
  X+=w;i++;
 }
 y=line_done(n,ls,i<len?i:len,y);n++;LINEY[n]=y;
 for(u32 j=0;j<len;j++){int w=is_word(TEXT[j]);if(w&&!in)words++;in=w;}
 x->nl=n;x->words=words;
}
static u32 line_of(u32 pos){struct Ctx *x=CTX;u32 lo=0,hi=x->nl-1;while(lo<hi){u32 m=(lo+hi+1)/2;if(LINES[m]<=pos)lo=m;else hi=m-1;}return lo;}
static u32 line_end(u32 l){struct Ctx *x=CTX;return l+1<x->nl?LINES[l+1]:x->len;}
/* The last place the caret may stand on line l. */
static u32 line_last(u32 l){struct Ctx *x=CTX;u32 e=line_end(l);if(e>LINES[l]&&(TEXT[e-1]=='\n'||l+1<x->nl))return e-1;return e;}
/* Pixels from the line's start to pos, and the place nearest X (1/64 px) on line l. */
static u32 x_of(u32 pos){u32 l=line_of(pos),X=0;for(u32 p=LINES[l];p<pos;p++)X+=adv(ATTR[p],TEXT[p]);return X/64;}
static u32 pos_x(u32 l,u32 X){u32 p=LINES[l],m=line_last(l),acc=0;while(p<m){u32 w=adv(ATTR[p],TEXT[p]);if(acc+w/2>X)break;acc+=w;p++;}return p;}
static u32 line_h(u32 l){return LINEM[l]>>16;}
/* ---- Undo: a log of insertions and deletions with their text ---- */
static void undo_reset(void){struct Ctx *x=CTX;x->nops=0;x->utop=0;x->merge=0;}
static void undo_log(u32 pos,const u8 *t,u32 n,u32 ins){
 struct Ctx *x=CTX;if(!n)return;
 if(n>UTXT_CAP){undo_reset();return;}
 /* The styles go with the letters (ATTR is already the inserted text's, or still the deleted one's). */
 if(ins&&x->merge&&x->nops){struct Op *o=&OPS[x->nops-1];if(o->ins==1&&o->pos+o->len==pos&&x->utop+n<=UTXT_CAP&&o->at+o->len==x->utop){move(UTXT+x->utop,t,n);move(UATTR+x->utop,ATTR+pos,n);x->utop+=n;o->len+=n;return;}}
 if(x->nops>=OPS_CAP||x->utop+n>UTXT_CAP)undo_reset();
 struct Op *o=&OPS[x->nops++];o->pos=pos;o->len=n;o->at=x->utop;o->ins=ins;move(UTXT+x->utop,t,n);move(UATTR+x->utop,ATTR+pos,n);x->utop+=n;
}
/* ---- Editing ---- */
static int ins_raw(u32 pos,const u8 *t,const u8 *a,u32 n){
 struct Ctx *x=CTX;if(!n)return 1;if(x->len+n>TEXT_CAP){x->msg[0]=0;scat(x->msg,0,"Documento demasiado grande");return 0;}
 for(u32 i=x->len;i>pos;i--){TEXT[i-1+n]=TEXT[i-1];ATTR[i-1+n]=ATTR[i-1];}
 for(u32 i=0;i<n;i++){TEXT[pos+i]=t[i];ATTR[pos+i]=a?a[i]:(u8)x->tsty;}x->len+=n;x->dirty=1;return 1;
}
static void del_raw(u32 pos,u32 n){struct Ctx *x=CTX;if(!n)return;move(TEXT+pos,TEXT+pos+n,x->len-pos-n);move(ATTR+pos,ATTR+pos+n,x->len-pos-n);x->len-=n;x->dirty=1;}
static void insert_a(const u8 *t,const u8 *a,u32 n,u32 typed){
 struct Ctx *x=CTX;u32 pos=x->cur;
 if(!ins_raw(pos,t,a,n))return;
 x->merge=typed;undo_log(pos,t,n,1);x->merge=typed;
 x->cur=x->anc=pos+n;
}
static void insert(const u8 *t,u32 n,u32 typed){
 struct Ctx *x=CTX;u32 pos=x->cur;
 if(!ins_raw(pos,t,0,n))return;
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
 if(o->ins==1){del_raw(o->pos,o->len);x->cur=x->anc=o->pos;}
 else if(o->ins==2){move(ATTR+o->pos,UATTR+o->at,o->len);x->cur=o->pos+o->len;x->anc=o->pos;x->dirty=1;}
 else{ins_raw(o->pos,UTXT+o->at,UATTR+o->at,o->len);x->cur=o->pos+o->len;x->anc=o->pos;}
 x->utop=o->at;x->merge=0;
}
static void copy_sel(void){struct Ctx *x=CTX;if(!has_sel())return;u32 n=sel_b()-sel_a();if(n>CLIP_CAP)n=CLIP_CAP;move(CLIP,TEXT+sel_a(),n);move(CLIPA,ATTR+sel_a(),n);x->clen=n;}
/* The typing style follows the caret: the letter before it (the first one at the start). */
static void caret_style(void){struct Ctx *x=CTX;if(x->cur)x->tsty=ATTR[x->cur-1];else if(x->len)x->tsty=ATTR[0];}
/* ---- Format: on the selection (one undo step), or on what is typed next ---- */
enum {FM_FAM,FM_SIZE,FM_COLOR,FM_BOLD,FM_ITAL,FM_UNDER,FM_GROW};
static u32 cur_sty(void){struct Ctx *x=CTX;return x->cur!=x->anc?ATTR[x->cur<x->anc?x->cur:x->anc]:x->tsty;}
static u32 sty_derive(u32 s,u32 what,u32 val,u32 on){
 struct Sty t=STY[s];if(!t.fam[0])t=STY[0];
 if(what==FM_FAM){zero(t.fam,44);const char *n=FAMS[val].name;for(u32 i=0;n[i]&&i<43;i++)t.fam[i]=n[i];}
 else if(what==FM_SIZE)t.size=(u8)val;
 else if(what==FM_GROW){s32 v=(s32)t.size+(s32)val;if(v<(s32)SIZE_MIN)v=SIZE_MIN;if(v>(s32)SIZE_MAX)v=SIZE_MAX;t.size=(u8)v;}
 else if(what==FM_COLOR)t.color=val;
 else{u32 b=what==FM_BOLD?F_BOLD:what==FM_ITAL?F_ITAL:F_UNDER;if(on)t.flags|=(u8)b;else t.flags&=(u8)~b;}
 if(sty_same(&t,&STY[s]))return s;
 u32 r=sty_find(&t);return r<256?r:s;
}
static void refresh(void);static void paint_fbar(void);
static void fmt_set(u32 what,u32 val){
 struct Ctx *x=CTX;u32 s0=cur_sty(),on=0; if(what==FM_BOLD)on=!(STY[s0].flags&F_BOLD);else if(what==FM_ITAL)on=!(STY[s0].flags&F_ITAL);else if(what==FM_UNDER)on=!(STY[s0].flags&F_UNDER);
 if(x->cur==x->anc){x->tsty=sty_derive(x->tsty,what,val,on);paint_fbar();return;}
 u32 a=x->cur<x->anc?x->cur:x->anc,b=x->cur<x->anc?x->anc:x->cur,n=b-a;
 static u16 map[256];for(u32 i=0;i<256;i++)map[i]=0xffff;
 if(n<=UTXT_CAP){x->merge=0;undo_log(a,TEXT+a,n,2);}else undo_reset();
 for(u32 p=a;p<b;p++){u32 s=ATTR[p];if(map[s]==0xffff)map[s]=(u16)sty_derive(s,what,val,on);ATTR[p]=(u8)map[s];}
 x->dirty=1;refresh();
}
/* ---- Painting ---- */
#define C_DESK 0xdfe5eeu
#define C_PAGE 0xffffffu
#define C_INK 0x1b2333u
#define C_SEL 0xbfdbfeu
#define C_BAR 0x0f172au
#define C_BAR2 0x1e293bu
#define C_ACCENT 0x22d3eeu
/* Line l at screen row y, hc rows of it at most (the page's bottom cuts the last one). */
static void paint_line(u32 l,u32 y,u32 hc){
 struct Ctx *x=CTX;u32 k=x->k,w=x->pw,h=line_h(l),asc=LINEM[l]&0xffff;
 if(h>hc)h=hc;if(!h||w*h>ROWBUF_PX)return;
 for(u32 i=0;i<w*h;i++)ROWBUF[i]=C_PAGE;
 u32 s=LINES[l],e=line_end(l),a=sel_a(),b=sel_b(),X=x->pad*64,cx=~0u;int caret=line_of(x->cur)==l&&x->mode==M_EDIT;
 for(u32 p=s;p<e;p++){
  u8 c=TEXT[p];u32 st=ATTR[p],wv=adv(st,c);if(p==x->cur)cx=X/64;
  if(p>=a&&p<b){u32 ww=c=='\n'?adv(st,' '):wv,x0=X/64,x1=(X+ww)/64;for(u32 j=0;j<h;j++)for(u32 i=x0;i<x1&&i<w;i++)ROWBUF[j*w+i]=C_SEL;}
  if(c=='\n')break;
  X+=wv;
 }
 /* The letters over the selection's colour, then the underlines. */
 X=x->pad*64;
 for(u32 p=s;p<e;p++){
  u8 c=TEXT[p];if(c=='\n')break;u32 st=ATTR[p],wv=adv(st,c);
  draw_letter(st,c,(s32)(X/64),(s32)asc,ROWBUF,w,h,0,0,0);
  if(STY[st].flags&F_UNDER){u32 px=CTX->spx[st],t=px/16?px/16:1,uy=asc+(px/10?px/10:1);for(u32 j=uy;j<uy+t&&j<h;j++)for(u32 i=X/64;i<(X+wv)/64&&i<w;i++)ROWBUF[j*w+i]=STY[st].color&0xffffff;}
  X+=wv;
 }
 if(caret){if(cx==~0u)cx=X/64;u32 cw=k;for(u32 j=k;j+k<h;j++)for(u32 i=0;i<2*cw;i++)if(cx+i<w)ROWBUF[j*w+cx+i]=C_INK;}
 pointer_hide();
 if(plain())for(u32 j=0;j<h;j++){u32 *d=(void *)(P.fb+(u64)(y+j)*P.stride+x->px0);const u32 *q=ROWBUF+j*w;u64 n=w;__asm__ volatile("rep movsl":"+D"(d),"+S"(q),"+c"(n)::"memory");}
 else for(u32 j=0;j<h;j++)for(u32 i=0;i<w;i++)spx(x->px0+i,y+j,pack_rgb(ROWBUF[j*w+i]));
 pointer_show();
}
/* How many whole lines fit from the top one. */
static u32 vis_lines(void){struct Ctx *x=CTX;u32 n=0;while(x->top+n<x->nl&&LINEY[x->top+n+1]-LINEY[x->top]<=x->vh)n++;return n?n:1;}
static void paint_scroll(void){
 struct Ctx *x=CTX;u32 y0=x->ty,hh=x->vh;x->rows=vis_lines();
 pointer_hide();rect(x->sbx,y0,x->sbw,hh,0xcbd5e1u);
 u32 total=x->nl>x->rows?x->nl:x->rows,th=hh*x->rows/total;if(th<12*x->k)th=12*x->k;if(th>hh)th=hh;
 u32 ty=total>x->rows?y0+(hh-th)*x->top/(total-x->rows):y0;rect(x->sbx,ty,x->sbw,th,0x64748bu);
 pointer_show();
}
static void paint_text(void){
 struct Ctx *x=CTX;u32 l=x->top,yy=0;
 while(l<x->nl){yy=LINEY[l]-LINEY[x->top];if(yy>=x->vh)break;paint_line(l,x->ty+yy,x->vh-yy);yy+=line_h(l);l++;}
 if(yy<x->vh){pointer_hide();rect(x->px0,x->ty+yy,x->pw,x->vh-yy,C_PAGE);pointer_show();}
 paint_scroll();
}
static void paint_status(void){
 struct Ctx *x=CTX;u32 k=x->k,y=x->H-x->stat;char t[96];
 int off=off_begin(y,x->stat);
 pointer_hide();rect(0,y,x->W,x->stat,C_BAR2);
 u32 l=line_of(x->cur),n=scat(t,0,"L\xa1nea ");n=snum(t,n,l+1);n=scat(t,n,", columna ");n=snum(t,n,x->cur-LINES[l]+1);n=scat(t,n,"     ");n=snum(t,n,x->words);scat(t,n," palabras");
 fb_text(12*k,y+(x->stat-16*k)/2,t,0xcbd5e1u,k);
 const char *r=x->msg[0]?x->msg:x->dirty?"Sin guardar":"Guardado";char m[96];to850(m,r,96);
 fb_text(x->W-12*k-tcl(m)*8*k,y+(x->stat-16*k)/2,m,x->msg[0]?0xfde68au:x->dirty?0xfca5a5u:0x86efacu,k);
 pointer_show();off_end(off);
 /* The format bar shows the caret's style. */
 paint_fbar();
}
static const char BUTTONS_TXT[]="Nuevo\0Abrir\0Guardar\0Guardar como\0Deshacer\0Cortar\0Copiar\0Pegar\0";
static const char *button_text(u32 i){const char *t=BUTTONS_TXT;while(i--)t+=slen(t)+1;return t;}
static void paint_bar(void){
 struct Ctx *x=CTX;u32 k=x->k,bh=x->bar;
 int off=off_begin(0,bh);
 pointer_hide();rect(0,0,x->W,bh,C_BAR);rect(0,bh-k,x->W,k,0x334155u);
 u32 bx=12*k;
 for(u32 i=0;i<NBUTTONS;i++){const char *t=button_text(i);u32 w=(tcl(t)*8+16)*k,h=28*k,y=(bh-h)/2;
  /* A small gap between the file buttons and the editing ones. */
  if(i==4)bx+=10*k;x->bx[i]=bx;x->bw[i]=w;
  u32 hov=x->hover==H_NEW+i;rect(bx,y,w,h,hov?0x334155u:0x1e293bu);rect(bx,y+h-k,w,k,hov?C_ACCENT:0x475569u);
  fb_text(bx+8*k,y+(h-16*k)/2,t,0xe2e8f0u,k);bx+=w+6*k;}
 /* The title only where it fits, between the buttons and the close box. */
 char t[120],m[120];to850(m,x->name[0]?x->name:"Sin t\xedtulo",120);u32 n=scat(t,0,"Editor de texto - ");scat(t,n,m);
 u32 room=x->W-2*bh>bx+24*k?x->W-2*bh-bx-24*k:0;const char *show=tcl(t)*8*k<=room?t:tcl(m)*8*k<=room?m:0;
 if(show){u32 tw=tcl(show)*8*k,tx=x->W/2>tw/2?x->W/2-tw/2:0;if(tx<bx+16*k)tx=bx+16*k;fb_text(tx,(bh-16*k)/2,show,0xf8fafcu,k);}
 u32 cx=x->W-bh;rect(cx,0,bh,bh-k,x->hover==H_CLOSE?0xdc2626u:0xc42b1cu);
 u32 c=0xffffffu,m0=bh/3,m1=bh-bh/3;
 for(u32 i=m0;i<m1;i++)for(u32 t2=0;t2<2*k;t2++){u32 o=cx+i+t2;spx(o,i,pack_rgb(c));spx(cx+bh-1-i-t2,i,pack_rgb(c));}
 /* 2026-12-18: "-", to minimise (include/minimo.h). */
 if(ventana_puede()){cx-=bh;rect(cx,0,bh,bh-k,x->hover==H_MIN?0x475569u:C_BAR);rect(cx+bh/3,bh/2-k,bh-2*(bh/3),2*k,0xffffffu);}
 pointer_show();off_end(off);
}
/* ---- The format bar: font, size, smaller, bigger, bold, italic, underline, colour ---- */
static const u8 SIZES[]={8,9,10,11,12,14,16,18,20,22,24,28,32,36,40,48,56,64,72,96};
#define NSIZES (sizeof(SIZES))
static const u32 COLORS[]={0x1b2333,0x000000,0x475569,0x94a3b8,0xffffff,0x7f1d1d,0xdc2626,0xf97316,0xeab308,0x854d0e,
 0x15803d,0x22c55e,0x0f766e,0x06b6d4,0x1d4ed8,0x3b82f6,0x4338ca,0x7c3aed,0xa21caf,0xdb2777,0xf9a8d4,0xfde68a,0xbbf7d0,0xbfdbfe};
#define NCOLORS (sizeof(COLORS)/4)
static const char *const FB_LABEL[NFBUTTONS]={0,0,"A-","A+","N","K","S",0};
static void fb_geom(void){
 struct Ctx *x=CTX;u32 k=x->k,bx=12*k;static const u16 wd[NFBUTTONS]={240,64,34,34,30,30,30,50};
 for(u32 i=0;i<NFBUTTONS;i++){if(i==2||i==4||i==7)bx+=10*k;x->fx[i]=bx;x->fw[i]=wd[i]*k;bx+=wd[i]*k+4*k;}
}
static void paint_fbar(void){
 struct Ctx *x=CTX;u32 k=x->k,y0=x->bar,bh=x->fbar,s=cur_sty();struct Sty *t=&STY[s];char m[64];
 int off=off_begin(y0,bh);
 pointer_hide();rect(0,y0,x->W,bh,0xe2e8f0u);rect(0,y0+bh-k,x->W,k,0xcbd5e1u);fb_geom();
 for(u32 i=0;i<NFBUTTONS;i++){u32 bx=x->fx[i],w=x->fw[i],h=26*k,y=y0+(bh-h)/2,hov=x->hover==H_FONT+i;
  u32 on=(i==4&&(t->flags&F_BOLD))||(i==5&&(t->flags&F_ITAL))||(i==6&&(t->flags&F_UNDER))||x->pop==(i==0?1u:i==1?2u:i==7?3u:9u);
  rect(bx,y,w,h,on?0xbfdbfeu:hov?0xf8fafcu:0xffffffu);rect(bx,y+h-k,w,k,on||hov?0x3b82f6u:0x94a3b8u);
  if(i==0){to850(m,t->fam[0]?t->fam:"Sistema",30);u32 n=slen(m),room=(w-28*k)/(8*k);if(n>room){m[room]=0;}fb_text(bx+8*k,y+(h-16*k)/2,m,C_INK,k);fb_text(bx+w-18*k,y+(h-16*k)/2,"\x1f",0x475569u,k);}
  else if(i==1){u32 n=snum(m,0,t->size);m[n]=0;fb_text(bx+8*k,y+(h-16*k)/2,m,C_INK,k);fb_text(bx+w-18*k,y+(h-16*k)/2,"\x1f",0x475569u,k);}
  else if(i==7){rect(bx+6*k,y+5*k,w-26*k,h-10*k,0x475569u);rect(bx+7*k,y+6*k,w-28*k,h-12*k,t->color&0xffffff);fb_text(bx+w-17*k,y+(h-16*k)/2,"\x1f",0x475569u,k);}
  else{const char *l=FB_LABEL[i];if(i>=4&&i<=6){static const char *const FK[3]={"editor|N","editor|K","editor|S"};const char *t=idioma_tr(K,FK[i-4]);if(t!=FK[i-4])l=t;}u32 tw=tcl(l)*8*k,tx=bx+(w-tw)/2,ty=y+(h-16*k)/2;fb_text(tx,ty,l,C_INK,k);
   if(i==4)fb_text(tx+k,ty,l,C_INK,k);if(i==6)rect(tx,ty+15*k,tw,k,C_INK);}}
 pointer_show();off_end(off);
}
/* The lists under the font, size and colour buttons (pop 1, 2, 3). */
#define POP_VIS 14u
static u32 pop_rh(void){return CTX->pop==1?30*CTX->k:22*CTX->k;}
static u32 pop_count(void){struct Ctx *x=CTX;return x->pop==1?nfam:x->pop==2?NSIZES:NCOLORS;}
/* One colour cell, or one row of the font or size list (its own letters kept inside the row). Hovering only
 * paints the row that loses the mark and the one that gets it (user, 2026-11-27: no repainting everything). */
static void pop_cell(u32 i){
 struct Ctx *x=CTX;u32 k=x->k,cx=x->pop_x+6*k+(i%6)*30*k,cy=x->pop_y+6*k+(i/6)*30*k;
 rect(cx-2*k,cy-2*k,30*k,30*k,i==x->pop_sel?0x3b82f6u:0xffffffu);rect(cx,cy,26*k,26*k,0x94a3b8u);rect(cx+k,cy+k,24*k,24*k,COLORS[i]);
}
static void pop_row(u32 r){
 struct Ctx *x=CTX;u32 k=x->k,px=x->pop_x,w=x->pop_w,rh=pop_rh();
 if(r<x->pop_top||r>=x->pop_top+POP_VIS||r>=pop_count())return;
 u32 y=x->pop_y+4*k+(r-x->pop_top)*rh;rect(px+3*k,y,w-12*k,rh,r==x->pop_sel?C_SEL:0xffffffu);
 char m[64];
 if(x->pop==2){u32 j=snum(m,0,SIZES[r]);m[j]=0;fb_text(px+12*k,y+(rh-16*k)/2,m,C_INK,k);return;}
 /* Each family's name in its own letters (the system's: its own font). */
 if(r==0){fb_text(px+12*k,y+(rh-16*k)/2,"Sistema",C_INK,k);return;}
 struct Sty tmp;sty_default(&tmp);zero(tmp.fam,44);for(u32 j=0;FAMS[r].name[j]&&j<43;j++)tmp.fam[j]=FAMS[r].name[j];tmp.size=18;
 /* Slot 255 is only lent for the drawing. */
 struct Sty keep=STY[255];u32 kok=x->sok[255];STY[255]=tmp;x->sok[255]=0;
 s32 asc=((s32)rh-(s32)sty_h(255))/2+(s32)sty_asc(255);if(asc<0)asc=0;
 u32 X=0;for(const char *t=FAMS[r].name;*t;t++){u32 a=adv(255,(u8)*t);if((X+a)/64>w-28*k)break;draw_letter(255,(u8)*t,(s32)(X/64),asc,0,w-14*k,rh,1,px+12*k,y);X+=a;}
 STY[255]=keep;x->sok[255]=(u8)kok;if(kok)sty_work(255);
}
static void pop_mark(u32 s){
 struct Ctx *x=CTX;u32 old=x->pop_sel;x->pop_sel=s;pointer_hide();
 if(x->pop==3){if(old<NCOLORS)pop_cell(old);pop_cell(s);}else{pop_row(old);pop_row(s);}
 pointer_show();
}
static void paint_pop(void){
 struct Ctx *x=CTX;u32 k=x->k,px=x->pop_x,py=x->pop_y,w=x->pop_w,h=x->pop_h;
 pointer_hide();rect(px+3*k,py+3*k,w,h,0x94a3b8u);rect(px,py,w,h,0x475569u);rect(px+k,py+k,w-2*k,h-2*k,0xffffffu);
 if(x->pop==3){for(u32 i=0;i<NCOLORS;i++)pop_cell(i);pointer_show();return;}
 u32 rh=pop_rh(),n=pop_count();
 for(u32 i=0;i<POP_VIS&&x->pop_top+i<n;i++)pop_row(x->pop_top+i);
 if(n>POP_VIS){u32 hh=POP_VIS*rh,th=hh*POP_VIS/n,ty=py+4*k+(u32)((u64)(hh-th)*x->pop_top/(n-POP_VIS));rect(px+w-6*k,ty,3*k,th,0x94a3b8u);}
 pointer_show();
}
static void pop_open(u32 which){
 struct Ctx *x=CTX;u32 k=x->k,s=cur_sty(),i=which==1?0:which==2?1:7;fb_geom(); x->pop=which;x->pop_sel=0;x->pop_top=0;
 if(which==1){u32 f=fam_find(STY[s].fam);x->pop_sel=f==~0u?0:f;}
 if(which==2)for(u32 j=0;j<NSIZES;j++)if(SIZES[j]<=STY[s].size)x->pop_sel=j;
 if(which==3)for(u32 j=0;j<NCOLORS;j++)if(COLORS[j]==(STY[s].color&0xffffff))x->pop_sel=j;
 u32 n=pop_count();if(x->pop_sel>=POP_VIS)x->pop_top=x->pop_sel-POP_VIS/2;if(n>POP_VIS&&x->pop_top>n-POP_VIS)x->pop_top=n-POP_VIS;
 x->pop_x=x->fx[i];x->pop_y=x->bar+x->fbar-2*k;
 if(which==3){x->pop_w=(6*30+10)*k;x->pop_h=(4*30+10)*k;if(x->pop_x+x->pop_w>x->W)x->pop_x=x->W-x->pop_w-4*k;}
 else{x->pop_w=which==1?320*k:90*k;x->pop_h=(n<POP_VIS?n:POP_VIS)*pop_rh()+8*k;}
 paint_fbar();paint_pop();
}
static void paint_all(void);
static void pop_close(void){CTX->pop=0;paint_all();}
static void pop_choose(u32 r){
 struct Ctx *x=CTX;u32 which=x->pop;x->pop=0;paint_all();
 if(which==1&&r<nfam)fmt_set(FM_FAM,r);else if(which==2&&r<NSIZES)fmt_set(FM_SIZE,SIZES[r]);else if(which==3&&r<NCOLORS)fmt_set(FM_COLOR,COLORS[r]);
 paint_fbar();
}
static u32 pop_item(u32 px,u32 py){
 struct Ctx *x=CTX;u32 k=x->k;if(px<x->pop_x||px>=x->pop_x+x->pop_w||py<x->pop_y||py>=x->pop_y+x->pop_h)return ~0u;
 if(x->pop==3){if(px<x->pop_x+6*k||py<x->pop_y+6*k)return ~0u;u32 c=(px-x->pop_x-6*k)/(30*k),r=(py-x->pop_y-6*k)/(30*k);if(c>=6)return ~0u;u32 i=r*6+c;return i<NCOLORS?i:~0u;}
 if(py<x->pop_y+4*k)return ~0u;u32 i=x->pop_top+(py-x->pop_y-4*k)/pop_rh();return i<pop_count()?i:~0u;
}
static void pop_key(u8 k){
 struct Ctx *x=CTX;u32 n=pop_count(),s=x->pop_sel,step=x->pop==3?6:1;
 if(k==0x01){pop_close();return;}
 if(k==0x1c){pop_choose(s);return;}
 if(k==0x48||(x->pop==3&&k==0x4b)){u32 d=k==0x4b?1:step;s=s>=d?s-d:0;}
 else if(k==0x50||(x->pop==3&&k==0x4d)){u32 d=k==0x4d?1:step;s=s+d<n?s+d:n-1;}
 else if(k==0x49)s=s>POP_VIS?s-POP_VIS:0;else if(k==0x51)s=s+POP_VIS<n?s+POP_VIS:n-1;
 else if(k==0x47)s=0;else if(k==0x4f)s=n-1;else return;
 u32 nt=x->pop_top;if(x->pop!=3){if(s<nt)nt=s;else if(s>=nt+POP_VIS)nt=s-POP_VIS+1;}
 if(nt!=x->pop_top){x->pop_top=nt;x->pop_sel=s;paint_pop();}else pop_mark(s);
}
static void paint_desk(void){
 struct Ctx *x=CTX;u32 k=x->k;
 pointer_hide();
 rect(0,x->bar+x->fbar,x->W,x->H-x->bar-x->fbar-x->stat,C_DESK);
 rect(x->px0+3*k,x->top_y+3*k,x->pw,x->bot_y-x->top_y,0xc3cad6u);
 rect(x->px0,x->top_y,x->pw,x->bot_y-x->top_y,C_PAGE);
 pointer_show();
}
/* ---- Dialogs, drawn over the page ---- */
static u32 dlg_lines(void){return CTX->mode==M_OPEN?LIST_VIS+1:CTX->mode==M_SAVEAS?5:3;}
/* Guardar como: the formats' row, under the name. */
#define FMTC_W(k) (56*(k))
static void fmt_chip(u32 f,u32 *x0,u32 *y0,u32 *w,u32 *h);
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
  char m[40];to850(m,lab[i],40);fb_text(x0+(DLG_BTN_W(k)-tcl(m)*8*k)/2,y0+(h-16*k)/2,m,i?C_INK:0xffffffu,k);}
 if(hint&&bx+12*k+tcl(hint)*8*k+8*k<=left)fb_text(bx+12*k,by+bh-27*k,hint,0x64748bu,k);
}
static void fmt_chip(u32 f,u32 *x0,u32 *y0,u32 *w,u32 *h){
 struct Ctx *x=CTX;u32 k=x->k,bx,by,bw,bh;dlg_geom(&bx,&by,&bw,&bh);(void)bw;(void)bh;
 *w=FMTC_W(k);*h=22*k;*x0=bx+88*k+f*(FMTC_W(k)+4*k);*y0=by+100*k;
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
   u32 n;if(e==UP_ROW)n=scat(t,0,".. (subir una carpeta)");else if(e&FOLDER_ROW){to850(m,FNAMES[e&~FOLDER_ROW],96);n=scat(t,0,m);n=scat(t,n,"/");}
   else{to850(m,DIR[e].name+slen(x->dir),90);n=scat(t,0,m);}
   if(n>chars){t[chars]=0;if(chars>2){t[chars-1]='.';t[chars-2]='.';}}
   fb_text(bx+32*k,yy,t,C_INK,k);
   if(e!=UP_ROW&&!(e&FOLDER_ROW)){u64 kb=(DIR[e].bytes+1023)/1024;u32 j=snum(m,0,(u32)kb);scat(m,j," KB");fb_text(bx+bw-12*k-tcl(m)*8*k,yy,m,0x64748bu,k);}}
  if(x->lcount>LIST_VIS){u32 h=LIST_VIS*20*k,th=h*LIST_VIS/x->lcount,ty=by+38*k+(u32)((u64)(h-th)*x->ltop/(x->lcount-LIST_VIS));rect(bx+bw-5*k,ty,3*k,th,0x94a3b8u);}
  paint_dlg_buttons("Doble clic o Intro abre");
 }else if(x->mode==M_SAVEAS){
  box(&bx,&by,&bw,&bh,3);fb_text(bx+12*k,by+7*k,"Guardar como",0xffffffu,k);
  fb_text(bx+12*k,by+44*k,"Nombre (se guarda en " FOLDER "):",0x334155u,k);
  rect(bx+12*k,by+66*k,bw-24*k,24*k,0xffffffu);rect(bx+12*k,by+89*k,bw-24*k,k,C_ACCENT);
  to850(m,x->input,90);u32 n=scat(t,0,m);n=scat(t,n,"_");scat(t,n,FMT_EXT[x->sfmt]);fb_text(bx+16*k,by+70*k,t,C_INK,k);
  fb_text(bx+12*k,by+104*k,"Formato:",0x334155u,k);
  for(u32 f=0;f<NFMT;f++){u32 cx,cy,cw,ch;fmt_chip(f,&cx,&cy,&cw,&ch);u32 on=f==x->sfmt;
   rect(cx,cy,cw,ch,on?C_BAR2:0xe2e8f0u);rect(cx,cy+ch-k,cw,k,on?C_ACCENT:0x94a3b8u);
   fb_text(cx+(cw-tcl(FMT_LABEL[f])*8*k)/2,cy+(ch-16*k)/2,FMT_LABEL[f],on?0xffffffu:C_INK,k);}
  to850(m,FMT_INFO[x->sfmt],60);fb_text(bx+12*k,by+128*k,m,0x64748bu,k);
  paint_dlg_buttons("Tab: formato");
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
static void paint_all(void){paint_bar();paint_fbar();paint_desk();paint_text();paint_status();if(CTX->mode!=M_EDIT)paint_dialog();if(CTX->pop)paint_pop();}
/* Keeps the caret in view; returns 1 when the view moved. */
static int follow(void){
 struct Ctx *x=CTX;u32 l=line_of(x->cur),t=x->top;
 if(x->top>=x->nl)x->top=x->nl-1;
 if(l<x->top)x->top=l;else while(x->top<l&&LINEY[l+1]-LINEY[x->top]>x->vh)x->top++;
 /* The end of the document at the bottom of the page, not higher. */
 while(x->top&&LINEY[x->nl]-LINEY[x->top-1]<=x->vh)x->top--;
 x->rows=vis_lines();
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
static void doc_new(void){struct Ctx *x=CTX;x->len=0;x->cur=x->anc=0;x->top=0;x->name[0]=0;x->dirty=0;undo_reset();sty_reset();x->msg[0]=0;layout();}
/* ---- The document with its styles: "SAIDOC1\n", the styles (index, family, bits, size, colour), the text
 * and its styles in runs. Anything else is text. ---- */
static const char SAI_MAGIC[8]={'S','A','I','D','O','C','1','\n'};
static int ends_sai(const char *n){return ends_with(n,".sai");}
static int has_format(void){struct Ctx *x=CTX;if(ends_sai(x->name))return 1;for(u32 i=0;i<x->len;i++)if(ATTR[i])return 1;return 0;}
static void put32(u8 *p,u32 v){p[0]=(u8)v;p[1]=(u8)(v>>8);p[2]=(u8)(v>>16);p[3]=(u8)(v>>24);}
static u32 get32(const u8 *p){return (u32)p[0]|(u32)p[1]<<8|(u32)p[2]<<16|(u32)p[3]<<24;}
/* Into buf (len*6 + 20 KB at least); returns its bytes. */
static u32 sai_pack(u8 *b){
 struct Ctx *x=CTX;u32 o=8,nst=0;move(b,SAI_MAGIC,8);u32 at=o;o+=2;
 for(u32 i=0;i<256;i++){struct Sty *t=&STY[i];if(!t->fam[0])continue;u32 l=slen(t->fam);b[o++]=(u8)i;b[o++]=(u8)l;move(b+o,t->fam,l);o+=l;b[o++]=t->flags;b[o++]=t->size;put32(b+o,t->color);o+=4;nst++;}
 b[at]=(u8)nst;b[at+1]=(u8)(nst>>8);
 put32(b+o,x->len);o+=4;move(b+o,TEXT,x->len);o+=x->len;
 u32 rn=o;o+=4;u32 runs=0;
 for(u32 i=0;i<x->len;){u32 j=i;while(j<x->len&&ATTR[j]==ATTR[i])j++;put32(b+o,j-i);b[o+4]=ATTR[i];o+=5;runs++;i=j;}
 put32(b+rn,runs);return o;
}
static int sai_unpack(const u8 *b,u32 n){
 struct Ctx *x=CTX;if(n<16)return 0;u32 o=8,nst=b[o]|b[o+1]<<8;o+=2;sty_reset();zero(STY,256*sizeof(struct Sty));
 for(u32 i=0;i<nst;i++){if(o+2>n)return 0;u32 idx=b[o],l=b[o+1];o+=2;if(o+l+6>n||l>43)return 0;struct Sty *t=&STY[idx];zero(t,sizeof(*t));move(t->fam,b+o,l);o+=l;t->flags=b[o];t->size=b[o+1];t->color=get32(b+o+2);o+=6;}
 if(!STY[0].fam[0])sty_default(&STY[0]);
 if(o+4>n)return 0;u32 len=get32(b+o);o+=4;if(len>TEXT_CAP||o+len+4>n)return 0;
 move(TEXT,b+o,len);o+=len;u32 runs=get32(b+o);o+=4;u32 p=0;
 for(u32 r=0;r<runs&&p<len;r++){if(o+5>n)return 0;u32 c=get32(b+o);u8 s=b[o+4];o+=5;if(!STY[s].fam[0])s=0;for(u32 j=0;j<c&&p<len;j++)ATTR[p++]=s;}
 while(p<len)ATTR[p++]=0;
 x->len=len;for(u32 i=0;i<256;i++)x->sok[i]=0;return 1;
}
static int doc_load(const char *name){
 struct Ctx *x=CTX;struct Disk d;x->msg[0]=0;
 if(!disk_open(&d))return -1;
 if(!super_ok(&d)||!dir_load(&d)){disk_close(&d);scat(x->msg,0,"Disco de datos sin formato");return -1;}
 u32 i=dir_find(name);if(i==DISCO_NADA){disk_close(&d);scat(x->msg,0,"No existe ese documento");return 0;}
 u64 bytes=DIR[i].bytes;
 /* A model, a module or a picture is not text: its first 32 KB are looked at, and a zero byte means it is
  * not. Such a file is shown in hexadecimal (user, 2026-11-24: "el editor ha de tener capacidad de leer bin y
  * hexadecimal"), its first 400 KB; the view has no name, so saving makes a new text and never touches it. */
 {u32 look=bytes<32768?(u32)bytes:32768u,ls=(look+511)/512;u8 *probe=(u8 *)ROWBUF;int bin=0;
  if(ls&&!blk(&d,probe,DIR[i].lba,ls,0)){disk_close(&d);scat(x->msg,0,"Error de lectura");return -1;}
  /* A document with styles (phase 2). */
  if(look>=16){int sai=1;for(u32 j=0;j<8;j++)if(probe[j]!=(u8)SAI_MAGIC[j])sai=0;
   if(sai){
    if(bytes>TEXT_CAP*7ull){disk_close(&d);scat(x->msg,0,"Documento demasiado grande");return -1;}
    u32 pages=(u32)((bytes+4095)/4096);u8 *raw=K->alloc(pages);if(!raw){disk_close(&d);scat(x->msg,0,"Sin memoria");return -1;}
    u32 ns=(u32)((bytes+511)/512);int rok=1;for(u32 s=0;s<ns&&rok;s+=2048){u32 c=ns-s>2048?2048:ns-s;rok=blk(&d,raw+(u64)s*512,DIR[i].lba+s,c,0);}
    disk_close(&d);
    int ok=rok&&sai_unpack(raw,(u32)bytes);K->free(raw,pages);
    if(!ok){doc_new();scat(x->msg,0,rok?"Documento con formato estropeado":"Error de lectura");return -1;}
    x->cur=x->anc=0;x->top=0;set_name(name);x->dirty=0;undo_reset();caret_style();layout();
    scat(x->msg,0,"Documento abierto");return 1;
   }}
  for(u32 j=0;j<look;j++)if(!probe[j]){bin=1;break;}
  if(bin){
   static const char hx[]="0123456789ABCDEF";u32 n=bytes>409600u?409600u:(u32)bytes,ns=(n+511)/512;u8 *raw=UTXT;int rok=1;
   for(u32 s=0;s<ns&&rok;s+=256){u32 c=ns-s>256?256:ns-s;rok=blk(&d,raw+s*512,DIR[i].lba+s,c,0);}
   disk_close(&d);
   if(!rok){scat(x->msg,0,"Error de lectura");return -1;}
   u32 o=0;
   for(u32 a=0;a<n;a+=16){
    for(int sh=28;sh>=0;sh-=4)TEXT[o++]=(u8)hx[(a>>sh)&15];TEXT[o++]=' ';TEXT[o++]=' ';
    for(u32 j=0;j<16;j++){if(a+j<n){TEXT[o++]=(u8)hx[raw[a+j]>>4];TEXT[o++]=(u8)hx[raw[a+j]&15];}else{TEXT[o++]=' ';TEXT[o++]=' ';}TEXT[o++]=' ';if(j==7)TEXT[o++]=' ';}
    TEXT[o++]=' ';TEXT[o++]='|';for(u32 j=0;j<16&&a+j<n;j++){u8 c=raw[a+j];TEXT[o++]=c>=0x20&&c<0x7f?c:'.';}TEXT[o++]='|';TEXT[o++]='\n';
   }
   /* Columns that line up and fit the page: the system's letters, as before. */
   sty_reset();zero(STY[0].fam,44);scat(STY[0].fam,0,"Sistema");STY[0].size=16;
   zero(ATTR,o);x->len=o;x->cur=x->anc=0;x->top=0;x->name[0]=0;x->dirty=0;undo_reset();layout();
   u32 k=scat(x->msg,0,"Vista hexadecimal (solo lectura)");if(bytes>n)scat(x->msg,k,": los primeros 400 KB");
   return 1;
  }}
 if(bytes>TEXT_CAP){disk_close(&d);scat(x->msg,0,"Documento demasiado grande (2 MB como mucho)");return -1;}
 u64 sec=(bytes+511)/512;int ok=1;
 for(u64 s=0;s<sec&&ok;s+=2048){u32 c=sec-s>2048?2048:(u32)(sec-s);ok=blk(&d,TEXT+s*512,DIR[i].lba+s,c,0);}
 disk_close(&d);
 if(!ok){x->len=0;scat(x->msg,0,"Error de lectura");layout();return -1;}
 x->len=(u32)bytes;normalise();sty_reset();zero(ATTR,x->len);x->cur=x->anc=0;x->top=0;set_name(name);x->dirty=0;undo_reset();layout();
 scat(x->msg,0,"Documento abierto");return 1;
}
/* ---- Standard formats for other computers (user, 2026-11-27: "guardar como tiene que poder guardar también
 * en formatos estándar"): RTF (Word, WordPad, LibreOffice), DOCX (Word) and HTML (any browser), with fonts,
 * sizes (px x 0.75 = points), colours, bold, italic and underline. ---- */
struct Wr {u8 *b;u32 n,cap;int over;};
static void wc(struct Wr *w,u8 c){if(w->n<w->cap)w->b[w->n++]=c;else w->over=1;}
static void ws(struct Wr *w,const char *s){while(*s)wc(w,(u8)*s++);}
static void wn(struct Wr *w,u32 v){char t[12];u32 n=0;do{t[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)wc(w,(u8)t[--n]);}
static void whex(struct Wr *w,u32 v,u32 digits){static const char h[]="0123456789ABCDEF";while(digits--)wc(w,(u8)h[(v>>(digits*4))&15]);}
/* A Latin-1 letter as UTF-8 (HTML, DOCX), with &, < and > escaped. */
static void wu8(struct Wr *w,u8 c){if(c=='&')ws(w,"&amp;");else if(c=='<')ws(w,"&lt;");else if(c=='>')ws(w,"&gt;");else if(c=='"')ws(w,"&quot;");else if(c<0x80)wc(w,c);else{wc(w,(u8)(0xc0|c>>6));wc(w,(u8)(0x80|(c&0x3f)));}}
static void wu8s(struct Wr *w,const char *s){while(*s)wu8(w,(u8)*s++);}
static const char *exp_font(u32 s){const char *f=STY[s].fam[0]?STY[s].fam:STY[0].fam;return same_ci(f,"Sistema")?"Courier New":f;}
static u32 exp_half(u32 s){u32 z=STY[s].size?STY[s].size:DEF_SIZE;return z*3/2;}   /* half-points */
static void exp_rtf(struct Wr *w){
 struct Ctx *x=CTX;u8 fi[256],ci[256];const char *fn[256];u32 nf=0,cols[256],nc=0;
 for(u32 s=0;s<256;s++){fi[s]=ci[s]=0;if(!STY[s].fam[0]&&s)continue;const char *f=exp_font(s);u32 j=0;while(j<nf&&!same(fn[j],f))j++;if(j==nf)fn[nf++]=f;fi[s]=(u8)j;
  u32 c=STY[s].color&0xffffff,q=0;while(q<nc&&cols[q]!=c)q++;if(q==nc)cols[nc++]=c;ci[s]=(u8)(q+1);}
 ws(w,"{\\rtf1\\ansi\\ansicpg1252\\deff0{\\fonttbl");
 for(u32 j=0;j<nf;j++){ws(w,"{\\f");wn(w,j);wc(w,' ');for(const char *p=fn[j];*p;p++)wc(w,(u8)*p);ws(w,";}");}
 ws(w,"}{\\colortbl;");for(u32 q=0;q<nc;q++){ws(w,"\\red");wn(w,cols[q]>>16);ws(w,"\\green");wn(w,(cols[q]>>8)&255);ws(w,"\\blue");wn(w,cols[q]&255);wc(w,';');}
 ws(w,"}\r\n");
 for(u32 i=0;i<x->len;){u32 s=ATTR[i],e=i;while(e<x->len&&ATTR[e]==s)e++;
  ws(w,"{\\f");wn(w,fi[s]);ws(w,"\\fs");wn(w,exp_half(s));ws(w,"\\cf");wn(w,ci[s]);if(STY[s].flags&F_BOLD)ws(w,"\\b");if(STY[s].flags&F_ITAL)ws(w,"\\i");if(STY[s].flags&F_UNDER)ws(w,"\\ul");wc(w,' ');
  for(;i<e;i++){u8 c=TEXT[i];if(c=='\n')ws(w,"\\par\r\n");else if(c=='\\'||c=='{'||c=='}'){wc(w,'\\');wc(w,c);}else if(c>=0x80){ws(w,"\\'");whex(w,c,2);}else if(c>=0x20)wc(w,c);}
  ws(w,"}");}
 ws(w,"}\r\n");
}
static void exp_html(struct Wr *w){
 struct Ctx *x=CTX;
 ws(w,"<!DOCTYPE html>\r\n<html lang=\"es\"><head><meta charset=\"utf-8\"><title>");const char *b=x->name;for(u32 i=0;x->name[i];i++)if(x->name[i]=='/')b=x->name+i+1;wu8s(w,b[0]?b:"Documento");
 ws(w,"</title></head>\r\n<body style=\"max-width:50em;margin:2em auto\">\r\n<p>");
 u32 open=0;
 for(u32 i=0;i<=x->len;i++){
  if(i==x->len||TEXT[i]=='\n'||(open&&ATTR[i]!=ATTR[i-1])){if(open){ws(w,"</span>");open=0;}}
  if(i==x->len)break;
  if(TEXT[i]=='\n'){if(i==0||TEXT[i-1]=='\n')ws(w,"&nbsp;");ws(w,"</p>\r\n<p>");continue;}
  if(!open){u32 s=ATTR[i];ws(w,"<span style=\"font-family:'");wu8s(w,exp_font(s));ws(w,"';font-size:");wn(w,exp_half(s)/2);if(exp_half(s)&1)ws(w,".5");ws(w,"pt;color:#");whex(w,STY[s].color&0xffffff,6);
   if(STY[s].flags&F_BOLD)ws(w,";font-weight:bold");if(STY[s].flags&F_ITAL)ws(w,";font-style:italic");if(STY[s].flags&F_UNDER)ws(w,";text-decoration:underline");ws(w,"\">");open=1;}
  u8 c=TEXT[i];if(c==' '&&(i==0||TEXT[i-1]==' '||TEXT[i-1]=='\n'))ws(w,"&nbsp;");else if(c>=0x20)wu8(w,c);
 }
 ws(w,"</p>\r\n</body></html>\r\n");
}
static void exp_docx_doc(struct Wr *w){
 struct Ctx *x=CTX;
 ws(w,"<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n<w:document xmlns:w=\"http://schemas.openxmlformats.org/wordprocessingml/2006/main\"><w:body><w:p>");
 for(u32 i=0;i<x->len;){
  if(TEXT[i]=='\n'){ws(w,"</w:p><w:p>");i++;continue;}
  u32 s=ATTR[i],e=i;while(e<x->len&&ATTR[e]==s&&TEXT[e]!='\n')e++;
  ws(w,"<w:r><w:rPr><w:rFonts w:ascii=\"");wu8s(w,exp_font(s));ws(w,"\" w:hAnsi=\"");wu8s(w,exp_font(s));ws(w,"\" w:cs=\"");wu8s(w,exp_font(s));ws(w,"\"/>");
  if(STY[s].flags&F_BOLD)ws(w,"<w:b/>");if(STY[s].flags&F_ITAL)ws(w,"<w:i/>");
  ws(w,"<w:color w:val=\"");whex(w,STY[s].color&0xffffff,6);ws(w,"\"/><w:sz w:val=\"");wn(w,exp_half(s));ws(w,"\"/><w:szCs w:val=\"");wn(w,exp_half(s));ws(w,"\"/>");
  if(STY[s].flags&F_UNDER)ws(w,"<w:u w:val=\"single\"/>");
  ws(w,"</w:rPr><w:t xml:space=\"preserve\">");for(;i<e;i++)if(TEXT[i]>=0x20)wu8(w,TEXT[i]);ws(w,"</w:t></w:r>");
 }
 ws(w,"</w:p><w:sectPr/></w:body></w:document>\r\n");
}
/* A ZIP with the files stored as they are (no compression): what DOCX is. */
static u32 crc32(const u8 *p,u32 n){u32 c=0xffffffffu;for(u32 i=0;i<n;i++){c^=p[i];for(int k=0;k<8;k++)c=c&1?(c>>1)^0xedb88320u:c>>1;}return ~c;}
static void w16(struct Wr *w,u32 v){wc(w,(u8)v);wc(w,(u8)(v>>8));}
static void w32(struct Wr *w,u32 v){w16(w,v&0xffff);w16(w,v>>16);}
static void zip_files(struct Wr *w,const char *const *names,const u8 *const *data,const u32 *len,u32 n){
 u32 off[4],crc[4];const u32 date=((2026-1980)<<9)|(11<<5)|27,time=12<<11;
 for(u32 f=0;f<n;f++){off[f]=w->n;crc[f]=crc32(data[f],len[f]);u32 nl=slen(names[f]);
  w32(w,0x04034b50);w16(w,20);w16(w,0);w16(w,0);w16(w,time);w16(w,date);w32(w,crc[f]);w32(w,len[f]);w32(w,len[f]);w16(w,nl);w16(w,0);ws(w,names[f]);
  for(u32 i=0;i<len[f];i++)wc(w,data[f][i]);}
 u32 cd=w->n;
 for(u32 f=0;f<n;f++){u32 nl=slen(names[f]);
  w32(w,0x02014b50);w16(w,20);w16(w,20);w16(w,0);w16(w,0);w16(w,time);w16(w,date);w32(w,crc[f]);w32(w,len[f]);w32(w,len[f]);w16(w,nl);w16(w,0);w16(w,0);w16(w,0);w16(w,0);w32(w,0);w32(w,off[f]);ws(w,names[f]);}
 u32 cdn=w->n-cd;w32(w,0x06054b50);w16(w,0);w16(w,0);w16(w,n);w16(w,n);w32(w,cdn);w32(w,cd);w16(w,0);
}
static const char DOCX_TYPES[]="<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n<Types xmlns=\"http://schemas.openxmlformats.org/package/2006/content-types\"><Default Extension=\"rels\" ContentType=\"application/vnd.openxmlformats-package.relationships+xml\"/><Default Extension=\"xml\" ContentType=\"application/xml\"/><Override PartName=\"/word/document.xml\" ContentType=\"application/vnd.openxmlformats-officedocument.wordprocessingml.document.main+xml\"/></Types>";
static const char DOCX_RELS[]="<?xml version=\"1.0\" encoding=\"UTF-8\" standalone=\"yes\"?>\r\n<Relationships xmlns=\"http://schemas.openxmlformats.org/package/2006/relationships\"><Relationship Id=\"rId1\" Type=\"http://schemas.openxmlformats.org/officeDocument/2006/relationships/officeDocument\" Target=\"word/document.xml\"/></Relationships>";
/* The page in a standard format, written as NAME (the page keeps its own name and file). */
static int doc_export(const char *name,u32 fmt){
 struct Ctx *x=CTX;struct Disk d;x->msg[0]=0;
 /* Room: every letter as up to 6 bytes, and each change of style ~400 more. */
 u32 runs=1;for(u32 i=1;i<x->len;i++)if(ATTR[i]!=ATTR[i-1]||TEXT[i]=='\n')runs++;
 u64 cap=(u64)x->len*6+(u64)runs*400+65536;if(cap>(200ull<<20)){scat(x->msg,0,"Documento demasiado grande para exportar");return 0;}
 u32 pages=(u32)((cap+4095)/4096);u8 *b=K->alloc(pages);if(!b){scat(x->msg,0,"Sin memoria");return 0;}
 struct Wr w={b,0,(u32)cap,0};u8 *z=0;u32 zp=0;
 if(fmt==FMT_RTF)exp_rtf(&w);else if(fmt==FMT_HTML)exp_html(&w);
 else{exp_docx_doc(&w);zp=(u32)((cap+8192+4095)/4096);z=K->alloc(zp);
  if(z&&!w.over){static const char *const names[3]={"[Content_Types].xml","_rels/.rels","word/document.xml"};const u8 *data[3]={(const u8 *)DOCX_TYPES,(const u8 *)DOCX_RELS,b};u32 len[3]={slen(DOCX_TYPES),slen(DOCX_RELS),w.n};
   struct Wr zw={z,0,zp*4096,0};zip_files(&zw,names,data,len,3);w=zw;}
  else w.over=1;}
 int ok=0;
 if(!w.over&&disk_open(&d)){if(super_ok(&d)&&dir_load(&d)){u32 pad=(512-w.n%512)%512;if(w.n+pad<=w.cap)for(u32 i=0;i<pad;i++)w.b[w.n+i]=0;ok=fs_write(&d,name,w.b,w.n);}disk_close(&d);}
 K->free(b,pages);if(z)K->free(z,zp);
 if(!ok){if(!x->msg[0])scat(x->msg,0,w.over?"No cabe al exportar":"No se ha podido exportar");return 0;}
 const char *bn=name;for(u32 i=0;name[i];i++)if(name[i]=='/')bn=name+i+1;u32 k=scat(x->msg,0,"Exportado: ");scat(x->msg,k,bn);return 1;
}
/* A document with styles goes to NAME.sai (a .txt keeps only letters); plain text stays text. force: -1 as it
 * comes, FMT_SAI or FMT_TXT (Guardar como chose it). */
static int doc_save2(const char *name0,int force);
static int doc_save(const char *name0){return doc_save2(name0,-1);}
static int doc_save2(const char *name0,int force){
 struct Ctx *x=CTX;struct Disk d;x->msg[0]=0;char name[100];u32 nl=0;for(;name0[nl]&&nl<95;nl++)name[nl]=name0[nl];name[nl]=0;
 int fmt=force==FMT_SAI?1:force==FMT_TXT?0:has_format();
 if(fmt&&!ends_sai(name)){if(ends_with(name,".txt"))nl-=4;if(nl+4>95){scat(x->msg,0,"Nombre demasiado largo");return 0;}scat(name,nl,".sai");}
 if(!disk_open(&d))return 0;
 if(!super_ok(&d)||!dir_load(&d)){disk_close(&d);scat(x->msg,0,"Disco de datos sin formato");return 0;}
 int ok;
 if(fmt){u32 pages=(u32)(((u64)x->len*6+20480+4095)/4096);u8 *b=K->alloc(pages);if(!b){disk_close(&d);scat(x->msg,0,"Sin memoria");return 0;}
  u32 n=sai_pack(b);u32 pad=(512-n%512)%512;for(u32 i=0;i<pad;i++)b[n+i]=0;ok=fs_write(&d,name,b,n);K->free(b,pages);}
 else{u32 pad=(512-x->len%512)%512;for(u32 i=0;i<pad;i++)TEXT[x->len+i]=0;ok=fs_write(&d,name,TEXT,x->len);}
 disk_close(&d);
 if(!ok){if(!x->msg[0])scat(x->msg,0,"No se ha podido guardar");return 0;}
 int renamed=!same(name,name0);set_name(name);x->dirty=0;
 if(renamed){u32 k=scat(x->msg,0,"Con formato: guardado como ");const char *b=name;for(u32 i=0;name[i];i++)if(name[i]=='/')b=name+i+1;scat(x->msg,k,b);}
 else scat(x->msg,0,"Guardado en el disco de datos");return 1;
}
/* Every file of the folder x->dir of the data disk, and its folders: ".." first, then the folders,
 * then the files, each by name. */
static char lowc(char c){return c>='A'&&c<='Z'?(char)(c+32):c;}
static const char *row_text(u32 e){return e&FOLDER_ROW?FNAMES[e&~FOLDER_ROW]:DIR[e].name+slen(CTX->dir);}
static int row_before(u32 a,u32 b){
 if(a==UP_ROW||b==UP_ROW)return a==UP_ROW&&b!=UP_ROW;
 if((a^b)&FOLDER_ROW)return (a&FOLDER_ROW)!=0;
 const char *p=row_text(a),*q=row_text(b);for(;;p++,q++){char c=lowc(*p),e=lowc(*q);if(c!=e)return (u8)c<(u8)e;if(!c)return 0;}
}
static void list_docs(void){
 struct Ctx *x=CTX;struct Disk d;x->lcount=0;x->lsel=0;x->ltop=0;x->nfold=0;x->lclick_row=~0u;
 if(!disk_open(&d)){if(x->dir[0]&&LIST)LIST[x->lcount++]=UP_ROW;return;}
 u32 total=disco->total;
 if(total+1>list_cap){
  if(LIST)K->free(LIST,list_pages);
  list_pages=((u64)(total+1)*100+4095)/4096;LIST=K->alloc(list_pages);list_cap=LIST?total+1:0;FNAMES=(char (*)[96])(LIST+list_cap);
  if(!LIST){disk_close(&d);scat(x->msg,0,"Sin memoria para la lista de archivos");return;}
 }
 if(x->dir[0])LIST[x->lcount++]=UP_ROW;
 u32 dl=slen(x->dir);
 if(super_ok(&d)&&dir_load(&d))for(u32 i=0;i<total;i++){
  if(!DIR[i].used)continue;const char *n=DIR[i].name;u32 j=0;while(j<dl&&n[j]==x->dir[j])j++;if(j<dl)continue;
  const char *r=n+dl;u32 s=0;while(r[s]&&r[s]!='/')s++;
  if(!r[s]){LIST[x->lcount++]=i;continue;}
  /* One row per folder, however many files it holds. */
  u32 f=0;for(;f<x->nfold;f++){u32 c=0;while(c<s&&FNAMES[f][c]==r[c])c++;if(c==s&&!FNAMES[f][s])break;}
  if(f==x->nfold&&s<95){for(u32 c=0;c<s;c++)FNAMES[f][c]=r[c];FNAMES[f][s]=0;x->nfold++;LIST[x->lcount++]=FOLDER_ROW|f;}
 }
 disk_close(&d);
 u32 gap=1;while(gap<x->lcount/3)gap=gap*3+1;
 for(;gap;gap/=3)for(u32 i=gap;i<x->lcount;i++){u32 v=LIST[i],j=i;while(j>=gap&&row_before(v,LIST[j-gap])){LIST[j]=LIST[j-gap];j-=gap;}LIST[j]=v;}
}
static void open_select(u32 r){struct Ctx *x=CTX;if(!x->lcount)return;if(r>=x->lcount)r=x->lcount-1;x->lsel=r;if(r<x->ltop)x->ltop=r;else if(r>=x->ltop+LIST_VIS)x->ltop=r-LIST_VIS+1;paint_dialog();}
static void open_up(void){struct Ctx *x=CTX;u32 n=slen(x->dir);if(!n)return;n--;while(n&&x->dir[n-1]!='/')n--;x->dir[n]=0;list_docs();paint_all();}
static void leave_dialog(void);
/* Enter on a row: into the folder, up, or the file into the page. */
static void open_row(void){
 struct Ctx *x=CTX;if(!x->lcount)return;u32 e=LIST[x->lsel];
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
/* The name without the extension of one of the formats (the format row says which). */
static void input_strip_ext(void){struct Ctx *x=CTX;for(u32 f=0;f<NFMT;f++)if(ends_with(x->input,FMT_EXT[f])){x->ilen-=slen(FMT_EXT[f]);x->input[x->ilen]=0;return;}
 if(ends_with(x->input,".htm")){x->ilen-=4;x->input[x->ilen]=0;}}
static void start_saveas(void){
 struct Ctx *x=CTX;x->input[0]=0;x->ilen=0;
 if(x->name[0]){const char *n=x->name;u32 f=slen(FOLDER),i=0;if(slen(n)>f){u32 j=0;for(;j<f&&n[j]==FOLDER[j];j++){}if(j==f)n+=f;}for(;n[i]&&i<80;i++)x->input[i]=n[i];x->input[i]=0;x->ilen=i;}
 x->sfmt=has_format()?FMT_SAI:FMT_TXT;input_strip_ext();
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
 struct Ctx *x=CTX;
 /* An extension typed by hand chooses the format. */
 for(u32 f=0;f<NFMT;f++)if(ends_with(x->input,FMT_EXT[f]))x->sfmt=f;if(ends_with(x->input,".htm"))x->sfmt=FMT_HTML;
 input_strip_ext();
 char full[100];u32 n=scat(full,0,FOLDER);n=scat(full,n,x->input);scat(full,n,FMT_EXT[x->sfmt]);
 if(!name_ok(full)||!x->ilen){scat(x->msg,0,"Escribe un nombre");paint_status();return;}
 if(!replace&&!(x->name[0]&&same(full,x->name))){struct Disk d;int exists=0;if(disk_open(&d)){if(super_ok(&d)&&dir_load(&d))exists=dir_find(full)!=DISCO_NADA;disk_close(&d);}
  if(exists){u32 i=0;for(;full[i];i++)x->input[i]=full[i];x->input[i]=0;enter(M_OVERWRITE);return;}}
 /* SAI and TXT become the page's file; the standard formats are a copy for other computers (the page keeps
  * its name), and count as saved when closing asked for it. */
 int ok=x->sfmt<=FMT_TXT?doc_save2(full,(int)x->sfmt):doc_export(full,x->sfmt);
 if(ok&&x->sfmt>FMT_TXT&&x->next!=A_NONE)x->dirty=0;
 if(ok&&x->next!=A_NONE){run_next();return;}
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
 if(x->npad)return (u8)x->npad;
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
static void move_to(u32 pos,int extend){struct Ctx *x=CTX;x->cur=pos;if(!extend)x->anc=pos;x->merge=0;caret_style();follow();paint_text();paint_status();}
/* ---- What the buttons, the keys and the right-button menu do ---- */
static int action_ok(u32 a){struct Ctx *x=CTX;if(a==MI_CUT||a==MI_COPY)return has_sel();if(a==MI_PASTE)return x->clen!=0;if(a==MI_UNDO)return x->nops!=0;if(a==MI_ALL)return x->len!=0;return 1;}
static void do_action(u32 a){
 struct Ctx *x=CTX;
 switch(a){
  case MI_UNDO:if(!x->nops){scat(x->msg,0,"Nada que deshacer");paint_status();return;}undo();refresh();return;
  case MI_CUT:if(!has_sel()){scat(x->msg,0,"Selecciona antes el texto");paint_status();return;}copy_sel();erase_sel();refresh();scat(x->msg,0,"Cortado");paint_status();return;
  case MI_COPY:if(!has_sel()){scat(x->msg,0,"Selecciona antes el texto");paint_status();return;}copy_sel();scat(x->msg,0,"Copiado");paint_status();return;
  case MI_PASTE:if(!x->clen){scat(x->msg,0,"No hay nada copiado");paint_status();return;}erase_sel();insert_a(CLIP,CLIPA,x->clen,0);refresh();return;
  case MI_BOLD:fmt_set(FM_BOLD,0);return;
  case MI_ITAL:fmt_set(FM_ITAL,0);return;
  case MI_UNDER:fmt_set(FM_UNDER,0);return;
  case MI_FONT:pop_open(1);return;
  case MI_SIZE:pop_open(2);return;
  case MI_COLOR:pop_open(3);return;
  case MI_ALL:x->anc=0;x->cur=x->len;paint_text();paint_status();return;
  case MI_OPEN:guarded(A_OPEN);return;
  case MI_SAVE:save();return;
  case MI_SAVEAS:start_saveas();return;
  case MI_NEW:guarded(A_NEW);return;
  default:return;
 }
}
static const char MENU_TXT[MENU_ITEMS][2][20]={{"Deshacer","Ctrl+Z"},{"Cortar","Ctrl+X"},{"Copiar","Ctrl+C"},{"Pegar","Ctrl+V"},{"Seleccionar todo","Ctrl+A"},
 {"Abrir...","Ctrl+O"},{"Guardar","Ctrl+S"},{"Guardar como...","May+Ctrl+S"},{"Nuevo","Ctrl+N"},
 {"Negrita","Ctrl+B"},{"Cursiva","Ctrl+I"},{"Subrayado","Ctrl+U"},{"Fuente...",""},{"Tama\xf1o...",""},{"Color...",""}};
#define MENU_RH(k) (22*(k))
static u32 menu_w(void){return (28*8+24)*CTX->k;}
static u32 menu_h(void){return MENU_ITEMS*MENU_RH(CTX->k)+8*CTX->k;}
static void menu_row(u32 i){
 struct Ctx *x=CTX;u32 k=x->k,mx=x->menu_x,w=menu_w(),y=x->menu_y+4*k+i*MENU_RH(k);int ok=action_ok(i);
 rect(mx+3*k,y,w-6*k,MENU_RH(k),i==x->menu_sel&&ok?C_SEL:0xffffffu);
 if(i==MI_OPEN||i==MI_BOLD)rect(mx+8*k,y,w-16*k,k,0xcbd5e1u);
 char m[24];to850(m,MENU_TXT[i][0],24);fb_text(mx+12*k,y+3*k,m,ok?C_INK:0xa0aab8u,k);
 fb_text(mx+w-12*k-tcl(MENU_TXT[i][1])*8*k,y+3*k,MENU_TXT[i][1],0x94a3b8u,k);
}
static void paint_menu(void){
 struct Ctx *x=CTX;u32 k=x->k,mx=x->menu_x,my=x->menu_y,w=menu_w(),h=menu_h();
 pointer_hide();rect(mx+3*k,my+3*k,w,h,0x94a3b8u);rect(mx,my,w,h,0x475569u);rect(mx+k,my+k,w-2*k,h-2*k,0xffffffu);
 for(u32 i=0;i<MENU_ITEMS;i++)menu_row(i);
 pointer_show();
}
/* Hovering repaints only the item that loses the mark and the one that gets it. */
static void menu_mark(u32 s){struct Ctx *x=CTX;u32 old=x->menu_sel;x->menu_sel=s;pointer_hide();if(old<MENU_ITEMS)menu_row(old);if(s<MENU_ITEMS)menu_row(s);pointer_show();}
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
/* Up and down keep the caret's place in pixels (goal-1). */
static void vertical(s32 d,int extend){
 struct Ctx *x=CTX;u32 l=line_of(x->cur);if(!x->goal)x->goal=x_of(x->cur)+1;
 s32 nl=(s32)l+d;if(nl<0)nl=0;if(nl>=(s32)x->nl)nl=(s32)x->nl-1;
 u32 g=x->goal;move_to(pos_x((u32)nl,(g-1)*64),extend);x->goal=g;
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
   case 0x2f:if(x->clen){erase_sel();insert_a(CLIP,CLIPA,x->clen,0);refresh();}return;
   case 0x2c:undo();caret_style();refresh();return;
   case 0x30:fmt_set(FM_BOLD,0);return;
   case 0x17:fmt_set(FM_ITAL,0);return;
   case 0x16:fmt_set(FM_UNDER,0);return;
   case 0x1b:fmt_set(FM_GROW,2);return;
   case 0x35:fmt_set(FM_GROW,(u32)-2);return;
   case 0x4b:move_to(word_left(x->cur),ext);return;
   case 0x4d:move_to(word_right(x->cur),ext);return;
   case 0x47:move_to(0,ext);return;
   case 0x4f:move_to(x->len,ext);return;
   default:return;
  }
 }
 if(x->npad){x->goal=0;type_char((u8)x->npad);return;}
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
  if(k==0x0f){x->sfmt=x->shift?(x->sfmt+NFMT-1)%NFMT:(x->sfmt+1)%NFMT;paint_dialog();return;}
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
 struct Ctx *x=CTX;int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;
  if(k==0xe0){x->e0=1;continue;}
  int e0=x->e0;x->e0=0;
  if(k==0x2a||k==0x36){x->shift=1;continue;}
  if(k==0xaa||k==0xb6){x->shift=0;continue;}
  if(k==0x1d){x->ctrl=1;continue;}
  if(k==0x9d){x->ctrl=0;continue;}
  if(k==0x38){if(e0)x->altgr=1;continue;}
  if(k==0xb8){x->altgr=0;continue;}
  if(k>=0x80)continue;
  if(k==0x45&&!e0&&!x->ctrl){x->numoff=!x->numoff;continue;}
  x->npad=x->ctrl?0:numerico(k,e0,(int)x->numoff,(int)x->shift);
  int fk=(k>=0x3b&&k<=0x44)||k==0x57||k==0x58;
  /* A list of the format bar takes them too. */
  if(x->pop){if(fk){pop_close();}else{pop_key(k);continue;}}
  /* The right-button menu takes the keys while it is open: arrows, Intro and Esc. */
  if(x->menu){
   if(fk||k==0x01){menu_close();if(!fk)continue;}
   else{u32 s=x->menu_sel;
    if(k==0x48||k==0x50){u32 n=0;do{s=k==0x50?(s>=MENU_ITEMS-1?0:s+1):(s==0||s>=MENU_ITEMS?MENU_ITEMS-1:s-1);n++;}while(!action_ok(s)&&n<MENU_ITEMS);menu_mark(s);}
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
 struct Ctx *x=CTX;u32 l=x->top;
 if(py<x->ty){l=x->top?x->top-1:0;}
 else{u32 yy=py-x->ty+LINEY[x->top];while(l+1<x->nl&&LINEY[l+1]<=yy)l++;}
 s32 X=(s32)px-(s32)(x->px0+x->pad);if(X<0)X=0;
 return pos_x(l,(u32)X*64);
}
static u32 hit(u32 px,u32 py){
 struct Ctx *x=CTX;
 if(py<x->bar){if(px>=x->W-x->bar)return H_CLOSE;if(px>=x->W-2*x->bar&&ventana_puede())return H_MIN;for(u32 i=0;i<NBUTTONS;i++)if(px>=x->bx[i]&&px<x->bx[i]+x->bw[i])return H_NEW+i;return H_NONE;}
 if(py<x->bar+x->fbar){for(u32 i=0;i<NFBUTTONS;i++)if(px>=x->fx[i]&&px<x->fx[i]+x->fw[i])return H_FONT+i;return H_NONE;}
 return H_NONE;
}
static void click_button(u32 h){
 if(h==H_NEW)guarded(A_NEW);else if(h==H_OPEN)guarded(A_OPEN);else if(h==H_SAVE)save();else if(h==H_SAVEAS)start_saveas();
 else if(h>=H_UNDO&&h<=H_PASTE)do_action(MI_UNDO+(h-H_UNDO));
 else if(h==H_FONT)pop_open(1);else if(h==H_SIZE)pop_open(2);else if(h==H_COLOR)pop_open(3);
 else if(h==H_SMALLER)fmt_set(FM_GROW,(u32)-2);else if(h==H_BIGGER)fmt_set(FM_GROW,2);
 else if(h==H_BOLD)fmt_set(FM_BOLD,0);else if(h==H_ITAL)fmt_set(FM_ITAL,0);else if(h==H_UNDER)fmt_set(FM_UNDER,0);
}
/* A click in a dialog: its buttons, and in Abrir the list (one click chooses, two open) and its bar. */
static void dialog_click(u32 px,u32 py){
 struct Ctx *x=CTX;u32 k=x->k,bx,by,bw,bh;dlg_geom(&bx,&by,&bw,&bh);const char *lab[3];u8 key[3];u32 n=dlg_buttons(lab,key);
 for(u32 i=0;i<n;i++){u32 x0,y0,h;dlg_button_at(i,n,&x0,&y0,&h);if(px>=x0&&px<x0+DLG_BTN_W(k)&&py>=y0&&py<y0+h){dialog_key(key[i]);return;}}
 if(x->mode==M_SAVEAS){for(u32 f=0;f<NFMT;f++){u32 cx,cy,cw,ch;fmt_chip(f,&cx,&cy,&cw,&ch);if(px>=cx&&px<cx+cw&&py>=cy&&py<cy+ch){x->sfmt=f;paint_dialog();return;}}}
 if(x->mode!=M_OPEN||px<bx||px>=bx+bw||py<by+38*k||py>=by+38*k+LIST_VIS*20*k)return;
 if(x->lcount>LIST_VIS&&px>=bx+bw-14*k){u32 mid=by+38*k+LIST_VIS*10*k;if(py<mid){x->ltop=x->ltop>LIST_VIS?x->ltop-LIST_VIS:0;}else{x->ltop+=LIST_VIS;if(x->ltop>x->lcount-LIST_VIS)x->ltop=x->lcount-LIST_VIS;}
  if(x->lsel<x->ltop)x->lsel=x->ltop;if(x->lsel>=x->ltop+LIST_VIS)x->lsel=x->ltop+LIST_VIS-1;paint_dialog();return;}
 u32 r=x->ltop+(py-by-38*k)/(20*k);if(r>=x->lcount)return;
 u64 now=CLOCK;int twice=x->lclick_row==r&&now-x->lclick_at<50;x->lclick_row=twice?~0u:r;x->lclick_at=now;
 x->lsel=r;paint_dialog();if(twice)open_row();
}
static int mouse(void){
 struct Ctx *x=CTX;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 /* Bit 0 the left button, bit 1 the right one (USB and PS/2 alike). */
 u32 b=raton->buttons,pressed=b&~x->buttons&1,right=b&~x->buttons&2,held=b&1;x->buttons=b; if(nx!=x->ppx||ny!=x->ppy){
  pointer_hide();x->ppx=nx;x->ppy=ny;pointer_show();
  if(x->menu){u32 s=menu_item(x->ppx,x->ppy);if(s!=x->menu_sel)menu_mark(s);}
  else if(x->pop){u32 s=pop_item(x->ppx,x->ppy);if(s!=~0u&&s!=x->pop_sel)pop_mark(s);}
  else{u32 h=hit(x->ppx,x->ppy);if(h!=x->hover){u32 was=x->hover;x->hover=h;if(was>=H_FONT||h>=H_FONT)paint_fbar();if(was<H_FONT||h<H_FONT)paint_bar();}}
  if(x->drag&&held&&x->mode==M_EDIT&&!x->menu){u32 p=text_pos(x->ppx,x->ppy);if(p!=x->cur){x->cur=p;follow();paint_text();paint_status();}}
 }
 if(!held)x->drag=0;
 /* Menu open: a click on an item does it; anywhere else only closes the menu. */
 if(x->menu){if(!pressed&&!right)return 0;u32 s=menu_item(x->ppx,x->ppy);menu_close();if(pressed&&s<MENU_ITEMS&&action_ok(s))do_action(s);return x->quit;}
 /* A format list open: a click on an item chooses it; the list's bar pages; anywhere else closes it. */
 if(x->pop){if(!pressed&&!right)return 0;u32 k=x->k;
  if(pressed&&x->pop!=3&&pop_count()>POP_VIS&&x->ppx>=x->pop_x+x->pop_w-14*k&&x->ppx<x->pop_x+x->pop_w&&x->ppy>=x->pop_y&&x->ppy<x->pop_y+x->pop_h){
   u32 n=pop_count(),mid=x->pop_y+x->pop_h/2;if(x->ppy<mid)x->pop_top=x->pop_top>POP_VIS?x->pop_top-POP_VIS:0;else{x->pop_top+=POP_VIS;if(x->pop_top>n-POP_VIS)x->pop_top=n-POP_VIS;}paint_pop();return 0;}
  u32 s=pop_item(x->ppx,x->ppy);if(pressed&&s!=~0u)pop_choose(s);else pop_close();return 0;}
 if(right&&x->mode==M_EDIT&&x->ppy>=x->bar&&x->ppy<x->H-x->stat){
  /* On the page and outside the selection, the caret goes there first, as in other editors. */
  if(x->ppy>=x->top_y&&x->ppy<x->bot_y&&x->ppx>=x->px0&&x->ppx<x->px0+x->pw){u32 p=text_pos(x->ppx,x->ppy);if(!has_sel()||p<sel_a()||p>sel_b()){x->cur=x->anc=p;x->goal=0;x->merge=0;paint_text();paint_status();}}
  menu_open(x->ppx,x->ppy);return 0;}
 if(!pressed)return 0;
 u32 h=hit(x->ppx,x->ppy);
 if(h==H_MIN){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(h==H_CLOSE){if(x->mode!=M_EDIT)return 0;guarded(A_QUIT);return x->quit;}
 if(x->mode!=M_EDIT){dialog_click(x->ppx,x->ppy);return x->quit;}
 if(h>=H_NEW&&h<=H_COLOR){click_button(h);return x->quit;}
 if(x->ppx>=x->sbx&&x->ppx<x->sbx+x->sbw&&x->ppy>=x->ty){u32 mid=x->ty+x->vh/2;s32 d=x->ppy<mid?-(s32)x->rows:(s32)x->rows;s32 t=(s32)x->top+d;if(t<0)t=0;if(x->nl>x->rows&&t>(s32)(x->nl-x->rows))t=(s32)(x->nl-x->rows);if(x->nl<=x->rows)t=0;x->top=(u32)t;paint_text();return 0;}
 if(x->ppy>=x->top_y&&x->ppy<x->bot_y&&x->ppx>=x->px0&&x->ppx<x->px0+x->pw){
  u32 p=text_pos(x->ppx,x->ppy);u64 now=CLOCK;
  if(now-x->click_at<50&&p==x->click_pos){u32 a=p,e=p;while(a&&is_word(TEXT[a-1]))a--;while(e<x->len&&is_word(TEXT[e]))e++;x->anc=a;x->cur=e;}
  else{x->cur=p;if(!x->shift)x->anc=p;x->drag=1;}
  x->click_at=now;x->click_pos=p;x->goal=0;x->merge=0;caret_style();paint_text();paint_status();
 }
 return 0;
}
static u32 loop(void){
 struct Ctx *x=CTX;u64 serviced=0;
 for(;;){
  u64 now=CLOCK;(void)serviced;(void)now;
  u32 k=keys();if(k)return k;
  if(mouse())return x->fkey?x->fkey:1;
  __asm__ volatile("hlt");
 }
}
static void screen_copy(int restore){
 u64 n=(u64)P.stride*4*P.height;u8 *fb=(u8 *)P.fb,*m=SAVED;
 if(restore){__asm__ volatile("rep movsb":"+D"(fb),"+S"(m),"+c"(n)::"memory");}else{__asm__ volatile("rep movsb":"+D"(m),"+S"(fb),"+c"(n)::"memory");}
}
static int geometry(void){
 struct Ctx *x=CTX;u32 k=P.width>=1600?2:1;x->k=k;x->W=P.width;x->H=P.height;x->bar=40*k;x->stat=28*k;
 x->cw=8*k;x->ch=20*k;x->pad=24*k;x->sbw=10*k;
 u32 room=x->W>2*(24*k)+x->sbw+16*k?x->W-2*(24*k)-x->sbw-16*k:0;u32 cols=(room>2*x->pad?room-2*x->pad:0)/x->cw;if(cols>80)cols=80;if(cols<20)return 0;
 x->cols=cols;x->pw=cols*x->cw+2*x->pad;x->px0=(x->W-x->pw-x->sbw-16*k)/2;x->sbx=x->px0+x->pw+12*k;
 x->fbar=36*k;x->top_y=x->bar+x->fbar+16*k;x->bot_y=x->H-x->stat-12*k;x->ty=x->top_y+16*k;
 if(x->bot_y<x->ty+4*x->ch)return 0;
 x->vh=x->bot_y-x->ty-8*k;x->rows=x->vh/x->ch;
 return x->pw*x->ch<=ROWBUF_PX;
}
/* What the slot keeps: the document stays in TEXT (EB), which is shared with the browser's pictures until the
 * kernel hands out memory, so its checksum says whether it is still whole. */
struct EdKept {u32 len,cur,anc,top,dirty,sum;char name[96];u32 asum,ssum,tsty,v2;};
static void ed_keep(void){struct Ctx *x=CTX;
 if(!x->keep||(!x->len&&!x->dirty)){hueco_quitar(HUECO_EDITOR);return;}
 struct EdKept e;zero(&e,sizeof(e));e.len=x->len;e.cur=x->cur;e.anc=x->anc;e.top=x->top;e.dirty=x->dirty;e.sum=hueco_suma(TEXT,x->len);for(u32 i=0;i<95&&x->name[i];i++)e.name[i]=x->name[i];
 e.asum=hueco_suma(ATTR,x->len);e.ssum=hueco_suma((const u8 *)STY,256*sizeof(struct Sty));e.tsty=x->tsty;e.v2=2;
 hueco_guardar(HUECO_EDITOR,x->dirty?"Editor *":"Editor","editor",&e,sizeof(e));
}
static int ed_resume(void){struct Ctx *x=CTX;struct EdKept e;
 if(!hueco_leer(HUECO_EDITOR,&e,sizeof(e)))return 0;
 if(e.v2!=2||e.len>TEXT_CAP||hueco_suma(TEXT,e.len)!=e.sum||hueco_suma(ATTR,e.len)!=e.asum||hueco_suma((const u8 *)STY,256*sizeof(struct Sty))!=e.ssum){hueco_quitar(HUECO_EDITOR);scat(x->msg,0,"El documento que dejaste abierto se ha perdido");return 0;}
 x->tsty=e.tsty<256?e.tsty:0;for(u32 i=0;i<256;i++)x->sok[i]=0;
 x->len=e.len;x->cur=e.cur<=e.len?e.cur:e.len;x->anc=e.anc<=e.len?e.anc:x->cur;x->top=e.top;x->dirty=e.dirty;
 for(u32 i=0;i<96;i++)x->name[i]=e.name[i];x->name[95]=0;layout();scat(x->msg,0,e.dirty?"Documento recuperado, sin guardar":"Documento recuperado");
 return 1;
}
__attribute__((used,noinline)) static u64 editor_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"editor");int from_lama=word(&arg,"lama");int from_files=!from_lama&&word(&arg,"archivos"),files_lama=from_files&&word(&arg,"lama");
 (void)caller;
 struct Ctx *x=CTX;zero(x,sizeof(*x));
 if(!geometry()){K->print("Editor: pantalla demasiado pequena\n");return 1;}
 x->ppx=(u32)raton->x;x->ppy=(u32)raton->y;x->buttons=raton->buttons;x->hover=H_NONE;
 teclas_vaciar();
 screen_copy(0);x->ui=1;fonts_scan();
 /* Put away before: it comes back as it was (letters, styles and all), unless a file is asked for by name. */
 if(!*arg&&ed_resume()){}else{char m[96];move(m,x->msg,96);doc_new();move(x->msg,m,96);}
 /* A bare name is a document of Documentos; a name with a folder ("IA/ia.cfg") is that file. Only a
  * name without a dot gets ".txt". A file that cannot be opened is not taken as the page's name, so
  * saving never writes over it. */
 if(*arg){char n[100];u32 k=0,slash=0,dot=0;for(u32 i=0;arg[i];i++){if(arg[i]=='/')slash=1,dot=0;else if(arg[i]=='.')dot=1;}
  /* From the explorer the name is the whole name on the disk, as it is. */
  if(!slash&&!from_files)k=scat(n,0,FOLDER);for(u32 i=0;arg[i]&&k<94;i++)n[k++]=arg[i];n[k]=0;if(!dot&&!from_files&&k<90)scat(n,k,".txt");
  int r=doc_load(n);if(!r){set_name(n);x->msg[0]=0;scat(x->msg,0,"Documento nuevo");}}
 paint_all();pointer_show(); u32 out=loop();
 pointer_hide();x->ui=0;screen_copy(1);teclas_vaciar(); ed_keep();
 (void)out;(void)from_lama;(void)files_lama;
 return 1;
}
/* nucleo2: the lamas call it ("editor lama"); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=((u64)P.stride*4*P.height+4095)/4096;
 eb_mem=(u64)k->find(EB_NAME);
 if(!eb_mem){eb_mem=(u64)k->alloc(EB_BYTES/4096);if(eb_mem)k->publish(EB_NAME,eb_mem);}
 ctx_mem=k->alloc(cp);saved_mem=k->alloc(sp);
 if(!ctx_mem||!saved_mem||!eb_mem){k->print("Editor: sin memoria\n");if(ctx_mem)k->free(ctx_mem,cp);if(saved_mem)k->free(saved_mem,sp);return 1;}
 /* The letters' store and the font engine's scratch: without them, only the system's letters. */
 u32 tp=GN*sizeof(struct GEnt)/4096,ap=GCAP/4096,scp=SCRATCH/4096;
 GTAB=k->alloc(tp);GARENA=k->alloc(ap);GSCR=k->alloc(scp);
 if(!GTAB||!GARENA||!GSCR){if(GTAB)k->free(GTAB,tp);if(GARENA)k->free(GARENA,ap);if(GSCR)k->free(GSCR,scp);GTAB=0;GARENA=0;GSCR=0;}
 else{zero(GTAB,GN*sizeof(struct GEnt));GTOP=0;GCOUNT=0;ft_scratch(GSCR,SCRATCH);}
 char line[160]="editor ";u32 n=7;for(u32 i=0;args[i]&&n<159;i++)line[n++]=args[i];line[n]=0;
 editor_impl(line,0);
 fonts_free();if(GTAB){k->free(GTAB,tp);k->free(GARENA,ap);k->free(GSCR,scp);}
 if(LIST){k->free(LIST,list_pages);LIST=0;list_cap=0;}
 k->free(ctx_mem,cp);k->free(saved_mem,sp);return 0;
}
