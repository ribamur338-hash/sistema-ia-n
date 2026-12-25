/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* HOJA.MOD: the spreadsheet (user, 2026-12-11: "como lo tienes para hacer una hoja de calculo" ... "me sirve esa
 * primera version"). Lamas > Aplicaciones > Hoja de calculo, or the console word "hoja" [NAME].
 * First version: a grid of 26 columns (A-Z) by 99 rows; a cell holds a number, a text or a formula ("=A1+B2*3")
 * with ranges (A1:A10) and SUMA, PROMEDIO, MIN, MAX, CONTAR, PRODUCTO, SI, ABS, REDONDEAR, RAIZ (and their English
 * names); arguments separated by ';' and ',' as the decimal sign, as in Spanish spreadsheets. Everything is
 * recalculated after each change; a cell that depends on itself says #CICLO. Saved to the data disk as
 * Documentos/NAME.hoja (its own text: "A1<TAB>what was typed") and Documentos/NAME.csv (values, ';', Latin-1, for
 * Windows). The sheet stays in memory between runs ("hoja.datos"). It takes the whole screen and gives it back.
 * Cells are kept in code page 437, the letters of the BIOS font every module draws with. The kernel is not touched. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../include/ventana.h"
#include "../../include/idioma.h"
#include "../../include/disco.h"
#include "../../include/numerico.h"
__attribute__((used)) const char mod_ayuda[] = "Hoja de calculo (lamas: Aplicaciones > Hoja de calculo): hoja [NOMBRE]";
typedef int32_t s32;typedef int64_t s64;typedef uint16_t u16;
#define NC 26u
#define NR 99u
#define CL 64u
#define HOJA_MAGIC 0x31414a48u /* "HJA1" */
/* What stays between runs. */
struct Hoja {u32 magic,r,c,top,left,dirty;char name[40];char cell[NR][NC][CL];};
static struct Hoja *H;
enum {E_OK,E_SYN,E_DIV,E_CYC,E_VAL,E_REF,E_DEEP};
static const char *const ERRTXT[]={"","#ERROR","#DIV/0!","#CICLO","#VALOR!","#REF!","#LARGO"};
#define PTR_W 12u
#define PTR_H 18u
struct Ctx {
 u32 k,W,H,tb,fb,gy,hh,rh,lw,cw,sh,vc,vr;
 int editing;char ebuf[CL];u32 elen,ecur;
 int prompt;char pbuf[40];u32 plen;
 int confirm_new;
 const char *msg;char msgbuf[120];
 u32 shift,ctrl,altgr,e0,dead,caps,numoff,npad;
 u32 px,py,under_on,buttons;u32 under[PTR_W*PTR_H];
 char clip[CL];
 double val[NR][NC];u8 kind[NR][NC],err[NR][NC],st[NR][NC];
 u32 depth;
};
static struct Ctx *X;
static u32 *screen_mem;
/* ---- Text in code page 437 ---- */
static const u8 PAIRS[][2]={{0xe1,0xa0},{0xe9,0x82},{0xed,0xa1},{0xf3,0xa2},{0xfa,0xa3},{0xf1,0xa4},{0xd1,0xa5},{0xfc,0x81},{0xdc,0x9a},
 {0xe7,0x87},{0xc7,0x80},{0xc9,0x90},{0xbf,0xa8},{0xa1,0xad},{0xba,0xa7},{0xaa,0xa6},{0xe0,0x85},{0xe8,0x8a},{0xec,0x8d},{0xf2,0x95},
 {0xf9,0x97},{0xe4,0x84},{0xeb,0x89},{0xef,0x8b},{0xf6,0x94},{0xe2,0x83},{0xea,0x88},{0xee,0x8c},{0xf4,0x93},{0xfb,0x96},{0xb7,0xfa},{0xac,0xaa},
 {0xc4,0x8e},{0xd6,0x99}};
static u8 lat2cp(u8 c){if(c<128)return c;for(u32 i=0;i<sizeof(PAIRS)/2;i++)if(PAIRS[i][0]==c)return PAIRS[i][1];
 switch(c){case 0xc1:return 'A';case 0xcd:return 'I';case 0xd3:return 'O';case 0xda:return 'U';case 0xb4:return '\'';case 0xa8:return '"';default:return '?';}}
static u8 cp2lat(u8 c){if(c<128)return c;for(u32 i=0;i<sizeof(PAIRS)/2;i++)if(PAIRS[i][1]==c)return PAIRS[i][0];return '?';}
static u32 slen(const char *s){u32 n=0;while(s[n])n++;return n;}
static u32 scpy(char *d,const char *s,u32 cap){u32 n=0;while(s[n]&&n+1<cap){d[n]=s[n];n++;}d[n]=0;return n;}
static u32 scat(char *d,const char *s,u32 cap){u32 n=slen(d);while(*s&&n+1<cap)d[n++]=*s++;d[n]=0;return n;}
static int upc(int c){return c>='a'&&c<='z'?c-32:c;}
static void cellname(u32 r,u32 c,char *o){u32 n=0;o[n++]=(char)('A'+c);r++;if(r>=10)o[n++]=(char)('0'+r/10);o[n++]=(char)('0'+r%10);o[n]=0;}
static u32 put_u(char *o,u32 n,u64 v){char t[24];u32 k=0;do{t[k++]=(char)('0'+v%10);v/=10;}while(v);while(k)o[n++]=t[--k];o[n]=0;return n;}
/* ---- Numbers ---- */
static double dabs(double v){return v<0?-v:v;}
static double dfloor(double v){if(v>=9.2e18||v<=-9.2e18)return v;s64 i=(s64)v;double d=(double)i;return d>v?d-1:d;}
static int finite_(double v){return v==v&&v<1.7e308&&v>-1.7e308;}
/* A number as the sheet shows it: up to 8 decimals without the trailing zeros, ',' as the decimal sign. */
static void fmtnum(double v,char *o){
 u32 n=0;if(!finite_(v)){scpy(o,"#VALOR!",12);return;}
 if(v<0){o[n++]='-';v=-v;}
 if(v>=1e15||(v<1e-6&&v>0)){
  s32 e=0;while(v>=10){v/=10;e++;}while(v<1){v*=10;e--;}
  u64 m=(u64)(v*100000+0.5);if(m>=1000000){m/=10;e++;}
  o[n++]=(char)('0'+m/100000);m%=100000;
  if(m){o[n++]=',';for(u64 d=10000;d&&m;d/=10){o[n++]=(char)('0'+m/d);m%=d;}}
  o[n++]='E';o[n++]=e<0?'-':'+';n=put_u(o,n,(u64)(e<0?-e:e));return;
 }
 u64 ip=(u64)v;double fr=v-(double)ip;u64 f=(u64)(fr*1e8+0.5);if(f>=100000000ull){ip++;f-=100000000ull;}
 n=put_u(o,n,ip);
 if(f){o[n++]=',';char t[8];for(int i=7;i>=0;i--){t[i]=(char)('0'+f%10);f/=10;}int last=7;while(last>=0&&t[last]=='0')last--;for(int i=0;i<=last;i++)o[n++]=t[i];}
 o[n]=0;if(o[0]=='-'&&o[1]=='0'&&!o[2]){o[0]='0';o[1]=0;}
}
/* A typed number: optional sign, digits with '.' or ',' as the decimal sign, an optional '%'. 1 = it is one. */
static int parse_number(const char *s,double *out){
 while(*s==' ')s++;int neg=0;if(*s=='-'||*s=='+'){neg=*s=='-';s++;}
 double v=0;int digits=0;while(*s>='0'&&*s<='9'){v=v*10+(*s-'0');s++;digits++;}
 if(*s=='.'||*s==','){s++;double f=0.1;while(*s>='0'&&*s<='9'){v+=(*s-'0')*f;f/=10;s++;digits++;}}
 if(!digits)return 0;if(*s=='%'){v/=100;s++;}while(*s==' ')s++;if(*s)return 0;*out=neg?-v:v;return 1;
}
/* ---- Formulas ---- */
struct P {const char *s;int e;};
static void seterr(struct P *p,int e){if(!p->e)p->e=e;}
static void ws(struct P *p){while(*p->s==' ')p->s++;}
static void ev_cell(u32 r,u32 c);
static double expr(struct P *p);
/* A cell reference (A1, $A$1); 1 = read (an out-of-range row sets #REF!). */
static int read_ref(struct P *p,u32 *r,u32 *c){
 const char *s=p->s;if(*s=='$')s++;int L=upc((u8)*s);if(L<'A'||L>'Z')return 0;s++;if(*s=='$')s++;if(*s<'0'||*s>'9')return 0;
 u32 n=0;while(*s>='0'&&*s<='9'){if(n<1000)n=n*10+(u32)(*s-'0');s++;}
 if((*s>='A'&&*s<='Z')||(*s>='a'&&*s<='z')||*s=='(')return 0;
 *c=(u32)(L-'A');if(n<1||n>NR){seterr(p,E_REF);*r=0;}else *r=n-1;p->s=s;return 1;
}
static double ref_val(struct P *p,u32 r,u32 c){
 ev_cell(r,c);u8 k=X->kind[r][c];
 if(k==1)return X->val[r][c];if(k==2){seterr(p,E_VAL);return 0;}if(k==3){seterr(p,X->err[r][c]);return 0;}return 0;
}
static double num(struct P *p){
 double v=0;while(*p->s>='0'&&*p->s<='9'){v=v*10+(*p->s-'0');p->s++;}
 if(*p->s=='.'||*p->s==','){p->s++;double f=0.1;while(*p->s>='0'&&*p->s<='9'){v+=(*p->s-'0')*f;f/=10;p->s++;}}
 if(*p->s=='%'){v/=100;p->s++;}return v;
}
static int is(const char *a,const char *b){return same(a,b);}
/* Aggregates: every argument is a range or a value. */
struct Agg {double sum,prod,min,max;u32 n;};
static void agg_add(struct Agg *a,double v){if(!a->n){a->min=v;a->max=v;}if(v<a->min)a->min=v;if(v>a->max)a->max=v;a->sum+=v;a->prod*=v;a->n++;}
static double func(struct P *p,const char *f){
 int sum=is(f,"SUMA")||is(f,"SUM"),avg=is(f,"PROMEDIO")||is(f,"AVERAGE"),mn=is(f,"MIN"),mx=is(f,"MAX"),cnt=is(f,"CONTAR")||is(f,"COUNT"),
     prd=is(f,"PRODUCTO")||is(f,"PRODUCT");
 if(sum||avg||mn||mx||cnt||prd){
  struct Agg a;a.sum=0;a.prod=1;a.min=0;a.max=0;a.n=0;
  for(;;){
   ws(p);if(*p->s==')'){p->s++;break;}
   const char *at=p->s;u32 r1,c1,r2,c2;int range=0;
   if(read_ref(p,&r1,&c1)){ws(p);if(*p->s==':'){p->s++;ws(p);if(read_ref(p,&r2,&c2))range=1;else{seterr(p,E_SYN);return 0;}}else p->s=at;}
   if(range){
    if(r1>r2){u32 t=r1;r1=r2;r2=t;}if(c1>c2){u32 t=c1;c1=c2;c2=t;}
    for(u32 r=r1;r<=r2;r++)for(u32 c=c1;c<=c2;c++){ev_cell(r,c);u8 k=X->kind[r][c];if(k==1)agg_add(&a,X->val[r][c]);else if(k==3)seterr(p,X->err[r][c]);}
   }else agg_add(&a,expr(p));
   ws(p);if(*p->s==';'){p->s++;continue;}if(*p->s==')'){p->s++;break;}seterr(p,E_SYN);return 0;
  }
  if(cnt)return a.n;if(sum)return a.sum;if(prd)return a.n?a.prod:0;if(!a.n){if(avg)seterr(p,E_DIV);return 0;}
  if(avg)return a.sum/a.n;return mn?a.min:a.max;
 }
 if(is(f,"SI")||is(f,"IF")){
  int e0=p->e;p->e=0;double cnd=expr(p);int ec=p->e;p->e=0;double a=0,b=0;int ea=0,eb=0;
  ws(p);if(*p->s==';'){p->s++;a=expr(p);ea=p->e;p->e=0;ws(p);if(*p->s==';'){p->s++;b=expr(p);eb=p->e;p->e=0;}}
  ws(p);if(*p->s==')')p->s++;else ec=ec?ec:E_SYN;
  p->e=e0?e0:ec?ec:(cnd!=0?ea:eb);return cnd!=0?a:b;
 }
 /* One or two plain arguments. */
 double a=expr(p),b=0;int two=0;ws(p);if(*p->s==';'){p->s++;b=expr(p);two=1;ws(p);}
 if(*p->s==')')p->s++;else{seterr(p,E_SYN);return 0;}
 if(is(f,"ABS")&&!two)return dabs(a);
 if((is(f,"REDONDEAR")||is(f,"ROUND"))){double m=1;s32 d=(s32)b;for(s32 i=0;i<d&&i<12;i++)m*=10;for(s32 i=0;i>d&&i>-12;i--)m/=10;
  double r=dfloor(dabs(a)*m+0.5)/m;return a<0?-r:r;}
 if((is(f,"RAIZ")||is(f,"SQRT"))&&!two){if(a<0){seterr(p,E_VAL);return 0;}if(a==0)return 0;double g=a>1?a/2:1;for(int i=0;i<200;i++){double n=(g+a/g)/2;if(n==g)break;g=n;}return g;}
 seterr(p,E_SYN);return 0;
}
static double primary(struct P *p){
 ws(p);char ch=*p->s;
 if(ch=='('){p->s++;double v=expr(p);ws(p);if(*p->s==')')p->s++;else seterr(p,E_SYN);return v;}
 if((ch>='0'&&ch<='9')||ch=='.'||ch==',')return num(p);
 if(ch=='$'||(upc((u8)ch)>='A'&&upc((u8)ch)<='Z')){
  u32 r,c;if(read_ref(p,&r,&c)){if(p->e)return 0;return ref_val(p,r,c);}
  char f[16];u32 n=0;while(upc((u8)*p->s)>='A'&&upc((u8)*p->s)<='Z'){if(n<15)f[n++]=(char)upc((u8)*p->s);p->s++;}f[n]=0;
  ws(p);if(*p->s!='('){seterr(p,E_SYN);return 0;}p->s++;return func(p,f);
 }
 seterr(p,E_SYN);if(*p->s)p->s++;return 0;
}
static double unary(struct P *p);
static double power(struct P *p){
 double v=primary(p);ws(p);
 if(*p->s=='^'){p->s++;double e=unary(p);if(e==dfloor(e)&&dabs(e)<=1024){double r=1;s32 n=(s32)(e<0?-e:e);double b=v;while(n){if(n&1)r*=b;b*=b;n>>=1;}if(e<0){if(r==0){seterr(p,E_DIV);return 0;}r=1/r;}return r;}
  seterr(p,E_VAL);return 0;}
 return v;
}
static double unary(struct P *p){ws(p);if(*p->s=='-'){p->s++;return -unary(p);}if(*p->s=='+'){p->s++;return unary(p);}return power(p);}
static double term(struct P *p){
 double v=unary(p);
 for(;;){ws(p);char o=*p->s;if(o!='*'&&o!='/')return v;p->s++;double b=unary(p);if(o=='*')v*=b;else{if(b==0){seterr(p,E_DIV);return 0;}v/=b;}}
}
static double sumx(struct P *p){double v=term(p);for(;;){ws(p);char o=*p->s;if(o!='+'&&o!='-')return v;p->s++;double b=term(p);v=o=='+'?v+b:v-b;}}
static double expr(struct P *p){
 double v=sumx(p);ws(p);const char *s=p->s;int op=0;
 if(s[0]=='<'&&s[1]=='='){op=1;p->s+=2;}else if(s[0]=='>'&&s[1]=='='){op=2;p->s+=2;}else if(s[0]=='<'&&s[1]=='>'){op=3;p->s+=2;}
 else if(s[0]=='<'){op=4;p->s++;}else if(s[0]=='>'){op=5;p->s++;}else if(s[0]=='='){op=6;p->s++;}
 if(!op)return v;double b=sumx(p);
 switch(op){case 1:return v<=b;case 2:return v>=b;case 3:return v!=b;case 4:return v<b;case 5:return v>b;default:return v==b;}
}
/* A cell's value; st: 0 to do, 1 being worked out (meeting it again is a cycle), 2 done. */
static void ev_cell(u32 r,u32 c){
 struct Ctx *x=X;if(x->st[r][c]==2)return;
 if(x->st[r][c]==1){x->kind[r][c]=3;x->err[r][c]=E_CYC;return;}
 const char *s=H->cell[r][c];while(*s==' ')s++;
 if(!*s){x->kind[r][c]=0;x->st[r][c]=2;return;}
 if(*s!='='){double v;if(parse_number(s,&v)){x->kind[r][c]=1;x->val[r][c]=v;}else x->kind[r][c]=2;x->st[r][c]=2;return;}
 if(x->depth>=200){x->kind[r][c]=3;x->err[r][c]=E_DEEP;return;}
 x->depth++;x->st[r][c]=1;
 struct P p;p.s=s+1;p.e=0;double v=expr(&p);ws(&p);if(!p.e&&*p.s)p.e=E_SYN;if(!p.e&&!finite_(v))p.e=E_VAL;
 x->depth--;
 if(p.e){x->kind[r][c]=3;x->err[r][c]=(u8)p.e;}else{x->kind[r][c]=1;x->val[r][c]=v;}
 x->st[r][c]=2;
}
static void recalc(void){
 struct Ctx *x=X;for(u32 r=0;r<NR;r++)for(u32 c=0;c<NC;c++)x->st[r][c]=0;x->depth=0;
 /* Row by row first, so chains that go down the sheet are short. */
 for(u32 r=0;r<NR;r++)for(u32 c=0;c<NC;c++)ev_cell(r,c);
 for(u32 r=0;r<NR;r++)for(u32 c=0;c<NC;c++)if(x->st[r][c]!=2){x->st[r][c]=0;ev_cell(r,c);}
}
/* What a cell shows. */
static void shown(u32 r,u32 c,char *o){
 u8 k=X->kind[r][c];if(k==0){o[0]=0;return;}if(k==1){fmtnum(X->val[r][c],o);return;}if(k==3){scpy(o,ERRTXT[X->err[r][c]],CL);return;}
 scpy(o,H->cell[r][c],CL);
}
/* ---- Screen ---- */
#define BG 0x0b1220u
#define LINE 0x23314fu
#define HEAD 0x16223du
#define HEAD_T 0x8ea6ccu
#define TXT 0xe7f0ffu
#define SEL 0x4f7cffu
#define SEL_BG 0x1a2848u
#define ERR_T 0xff8a8au
#define BAR 0x101a30u
static void fb_fill(u32 x,u32 y,u32 w,u32 h,u32 c){
 if(x>=P.width||y>=P.height)return;if(w>P.width-x)w=P.width-x;if(h>P.height-y)h=P.height-y;
 for(u32 j=0;j<h;j++){volatile u32 *d=P.fb+(u64)(y+j)*P.stride+x;for(u32 i=0;i<w;i++)d[i]=c;}
}
static u32 draw_text(u32 x,u32 y,u32 maxw,const char *t,u32 rgb){
 u32 k=X->k,w=0;
 while(*t){u16 rows[16];u32 gw=idioma_letra16(K,&t,rows);if(w+gw*k>maxw)break;
  for(u32 r=0;r<16;r++){u32 bits=rows[r];if(!bits)continue;for(u32 b=0;b<gw;b++)if(bits&(0x8000u>>b))fb_fill(x+w+b*k,y+r*k,k,k,rgb);}
  w+=gw*k;}
 return w;
}
static u32 text_w(const char *t){return idioma_ancho16(K,t)*X->k;}
/* The pointer, as in HERRAM.MOD. */
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PTR_H&&x>=3&&x<=6)return (x==3||x==6||y==PTR_H-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=X;if(!x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++)if(shape(i,j))px_set(x->px+i,x->py+j,x->under[j*PTR_W+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=X;if(x->under_on)return;for(u32 j=0;j<PTR_H;j++)for(u32 i=0;i<PTR_W;i++){u32 k=shape(i,j);if(k){x->under[j*PTR_W+i]=px_get(x->px+i,x->py+j);px_set(x->px+i,x->py+j,k==1?0:0xffffff);}}x->under_on=1;}
static int geometry(void){
 struct Ctx *x=X;u32 k=P.width>=1600?2:1;x->k=k;x->W=P.width;x->H=P.height;
 x->tb=28*k;x->fb=30*k;x->gy=x->tb+x->fb+4*k;x->hh=20*k;x->rh=20*k;x->lw=40*k;x->cw=96*k;x->sh=24*k;
 if(x->W<x->lw+3*x->cw||x->H<x->gy+x->hh+x->sh+5*x->rh)return 0;
 x->vc=(x->W-x->lw)/x->cw;if(x->vc>NC)x->vc=NC;x->vr=(x->H-x->gy-x->hh-x->sh)/x->rh;if(x->vr>NR)x->vr=NR;
 return 1;
}
static u32 col_x(u32 c){return X->lw+(c-H->left)*X->cw;}
static u32 row_y(u32 r){return X->gy+X->hh+(r-H->top)*X->rh;}
static int visible(u32 r,u32 c){return r>=H->top&&r<H->top+X->vr&&c>=H->left&&c<H->left+X->vc;}
static void paint_top(void){
 struct Ctx *x=X;u32 k=x->k;fb_fill(0,0,x->W,x->tb,BAR);
 char t[96];t[0]=0;scat(t,idioma_tr(K,"Hoja de c\240lculo"),96);scat(t," - ",96);scat(t,H->name[0]?H->name:idioma_tr(K,"sin nombre"),96);if(H->dirty)scat(t," *",96);
 draw_text(10*k,6*k,x->W-90*k,t,TXT);
 /* The close button. */
 u32 cx=x->W-30*k,cy=4*k,d=20*k;fb_fill(cx,cy,d,d,0x2a1a24u);for(u32 i=3*k;i<d-3*k;i++){fb_fill(cx+i,cy+i,k+1,k+1,0xffc8c8u);fb_fill(cx+d-1-i,cy+i,k+1,k+1,0xffc8c8u);}
 /* 2026-12-18: "-", to minimise (include/minimo.h). */
 if(ventana_puede()){cx-=26*k;fb_fill(cx,cy,d,d,0x2a3448u);fb_fill(cx+4*k,cy+d/2-k,d-8*k,2*k,0xffffffu);}
}
static void paint_formula(void){
 struct Ctx *x=X;u32 k=x->k,y=x->tb;fb_fill(0,y,x->W,x->fb,0x0e1730u);
 char nm[8];cellname(H->r,H->c,nm);fb_fill(6*k,y+4*k,52*k,x->fb-8*k,HEAD);draw_text(12*k,y+7*k,44*k,nm,0xd2f4ffu);
 u32 tx=66*k,tw=x->W-tx-8*k;
 if(x->prompt){const char *lab=idioma_tr(K,x->prompt==1?"Guardar como (Intro guarda, Esc cancela):":"Abrir la hoja (Intro abre, Esc cancela):");
  u32 w=draw_text(tx,y+7*k,tw,lab,0xffd27au);u32 px=tx+w+8*k;u32 w2=draw_text(px,y+7*k,tw>w+8*k?tw-w-8*k:0,x->pbuf,TXT);fb_fill(px+w2,y+6*k,k+1,18*k,TXT);return;}
 const char *s=x->editing?x->ebuf:H->cell[H->r][H->c];
 draw_text(tx,y+7*k,tw,s,TXT);
 if(x->editing){char tmp[CL];u32 i=0;for(;i<x->ecur&&i<CL-1;i++)tmp[i]=x->ebuf[i];tmp[i]=0;fb_fill(tx+text_w(tmp),y+6*k,k+1,18*k,0xffffffu);}
}
static void paint_cell(u32 r,u32 c){
 struct Ctx *x=X;if(!visible(r,c))return;u32 k=x->k,X0=col_x(c),Y0=row_y(r),w=x->cw,h=x->rh;
 int sel=r==H->r&&c==H->c;
 fb_fill(X0,Y0,w,h,sel?SEL_BG:BG);fb_fill(X0+w-1,Y0,1,h,LINE);fb_fill(X0,Y0+h-1,w,1,LINE);
 if(sel){fb_fill(X0,Y0,w,2*k,SEL);fb_fill(X0,Y0+h-2*k,w,2*k,SEL);fb_fill(X0,Y0,2*k,h,SEL);fb_fill(X0+w-2*k,Y0,2*k,h,SEL);}
 if(sel&&x->editing){draw_text(X0+4*k,Y0+2*k,w-8*k,x->ebuf,TXT);return;}
 char o[CL];shown(r,c,o);if(!o[0])return;
 u8 kd=x->kind[r][c];u32 tw=text_w(o),room=w-8*k;
 if(kd==1){if(tw>room){scpy(o,"###",4);tw=text_w(o);}draw_text(X0+w-4*k-tw,Y0+2*k,room,o,TXT);}
 else draw_text(X0+4*k,Y0+2*k,room,o,kd==3?ERR_T:TXT);
}
static void paint_heads(void){
 struct Ctx *x=X;u32 k=x->k;fb_fill(0,x->gy,x->W,x->hh,HEAD);fb_fill(0,x->gy,x->lw,x->H-x->gy-x->sh,HEAD);
 for(u32 i=0;i<x->vc;i++){u32 c=H->left+i;char t[2]={(char)('A'+c),0};u32 X0=col_x(c);if(c==H->c)fb_fill(X0,x->gy,x->cw,x->hh,0x24365cu);
  fb_fill(X0+x->cw-1,x->gy,1,x->hh,LINE);draw_text(X0+(x->cw-8*k)/2,x->gy+2*k,8*k,t,c==H->c?0xffffffu:HEAD_T);}
 for(u32 i=0;i<x->vr;i++){u32 r=H->top+i;char t[4];put_u(t,0,r+1);u32 Y0=row_y(r);if(r==H->r)fb_fill(0,Y0,x->lw,x->rh,0x24365cu);
  fb_fill(0,Y0+x->rh-1,x->lw,1,LINE);draw_text(x->lw-6*k-text_w(t),Y0+2*k,x->lw,t,r==H->r?0xffffffu:HEAD_T);}
}
static void paint_grid(void){
 struct Ctx *x=X;u32 gx=x->lw+x->vc*x->cw,gyb=row_y(H->top+x->vr);
 fb_fill(gx,x->gy,x->W>gx?x->W-gx:0,x->H-x->gy-x->sh,BG);fb_fill(0,gyb,x->W,x->H-x->sh>gyb?x->H-x->sh-gyb:0,BG);
 paint_heads();for(u32 i=0;i<x->vr;i++)for(u32 j=0;j<x->vc;j++)paint_cell(H->top+i,H->left+j);
}
static void paint_status(void){
 struct Ctx *x=X;u32 k=x->k,y=x->H-x->sh;fb_fill(0,y,x->W,x->sh,BAR);
 if(x->msg)draw_text(10*k,y+4*k,x->W-20*k,idioma_tr(K,x->msg),0xffb48au);
 else draw_text(10*k,y+4*k,x->W-20*k,idioma_tr(K,"Intro escribe | F2 edita | Supr borra | Ctrl+G guarda | Ctrl+A abre | Ctrl+N nueva | Esc sale | =SUMA(A1:A5;B2)"),HEAD_T);
}
static void paint_all(void){pointer_hide();fb_fill(0,0,X->W,X->H,BG);paint_top();paint_formula();paint_grid();paint_status();pointer_show();}
static void say(const char *m){X->msg=m;}
/* ---- Moving ---- */
static int follow(void){
 struct Ctx *x=X;u32 t=H->top,l=H->left;
 if(H->r<H->top)H->top=H->r;if(H->r>=H->top+x->vr)H->top=H->r-x->vr+1;
 if(H->c<H->left)H->left=H->c;if(H->c>=H->left+x->vc)H->left=H->c-x->vc+1;
 return t!=H->top||l!=H->left;
}
static void go(s32 dr,s32 dc){
 u32 or=H->r,oc=H->c;s32 r=(s32)H->r+dr,c=(s32)H->c+dc;if(r<0)r=0;if(r>=(s32)NR)r=NR-1;if(c<0)c=0;if(c>=(s32)NC)c=NC-1;
 H->r=(u32)r;H->c=(u32)c;pointer_hide();
 if(follow())paint_grid();else{paint_cell(or,oc);paint_cell(H->r,H->c);paint_heads();for(u32 j=0;j<X->vc;j++)paint_cell(or,H->left+j);for(u32 j=0;j<X->vc;j++)paint_cell(H->r,H->left+j);}
 paint_formula();paint_status();pointer_show();
}
/* ---- Editing ---- */
static void edit_start(int keep){
 struct Ctx *x=X;x->editing=1;if(keep){x->elen=scpy(x->ebuf,H->cell[H->r][H->c],CL);}else{x->elen=0;x->ebuf[0]=0;}x->ecur=x->elen;
 pointer_hide();paint_cell(H->r,H->c);paint_formula();pointer_show();
}
static void edit_show(void){pointer_hide();paint_cell(H->r,H->c);paint_formula();pointer_show();}
static void set_cell(u32 r,u32 c,const char *s){if(!same(H->cell[r][c],s)){scpy(H->cell[r][c],s,CL);H->dirty=1;}}
static void edit_commit(void){
 struct Ctx *x=X;if(!x->editing)return;x->editing=0;set_cell(H->r,H->c,x->ebuf);recalc();
 pointer_hide();paint_top();paint_grid();paint_formula();pointer_show();
}
static void edit_cancel(void){X->editing=0;edit_show();}
static void edit_insert(u8 ch){
 struct Ctx *x=X;if(x->elen>=CL-1)return;for(u32 i=x->elen;i>x->ecur;i--)x->ebuf[i]=x->ebuf[i-1];x->ebuf[x->ecur++]=(char)ch;x->elen++;x->ebuf[x->elen]=0;edit_show();
}
static void edit_back(void){struct Ctx *x=X;if(!x->ecur)return;for(u32 i=x->ecur-1;i<x->elen;i++)x->ebuf[i]=x->ebuf[i+1];x->ecur--;x->elen--;edit_show();}
static void edit_del(void){struct Ctx *x=X;if(x->ecur>=x->elen)return;for(u32 i=x->ecur;i<x->elen;i++)x->ebuf[i]=x->ebuf[i+1];x->elen--;edit_show();}
/* ---- The disk ---- */
static struct Disco *disco;
static int disk_open(void){
 disco=(struct Disco *)K->find("disco");if(!disco){K->run("disco","");disco=(struct Disco *)K->find("disco");}
 if(!disco||disco->magic!=DISCO_MAGIC){say("Disco no disponible");return 0;}
 if(!disco->abrir()){scpy(X->msgbuf,disco->error,sizeof(X->msgbuf));say(X->msgbuf);return 0;}return 1;
}
static void path(char *o,const char *name,const char *ext){o[0]=0;scat(o,"Documentos/",96);scat(o,name,96);scat(o,ext,96);}
static int name_ok(const char *n){if(!n[0])return 0;for(u32 i=0;n[i];i++){char c=n[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'))return 0;}return 1;}
static u32 last_used(u32 *mr,u32 *mc){u32 n=0;*mr=0;*mc=0;for(u32 r=0;r<NR;r++)for(u32 c=0;c<NC;c++)if(H->cell[r][c][0]){n++;if(r+1>*mr)*mr=r+1;if(c+1>*mc)*mc=c+1;}return n;}
static void save(void){
 struct Ctx *x=X;u64 pages=(NR*NC*(CL+8)+8192)/4096+1;u8 *b=K->alloc(pages);if(!b){say("Sin memoria para guardar");return;}
 u64 cap=pages*4096-1024,n=0;const char *head="Sistema IA Ñ HOJA 1\n";while(*head)b[n++]=(u8)*head++;
 for(u32 r=0;r<NR;r++)for(u32 c=0;c<NC;c++)if(H->cell[r][c][0]&&n+CL+8<cap){char nm[8];cellname(r,c,nm);for(u32 i=0;nm[i];i++)b[n++]=(u8)nm[i];b[n++]='\t';
  for(u32 i=0;H->cell[r][c][i];i++)b[n++]=(u8)H->cell[r][c][i];b[n++]='\n';}
 int ok=0;char p[96];
 if(disk_open()){
  u64 pad=(512-n%512)%512;for(u64 i=0;i<pad;i++)b[n+i]=0;path(p,H->name,".hoja");ok=disco->escribir(p,b,n);
  if(ok){/* The values for Windows: ';' between cells, Latin-1, CRLF. */
   u32 mr,mc;last_used(&mr,&mc);u64 m=0;
   for(u32 r=0;r<mr;r++){for(u32 c=0;c<mc&&m+2*CL+8<cap;c++){if(c)b[m++]=';';char o[CL];shown(r,c,o);int q=0;for(u32 i=0;o[i];i++)if(o[i]==';'||o[i]=='"')q=1;
     if(q)b[m++]='"';for(u32 i=0;o[i];i++){if(o[i]=='"')b[m++]='"';b[m++]=cp2lat((u8)o[i]);}if(q)b[m++]='"';}b[m++]='\r';b[m++]='\n';}
   pad=(512-m%512)%512;for(u64 i=0;i<pad;i++)b[m+i]=0;path(p,H->name,".csv");ok=disco->escribir(p,b,m);
  }
  if(!ok){scpy(x->msgbuf,disco->error,sizeof(x->msgbuf));say(x->msgbuf);}
  disco->cerrar();
 }
 K->free(b,pages);
 if(ok){H->dirty=0;x->msgbuf[0]=0;scat(x->msgbuf,idioma_tr(K,"Guardada en Documentos/"),120);scat(x->msgbuf,H->name,120);scat(x->msgbuf,".hoja y .csv",120);say(x->msgbuf);}
}
static void clear_sheet(void){for(u32 r=0;r<NR;r++)for(u32 c=0;c<NC;c++)H->cell[r][c][0]=0;H->r=H->c=H->top=H->left=0;H->dirty=0;}
static int load(const char *name){
 struct Ctx *x=X;char p[96];path(p,name,".hoja");if(!disk_open())return 0;
 u32 i=0;for(;i<disco->total;i++)if(disco->dir[i].used&&same(disco->dir[i].name,p))break;
 if(i==disco->total){disco->cerrar();x->msgbuf[0]=0;scat(x->msgbuf,idioma_tr(K,"No existe "),120);scat(x->msgbuf,p,120);say(x->msgbuf);return 0;}
 u64 bytes=disco->dir[i].bytes,lba=disco->dir[i].lba;if(bytes>2*1024*1024){disco->cerrar();say("Archivo demasiado grande");return 0;}
 u64 sec=(bytes+511)/512,pages=(sec*512+4095)/4096+1;u8 *b=K->alloc(pages);if(!b){disco->cerrar();say("Sin memoria para abrir");return 0;}
 int ok=1;for(u64 s=0;s<sec&&ok;s+=256){u32 c=(u32)(sec-s>256?256:sec-s);ok=disco->leer(lba+s,b+s*512,c);}
 disco->cerrar();
 if(!ok){K->free(b,pages);say("Error de lectura");return 0;}
 clear_sheet();u64 at=0;
 while(at<bytes){u64 e=at;while(e<bytes&&b[e]!='\n')e++;
  struct P q;char line[CL+16];u32 n=0;for(u64 j=at;j<e&&n<sizeof(line)-1;j++)line[n++]=(char)b[j];line[n]=0;
  u32 tab=0;while(line[tab]&&line[tab]!='\t')tab++;
  if(line[tab]=='\t'){line[tab]=0;q.s=line;q.e=0;u32 r,c;if(read_ref(&q,&r,&c)&&!q.e&&!*q.s)scpy(H->cell[r][c],line+tab+1,CL);}
  at=e+1;}
 K->free(b,pages);scpy(H->name,name,sizeof(H->name));H->dirty=0;return 1;
}
static void prompt_start(int kind){
 struct Ctx *x=X;if(x->editing)edit_commit();x->prompt=kind;x->plen=scpy(x->pbuf,kind==1&&H->name[0]?H->name:"",sizeof(x->pbuf));
 if(kind==1&&!x->plen)x->plen=scpy(x->pbuf,"hoja1",sizeof(x->pbuf));pointer_hide();paint_formula();pointer_show();
}
static void prompt_done(void){
 struct Ctx *x=X;int kind=x->prompt;x->prompt=0;
 if(!name_ok(x->pbuf)){say("Nombre no valido: solo letras inglesas, cifras, _ y -");}
 else if(kind==1){scpy(H->name,x->pbuf,sizeof(H->name));save();}
 else{if(load(x->pbuf)){recalc();x->msgbuf[0]=0;scat(x->msgbuf,idioma_tr(K,"Abierta "),120);scat(x->msgbuf,H->name,120);say(x->msgbuf);}}
 paint_all();
}
/* ---- Keyboard: Spanish layout, as EDITOR.MOD ---- */
static const char ROW_Q[]="qwertyuiop",ROW_A[]="asdfghjkl",ROW_Z[]="zxcvbnm";
static u8 letter(u8 k){if(k>=0x10&&k<=0x19)return (u8)ROW_Q[k-0x10];if(k>=0x1e&&k<=0x26)return (u8)ROW_A[k-0x1e];if(k>=0x2c&&k<=0x32)return (u8)ROW_Z[k-0x2c];return 0;}
static u8 compose(u32 dead,u8 c){
 static const char base[]="aeiouAEIOU";static const u8 tab[4][10]={{0xe1,0xe9,0xed,0xf3,0xfa,0xc1,0xc9,0xcd,0xd3,0xda},{0xe4,0xeb,0xef,0xf6,0xfc,0xc4,0xcb,0xcf,0xd6,0xdc},{0xe0,0xe8,0xec,0xf2,0xf9,0xc0,0xc8,0xcc,0xd2,0xd9},{0xe2,0xea,0xee,0xf4,0xfb,0xc2,0xca,0xce,0xd4,0xdb}};
 for(u32 i=0;i<10;i++)if((u8)base[i]==c)return tab[dead-1][i];return 0;
}
static const u8 DEAD_ALONE[5]={0,0xb4,0xa8,'`','^'};
static u8 key_char(u8 k){
 struct Ctx *x=X;int sh=x->shift,ag=x->altgr;
 if(x->npad)return (u8)x->npad;
 u8 l=letter(k);if(l){if(ag)return 0;int up=sh^x->caps;return up?(u8)(l-32):l;}
 if(ag){switch(k){case 0x02:return '|';case 0x03:return '@';case 0x04:return '#';case 0x05:return '~';case 0x1a:return '[';case 0x1b:return ']';case 0x28:return '{';case 0x2b:return '}';case 0x29:return '\\';default:return 0;}}
 static const char digits[]="1234567890",shifted[]="!\"\xb7$%&/()=";
 if(k>=0x02&&k<=0x0b)return (u8)(sh?shifted[k-2]:digits[k-2]);
 switch(k){
  case 0x0c:return sh?'?':'\'';case 0x0d:return sh?0xbf:0xa1;case 0x1b:return sh?'*':'+';case 0x27:return (sh^x->caps)?0xd1:0xf1;
  case 0x29:return sh?0xaa:0xba;case 0x2b:return (sh^x->caps)?0xc7:0xe7;case 0x33:return sh?';':',';case 0x34:return sh?':':'.';
  case 0x35:return sh?'_':'-';case 0x56:return sh?'>':'<';case 0x39:return ' ';default:return 0;
 }
}
/* A typed character (Latin-1) into the cell or the name being asked. */
static void type_char(u8 c){
 struct Ctx *x=X;
 if(x->dead){u32 d=x->dead;x->dead=0;u8 m=compose(d,c);if(m)c=m;else if(c==' ')c=DEAD_ALONE[d];else type_char(DEAD_ALONE[d]);}
 u8 cp=lat2cp(c);
 if(x->prompt){if(x->plen<sizeof(x->pbuf)-1){x->pbuf[x->plen++]=(char)cp;x->pbuf[x->plen]=0;}pointer_hide();paint_formula();pointer_show();return;}
 if(!x->editing)edit_start(0);edit_insert(cp);
}
static void clear_msg(void){if(X->msg){X->msg=0;pointer_hide();paint_status();pointer_show();}}
/* 0 = go on, 1 = leave, or the function key that goes on to the system. */
static u32 keys(void){
 struct Ctx *x=X;int r;
 while((r=tecla_cruda())>=0){
  u8 k=(u8)r;
  if(k==0xe0){x->e0=1;continue;}
  int e0=x->e0;x->e0=0;
  if(k==0x2a||k==0x36){x->shift=1;continue;}if(k==0xaa||k==0xb6){x->shift=0;continue;}
  if(k==0x1d){x->ctrl=1;continue;}if(k==0x9d){x->ctrl=0;continue;}
  if(k==0x38){if(e0)x->altgr=1;continue;}if(k==0xb8){x->altgr=0;continue;}
  if(k>=0x80)continue;
  if(k==0x45&&!e0&&!x->ctrl){x->numoff=!x->numoff;continue;}
  x->npad=x->ctrl?0:numerico(k,e0,(int)x->numoff,(int)x->shift);
  if(k!=0x31)x->confirm_new=0;
  clear_msg();
  if(k==0x3c&&!x->prompt){if(!x->editing)edit_start(1);continue;}           /* F2: edit what the cell has */
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58){if(x->editing)edit_commit();return k;}
  if(x->prompt){
   if(k==0x01){x->prompt=0;pointer_hide();paint_formula();pointer_show();continue;}
   if(k==0x1c){prompt_done();continue;}
   if(k==0x0e){if(x->plen){x->pbuf[--x->plen]=0;pointer_hide();paint_formula();pointer_show();}continue;}
   u8 ch=key_char(k);if(ch&&ch!=' ')type_char(ch);continue;
  }
  if(x->ctrl){
   if(k==0x22){prompt_start(1);continue;}                                   /* Ctrl+G */
   if(k==0x1e){prompt_start(2);continue;}                                   /* Ctrl+A */
   if(k==0x31){if(x->editing)edit_cancel();if(H->dirty&&!x->confirm_new){x->confirm_new=1;say("La hoja no est\240 guardada: pulsa Ctrl+N otra vez para empezar una nueva");pointer_hide();paint_status();pointer_show();continue;}
    x->confirm_new=0;clear_sheet();H->name[0]=0;recalc();say("Hoja nueva");paint_all();continue;}
   if(k==0x2e&&!x->editing){scpy(x->clip,H->cell[H->r][H->c],CL);say("Copiado");pointer_hide();paint_status();pointer_show();continue;}
   if(k==0x2f&&!x->editing){set_cell(H->r,H->c,x->clip);recalc();pointer_hide();paint_top();paint_grid();paint_formula();pointer_show();continue;}
   continue;
  }
  if(x->npad){type_char((u8)x->npad);continue;}
  if(x->editing){
   switch(k){
    case 0x01:edit_cancel();continue;
    case 0x1c:edit_commit();go(1,0);continue;
    case 0x0f:edit_commit();go(0,x->shift?-1:1);continue;
    case 0x48:edit_commit();go(-1,0);continue;
    case 0x50:edit_commit();go(1,0);continue;
    case 0x4b:if(x->ecur){x->ecur--;edit_show();}continue;
    case 0x4d:if(x->ecur<x->elen){x->ecur++;edit_show();}continue;
    case 0x47:x->ecur=0;edit_show();continue;
    case 0x4f:x->ecur=x->elen;edit_show();continue;
    case 0x0e:edit_back();continue;
    case 0x53:if(e0){edit_del();continue;}break;
    case 0x3a:x->caps=!x->caps;continue;
    case 0x28:x->dead=x->shift?2:1;continue;
    case 0x1a:if(!x->altgr){x->dead=x->shift?4:3;continue;}break;
    default:break;
   }
  }else{
   switch(k){
    case 0x01:return 1;
    case 0x48:go(-1,0);continue;case 0x50:go(1,0);continue;case 0x4b:go(0,-1);continue;case 0x4d:go(0,1);continue;
    case 0x0f:go(0,x->shift?-1:1);continue;
    case 0x1c:edit_start(1);continue;
    case 0x49:go(-(s32)x->vr,0);continue;case 0x51:go((s32)x->vr,0);continue;
    case 0x47:go(0,-(s32)H->c);continue;
    case 0x53:if(e0){set_cell(H->r,H->c,"");recalc();pointer_hide();paint_top();paint_grid();paint_formula();pointer_show();continue;}break;
    case 0x0e:set_cell(H->r,H->c,"");recalc();edit_start(0);pointer_hide();paint_top();paint_grid();pointer_show();continue;
    case 0x3a:x->caps=!x->caps;continue;
    case 0x28:x->dead=x->shift?2:1;continue;
    case 0x1a:if(!x->altgr){x->dead=x->shift?4:3;continue;}break;
    default:break;
   }
  }
  u8 ch=key_char(k);if(ch)type_char(ch);
 }
 return 0;
}
/* ---- Mouse ---- */
static u32 mouse(void){
 struct Ctx *x=X;u32 nx=(u32)raton->x,ny=(u32)raton->y;
 if(nx!=x->px||ny!=x->py){pointer_hide();x->px=nx;x->py=ny;pointer_show();}
 u32 b=raton->buttons,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 k=x->k;clear_msg();
 if(x->py<x->tb&&x->px>=x->W-30*k)return 1;                                 /* the close button */
 if(x->py<x->tb&&x->px>=x->W-56*k&&ventana_puede()){pointer_hide();ventana_minimizar();pointer_show();return 0;}
 if(x->py>=x->tb&&x->py<x->tb+x->fb&&!x->prompt){if(!x->editing)edit_start(1);return 0;}
 u32 top=x->gy+x->hh;
 if(x->px>=x->lw&&x->py>=top&&x->py<x->H-x->sh){
  u32 c=H->left+(x->px-x->lw)/x->cw,r=H->top+(x->py-top)/x->rh;
  if(c<H->left+x->vc&&r<H->top+x->vr&&c<NC&&r<NR){if(x->editing)edit_commit();if(x->prompt){x->prompt=0;}go((s32)r-(s32)H->r,(s32)c-(s32)H->c);}
 }
 return 0;
}
static u32 loop(void){for(;;){u32 k=keys();if(k)return k;k=mouse();if(k)return k;__asm__ volatile("hlt");}}
static void screen_copy(int restore){
 for(u32 j=0;j<P.height;j++){volatile u32 *fb=P.fb+(u64)j*P.stride;u32 *m=screen_mem+(u64)j*P.width;
  for(u32 i=0;i<P.width;i++){if(restore)fb[i]=m[i];else m[i]=fb[i]&0xffffff;}}
}
/* The lamas call it ("hoja lama"); "hoja NAME" opens Documentos/NAME.hoja. */
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 H=(struct Hoja *)k->find("hoja.datos");
 u64 hp=(sizeof(struct Hoja)+4095)/4096;
 if(!H||H->magic!=HOJA_MAGIC){H=k->alloc(hp);if(!H){text("Hoja: sin memoria\n");return 1;}H->magic=HOJA_MAGIC;k->publish("hoja.datos",(u64)H);}
 u64 cp=(sizeof(struct Ctx)+4095)/4096,fp=((u64)P.width*P.height*4+4095)/4096;
 X=k->alloc(cp);screen_mem=k->alloc(fp);
 if(!X||!screen_mem){text("Hoja: sin memoria\n");if(X)k->free(X,cp);if(screen_mem)k->free(screen_mem,fp);return 1;}
 if(!geometry()){text("Hoja: pantalla demasiado peque\244a\n");k->free(X,cp);k->free(screen_mem,fp);return 1;}
 if(H->r>=NR||H->c>=NC){H->r=H->c=0;}H->top=H->r<H->top?H->r:H->top;H->left=H->c<H->left?H->c:H->left;follow();
 if(args&&args[0]&&!same(args,"lama")){if(name_ok(args)){if(load(args)){H->top=H->left=0;}}else say("Nombre no valido");}
 recalc();
 X->px=(u32)raton->x;X->py=(u32)raton->y;X->buttons=raton->buttons;
 teclas_vaciar();screen_copy(0);paint_all();
 u32 out=loop();
 pointer_hide();screen_copy(1);teclas_vaciar();
 if(out==0x3b)K->publish("lamas.f1",1);
 k->free(X,cp);k->free(screen_mem,fp);
 return 0;
}
