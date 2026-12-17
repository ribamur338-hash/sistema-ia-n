/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* MAQUETA: layout with CSS for the browser (js/maqueta.h). Runs in JS.BIN, CPL3, on the engine's stack.
 * Steps, each one only when the page or its sheets changed (a hash of both): the HTML tree, the styles (external sheets,
 * <style>, style=""), the cascade, and then the layout itself, which runs at every call because pictures
 * that finished change their boxes. Limits are checked everywhere: a page can only make it stop early. */
#include <stdint.h>
#include <string.h>
#include "fuente.h"
int32_t fu_adv64(uint32_t face,uint32_t px,uint32_t ch);
#include "maqueta.h"
#include "jsmapa.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;typedef int32_t s32;typedef int16_t s16;typedef int64_t s64;

/* ================= Memory ================= */
static struct MqJob *J;
static u8 *M;static u64 MU,MC;
static void *take(u64 n){n=(n+15)&~15ull;if(MU+n>MC)return 0;void *p=M+MU;MU+=n;memset(p,0,n);return p;}
static u32 ticks;
static void yield(void){if(J->yield&&!(++ticks&2047))J->yield();}

/* ================= Text helpers ================= */
static u8 lo(u8 c){return c>='A'&&c<='Z'?c+32:c;}
static int sp(u8 c){return c==' '||c=='\n'||c=='\r'||c=='\t'||c=='\f';}
static u32 hlo(const u8 *s,u32 n){u32 h=2166136261u;for(u32 i=0;i<n;i++){h^=lo(s[i]);h*=16777619u;}return h?h:1;}
static u32 hcs(const u8 *s,u32 n){u32 h=2166136261u;for(u32 i=0;i<n;i++){h^=s[i];h*=16777619u;}return h?h:1;}
static u32 slen(const char *s,u32 cap){u32 n=0;while(n<cap&&s[n])n++;return n;}
static void scopy(char *d,const char *s,u32 cap){u32 i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static int seq(const char *a,const char *b){while(*a&&lo((u8)*a)==lo((u8)*b)){a++;b++;}return !*a&&!*b;}
static int spre(const char *s,const char *p){while(*p)if(lo((u8)*s++)!=lo((u8)*p++))return 0;return 1;}
static int nameis(const u8 *s,u32 n,const char *w){u32 k=0;while(k<n&&w[k]&&lo(s[k])==(u8)w[k])k++;return k==n&&!w[k];}
static int sappend(char *d,const char *s,u32 cap){u32 n=slen(d,cap),k=slen(s,cap);if(n+k>=cap)return 0;memcpy(d+n,s,k+1);return 1;}
/* Addresses of any length (js/red/url.h): resolved whole, then kept as they are or as a short mark. */
#include "red/url.h"
static int burl(const char *base,const char *in,char *out){static char full[URL_MAX];if(!url_join(base,in,full))return 0;return url_short(full,out);}
/* A form's address: without its query, which the form makes again. */
static int burl_form(const char *base,const char *in,char *out){static char full[URL_MAX];if(!url_join(base,in,full))return 0;u32 c=0;while(full[c]&&full[c]!='?'&&full[c]!='#')c++;full[c]=0;return url_short(full,out);}
/* Code point to the font's code page 437 (same table as NAV). */
static u8 cp437(u32 v){
 static const u8 latin[96]={' ',0xAD,0x9B,0x9C,'?',0x9D,'|',0x15,'"','c',0xA6,0xAE,0xAA,'-','r','-',0xF8,0xF1,0xFD,'3','\'',0xE6,0x14,0xFA,',','1',0xA7,0xAF,0xAC,0xAB,'?',0xA8,'A','A','A','A',0x8E,0x8F,0x92,0x80,'E',0x90,'E','E','I','I','I','I','D',0xA5,'O','O','O','O',0x99,'x','O','U','U','U',0x9A,'Y','?',0xE1,0x85,0xA0,0x83,'a',0x84,0x86,0x91,0x87,0x8A,0x82,0x88,0x89,0x8D,0xA1,0x8C,0x8B,'d',0xA4,0x95,0xA2,0x93,'o',0x94,0xF6,'o',0x97,0xA3,0x96,0x81,'y','?',0x98};
 if(v<0x80)return (u8)v;if(v>=0xA0&&v<=0xFF)return latin[v-0xA0];
 return v==0x2013||v==0x2014||v==0x2212?'-':v==0x2018||v==0x2019?'\'':v==0x201C||v==0x201D?'"':v==0x2026?'.':v==0x20AC?'E':v==0x2022||v==0x25CF?7:v==0x200B||v==0x200C||v==0x200D||v==0xFEFF||v==0xAD?0:v==0x2192?26:v==0x2190?27:v==0x00D7||v==0x2715||v==0x2716?'x':'?';
}
/* One character of HTML text at *p: entities and UTF-8; returns the code point. */
static u32 entity(const u8 *e,u32 n){
 static const struct {char name[7];u16 v;} t[]={{"amp",'&'},{"lt",'<'},{"gt",'>'},{"quot",'"'},{"apos",'\''},{"nbsp",0xA0},{"iexcl",0xA1},{"copy",0xA9},{"ordf",0xAA},{"laquo",0xAB},{"reg",0xAE},{"deg",0xB0},{"middot",0xB7},{"ordm",0xBA},{"raquo",0xBB},{"iquest",0xBF},{"Aacute",0xC1},{"Eacute",0xC9},{"Iacute",0xCD},{"Ntilde",0xD1},{"Oacute",0xD3},{"Uacute",0xDA},{"Uuml",0xDC},{"agrave",0xE0},{"aacute",0xE1},{"ccedil",0xE7},{"egrave",0xE8},{"eacute",0xE9},{"iacute",0xED},{"ntilde",0xF1},{"ograve",0xF2},{"oacute",0xF3},{"uacute",0xFA},{"uuml",0xFC},{"ndash",0x2013},{"mdash",0x2014},{"hellip",0x2026},{"euro",0x20AC},{"bull",0x2022},{"rsquo",0x2019},{"lsquo",0x2018},{"rdquo",0x201D},{"ldquo",0x201C},{"times",0xD7},{"rarr",0x2192},{"larr",0x2190},{"shy",0xAD},{"zwnj",0x200C},{"thinsp",' '},{"ensp",' '},{"emsp",' '},{"sect",0xA7},{"para",0xB6},{"pound",0xA3},{"cent",0xA2},{"plusmn",0xB1},{"frac12",0xBD},{"frac14",0xBC},{"sup2",0xB2},{"acute",0xB4},{"micro",0xB5}};
 if(n&&e[0]=='#'){u32 v=0,k=1,base=10;if(n>1&&(e[1]=='x'||e[1]=='X')){k=2;base=16;}for(;k<n;k++){u8 x=e[k];u32 d=x>='0'&&x<='9'?x-'0':(x|32)>='a'&&(x|32)<='f'?(u32)(x|32)-'a'+10:99;if(d>=base)return 0;v=v*base+d;if(v>0x10FFFF)return 0;}return v;}
 for(u32 i=0;i<sizeof(t)/sizeof(t[0]);i++){u32 k=0;while(k<n&&t[i].name[k]==(char)e[k])k++;if(k==n&&!t[i].name[k])return t[i].v;}
 return 0;
}
static u32 next_char(const u8 **pp,const u8 *end){
 const u8 *p=*pp;u8 c=*p++;
 if(c=='&'){const u8 *q=p;u32 m=0;while(q<end&&m<10&&*q!=';'&&!sp(*q)&&*q!='<'&&*q!='&'){q++;m++;}if(q<end&&*q==';'&&m){u32 v=entity(p,m);if(v){*pp=q+1;return v;}}*pp=p;return '&';}
 if(c<0x80){*pp=p;return c;}
 u32 extra=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0,v=c&(extra==3?7:extra==2?15:31);
 if(!extra||p+extra>end){*pp=p;return c>=0xA0?c:'?';}
 for(u32 i=0;i<extra;i++){if((p[i]&0xC0)!=0x80){*pp=p;return c>=0xA0?c:'?';}v=(v<<6)|(p[i]&63);}
 *pp=p+extra;return v;
}

/* ================= HTML tree ================= */
enum{T_X,T_HTML,T_HEAD,T_BODY,T_TITLE,T_META,T_LINK,T_STYLE,T_SCRIPT,T_NOSCRIPT,T_BASE,T_DIV,T_P,T_SPAN,T_A,T_IMG,T_BR,T_HR,T_UL,T_OL,T_LI,T_DL,T_DT,T_DD,T_TABLE,T_THEAD,T_TBODY,T_TFOOT,T_TR,T_TD,T_TH,T_CAPTION,T_COL,T_COLGROUP,T_H1,T_H2,T_H3,T_H4,T_H5,T_H6,T_PRE,T_CODE,T_B,T_STRONG,T_I,T_EM,T_U,T_INS,T_S,T_DEL,T_SMALL,T_BIG,T_SUB,T_SUP,T_FONT,T_CENTER,T_BLOCKQUOTE,T_FORM,T_INPUT,T_BUTTON,T_SELECT,T_OPTION,T_TEXTAREA,T_LABEL,T_FIELDSET,T_LEGEND,T_SECTION,T_ARTICLE,T_HEADER,T_FOOTER,T_NAV,T_MAIN,T_ASIDE,T_FIGURE,T_FIGCAPTION,T_ADDRESS,T_DETAILS,T_SUMMARY,T_HGROUP,T_SVG,T_TEMPLATE,T_IFRAME,T_OBJECT,T_EMBED,T_CANVAS,T_VIDEO,T_AUDIO,T_MATH,T_MAP,T_DATALIST,T_PICTURE,T_SOURCE,T_WBR,T_AREA,T_PARAM,T_TRACK,T_DIALOG,T_MENU,T_TT,T_KBD,T_SAMP,T_STRIKE,T_ABBR,T_CITE,T_MARK,T_Q,T_TIME,T_VAR,T_DFN,T_OPTGROUP,T_COUNT};
static const char TAGS[]="html head body title meta link style script noscript base div p span a img br hr ul ol li dl dt dd table thead tbody tfoot tr td th caption col colgroup h1 h2 h3 h4 h5 h6 pre code b strong i em u ins s del small big sub sup font center blockquote form input button select option textarea label fieldset legend section article header footer nav main aside figure figcaption address details summary hgroup svg template iframe object embed canvas video audio math map datalist picture source wbr area param track dialog menu tt kbd samp strike abbr cite mark q time var dfn optgroup";
static u32 tag_hash[T_COUNT];
static void tags_init(void){u32 k=1;const u8 *s=(const u8 *)TAGS;while(*s&&k<T_COUNT){const u8 *a=s;while(*s&&*s!=' ')s++;tag_hash[k++]=hlo(a,(u32)(s-a));if(*s)s++;}if(k!=T_COUNT||*s)J->error=1;}
static u32 tag_of(u32 h){for(u32 i=1;i<T_COUNT;i++)if(tag_hash[i]==h)return i;return T_X;}
#define NO 0xFFFFFFFFu
struct Node{u32 parent,first,last,next,a,e,h,idh,cls,sty;u16 tag,ncls;u8 text,pad[3];};
static struct Node *N;static u32 NN,NMAX;
static u32 *CLS;static u32 NCLS,CLSMAX;
static u8 *SCSS;static u32 SCSSN,SCSSMAX; /* the page's own <style> text, copied in order */
static u32 ROOT,BODY;
static u32 node_new(u32 parent,u32 text,u32 a,u32 e){
 if(NN>=NMAX)return NO;u32 i=NN++;struct Node *n=&N[i];n->parent=parent;n->first=n->last=n->next=NO;n->a=a;n->e=e;n->text=(u8)text;n->sty=NO;
 if(parent!=NO){struct Node *p=&N[parent];if(p->last==NO)p->first=i;else N[p->last].next=i;p->last=i;}
 return i;
}
/* Raw attribute value inside the element's tag text. */
static int attr_raw(u32 n,const char *name,const u8 **v,u32 *vn){
 const u8 *h=J->html,*p=h+N[n].a,*end=h+N[n].e;
 while(p<end){
  while(p<end&&(sp(*p)||*p=='/'))p++;const u8 *a=p;while(p<end&&*p!='='&&!sp(*p)&&*p!='/')p++;const u8 *ae=p;while(p<end&&sp(*p))p++;
  const u8 *vs=p,*ve=p;
  if(p<end&&*p=='='){p++;while(p<end&&sp(*p))p++;u8 q=p<end&&(*p=='"'||*p=='\'')?*p++:0;vs=p;while(p<end&&(q?*p!=q:!sp(*p)))p++;ve=p;if(q&&p<end)p++;}
  if(ae>a&&nameis(a,(u32)(ae-a),name)){*v=vs;*vn=(u32)(ve-vs);return 1;}
  if(p==a)p++;
 }
 return 0;
}
/* As NAV's h_attr: &amp; decoded, spaces and bytes over 127 as %XX, for URLs and fields. */
static u32 attr(u32 n,const char *name,char *out,u32 cap){
 const u8 *v;u32 vn;if(!attr_raw(n,name,&v,&vn))return 0;u32 k=0;
 for(u32 i=0;i<vn;i++){u8 c=v[i];if(c=='&'&&i+4<vn&&v[i+1]=='a'&&v[i+2]=='m'&&v[i+3]=='p'&&v[i+4]==';')i+=4;
  if(c>=0x80||c==' '){if(k+4>cap)return 0;static const char hx[]="0123456789ABCDEF";out[k++]='%';out[k++]=hx[c>>4];out[k++]=hx[c&15];continue;}
  if(k+2>cap)return 0;out[k++]=(char)c;}
 out[k]=0;return k?k:1;
}
static int has_attr(u32 n,const char *name){const u8 *v;u32 vn;return attr_raw(n,name,&v,&vn);}
static s32 attr_int(u32 n,const char *name,u32 *pct){const u8 *v;u32 vn;if(pct)*pct=0;if(!attr_raw(n,name,&v,&vn))return -1;s32 x=0;u32 i=0,d=0;while(i<vn&&sp(v[i]))i++;while(i<vn&&v[i]>='0'&&v[i]<='9'&&d<6){x=x*10+(v[i++]-'0');d++;}if(!d)return -1;if(i<vn&&v[i]=='%'&&pct)*pct=1;return x;}
static int void_tag(u32 t){return t==T_META||t==T_LINK||t==T_BASE||t==T_IMG||t==T_BR||t==T_HR||t==T_INPUT||t==T_COL||t==T_WBR||t==T_AREA||t==T_PARAM||t==T_TRACK||t==T_SOURCE||t==T_EMBED;}
static int raw_tag(u32 t){return t==T_SCRIPT||t==T_STYLE||t==T_TEXTAREA||t==T_TITLE||t==T_SVG||t==T_MATH||t==T_TEMPLATE||t==T_NOSCRIPT;}
static int closes_p(u32 t){return t==T_ADDRESS||t==T_ARTICLE||t==T_ASIDE||t==T_BLOCKQUOTE||t==T_DETAILS||t==T_DIV||t==T_DL||t==T_FIELDSET||t==T_FIGCAPTION||t==T_FIGURE||t==T_FOOTER||t==T_FORM||(t>=T_H1&&t<=T_H6)||t==T_HEADER||t==T_HR||t==T_MAIN||t==T_MENU||t==T_NAV||t==T_OL||t==T_P||t==T_PRE||t==T_SECTION||t==T_TABLE||t==T_UL||t==T_LI||t==T_DD||t==T_DT;}
static u32 stk[256],depth;
static void pop_to(u32 i){depth=i;}
static u32 top_tag(void){return depth?N[stk[depth-1]].tag:T_X;}
/* Pops back to the nearest open tag in want, unless a tag in stop comes first. */
static void close_upto(const u32 *want,u32 nw,const u32 *stop,u32 ns){
 for(u32 d=depth;d>1;d--){u32 t=N[stk[d-1]].tag;for(u32 k=0;k<nw;k++)if(t==want[k]){pop_to(d-1);return;}for(u32 k=0;k<ns;k++)if(t==stop[k])return;}
}
static void style_text(const u8 *a,const u8 *b){u32 n=(u32)(b-a);if(SCSSN+n+2>SCSSMAX)return;memcpy(SCSS+SCSSN,a,n);SCSSN+=n;SCSS[SCSSN++]='\n';}
static void sheet_link(u32 n){
 char rel[64],href[2048],res[192],media[32];if(!attr(n,"rel",rel,64)||!attr(n,"href",href,2048))return;
 u32 ok=0;for(u32 i=0;rel[i];i++)if(spre(rel+i,"stylesheet"))ok=1;for(u32 i=0;rel[i];i++)if(spre(rel+i,"alternate"))ok=0;if(!ok)return;
 if(attr(n,"media",media,32)&&(spre(media,"print")||spre(media,"speech")))return;
 if(!burl(J->base,href,res)||J->nsheets>=MQ_SHEETS)return;for(u32 i=0;i<J->nsheets;i++)if(seq(J->sheets[i],res))return;scopy(J->sheets[J->nsheets++],res,192);
}
static void title_text(const u8 *a,const u8 *b){
 if(!J->title)return;u32 k=0;const u8 *p=a;u32 space=0;
 while(p<b&&k<23){u32 v=next_char(&p,b);if(v<128&&sp((u8)v)){space=k>0;continue;}u8 c=cp437(v);if(!c)continue;if(space&&k<22)J->title[k++]=' ';space=0;J->title[k++]=(char)c;}
 J->title[k]=0;
}
static void parse_html(void){
 const u8 *h=J->html;u32 n=J->n,at=0;depth=0;
 ROOT=node_new(NO,0,0,0);N[ROOT].tag=T_HTML;N[ROOT].h=tag_hash[T_HTML];stk[depth++]=ROOT;BODY=NO;
 u32 text_from=NO;
 #define FLUSH_TEXT(to) do{if(text_from!=NO&&(to)>text_from){node_new(stk[depth-1],1,text_from,(to));}text_from=NO;}while(0)
 while(at<n){
  if(!(at&4095))yield();
  u8 c=h[at];
  if(c!='<'||at+1>=n){if(text_from==NO)text_from=at;at++;continue;}
  u8 d=h[at+1];
  if(d=='!'||d=='?'){FLUSH_TEXT(at);
   if(at+3<n&&h[at+2]=='-'&&h[at+3]=='-'){u32 q=at+4;while(q+2<n&&!(h[q]=='-'&&h[q+1]=='-'&&h[q+2]=='>'))q++;at=q+3;continue;}
   while(at<n&&h[at]!='>')at++;at++;continue;}
  u32 close=d=='/';u32 s=at+1+close;
  if(s>=n||!((lo(h[s])>='a'&&lo(h[s])<='z'))){if(text_from==NO)text_from=at;at++;continue;}
  FLUSH_TEXT(at);
  u32 ne=s;while(ne<n&&!sp(h[ne])&&h[ne]!='>'&&h[ne]!='/')ne++;
  /* As the HTML tokenizer: a quote opens a value only right after "=" (spaces between); a stray quote in a
   * name is just a character, so a broken attribute cannot swallow the rest of the page. */
  u32 q=ne;u8 quote=0,eq=0;while(q<n){u8 c=h[q];if(quote){if(c==quote)quote=0;}else if(eq&&(c=='"'||c=='\'')){quote=c;eq=0;}else if(c=='>')break;else if(c=='=')eq=1;else if(!sp(c))eq=0;q++;}
  u32 hh=hlo(h+s,ne-s),t=tag_of(hh);u32 self=q>ne&&h[q-1]=='/';at=q<n?q+1:n;
  if(close){
   if(t==T_HTML||t==T_BODY||t==T_HEAD)continue;
   for(u32 dd=depth;dd>1&&depth-dd<64;dd--)if(N[stk[dd-1]].h==hh){pop_to(dd-1);break;}
   continue;
  }
  if(t==T_HTML){N[ROOT].a=ne;N[ROOT].e=q;continue;}
  if(t==T_HEAD)continue;
  if(t==T_BODY){if(BODY==NO){BODY=node_new(ROOT,0,ne,q);N[BODY].tag=T_BODY;N[BODY].h=hh;pop_to(1);stk[depth++]=BODY;}continue;}
  /* Implied ends, as browsers do. */
  if(closes_p(t)&&top_tag()==T_P)pop_to(depth-1);
  if(t==T_LI){static const u32 w[]={T_LI},st[]={T_UL,T_OL,T_MENU,T_TABLE};close_upto(w,1,st,4);}
  if(t==T_DT||t==T_DD){static const u32 w[]={T_DT,T_DD},st[]={T_DL,T_TABLE};close_upto(w,2,st,2);}
  if(t==T_TR){static const u32 w[]={T_TR},st[]={T_TABLE,T_THEAD,T_TBODY,T_TFOOT};close_upto(w,1,st,4);}
  if(t==T_TD||t==T_TH){static const u32 w[]={T_TD,T_TH},st[]={T_TR,T_TABLE};close_upto(w,2,st,2);}
  if(t==T_THEAD||t==T_TBODY||t==T_TFOOT){static const u32 w[]={T_THEAD,T_TBODY,T_TFOOT},st[]={T_TABLE};close_upto(w,3,st,1);}
  if(t==T_OPTION&&top_tag()==T_OPTION)pop_to(depth-1);
  if(t==T_A){static const u32 w[]={T_A};close_upto(w,1,0,0);}
  u32 parent=stk[depth-1];
  if(BODY==NO&&parent==ROOT&&t!=T_TITLE&&t!=T_META&&t!=T_LINK&&t!=T_STYLE&&t!=T_SCRIPT&&t!=T_BASE&&t!=T_NOSCRIPT){BODY=node_new(ROOT,0,0,0);N[BODY].tag=T_BODY;N[BODY].h=tag_hash[T_BODY];stk[depth++]=BODY;parent=BODY;}
  u32 e=node_new(parent,0,ne,q);if(e==NO)break;N[e].tag=(u16)t;N[e].h=hh;
  if(t==T_LINK)sheet_link(e);
  if(raw_tag(t)&&!self){
   /* Raw text up to its own end tag. */
   u32 len=ne-s,p=at;while(p+len+2<n){if(h[p]=='<'&&h[p+1]=='/'){u32 m=0;while(m<len&&lo(h[p+2+m])==lo(h[s+m]))m++;if(m==len&&(sp(h[p+2+len])||h[p+2+len]=='>'))break;}p++;}
   if(p+len+2>=n)p=n;
   if(t==T_STYLE){char media[32];if(!(attr(e,"media",media,32)&&(spre(media,"print")||spre(media,"speech"))))style_text(h+at,h+p);}
   else if(t==T_TITLE&&J->title&&!J->title[0])title_text(h+at,h+p);
   else if(t==T_TEXTAREA){node_new(e,1,at,p);}
   at=p;while(at<n&&h[at]!='>')at++;if(at<n)at++;continue;
  }
  if(!void_tag(t)&&!self&&depth<255)stk[depth++]=e;
 }
 FLUSH_TEXT(n);
 #undef FLUSH_TEXT
 if(BODY==NO){BODY=node_new(ROOT,0,0,0);if(BODY!=NO){N[BODY].tag=T_BODY;N[BODY].h=tag_hash[T_BODY];}}
 /* Classes and ids, hashed once. */
 for(u32 i=0;i<NN;i++){struct Node *x=&N[i];if(x->text)continue;const u8 *v;u32 vn;
  if(attr_raw(i,"id",&v,&vn)&&vn)x->idh=hcs(v,vn);
  if(attr_raw(i,"class",&v,&vn)){x->cls=NCLS;for(u32 k=0;k<vn;){while(k<vn&&sp(v[k]))k++;u32 b=k;while(k<vn&&!sp(v[k]))k++;if(k>b&&NCLS<CLSMAX&&x->ncls<32){CLS[NCLS++]=hcs(v+b,k-b);x->ncls++;}}}
 }
}

/* ================= Styles ================= */
/* Lengths in 16 bits: value<<2 | unit. */
enum{U_AUTO,U_PX,U_PCT,U_NONE};
#define L_AUTO ((s16)0)
#define L_NONE ((s16)3)
static s16 L(s32 v,u32 u){if(v>8191)v=8191;if(v<-8191)v=-8191;return (s16)((v<<2)|(s32)u);}
static u32 lu(s16 l){return (u32)l&3;}
static s32 lv(s16 l){return (s32)l>>2;}
/* px of a length against base; dflt for auto/none. */
static s32 lpx(s16 l,s32 base,s32 dflt){u32 u=lu(l);if(u==U_PX)return lv(l);if(u==U_PCT)return base>0?(s32)((s64)base*lv(l)/1000):dflt;return dflt;}
enum{D_NONE,D_INLINE,D_BLOCK,D_IBLOCK,D_LIST,D_FLEX,D_IFLEX,D_GRID,D_TABLE,D_ROWGROUP,D_ROW,D_CELL,D_CAPTION,D_CONTENTS,D_ITABLE};
enum{WS_NORMAL,WS_NOWRAP,WS_PRE,WS_PREWRAP};
enum{J_START,J_CENTER,J_END,J_BETWEEN,J_AROUND,J_EVENLY};
#define CUR 0xFE000000u
struct Sty{
 u8 disp,flt,clr,pos,align,ws,vis,list,bold,ul,fsize,fdir,fwrap,just,ai,bbox,grow,shrink,mono,hide,gcols,gauto,gspan,ovf;
 u16 gat;
 s16 w,minw,maxw,h,maxh,m[4],p[4],b[4],gap,rgap,basis,left,top,gmin;
 s16 trk[12];
 u32 color,bg,bcol;
 u32 garea;
 s16 right,bottom;u8 odisp,gu,fam,ital;
 s16 lh,pad4; /* line-height: 0 normal, >0 px, <0 -(times 100) */
};
static struct Sty *SS;static u32 NSS,SSMAX;
/* ---- Properties ---- */
enum{P_DISPLAY,P_FLOAT,P_CLEAR,P_POSITION,P_ALIGN,P_WS,P_VIS,P_LIST,P_BOLD,P_UL,P_FSIZE,P_FDIR,P_FWRAP,P_JUST,P_AI,P_BBOX,P_GROW,P_SHRINK,P_GCOLS,P_GSPAN,P_OVF,
 P_W,P_MINW,P_MAXW,P_H,P_MAXH,P_MT,P_MR,P_MB,P_ML,P_PT,P_PR,P_PB,P_PL,P_BT,P_BR,P_BB,P_BL,P_GAP,P_RGAP,P_BASIS,P_LEFT,P_TOP,P_COLOR,P_BG,P_BCOL,P_CLIP,P_GAREA,P_GAREAS,P_RIGHT,P_BOTTOM,P_FAM,P_ITAL,P_LH,P_COUNT};
struct Decl{u8 prop,imp;u16 pad;s32 v;};
struct Comp{u32 tag,id,cls[3],notk;u8 ncls,ps,comb,nott;u32 att;s16 nth_a,nth_b;u8 nthk,natt,pad2[2];};
/* Attribute conditions of a compound: name and value in ATV, op one of 0 = ~ | ^ $ *, i flag. */
struct Att{u32 name,val;u16 nlen,vlen;u8 op,icase,pad[2];};
static struct Att *ATT;static u32 NATT,ATTMAX;static char *ATV;static u32 NATV,ATVMAX;
enum{NTH_CHILD=1,NTH_LAST=2,NTH_TYPE=3,NTH_LTYPE=4,PS2_EMPTY=8,PS2_CHECKED=16,PS2_DISABLED=32,PS2_ONLY=64};
enum{PS_NEVER=1,PS_FIRST=2,PS_LAST=4,PS_ROOT=8,PS_LINK=16};
struct Sel{u32 comp,ncomp,spec,rule,order;};
struct Rule{u32 decl,ndecl,vars,nvars,defer,ndefer;};
/* Custom properties as each element sees them (2026-11-12): rules keep their --x declarations (RV) and the
 * declarations whose value uses var() (RD) as text; every element gets a frame listing the rules (and its
 * own style="") that define variables for it, chained to its parent's frame, so values inherit as in CSS. */
struct RVar{u32 h;const u8 *v;u32 n;};
struct RDef{const u8 *pn;u32 nn;const u8 *v;u32 vn;};
struct VFr{u32 parent,first,count;};
static struct RVar *RV;static u32 NRV,RVMAX;static struct RDef *RD;static u32 NRD,RDMAX;
static u32 *EVP;static u32 NEVP,EVPMAX;static struct VFr *VFR;static u32 NVFR,VFRMAX;static u32 *EVF;
static u32 CAP;
static struct Decl *DC;static u32 NDC,DCMAX;
static struct Comp *CP;static u32 NCP,CPMAX;
static struct Sel *SL;static u32 NSL,SLMAX;
static struct Rule *RL;static u32 NRL,RLMAX;
/* Buckets by the key of the rightmost compound. */
#define HB 8192u
struct Hent{u32 key,sel,next;};
static struct Hent *HE;static u32 NHE,HEMAX;static u32 *HID,*HCL,*HTG;static u32 UNIV;
static void bucket(u32 *tab,u32 key,u32 sel){if(NHE>=HEMAX)return;struct Hent *e=&HE[NHE];e->key=key;e->sel=sel;u32 b=key&(HB-1);e->next=tab[b];tab[b]=NHE++;}
/* Custom properties of :root, html and body (themes), for var(). */
#define NVAR 1024u
struct Var{u32 h;const u8 *v;u32 n;};
static struct Var *VR;static u32 NVR;
/* ---- CSS text helpers ---- */
static const u8 *cskip(const u8 *p,const u8 *e){for(;;){while(p<e&&sp(*p))p++;if(p+1<e&&p[0]=='/'&&p[1]=='*'){p+=2;while(p+1<e&&!(p[0]=='*'&&p[1]=='/'))p++;p=p+2<=e?p+2:e;continue;}return p;}}
/* End of a block that starts after its '{'. */
static const u8 *block_end(const u8 *p,const u8 *e){u32 d=1;while(p<e){u8 c=*p;if(c=='"'||c=='\''){p++;while(p<e&&*p!=c){if(*p=='\\')p++;p++;}if(p<e)p++;continue;}if(c=='/'&&p+1<e&&p[1]=='*'){p+=2;while(p+1<e&&!(p[0]=='*'&&p[1]=='/'))p++;p+=2;continue;}if(c=='{')d++;else if(c=='}'){if(!--d)return p;}p++;}return e;}
static int is_ident(u8 c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c>=0x80||c=='\\';}
static int hexd_(u8 c){return (c>='0'&&c<='9')||((c|32)>='a'&&(c|32)<='f');}
/* An identifier with CSS escapes: "\:" one character, "\3A " up to six hex digits and one space. */
static const u8 *ident(const u8 *p,const u8 *e){
 while(p<e&&is_ident(*p)){
  if(*p=='\\'&&p+1<e){p++;if(hexd_(*p)){u32 k=0;while(p<e&&k<6&&hexd_(*p)){p++;k++;}if(p<e&&(*p==' '||*p=='\t'||*p=='\n'))p++;continue;}}
  p++;}
 return p;
}
/* Hash of an identifier as the page's attributes spell it: escapes undone, characters as UTF-8. */
static u32 hesc(const u8 *b,const u8 *e){
 u8 tmp[256];u32 n=0;
 for(const u8 *p=b;p<e&&n<sizeof(tmp)-4;){
  if(*p=='\\'&&p+1<e){p++;if(hexd_(*p)){u32 v=0,k=0;while(p<e&&k<6&&hexd_(*p)){u8 c=*p++;v=v*16+(c<='9'?c-'0':(c|32)-'a'+10);k++;}if(p<e&&(*p==' '||*p=='\t'||*p=='\n'))p++;
    if(v<0x80)tmp[n++]=(u8)v;else if(v<0x800){tmp[n++]=(u8)(0xC0|v>>6);tmp[n++]=(u8)(0x80|(v&63));}else{tmp[n++]=(u8)(0xE0|v>>12);tmp[n++]=(u8)(0x80|((v>>6)&63));tmp[n++]=(u8)(0x80|(v&63));}continue;}
   tmp[n++]=*p++;continue;}
  tmp[n++]=*p++;}
 return hcs(tmp,n);
}
/* ---- Selectors ---- */
/* [name], [name=v], [name~=v], [name|=v], [name^=v], [name$=v], [name*=v], with " i" for any case. */
static int attr_sel(struct Comp *c,const u8 *s,const u8 *e){
 if(!ATT||NATT>=ATTMAX||c->natt>=4)return 0;
 s=cskip(s,e);const u8 *nb=s;while(s<e&&(is_ident(*s)||*s==':'))s++;u32 nl=(u32)(s-nb);if(!nl||nl>60)return 0;
 s=cskip(s,e);u8 op=0;
 if(s<e&&*s=='='){op='=';s++;}else if(s+1<e&&s[1]=='='&&(*s=='~'||*s=='|'||*s=='^'||*s=='$'||*s=='*')){op=*s;s+=2;}else if(s<e)return 0;
 const u8 *vb=s,*ve=s;u8 ic=0;
 if(op){s=cskip(s,e);if(s<e&&(*s=='"'||*s=='\'')){u8 q=*s++;vb=s;while(s<e&&*s!=q)s++;ve=s;if(s<e)s++;}else{vb=s;while(s<e&&!sp(*s))s++;ve=s;}
  s=cskip(s,e);if(s<e&&(*s=='i'||*s=='I'))ic=1;}
 u32 vl=(u32)(ve-vb);if(NATV+nl+vl+2>ATVMAX)return 0;
 struct Att *a=&ATT[NATT];a->name=NATV;for(u32 i=0;i<nl;i++)ATV[NATV++]=(char)(nb[i]>='A'&&nb[i]<='Z'?nb[i]+32:nb[i]);ATV[NATV++]=0;
 a->val=NATV;memcpy(ATV+NATV,vb,vl);NATV+=vl;ATV[NATV++]=0;a->nlen=(u16)nl;a->vlen=(u16)vl;a->op=op;a->icase=ic;
 if(!c->natt)c->att=NATT;NATT++;c->natt++;return 1;
}
/* an+b, odd, even. */
static int nth_parse(const u8 *s,const u8 *e,s16 *A,s16 *B){
 s=cskip(s,e);while(e>s&&sp(e[-1]))e--;
 if(e-s==3&&nameis(s,3,"odd")){*A=2;*B=1;return 1;}if(e-s==4&&nameis(s,4,"even")){*A=2;*B=0;return 1;}
 s32 a=0,b=0,sg=1;const u8 *q=s;if(q<e&&(*q=='-'||*q=='+')){if(*q=='-')sg=-1;q++;}
 s32 v=0;u32 d=0;while(q<e&&*q>='0'&&*q<='9'){v=v*10+(*q++-'0');d++;}
 if(q<e&&(*q=='n'||*q=='N')){a=sg*(d?v:1);q++;q=cskip(q,e);if(q<e){s32 s2=1;if(*q=='-')s2=-1;else if(*q!='+')return 0;q=cskip(q+1,e);s32 w=0;u32 dd=0;while(q<e&&*q>='0'&&*q<='9'){w=w*10+(*q++-'0');dd++;}if(!dd)return 0;b=s2*w;}}
 else{if(!d)return 0;b=sg*v;}
 if(cskip(q,e)<e)return 0;*A=(s16)a;*B=(s16)b;return 1;
}
static u32 parse_comp(const u8 **pp,const u8 *e,struct Comp *c,u32 *spec){
 const u8 *p=*pp;memset(c,0,sizeof(*c));u32 any=0;
 while(p<e){
  u8 ch=*p;
  if(ch=='*'){p++;any=1;continue;}
  if(is_ident(ch)&&ch!='-'?1:(ch=='-'&&p+1<e&&is_ident(p[1]))){const u8 *b=p;p=ident(p,e);c->tag=hlo(b,(u32)(p-b));*spec+=1;any=1;continue;}
  if(ch=='#'){const u8 *b=++p;p=ident(p,e);c->id=hesc(b,p);*spec+=1u<<16;any=1;continue;}
  if(ch=='.'){const u8 *b=++p;p=ident(p,e);if(c->ncls<3)c->cls[c->ncls++]=hesc(b,p);else c->ps|=PS_NEVER;*spec+=1u<<8;any=1;continue;}
  if(ch=='['){const u8 *s=p+1;u32 d=0;while(p<e){if(*p=='[')d++;else if(*p==']'&&!--d){break;}p++;}const u8 *se=p;if(p<e)p++;any=1;*spec+=1u<<8;
   if(!attr_sel(c,s,se))c->ps|=PS_NEVER;continue;}
  if(ch==':'){p++;if(p<e&&*p==':')p++;const u8 *b=p;p=ident(p,e);u32 n=(u32)(p-b);
   const u8 *arg=0,*arge=0;if(p<e&&*p=='('){u32 d=0;arg=p+1;while(p<e){if(*p=='(')d++;else if(*p==')'&&!--d){arge=p;p++;break;}p++;}if(!arge)arge=p;}
   *spec+=1u<<8;any=1;
   if(nameis(b,n,"first-child")||nameis(b,n,"first-of-type"))c->ps|=PS_FIRST;
   else if(nameis(b,n,"last-child")||nameis(b,n,"last-of-type"))c->ps|=PS_LAST;
   else if(nameis(b,n,"root"))c->ps|=PS_ROOT;
   else if(nameis(b,n,"link")||nameis(b,n,"any-link"))c->ps|=PS_LINK;
   else if(nameis(b,n,"lang")||nameis(b,n,"dir"))continue;
   else if((nameis(b,n,"nth-child")||nameis(b,n,"nth-last-child")||nameis(b,n,"nth-of-type")||nameis(b,n,"nth-last-of-type"))&&arg){
    if(!nth_parse(arg,arge,&c->nth_a,&c->nth_b))c->ps|=PS_NEVER;else c->nthk=(u8)(nameis(b,n,"nth-child")?NTH_CHILD:nameis(b,n,"nth-last-child")?NTH_LAST:nameis(b,n,"nth-of-type")?NTH_TYPE:NTH_LTYPE);}
   else if(nameis(b,n,"only-child")||nameis(b,n,"only-of-type"))c->nthk|=PS2_ONLY;
   else if(nameis(b,n,"empty"))c->nthk|=PS2_EMPTY;
   else if(nameis(b,n,"checked"))c->nthk|=PS2_CHECKED;
   else if(nameis(b,n,"disabled"))c->nthk|=PS2_DISABLED;
   else if(nameis(b,n,"enabled")||nameis(b,n,"defined")||nameis(b,n,"scope"))continue;
   else if(nameis(b,n,"not")&&arg){const u8 *q=cskip(arg,arge);
    if(q<arge&&*q=='.'){const u8 *qb=++q;q=ident(q,arge);c->notk=hcs(qb,(u32)(q-qb));c->nott=1;}
    else if(q<arge&&*q=='#'){const u8 *qb=++q;q=ident(q,arge);c->notk=hcs(qb,(u32)(q-qb));c->nott=2;}
    else if(q<arge&&is_ident(*q)){const u8 *qb=q;q=ident(q,arge);c->notk=hlo(qb,(u32)(q-qb));c->nott=3;}
    else if(q+12<=arge&&q[0]==':'&&nameis(q+1,11,"first-child")){q+=12;c->nott=4;}
    else if(q+11<=arge&&q[0]==':'&&nameis(q+1,10,"last-child")){q+=11;c->nott=5;}
    else c->ps|=PS_NEVER;
    q=cskip(q,arge);if(q<arge)c->ps|=PS_NEVER;}
   else c->ps|=PS_NEVER;
   continue;}
  break;
 }
 *pp=p;return any;
}
static void add_selector(const u8 *a,const u8 *b,u32 rule,u32 order){
 const u8 *p=cskip(a,b);u32 first=NCP,n=0,spec=0;u8 comb=0;u32 never=0;
 while(p<b){
  if(NCP>=CPMAX){NCP=first;return;}
  struct Comp *c=&CP[NCP];if(!parse_comp(&p,b,c,&spec)){NCP=first;return;}c->comb=comb;if(c->ps&PS_NEVER)never=1;NCP++;n++;
  const u8 *q=p;p=cskip(p,b);if(p>=b)break;
  if(*p=='>'){comb=2;p=cskip(p+1,b);}else if(*p=='+'){comb=3;p=cskip(p+1,b);}else if(*p=='~'){comb=4;p=cskip(p+1,b);}else if(p>q)comb=1;else{NCP=first;return;}
 }
 if(!n||never||NSL>=SLMAX){NCP=first;return;}
 struct Sel *s=&SL[NSL];s->comp=first;s->ncomp=n;s->spec=spec;s->rule=rule;s->order=order;
 struct Comp *r=&CP[first+n-1];
 if(r->id)bucket(HID,r->id,NSL);else if(r->ncls)bucket(HCL,r->cls[0],NSL);else if(r->tag)bucket(HTG,r->tag,NSL);else bucket(&UNIV,0,NSL);
 NSL++;
}
/* ---- Values ---- */

static int num(const u8 **pp,const u8 *e,s32 *milli){
 const u8 *p=*pp;s32 sign=1;if(p<e&&(*p=='-'||*p=='+')){if(*p=='-')sign=-1;p++;}
 s64 v=0;u32 d=0;while(p<e&&*p>='0'&&*p<='9'){if(v<100000000)v=v*10+(*p-'0');p++;d++;}
 s64 f=0;u32 fd=0;if(p<e&&*p=='.'){p++;while(p<e&&*p>='0'&&*p<='9'){if(fd<3){f=f*10+(*p-'0');fd++;}p++;d++;}}
 if(!d)return 0;while(fd<3){f*=10;fd++;}*milli=(s32)(sign*(v*1000+f));*pp=p;return 1;
}
static u32 VPW; /* viewport width for vw */
#define VPH 720 /* the first screen, for fixed boxes and the page's own absolute ones */
/* A length; 0 when the token is not one. */
static int len_tok(const u8 *p,const u8 *e,s16 *out,u32 fs){
 p=cskip(p,e);
 if(e-p>=4&&nameis(p,4,"auto")){*out=L_AUTO;return 1;}
 if(e-p>=4&&nameis(p,4,"none")){*out=L_NONE;return 1;}
 if(e-p>5&&(nameis(p,5,"calc(")||nameis(p,4,"min(")||nameis(p,4,"max(")||nameis(p,6,"clamp("))){
  /* The percentage part if there is one, else the first length. */
  const u8 *q=p;while(q<e&&*q!='(')q++;q++;const u8 *f=q;
  for(const u8 *r=q;r<e;r++){if(*r=='%'){const u8 *b=r;while(b>q&&((b[-1]>='0'&&b[-1]<='9')||b[-1]=='.'))b--;s32 m;if(num(&b,r,&m)){*out=L(m/100,U_PCT);return 1;}}}
  if(nameis(p,6,"clamp(")){u32 c=0;for(const u8 *r=q;r<e;r++)if(*r==','&&++c==1){f=r+1;break;}}
  return len_tok(f,e,out,fs);
 }
 s32 m;if(!num(&p,e,&m))return 0;
 const u8 *u=p;p=ident(p,e);u32 n=(u32)(p-u);
 if(u<e&&*u=='%'){*out=L(m/100,U_PCT);return 1;}
 s64 px;
 if(!n){if(m)return 0;px=0;}
 else if(nameis(u,n,"px"))px=m/1000;
 else if(nameis(u,n,"em"))px=(s64)m*fs/1000;
 else if(nameis(u,n,"rem"))px=(s64)m*16/1000;
 else if(nameis(u,n,"pt"))px=(s64)m*4/3000;
 else if(nameis(u,n,"vw"))px=(s64)m*VPW/100000;
 else if(nameis(u,n,"vh"))px=(s64)m*768/100000;
 else if(nameis(u,n,"ch")||nameis(u,n,"ex"))px=(s64)m*8/1000;
 else if(nameis(u,n,"fr")){*out=L(m/1000,U_NONE);return 1;}
 else return 0;
 *out=L((s32)px,U_PX);return 1;
}
static int hexv(u8 c){return c>='0'&&c<='9'?c-'0':(c|32)>='a'&&(c|32)<='f'?(c|32)-'a'+10:-1;}
static u32 mix(u32 r,u32 g,u32 b,s32 alpha){if(alpha<=200)return MQ_NONE;if(alpha<1000){r=(r*alpha+255*(1000-alpha))/1000;g=(g*alpha+255*(1000-alpha))/1000;b=(b*alpha+255*(1000-alpha))/1000;}return r<<16|g<<8|b;}
static u32 hsl(s32 h,s32 s,s32 l){/* h degrees*1000, s and l in 1/1000 */
 h=((h/1000)%360+360)%360;s64 c=(s64)(1000-(2*l-1000>0?2*l-1000:1000-2*l))*s/1000;s64 x=c*(1000-((h*1000/60)%2000-1000>0?(h*1000/60)%2000-1000:1000-(h*1000/60)%2000))/1000;s64 m=l-c/2;
 s64 r=0,g=0,b=0;if(h<60){r=c;g=x;}else if(h<120){r=x;g=c;}else if(h<180){g=c;b=x;}else if(h<240){g=x;b=c;}else if(h<300){r=x;b=c;}else{r=c;b=x;}
 return (u32)((r+m)*255/1000)<<16|(u32)((g+m)*255/1000)<<8|(u32)((b+m)*255/1000);
}
static int color_tok(const u8 *p,const u8 *e,u32 *out){
 p=cskip(p,e);if(p>=e)return 0;
 if(*p=='#'){p++;const u8 *b=p;while(p<e&&hexv(*p)>=0)p++;u32 n=(u32)(p-b);u32 r,g,bl;s32 a=1000;
  if(n==3||n==4){r=hexv(b[0])*17;g=hexv(b[1])*17;bl=hexv(b[2])*17;if(n==4)a=hexv(b[3])*17*1000/255;}
  else if(n==6||n==8){r=hexv(b[0])*16+hexv(b[1]);g=hexv(b[2])*16+hexv(b[3]);bl=hexv(b[4])*16+hexv(b[5]);if(n==8)a=(hexv(b[6])*16+hexv(b[7]))*1000/255;}
  else return 0;*out=mix(r,g,bl,a);return 1;}
 const u8 *b=p;p=ident(p,e);u32 n=(u32)(p-b);
 if(p<e&&*p=='('&&n>=3){
  s32 v[4]={0,0,0,1000};u32 k=0;const u8 *q=p+1;u32 pct[4]={0,0,0,0};
  while(q<e&&*q!=')'&&k<4){q=cskip(q,e);if(q<e&&(*q==','||*q=='/')){q++;continue;}s32 m;if(!num(&q,e,&m)){if(q<e&&(*q=='d'||*q=='t'||*q=='r'))q=ident(q,e);else q++;continue;}if(q<e&&*q=='%'){pct[k]=1;q++;}else q=ident(q,e);v[k++]=m;}
  if(k<3)return 0;
  if(nameis(b,3,"rgb")){u32 c[3];for(u32 i=0;i<3;i++){s32 x=pct[i]?v[i]*255/100000:v[i]/1000;c[i]=(u32)(x<0?0:x>255?255:x);}s32 a=k>3?(pct[3]?v[3]/100:v[3]):1000;*out=mix(c[0],c[1],c[2],a);return 1;}
  if(nameis(b,3,"hsl")){u32 c=hsl(v[0],v[1]/100,v[2]/100);s32 a=k>3?(pct[3]?v[3]/100:v[3]):1000;*out=mix(c>>16,(c>>8)&255,c&255,a);return 1;}
  return 0;
 }
 static const struct {char n[14];u32 v;} named[]={{"black",0},{"white",0xFFFFFF},{"red",0xFF0000},{"green",0x008000},{"blue",0x0000FF},{"gray",0x808080},{"grey",0x808080},{"silver",0xC0C0C0},{"maroon",0x800000},{"purple",0x800080},{"fuchsia",0xFF00FF},{"lime",0x00FF00},{"olive",0x808000},{"yellow",0xFFFF00},{"navy",0x000080},{"teal",0x008080},{"aqua",0x00FFFF},{"orange",0xFFA500},{"darkgray",0xA9A9A9},{"darkgrey",0xA9A9A9},{"lightgray",0xD3D3D3},{"lightgrey",0xD3D3D3},{"whitesmoke",0xF5F5F5},{"gainsboro",0xDCDCDC},{"darkblue",0x00008B},{"darkred",0x8B0000},{"darkgreen",0x006400},{"steelblue",0x4682B4},{"royalblue",0x4169E1},{"dodgerblue",0x1E90FF},{"lightblue",0xADD8E6},{"skyblue",0x87CEEB},{"brown",0xA52A2A},{"crimson",0xDC143C},{"gold",0xFFD700},{"beige",0xF5F5DC},{"ivory",0xFFFFF0},{"pink",0xFFC0CB},{"tomato",0xFF6347},{"dimgray",0x696969},{"dimgrey",0x696969},{"slategray",0x708090},{"lightyellow",0xFFFFE0},{"aliceblue",0xF0F8FF},{"ghostwhite",0xF8F8FF},{"snow",0xFFFAFA},{"linen",0xFAF0E6},{"darkorange",0xFF8C00},{"indigo",0x4B0082},{"violet",0xEE82EE},{"coral",0xFF7F50},{"salmon",0xFA8072},{"khaki",0xF0E68C},{"cyan",0x00FFFF},{"magenta",0xFF00FF},{"midnightblue",0x191970},{"forestgreen",0x228B22},{"seagreen",0x2E8B57},{"firebrick",0xB22222},{"lightgreen",0x90EE90},{"honeydew",0xF0FFF0},{"mintcream",0xF5FFFA},{"lavender",0xE6E6FA},{"wheat",0xF5DEB3},{"tan",0xD2B48C},{"chocolate",0xD2691E},{"cornflowerblue",0x6495ED}};
 if(nameis(b,n,"transparent")){*out=MQ_NONE;return 1;}
 if(nameis(b,n,"currentcolor")){*out=CUR;return 1;}
 for(u32 i=0;i<sizeof(named)/sizeof(named[0]);i++)if(nameis(b,n,named[i].n)){*out=named[i].v;return 1;}
 return 0;
}
/* Splits a value into tokens at top level (spaces; commas end the first group). */
static u32 tokens(const u8 *p,const u8 *e,const u8 **ta,const u8 **te,u32 max,u32 stop_comma){
 u32 n=0;
 while(p<e&&n<max){p=cskip(p,e);if(p>=e)break;if(*p==','){if(stop_comma)break;p++;continue;}const u8 *b=p;u32 d=0;while(p<e){if(*p=='(')d++;else if(*p==')'){if(d)d--;}else if(!d&&(sp(*p)||*p==','||*p=='/'))break;p++;}if(p<e&&*p=='/'&&p==b){p++;continue;}ta[n]=b;te[n]=p;n++;if(p<e&&*p=='/')p++;}
 return n;
}
static int kw(const u8 *a,const u8 *b,const char *w){return nameis(a,(u32)(b-a),w);}
/* ---- Declarations ---- */
static u32 FS; /* font size in px for em while parsing */
static void decl(u32 prop,s32 v,u32 imp){if(NDC>=DCMAX)return;struct Decl *d=&DC[NDC++];d->prop=(u8)prop;d->imp=(u8)imp;d->v=v;}
enum{K_INHERIT=0x7FFF0001,K_INITIAL=0x7FFF0002};
/* var(--x, fallback) replaced by the theme's value; nested up to 4 times. */
static u8 VBUF[2][2048];
static int subst(const u8 **pa,const u8 **pe,u32 depth_){
 const u8 *a=*pa,*e=*pe;const u8 *v=0;for(const u8 *q=a;q+4<e;q++)if(q[0]=='v'&&q[1]=='a'&&q[2]=='r'&&q[3]=='('){v=q;break;}
 if(!v)return 1;if(depth_>=4)return 0;
 u8 *out=VBUF[(depth_+1)&1];u32 n=0;const u8 *p=a;
 while(p<e){
  if(p+4<e&&p[0]=='v'&&p[1]=='a'&&p[2]=='r'&&p[3]=='('){
   const u8 *q=cskip(p+4,e);const u8 *nb=q;q=ident(q,e);u32 h=hcs(nb,(u32)(q-nb));
   u32 d=1;const u8 *r=p+4,*comma=0;while(r<e){if(*r=='(')d++;else if(*r==')'){if(!--d)break;}else if(*r==','&&d==1&&!comma)comma=r;r++;}
   const u8 *val=0;u32 vn=0;for(u32 i=0;i<NVR;i++)if(VR[i].h==h){val=VR[i].v;vn=VR[i].n;}
   if(!val&&comma){val=comma+1;vn=(u32)(r-comma-1);}
   if(!val)return 0;
   if(n+vn+1>=sizeof(VBUF[0]))return 0;memcpy(out+n,val,vn);n+=vn;out[n++]=' ';p=r<e?r+1:e;continue;}
  if(n+1>=sizeof(VBUF[0]))return 0;out[n++]=*p++;
 }
 /* Input and output alternate between the two buffers. */
 *pa=out;*pe=out+n;return subst(pa,pe,depth_+1);
}
static void box4(u32 p0,const u8 *a,const u8 *e){
 const u8 *ta[4],*te[4];u32 n=tokens(a,e,ta,te,4,1);s16 v[4];if(!n)return;
 for(u32 i=0;i<n;i++)if(!len_tok(ta[i],te[i],&v[i],FS))return;
 s16 t=v[0],r=n>1?v[1]:t,b=n>2?v[2]:t,l=n>3?v[3]:r;decl(p0,t,0);decl(p0+1,r,0);decl(p0+2,b,0);decl(p0+3,l,0);
}
/* border, border-top...: width, style and colour in any order. */
static void border(u32 side,const u8 *a,const u8 *e){
 const u8 *ta[4],*te[4];u32 n=tokens(a,e,ta,te,4,1);s16 w=L(3,U_PX);u32 col=CUR,hw=0,none=0;
 for(u32 i=0;i<n;i++){s16 l;u32 c;
  if(kw(ta[i],te[i],"none")||kw(ta[i],te[i],"hidden")){none=1;continue;}
  if(kw(ta[i],te[i],"thin")){w=L(1,U_PX);hw=1;continue;}if(kw(ta[i],te[i],"medium")){w=L(3,U_PX);hw=1;continue;}if(kw(ta[i],te[i],"thick")){w=L(5,U_PX);hw=1;continue;}
  if(len_tok(ta[i],te[i],&l,FS)&&lu(l)==U_PX){w=l;hw=1;continue;}
  if(color_tok(ta[i],te[i],&c)){col=c;continue;}
 }
 (void)hw;if(none)w=L(0,U_PX);
 for(u32 s=0;s<4;s++)if(side==4||side==s)decl(P_BT+s,w,0);
 if(!none)decl(P_BCOL,(s32)col,0);
}
static s32 fsize_of(const u8 *a,const u8 *e){
 static const struct {char n[9];u8 v;} k[]={{"xx-small",9},{"x-small",10},{"small",13},{"medium",16},{"large",18},{"x-large",24},{"xx-large",32}};
 for(u32 i=0;i<7;i++)if(kw(a,e,k[i].n))return k[i].v;
 if(kw(a,e,"larger"))return -120;if(kw(a,e,"smaller"))return -83;
 s16 l;if(!len_tok(a,e,&l,FS))return 0;
 if(lu(l)==U_PCT)return -(lv(l)/10);if(lu(l)==U_PX)return lv(l)>0?lv(l):0;return 0;
}
/* Named grid areas (grid-template-areas): up to 6 rows of 6 columns, one name hash per cell, 0 for ".". */
#define GA_N 6u
struct GArea{u32 h[GA_N*GA_N];u8 rows,cols,pad[2];};
static struct GArea *GAT;static u32 NGAT,GATMAX;
static s16 TRK(const struct Sty *s,u32 i){return s->gu?s->trk[0]:i<12?s->trk[i]:L(1,U_NONE);}
static void grid_areas(const u8 *a,const u8 *e){
 if(!GAT||NGAT+1>=GATMAX)return;struct GArea *g=&GAT[NGAT+1];memset(g,0,sizeof(*g));
 for(const u8 *p=a;p<e&&g->rows<GA_N;){
  while(p<e&&*p!='"'&&*p!=39)p++;if(p>=e)break;u8 q=*p++;const u8 *s=p;while(p<e&&*p!=q)p++;const u8 *se=p;if(p<e)p++;
  u32 c=0;for(const u8 *x=s;x<se&&c<GA_N;){while(x<se&&sp(*x))x++;if(x>=se)break;const u8 *b=x;while(x<se&&!sp(*x))x++;
   g->h[g->rows*GA_N+c]=(x-b==1&&*b=='.')||(x>b&&*b=='.'&&x[-1]=='.')?0:hcs(b,(u32)(x-b));c++;}
  if(!c)continue;if(!g->rows||c>g->cols)g->cols=(u8)c;g->rows++;
 }
 if(!g->rows)return;NGAT++;decl(P_GAREAS,(s32)NGAT,0);
}
static void grid_cols(const u8 *a,const u8 *e){
 /* repeat(N, X) | repeat(auto-fill|auto-fit, minmax(Mpx, 1fr)) | list of tracks. */
 const u8 *p=cskip(a,e);s16 trk[12];u32 n=0,autof=0,reps=0,uni=0;s16 mn=L(0,U_PX);
 while(p<e&&n<12){
  p=cskip(p,e);if(p>=e)break;
  if(e-p>7&&nameis(p,7,"repeat(")){const u8 *q=p+7;const u8 *r=q;u32 d=1;while(r<e){if(*r=='(')d++;else if(*r==')'&&!--d)break;r++;}
   const u8 *c=q;while(c<r&&*c!=',')c++;
   s32 m;const u8 *qq=cskip(q,c);u32 cnt=0;
   if(num(&qq,c,&m))cnt=(u32)(m/1000);else{autof=1;
    const u8 *mm=c+1;while(mm<r&&*mm!='(')mm++;if(mm<r){s16 l;if(len_tok(mm+1,r,&l,FS))mn=l;}}
   reps++;if(cnt>24)cnt=24;{s16 l;const u8 *x=cskip(c+1,r);if(r-x>7&&nameis(x,7,"minmax(")){const u8 *cc=x+7;while(cc<r&&*cc!=',')cc++;if(!len_tok(cc+1,r,&l,FS))l=L(1,U_NONE);}else if(!len_tok(c+1,r,&l,FS))l=L(1,U_NONE);
    if(!n&&cnt>12){trk[0]=l;uni=cnt;n=1;}else for(u32 i=0;i<cnt&&n<12;i++)trk[n++]=l;}
   p=r<e?r+1:e;continue;}
  const u8 *b=p;u32 d=0;while(p<e){if(*p=='(')d++;else if(*p==')'){if(d)d--;}else if(!d&&sp(*p))break;p++;}
  s16 l;if(e-b>7&&nameis(b,7,"minmax(")){const u8 *c=b+7;while(c<p&&*c!=',')c++;if(!len_tok(c+1,p,&l,FS))l=L(1,U_NONE);}
  else if((p-b>=11&&nameis(b,11,"min-content"))||(p-b>=11&&nameis(b,11,"max-content"))||(p-b>=4&&nameis(b,4,"auto"))||(p-b>=12&&nameis(b,12,"fit-content(")))l=L(0,U_AUTO);
  else if(!len_tok(b,p,&l,FS))l=L(1,U_NONE);
  trk[n++]=l;
 }
 if(autof){decl(P_GCOLS,0x10000|(u16)mn,0);return;}
 if(!n)return;
 if(uni&&n==1&&reps==1){decl(P_GCOLS,(s32)((1u<<27)|(uni<<22)|(u16)trk[0]),0);return;}
 if(uni)n=n>12?12:n;
 for(u32 i=0;i<n;i++)decl(P_GCOLS,(s32)(((u32)i<<17)|((u32)n<<22)|(u16)trk[i]),0);
}
/* font-family: the first family we can tell, as Chrome falls back along the list; a family it does not have is
 * guessed from its name ("Open Sans" is sans), and a list with nothing known keeps the default, serif. */
static u32 family_of(const u8 *a,const u8 *e){
 static const struct {char n[16];u8 f;} k[]={{"sans-serif",FU_SANS},{"serif",FU_SERIF},{"monospace",FU_MONO},{"system-ui",FU_SANS},{"-apple-system",FU_SANS},
  {"blinkmacsystemfo",FU_SANS},{"arial",FU_SANS},{"helvetica",FU_SANS},{"verdana",FU_SANS},{"tahoma",FU_SANS},{"segoe ui",FU_SANS},{"roboto",FU_SANS},{"geneva",FU_SANS},
  {"times",FU_SERIF},{"times new roman",FU_SERIF},{"georgia",FU_SERIF},{"garamond",FU_SERIF},{"cambria",FU_SERIF},{"palatino",FU_SERIF},{"courier",FU_MONO},{"courier new",FU_MONO},{"consolas",FU_MONO},{"menlo",FU_MONO},{"monaco",FU_MONO}};
 const u8 *p=a;
 while(p<e){while(p<e&&(sp(*p)||*p==','))p++;if(p>=e)break;const u8 *b,*x;
  if(*p=='"'||*p==39){u8 q=*p++;b=p;while(p<e&&*p!=q)p++;x=p;if(p<e)p++;}else{b=p;while(p<e&&*p!=',')p++;x=p;while(x>b&&sp(x[-1]))x--;}
  u32 n=(u32)(x-b);if(!n)continue;
  for(u32 i=0;i<sizeof(k)/sizeof(k[0]);i++){u32 m=0;while(k[i].n[m])m++;if(m==n&&nameis(b,n,k[i].n))return k[i].f;}
  for(u32 i=0;i+4<=n;i++){if(nameis(b+i,4,"mono")||nameis(b+i,4,"code"))return FU_MONO;}
  for(u32 i=0;i+4<=n;i++)if(nameis(b+i,4,"sans"))return FU_SANS;
  for(u32 i=0;i+5<=n;i++)if(nameis(b+i,5,"serif"))return FU_SERIF;
 }
 return FU_SERIF|0x80u;
}
/* line-height: normal 0, a number or percentage -(times 100), a length in px. */
static int lh_of(const u8 *a,const u8 *e,s32 *out){
 a=cskip(a,e);while(e>a&&sp(e[-1]))e--;if(a>=e)return 0;
 if(kw(a,e,"normal")){*out=0;return 1;}
 const u8 *q=a;s32 m;if(num(&q,e,&m)&&q==e){*out=-(m/10);return 1;}
 if(e[-1]=='%'){q=a;if(num(&q,e-1,&m)&&q==e-1){*out=-(m/1000);return 1;}}
 s16 l;if(!len_tok(a,e,&l,FS)||lu(l)!=U_PX)return 0;*out=lv(l)>0?lv(l):1;return 1;
}
static void declaration(const u8 *pn,u32 nn,const u8 *a,const u8 *e){
 a=cskip(a,e);while(e>a&&sp(e[-1]))e--;
 u32 imp=0;{const u8 *q=e;while(q>a&&q[-1]!='!')q--;if(q>a&&e-q>=9&&nameis(q,9,"important")){imp=1;e=q-1;while(e>a&&sp(e[-1]))e--;}}
 if(a>=e)return;
 if(!subst(&a,&e,0))return;
 u32 first=NDC;
 #define IS(w) nameis(pn,nn,w)
 #define KW(w) kw(a,e,w)
 s16 l;u32 c;
 if(KW("inherit")||KW("initial")||KW("unset")||KW("revert")){
  s32 k=KW("inherit")?K_INHERIT:K_INITIAL;
  static const struct {char n[18];u8 p;} m[]={{"color",P_COLOR},{"display",P_DISPLAY},{"width",P_W},{"background-color",P_BG},{"text-align",P_ALIGN},{"font-weight",P_BOLD},{"float",P_FLOAT},{"margin-left",P_ML},{"margin-right",P_MR},{"height",P_H},{"max-width",P_MAXW}};
  for(u32 i=0;i<sizeof(m)/sizeof(m[0]);i++)if(IS(m[i].n))decl(m[i].p,k,imp);
  return;
 }
 if(IS("display")){
  static const struct {char n[19];u8 v;} d[]={{"none",D_NONE},{"inline",D_INLINE},{"block",D_BLOCK},{"inline-block",D_IBLOCK},{"list-item",D_LIST},{"flex",D_FLEX},{"inline-flex",D_IFLEX},{"grid",D_GRID},{"inline-grid",D_IBLOCK},{"table",D_TABLE},{"inline-table",D_ITABLE},{"table-row-group",D_ROWGROUP},{"table-header-group",D_ROWGROUP},{"table-footer-group",D_ROWGROUP},{"table-row",D_ROW},{"table-cell",D_CELL},{"table-caption",D_CAPTION},{"contents",D_CONTENTS},{"flow-root",D_BLOCK},{"table-column",D_NONE},{"table-column-group",D_NONE},{"-webkit-box",D_FLEX},{"-ms-flexbox",D_FLEX},{"-webkit-flex",D_FLEX}};
  const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);
  for(u32 i=0;i<sizeof(d)/sizeof(d[0]);i++)if(n&&kw(ta[0],te[0],d[i].n)){u32 v=d[i].v;if(n>1&&kw(ta[1],te[1],"flex"))v=v==D_INLINE?D_IFLEX:D_FLEX;if(n>1&&kw(ta[1],te[1],"flow-root"))v=v==D_INLINE?D_IBLOCK:D_BLOCK;decl(P_DISPLAY,(s32)v,imp);break;}
 }
 else if(IS("float")){decl(P_FLOAT,KW("left")?1:KW("right")?2:0,imp);}
 else if(IS("clear")){decl(P_CLEAR,KW("left")?1:KW("right")?2:KW("both")?3:0,imp);}
 else if(IS("position")){decl(P_POSITION,KW("absolute")?2:KW("fixed")?3:KW("relative")?1:KW("sticky")?4:0,imp);}
 else if(IS("text-align")){decl(P_ALIGN,KW("-webkit-center")?3:KW("center")?1:(KW("right")||KW("end")||KW("-webkit-right"))?2:0,imp);}
 else if(IS("white-space")||IS("white-space-collapse")||IS("text-wrap-mode")){decl(P_WS,KW("nowrap")?WS_NOWRAP:KW("pre")?WS_PRE:(KW("pre-wrap")||KW("pre-line")||KW("break-spaces")||KW("preserve"))?WS_PREWRAP:WS_NORMAL,imp);}
 else if(IS("visibility")){decl(P_VIS,KW("hidden")||KW("collapse")?1:0,imp);}
 else if(IS("list-style-type")||IS("list-style")){const u8 *ta[3],*te[3];u32 n=tokens(a,e,ta,te,3,1);s32 v=-1;for(u32 i=0;i<n;i++){if(kw(ta[i],te[i],"none"))v=0;else if(kw(ta[i],te[i],"decimal")||kw(ta[i],te[i],"decimal-leading-zero")||kw(ta[i],te[i],"lower-alpha")||kw(ta[i],te[i],"upper-alpha")||kw(ta[i],te[i],"lower-roman")||kw(ta[i],te[i],"upper-roman")||kw(ta[i],te[i],"lower-latin"))v=2;else if(kw(ta[i],te[i],"disc")||kw(ta[i],te[i],"circle")||kw(ta[i],te[i],"square"))v=1;}if(v>=0)decl(P_LIST,v,imp);}
 else if(IS("font-weight")){s32 m;const u8 *q=a;if(num(&q,e,&m))decl(P_BOLD,m>=600000,imp);else decl(P_BOLD,KW("bold")||KW("bolder"),imp);}
 else if(IS("font-size")){s32 v=fsize_of(a,e);if(v)decl(P_FSIZE,v,imp);}
 else if(IS("font-family")){decl(P_FAM,(s32)family_of(a,e),imp);}
 else if(IS("font-style")){decl(P_ITAL,KW("italic")||KW("oblique"),imp);}
 else if(IS("line-height")){s32 v;if(lh_of(a,e,&v))decl(P_LH,v,imp);}
 else if(IS("font")){const u8 *ta[8],*te[8];u32 n=tokens(a,e,ta,te,8,1);u32 bold=0,ital=0;
  for(u32 i=0;i<n;i++){s32 m;const u8 *q=ta[i];if(kw(ta[i],te[i],"bold")||kw(ta[i],te[i],"bolder"))bold=1;else if(kw(ta[i],te[i],"italic")||kw(ta[i],te[i],"oblique"))ital=1;else if(num(&q,te[i],&m)&&q==te[i]&&m>=600000)bold=1;
   else{const u8 *sl=ta[i];while(sl<te[i]&&*sl!='/')sl++;s32 v=fsize_of(ta[i],sl);if(v){decl(P_FSIZE,v,imp);s32 l;if(sl<te[i]&&lh_of(sl+1,te[i],&l))decl(P_LH,l,imp);else if(i+1<n&&*ta[i+1]=='/'){if(lh_of(ta[i+1]+1,te[i+1],&l))decl(P_LH,l,imp);}else decl(P_LH,0,imp);
    const u8 *fa=te[i];if(i+1<n&&*ta[i+1]=='/')fa=te[i+1];decl(P_FAM,(s32)family_of(fa,e),imp);break;}}}
  decl(P_BOLD,(s32)bold,imp);decl(P_ITAL,(s32)ital,imp);}
 else if(IS("text-decoration")||IS("text-decoration-line")){u32 u=0;for(const u8 *q=a;q+9<=e;q++)if(nameis(q,9,"underline"))u=1;decl(P_UL,(s32)u,imp);}
 else if(IS("flex-direction")){decl(P_FDIR,KW("column")||KW("column-reverse"),imp);}
 else if(IS("flex-wrap")){decl(P_FWRAP,KW("wrap")||KW("wrap-reverse"),imp);}
 else if(IS("flex-flow")){const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);for(u32 i=0;i<n;i++){if(kw(ta[i],te[i],"column")||kw(ta[i],te[i],"column-reverse"))decl(P_FDIR,1,imp);else if(kw(ta[i],te[i],"row")||kw(ta[i],te[i],"row-reverse"))decl(P_FDIR,0,imp);else if(kw(ta[i],te[i],"wrap"))decl(P_FWRAP,1,imp);else if(kw(ta[i],te[i],"nowrap"))decl(P_FWRAP,0,imp);}}
 else if(IS("justify-content")){decl(P_JUST,KW("center")?J_CENTER:(KW("flex-end")||KW("end")||KW("right"))?J_END:KW("space-between")?J_BETWEEN:KW("space-around")?J_AROUND:KW("space-evenly")?J_EVENLY:J_START,imp);}
 else if(IS("align-items")){decl(P_AI,KW("center")?1:(KW("flex-end")||KW("end"))?2:(KW("flex-start")||KW("start")||KW("baseline"))?3:0,imp);}
 else if(IS("box-sizing")){decl(P_BBOX,KW("border-box"),imp);}
 else if(IS("flex-grow")){s32 m;const u8 *q=cskip(a,e);if(num(&q,e,&m))decl(P_GROW,m/1000>255?255:m/1000,imp);}
 else if(IS("flex-shrink")){s32 m;const u8 *q=cskip(a,e);if(num(&q,e,&m))decl(P_SHRINK,m/1000>255?255:m/1000,imp);}
 else if(IS("flex-basis")){if(len_tok(a,e,&l,FS))decl(P_BASIS,l,imp);}
 else if(IS("flex")){
  const u8 *ta[3],*te[3];u32 n=tokens(a,e,ta,te,3,1);
  if(n==1&&kw(ta[0],te[0],"none")){decl(P_GROW,0,imp);decl(P_SHRINK,0,imp);decl(P_BASIS,L_AUTO,imp);}
  else if(n==1&&kw(ta[0],te[0],"auto")){decl(P_GROW,1,imp);decl(P_SHRINK,1,imp);decl(P_BASIS,L_AUTO,imp);}
  else{u32 k=0;s16 basis=L(0,U_PX);u32 hasb=0;for(u32 i=0;i<n;i++){s32 m;const u8 *q=ta[i];if(num(&q,te[i],&m)&&q==te[i]){if(k==0)decl(P_GROW,m/1000,imp);else decl(P_SHRINK,m/1000,imp);k++;}else if(len_tok(ta[i],te[i],&l,FS)){basis=l;hasb=1;}}
   if(k<2)decl(P_SHRINK,1,imp);decl(P_BASIS,hasb?basis:L(0,U_PX),imp);}
 }
 else if(IS("gap")||IS("grid-gap")){const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);if(n&&len_tok(ta[0],te[0],&l,FS)){decl(P_RGAP,l,imp);if(n>1)len_tok(ta[1],te[1],&l,FS);decl(P_GAP,l,imp);}}
 else if(IS("column-gap")||IS("grid-column-gap")){if(len_tok(a,e,&l,FS))decl(P_GAP,l,imp);}
 else if(IS("row-gap")||IS("grid-row-gap")){if(len_tok(a,e,&l,FS))decl(P_RGAP,l,imp);}
 else if(IS("grid-template-columns")){grid_cols(a,e);}
 else if(IS("grid-template-areas")){grid_areas(a,e);}
 else if(IS("grid-template")){const u8 *sl=a;while(sl<e&&*sl!='/')sl++;u32 qs=0;for(const u8 *q=a;q<sl;q++)if(*q=='"'||*q==39)qs=1;if(qs)grid_areas(a,sl);if(sl<e)grid_cols(sl+1,e);}
 else if(IS("grid-area")&&a<e&&((*a>='a'&&*a<='z')||(*a>='A'&&*a<='Z')||*a=='_')&&!(e-a>=4&&nameis(a,4,"span"))&&!(e-a>=4&&nameis(a,4,"auto"))){const u8 *b=cskip(a,e),*x=b;while(x<e&&!sp(*x)&&*x!='/')x++;decl(P_GAREA,(s32)hcs(b,(u32)(x-b)),imp);}
 else if(IS("grid-column")||IS("grid-column-end")||IS("grid-area")){u32 full=0,span=0;for(const u8 *q=a;q<e;q++){if(*q=='-'&&q+1<e&&q[1]=='1')full=1;}for(const u8 *q=a;q+4<=e;q++)if(nameis(q,4,"span")){const u8 *r=cskip(q+4,e);s32 m;if(num(&r,e,&m))span=(u32)(m/1000);}if(full)decl(P_GSPAN,255,imp);else if(span)decl(P_GSPAN,(s32)(span>24?24:span),imp);}
 else if(IS("overflow")||IS("overflow-x")||IS("overflow-y")){decl(P_OVF,(KW("visible")||KW("clip"))?0:1,imp);}
 else if(IS("width")){if(len_tok(a,e,&l,FS))decl(P_W,l,imp);}
 else if(IS("min-width")){if(len_tok(a,e,&l,FS))decl(P_MINW,l,imp);}
 else if(IS("max-width")){if(len_tok(a,e,&l,FS))decl(P_MAXW,l,imp);}
 else if(IS("height")){if(len_tok(a,e,&l,FS))decl(P_H,l,imp);}
 else if(IS("max-height")){if(len_tok(a,e,&l,FS))decl(P_MAXH,l,imp);}
 else if(IS("margin")){box4(P_MT,a,e);}
 else if(IS("padding")){box4(P_PT,a,e);}
 else if(IS("margin-top")||IS("margin-block-start")){if(len_tok(a,e,&l,FS))decl(P_MT,l,imp);}
 else if(IS("margin-right")||IS("margin-inline-end")){if(len_tok(a,e,&l,FS))decl(P_MR,l,imp);}
 else if(IS("margin-bottom")||IS("margin-block-end")){if(len_tok(a,e,&l,FS))decl(P_MB,l,imp);}
 else if(IS("margin-left")||IS("margin-inline-start")){if(len_tok(a,e,&l,FS))decl(P_ML,l,imp);}
 else if(IS("margin-inline")){const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);if(n&&len_tok(ta[0],te[0],&l,FS)){decl(P_ML,l,imp);if(n>1)len_tok(ta[1],te[1],&l,FS);decl(P_MR,l,imp);}}
 else if(IS("margin-block")){const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);if(n&&len_tok(ta[0],te[0],&l,FS)){decl(P_MT,l,imp);if(n>1)len_tok(ta[1],te[1],&l,FS);decl(P_MB,l,imp);}}
 else if(IS("padding-top")||IS("padding-block-start")){if(len_tok(a,e,&l,FS))decl(P_PT,l,imp);}
 else if(IS("padding-right")||IS("padding-inline-end")){if(len_tok(a,e,&l,FS))decl(P_PR,l,imp);}
 else if(IS("padding-bottom")||IS("padding-block-end")){if(len_tok(a,e,&l,FS))decl(P_PB,l,imp);}
 else if(IS("padding-left")||IS("padding-inline-start")){if(len_tok(a,e,&l,FS))decl(P_PL,l,imp);}
 else if(IS("padding-inline")){const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);if(n&&len_tok(ta[0],te[0],&l,FS)){decl(P_PL,l,imp);if(n>1)len_tok(ta[1],te[1],&l,FS);decl(P_PR,l,imp);}}
 else if(IS("padding-block")){const u8 *ta[2],*te[2];u32 n=tokens(a,e,ta,te,2,1);if(n&&len_tok(ta[0],te[0],&l,FS)){decl(P_PT,l,imp);if(n>1)len_tok(ta[1],te[1],&l,FS);decl(P_PB,l,imp);}}
 else if(IS("border")){border(4,a,e);}
 else if(IS("border-top")){border(0,a,e);}else if(IS("border-right")){border(1,a,e);}else if(IS("border-bottom")){border(2,a,e);}else if(IS("border-left")){border(3,a,e);}
 else if(IS("border-width")){box4(P_BT,a,e);}
 else if(IS("border-top-width")){if(len_tok(a,e,&l,FS))decl(P_BT,l,imp);}else if(IS("border-bottom-width")){if(len_tok(a,e,&l,FS))decl(P_BB,l,imp);}
 else if(IS("border-left-width")){if(len_tok(a,e,&l,FS))decl(P_BL,l,imp);}else if(IS("border-right-width")){if(len_tok(a,e,&l,FS))decl(P_BR,l,imp);}
 else if(IS("border-style")){if(KW("none")||KW("hidden"))for(u32 s=0;s<4;s++)decl(P_BT+s,L(0,U_PX),imp);}
 else if(IS("border-color")||IS("border-top-color")||IS("border-bottom-color")){const u8 *ta[1],*te[1];if(tokens(a,e,ta,te,1,1)&&color_tok(ta[0],te[0],&c))decl(P_BCOL,(s32)c,imp);}
 else if(IS("color")){if(color_tok(a,e,&c))decl(P_COLOR,(s32)c,imp);}
 else if(IS("background-color")){if(color_tok(a,e,&c))decl(P_BG,(s32)c,imp);}
 else if(IS("background")){const u8 *ta[8],*te[8];u32 n=tokens(a,e,ta,te,8,1);u32 got=0;for(u32 i=0;i<n;i++)if(color_tok(ta[i],te[i],&c)){decl(P_BG,(s32)c,imp);got=1;}if(!got&&(KW("none")||KW("transparent")))decl(P_BG,(s32)MQ_NONE,imp);}
 else if(IS("left")){if(len_tok(a,e,&l,FS))decl(P_LEFT,l,imp);}
 else if(IS("top")){if(len_tok(a,e,&l,FS))decl(P_TOP,l,imp);}
 else if(IS("right")){if(len_tok(a,e,&l,FS))decl(P_RIGHT,l,imp);}
 else if(IS("bottom")){if(len_tok(a,e,&l,FS))decl(P_BOTTOM,l,imp);}
 else if(IS("inset")){s16 v[4];u32 k=0;const u8 *q=a;while(q<e&&k<4){q=cskip(q,e);if(q>=e)break;const u8 *b=q;while(q<e&&!sp(*q))q++;if(!len_tok(b,q,&v[k],FS))break;k++;}
  if(k){if(k==1)v[1]=v[2]=v[3]=v[0];else if(k==2){v[2]=v[0];v[3]=v[1];}else if(k==3)v[3]=v[1];decl(P_TOP,v[0],imp);decl(P_RIGHT,v[1],imp);decl(P_BOTTOM,v[2],imp);decl(P_LEFT,v[3],imp);}}
 else if(IS("opacity")){const u8 *q=cskip(a,e);s32 m;if(num(&q,e,&m)&&m<=0)decl(P_VIS,1,imp);}
 else if(IS("clip")||IS("clip-path")){if(!KW("none")&&!KW("auto"))decl(P_CLIP,1,imp);}
 #undef IS
 #undef KW
 if(imp)for(u32 i=first;i<NDC;i++)DC[i].imp=1;
}
static void declarations(const u8 *p,const u8 *e){
 while(p<e){
  p=cskip(p,e);if(p>=e)break;if(*p==';'){p++;continue;}
  const u8 *nb=p;while(p<e&&*p!=':'&&*p!=';'&&*p!='}')p++;const u8 *ne=nb==p?p:p;while(ne>nb&&sp(ne[-1]))ne--;
  if(p>=e||*p!=':'){while(p<e&&*p!=';')p++;continue;}
  p++;const u8 *vb=p;u32 d=0;u8 q=0;while(p<e){if(q){if(*p=='\\')p++;else if(*p==q)q=0;}else if(*p=='"'||*p=='\'')q=*p;else if(*p=='('||*p=='[')d++;else if((*p==')'||*p==']')&&d)d--;else if(*p==';'&&!d)break;p++;}
  if(ne-nb>2&&nb[0]=='-'&&nb[1]=='-'){
   if(CAP&&RV&&NRV<RVMAX){const u8 *v=cskip(vb,p),*ve=p;while(ve>v&&sp(ve[-1]))ve--;{const u8 *q=ve;while(q>v&&q[-1]!='!')q--;if(q>v&&ve-q>=9&&nameis(q,9,"important")){ve=q-1;while(ve>v&&sp(ve[-1]))ve--;}}
    RV[NRV].h=hcs(nb,(u32)(ne-nb));RV[NRV].v=v;RV[NRV].n=(u32)(ve-v);NRV++;}
   continue;}
  if(CAP&&RD&&NRD<RDMAX){u32 hv=0;for(const u8 *q=vb;q+4<p;q++)if(q[0]=='v'&&q[1]=='a'&&q[2]=='r'&&q[3]=='('){hv=1;break;}
   if(hv){RD[NRD].pn=nb;RD[NRD].nn=(u32)(ne-nb);RD[NRD].v=vb;RD[NRD].vn=(u32)(p-vb);NRD++;continue;}}
  declaration(nb,(u32)(ne-nb),vb,p);
 }
}
/* Variables count from :root, html and body, and from html.x only when the page's html element has class x:
 * Wikipedia's night theme (html.skin-theme-clientpref-night) must not paint the day page dark. */
static int html_class(const u8 *c,u32 n){
 const u8 *v;u32 vn;if(!attr_raw(ROOT,"class",&v,&vn))return 0;
 for(u32 i=0;i<vn;){while(i<vn&&sp(v[i]))i++;u32 s=i;while(i<vn&&!sp(v[i]))i++;if(i-s==n){u32 k=0;while(k<n&&v[s+k]==c[k])k++;if(k==n)return 1;}}
 return 0;
}
static int sel_root(const u8 *s,const u8 *e){
 const u8 *p=s;
 if(e-p>=5&&nameis(p,5,":root"))p+=5;
 else if(e-p>=4&&(nameis(p,4,"html")||nameis(p,4,"body"))&&(e-p==4||!is_ident(p[4]))){int body=nameis(p,4,"body");p+=4;if(body)return p==e;}
 else return 0;
 while(p<e){if(*p!='.')return 0;const u8 *c=++p;while(p<e&&is_ident(*p))p++;if(p==c||!html_class(c,(u32)(p-c)))return 0;}
 return 1;
}
static int var_scope(const u8 *pre,const u8 *pe){
 for(const u8 *q=pre;q<pe;){const u8 *s=cskip(q,pe),*t=s;u32 d=0;while(t<pe&&(d||*t!=',')){if(*t=='(')d++;else if(*t==')'&&d)d--;t++;}const u8 *te=t;while(te>s&&sp(te[-1]))te--;if(te>s&&sel_root(s,te))return 1;q=t<pe?t+1:t;}
 return 0;
}
static void collect_vars(const u8 *pre,const u8 *pe,const u8 *p,const u8 *e){
 if(!var_scope(pre,pe))return;
 while(p<e){
  p=cskip(p,e);if(p>=e)break;const u8 *nb=p;while(p<e&&*p!=':'&&*p!=';')p++;const u8 *ne=p;while(ne>nb&&sp(ne[-1]))ne--;
  if(p>=e||*p!=':'){if(p<e)p++;continue;}p++;const u8 *vb=p;u32 d=0;while(p<e){if(*p=='('||*p=='{')d++;else if((*p==')'||*p=='}')&&d)d--;else if(*p==';'&&!d)break;p++;}
  if(ne-nb>2&&nb[0]=='-'&&nb[1]=='-'){u32 h=hcs(nb,(u32)(ne-nb));const u8 *v=cskip(vb,p);const u8 *ve=p;while(ve>v&&sp(ve[-1]))ve--;
   u32 i=0;for(;i<NVR;i++)if(VR[i].h==h)break;if(i==NVR){if(NVR>=NVAR)continue;NVR++;}VR[i].h=h;VR[i].v=v;VR[i].n=(u32)(ve-v);}
 }
}
static u32 ORDER;
static int media_ok(const u8 *p,const u8 *e){
 /* Comma: any; "and": all; screen/all fine, print and dark schemes not. */
 const u8 *q=p;
 while(q<=e){
  const u8 *b=q;while(q<e&&*q!=',')q++;const u8 *ce=q;u32 ok=1,not_=0;
  for(const u8 *r=b;r<ce;){r=cskip(r,ce);if(r>=ce)break;
   if(*r=='('){const u8 *f=r+1;const u8 *fe=f;while(fe<ce&&*fe!=')')fe++;const u8 *k=cskip(f,fe);const u8 *ke=ident(k,fe);const u8 *v=k;while(v<fe&&*v!=':')v++;
    s16 l=L_AUTO;if(v<fe)len_tok(v+1,fe,&l,16);s32 px=lu(l)==U_PX?lv(l):0;
    if(nameis(k,(u32)(ke-k),"min-width")){if((s32)VPW<px)ok=0;}
    else if(nameis(k,(u32)(ke-k),"max-width")){if((s32)VPW>px)ok=0;}
    else if(nameis(k,(u32)(ke-k),"min-height")){if(768<px)ok=0;}
    else if(nameis(k,(u32)(ke-k),"max-height")){if(768>px)ok=0;}
    else if(nameis(k,(u32)(ke-k),"prefers-color-scheme")){const u8 *x=cskip(v+1,fe);if(fe-x>=4&&nameis(x,4,"dark"))ok=0;}
    else if(nameis(k,(u32)(ke-k),"prefers-reduced-motion")||nameis(k,(u32)(ke-k),"forced-colors")||nameis(k,(u32)(ke-k),"prefers-contrast")){if(v<fe)ok=0;}
    else if(nameis(k,(u32)(ke-k),"orientation")){const u8 *x=cskip(v+1,fe);if(fe-x>=8&&nameis(x,8,"portrait"))ok=0;}
    r=fe<ce?fe+1:ce;continue;}
   const u8 *we=ident(r,ce);if(we==r){r++;continue;}
   if(nameis(r,(u32)(we-r),"print")||nameis(r,(u32)(we-r),"speech"))ok=0;
   else if(nameis(r,(u32)(we-r),"not"))not_=1;
   r=we;}
  if(not_)ok=!ok;if(ok)return 1;
  if(q>=e)break;q++;
 }
 return 0;
}
/* @import url(...): one more sheet for NAV to fetch. */
static void import_sheet(const u8 *u,const u8 *p){
 u=cskip(u,p);if(p-u>4&&nameis(u,4,"url("))u+=4;u=cskip(u,p);u8 qq=0;if(u<p&&(*u=='"'||*u=='\''))qq=*u++;
 const u8 *ue=u;while(ue<p&&(qq?*ue!=qq:(*ue!=')'&&!sp(*ue))))ue++;
 char url[2048],res[192];u32 k=(u32)(ue-u);if(!k||k>=2048||J->nsheets>=MQ_SHEETS)return;memcpy(url,u,k);url[k]=0;
 if(!burl(J->base,url,res))return;for(u32 i=0;i<J->nsheets;i++)if(seq(J->sheets[i],res))return;scopy(J->sheets[J->nsheets++],res,192);
}
static void sheet(const u8 *p,const u8 *e,u32 pass,u32 level){
 while(p<e){
  if(!(ORDER&63))yield();
  p=cskip(p,e);if(p>=e)break;
  if(*p=='}'||*p==';'){p++;continue;}
  if(*p=='<'&&e-p>=4&&p[1]=='!'){p+=4;continue;}
  if(*p=='-'&&e-p>=3&&p[1]=='-'&&p[2]=='>'){p+=3;continue;}
  const u8 *pre=p;u8 q=0;u32 d=0;
  while(p<e){if(q){if(*p=='\\')p++;else if(*p==q)q=0;}else if(*p=='"'||*p=='\'')q=*p;else if(*p=='(')d++;else if(*p==')'&&d)d--;else if(!d&&(*p=='{'||*p==';'))break;p++;}
  if(p>=e)break;
  if(*pre=='@'){
   const u8 *nb=pre+1,*ne=ident(nb,p);
   if(*p==';'){if(pass==1&&nameis(nb,(u32)(ne-nb),"import"))import_sheet(ne,p);p++;continue;}
   const u8 *body=p+1,*be=block_end(body,e);
   if(level<8&&(nameis(nb,(u32)(ne-nb),"media")&&media_ok(ne,p)))sheet(body,be,pass,level+1);
   else if(level<8&&(nameis(nb,(u32)(ne-nb),"supports")||nameis(nb,(u32)(ne-nb),"layer")||nameis(nb,(u32)(ne-nb),"document")||nameis(nb,(u32)(ne-nb),"-moz-document")||nameis(nb,(u32)(ne-nb),"scope")))sheet(body,be,pass,level+1);
   p=be<e?be+1:e;continue;
  }
  if(*p==';'){p++;continue;}
  const u8 *pe=p,*body=p+1,*be=block_end(body,e);p=be<e?be+1:e;
  if(pass==0){collect_vars(pre,pe,body,be);continue;}
  if(NRL>=RLMAX)continue;
  u32 r=NRL;RL[r].decl=NDC;RL[r].vars=NRV;RL[r].defer=NRD;FS=16;CAP=1;declarations(body,be);CAP=0;
  RL[r].ndecl=NDC-RL[r].decl;RL[r].nvars=NRV-RL[r].vars;RL[r].ndefer=NRD-RL[r].defer;if(!RL[r].ndecl&&!RL[r].nvars&&!RL[r].ndefer)continue;NRL++;
  u32 order=ORDER++;
  const u8 *s=pre;u32 dd=0;for(const u8 *x=pre;x<=pe;x++){if(x<pe&&(*x=='('||*x=='['))dd++;else if(x<pe&&(*x==')'||*x==']')&&dd)dd--;else if(x==pe||(!dd&&*x==',')){add_selector(s,x,r,order);s=x+1;}}
 }
}
/* ---- Matching ---- */
static int has_cls(u32 n,u32 h){struct Node *x=&N[n];for(u32 i=0;i<x->ncls;i++)if(CLS[x->cls+i]==h)return 1;return 0;}
static u32 prev_el(u32 n){u32 p=N[n].parent;if(p==NO)return NO;u32 r=NO;for(u32 c=N[p].first;c!=NO&&c!=n;c=N[c].next)if(!N[c].text)r=c;return r;}
static u32 next_el(u32 n){for(u32 c=N[n].next;c!=NO;c=N[c].next)if(!N[c].text)return c;return NO;}
static int att_ok(const struct Att *a,u32 n){
 const u8 *v;u32 vn;if(!attr_raw(n,ATV+a->name,&v,&vn))return 0;if(!a->op)return 1;
 const char *w=ATV+a->val;u32 wl=a->vlen;
#define AEQ(x,y) (a->icase?((x)|32)==((y)|32):(x)==(y))
 if(a->op=='='){if(vn!=wl)return 0;for(u32 i=0;i<wl;i++)if(!AEQ(v[i],(u8)w[i]))return 0;return 1;}
 if(!wl)return 0;
 if(a->op=='^'){if(vn<wl)return 0;for(u32 i=0;i<wl;i++)if(!AEQ(v[i],(u8)w[i]))return 0;return 1;}
 if(a->op=='$'){if(vn<wl)return 0;for(u32 i=0;i<wl;i++)if(!AEQ(v[vn-wl+i],(u8)w[i]))return 0;return 1;}
 if(a->op=='|'){if(vn<wl)return 0;for(u32 i=0;i<wl;i++)if(!AEQ(v[i],(u8)w[i]))return 0;return vn==wl||v[wl]=='-';}
 for(u32 s=0;s+wl<=vn;s++){
  if(a->op=='~'&&(s&&!sp(v[s-1])))continue;
  u32 i=0;while(i<wl&&AEQ(v[s+i],(u8)w[i]))i++;
  if(i==wl&&(a->op=='*'||s+wl==vn||sp(v[s+wl])))return 1;}
#undef AEQ
 return 0;
}
/* Position among siblings (1-based), from the start or the end, all elements or only the same tag. */
static s32 sib_index(u32 n,int last,int type){u32 p=N[n].parent;if(p==NO)return 1;s32 k=0,at=0;for(u32 c=N[p].first;c!=NO;c=N[c].next){if(N[c].text)continue;if(type&&N[c].h!=N[n].h)continue;k++;if(c==n)at=k;}return last?k-at+1:at;}
static int nth_ok(s32 a,s32 b,s32 i){if(!a)return i==b;s32 d=i-b;return d%a==0&&d/a>=0;}
static int comp_ok(const struct Comp *c,u32 n){
 struct Node *x=&N[n];
 if(c->tag&&x->h!=c->tag)return 0;if(c->id&&x->idh!=c->id)return 0;
 for(u32 i=0;i<c->ncls;i++)if(!has_cls(n,c->cls[i]))return 0;
 if(c->ps){if((c->ps&PS_ROOT)&&n!=ROOT)return 0;if((c->ps&PS_LINK)&&!(x->tag==T_A&&has_attr(n,"href")))return 0;if((c->ps&PS_FIRST)&&prev_el(n)!=NO)return 0;if((c->ps&PS_LAST)&&next_el(n)!=NO)return 0;}
 for(u32 i=0;i<c->natt;i++)if(!att_ok(&ATT[c->att+i],n))return 0;
 if(c->nthk){u8 k=c->nthk&7;if(k&&!nth_ok(c->nth_a,c->nth_b,sib_index(n,k==NTH_LAST||k==NTH_LTYPE,k>=NTH_TYPE)))return 0;
  if((c->nthk&PS2_ONLY)&&(prev_el(n)!=NO||next_el(n)!=NO))return 0;
  if(c->nthk&PS2_EMPTY){for(u32 ch=x->first;ch!=NO;ch=N[ch].next)if(!N[ch].text||N[ch].e>N[ch].a)return 0;}
  if((c->nthk&PS2_CHECKED)&&!has_attr(n,"checked")&&!has_attr(n,"selected"))return 0;
  if((c->nthk&PS2_DISABLED)&&!has_attr(n,"disabled"))return 0;}
 if(c->nott){u32 m=c->nott==1?has_cls(n,c->notk):c->nott==2?x->idh==c->notk:c->nott==3?x->h==c->notk:c->nott==4?prev_el(n)==NO:next_el(n)==NO;if(m)return 0;}
 return 1;
}
static int sel_ok(const struct Sel *s,u32 n){
 s32 i=(s32)s->ncomp-1;if(!comp_ok(&CP[s->comp+(u32)i],n))return 0;
 u32 cur=n;
 while(i>0){
  u8 comb=CP[s->comp+(u32)i].comb;i--;const struct Comp *c=&CP[s->comp+(u32)i];
  if(comb==2){cur=N[cur].parent;if(cur==NO||!comp_ok(c,cur))return 0;continue;}
  if(comb==3){cur=prev_el(cur);if(cur==NO||!comp_ok(c,cur))return 0;continue;}
  if(comb==4){for(;;){cur=prev_el(cur);if(cur==NO)return 0;if(comp_ok(c,cur))break;}continue;}
  for(;;){cur=N[cur].parent;if(cur==NO)return 0;if(comp_ok(c,cur))break;}
 }
 return 1;
}
/* ---- Cascade ---- */
static u64 *PRIO; /* per property, while one element is computed */
static void apply(struct Sty *s,const struct Sty *ps,u32 prop,s32 v){
 if(v==K_INHERIT||v==K_INITIAL){
  u32 inh=v==K_INHERIT&&ps;
  switch(prop){case P_COLOR:s->color=inh?ps->color:0x1A1A1A;break;case P_DISPLAY:s->disp=inh?ps->disp:D_INLINE;break;case P_W:s->w=inh?ps->w:L_AUTO;break;case P_BG:s->bg=inh?ps->bg:MQ_NONE;break;
   case P_ALIGN:s->align=inh?ps->align:0;break;case P_BOLD:s->bold=inh?ps->bold:0;break;case P_FLOAT:s->flt=0;break;case P_ML:s->m[3]=inh?ps->m[3]:L(0,U_PX);break;case P_MR:s->m[1]=inh?ps->m[1]:L(0,U_PX);break;case P_H:s->h=L_AUTO;break;case P_MAXW:s->maxw=L_NONE;break;}
  return;
 }
 switch(prop){
  case P_DISPLAY:s->disp=(u8)v;break;case P_FLOAT:s->flt=(u8)v;break;case P_CLEAR:s->clr=(u8)v;break;case P_POSITION:s->pos=(u8)v;break;
  case P_ALIGN:s->align=(u8)v;break;case P_WS:s->ws=(u8)v;break;case P_VIS:s->vis=(u8)v;break;case P_LIST:s->list=(u8)v;break;case P_BOLD:s->bold=(u8)v;break;case P_UL:s->ul=(u8)v;break;
  case P_FSIZE:{s32 f=v>0?v:(s32)((s32)ps->fsize*(-v)/100);if(f<6)f=6;if(f>120)f=120;s->fsize=(u8)f;break;}
  case P_FDIR:s->fdir=(u8)v;break;case P_FWRAP:s->fwrap=(u8)v;break;case P_JUST:s->just=(u8)v;break;case P_AI:s->ai=(u8)v;break;case P_BBOX:s->bbox=(u8)v;break;
  case P_GROW:s->grow=(u8)v;break;case P_SHRINK:s->shrink=(u8)v;break;case P_GSPAN:s->gspan=(u8)v;break;case P_GAREA:s->garea=(u32)v;break;case P_GAREAS:s->gat=(u16)v;break;case P_OVF:s->ovf=(u8)v;break;
  case P_GCOLS:if(v&0x10000){s->gauto=1;s->gmin=(s16)(v&0xFFFF);s->gcols=0;}else{u32 i=((u32)v>>17)&31,n=((u32)v>>22)&31;s->gauto=0;s->gcols=(u8)n;s->gu=(u8)(((u32)v>>27)&1);if(i<12)s->trk[i]=(s16)(v&0xFFFF);}break;
  case P_W:s->w=(s16)v;break;case P_MINW:s->minw=(s16)v;break;case P_MAXW:s->maxw=(s16)v;break;case P_H:s->h=(s16)v;break;case P_MAXH:s->maxh=(s16)v;break;
  case P_MT:case P_MR:case P_MB:case P_ML:s->m[prop-P_MT]=(s16)v;break;
  case P_PT:case P_PR:case P_PB:case P_PL:s->p[prop-P_PT]=(s16)v;break;
  case P_BT:case P_BR:case P_BB:case P_BL:s->b[prop-P_BT]=(s16)v;break;
  case P_GAP:s->gap=(s16)v;break;case P_RGAP:s->rgap=(s16)v;break;case P_BASIS:s->basis=(s16)v;break;case P_LEFT:s->left=(s16)v;break;case P_TOP:s->top=(s16)v;break;case P_RIGHT:s->right=(s16)v;break;case P_BOTTOM:s->bottom=(s16)v;break;
  case P_FAM:if(!((u32)v&0x80u))s->fam=(u8)v;else if(!ps)s->fam=FU_SERIF;break;case P_ITAL:s->ital=(u8)v;break;case P_LH:s->lh=(s16)v;break;
  case P_COLOR:s->color=(u32)v==CUR?ps->color:(u32)v;break;case P_BG:s->bg=(u32)v==CUR?s->color:(u32)v;break;case P_BCOL:s->bcol=(u32)v;break;case P_CLIP:s->hide|=2;break;
 }
}
static void apply_decls(struct Sty *s,const struct Sty *ps,u32 from,u32 n,u64 prio){
 for(u32 i=from;i<from+n;i++){const struct Decl *d=&DC[i];u64 pr=prio|((u64)d->imp<<62);if(pr>=PRIO[d->prop]){PRIO[d->prop]=pr;apply(s,ps,d->prop,d->v);}}
}
/* What browsers give every page. */
static u8 fs_mul(u32 f,u32 pct){u32 v=(f*pct+50)/100;return (u8)(v<6?6:v>120?120:v);}
static void ua(u32 n,struct Sty *s){
 u32 t=N[n].tag;
 #define PX(v) L(v,U_PX)
 switch(t){
  case T_HTML:case T_BODY:case T_DIV:case T_P:case T_UL:case T_OL:case T_DL:case T_DT:case T_DD:case T_BLOCKQUOTE:case T_PRE:case T_HR:case T_ADDRESS:case T_ARTICLE:case T_ASIDE:case T_FOOTER:case T_HEADER:case T_HGROUP:case T_MAIN:case T_NAV:case T_SECTION:case T_FIGURE:case T_FIGCAPTION:case T_FORM:case T_FIELDSET:case T_LEGEND:case T_DETAILS:case T_SUMMARY:case T_CENTER:case T_MENU:case T_H1:case T_H2:case T_H3:case T_H4:case T_H5:case T_H6:s->disp=D_BLOCK;break;
  case T_LI:s->disp=D_LIST;break;case T_TABLE:s->disp=D_TABLE;break;case T_TR:s->disp=D_ROW;break;case T_TD:case T_TH:s->disp=D_CELL;break;
  case T_THEAD:case T_TBODY:case T_TFOOT:s->disp=D_ROWGROUP;break;case T_CAPTION:s->disp=D_CAPTION;break;
  case T_HEAD:case T_TITLE:case T_META:case T_LINK:case T_STYLE:case T_SCRIPT:case T_NOSCRIPT:case T_BASE:case T_COL:case T_COLGROUP:case T_SVG:case T_TEMPLATE:case T_IFRAME:case T_OBJECT:case T_EMBED:case T_CANVAS:case T_VIDEO:case T_AUDIO:case T_MATH:case T_MAP:case T_DATALIST:case T_SOURCE:case T_AREA:case T_PARAM:case T_TRACK:case T_SELECT:case T_OPTION:case T_OPTGROUP:case T_DIALOG:s->disp=D_NONE;break;
  case T_IMG:case T_INPUT:case T_TEXTAREA:case T_BUTTON:s->disp=D_IBLOCK;break;
 }
 switch(t){
  case T_BODY:for(u32 i=0;i<4;i++)s->m[i]=PX(8);break;
  case T_P:s->m[0]=s->m[2]=PX(12);break;
  case T_H1:s->m[0]=s->m[2]=PX(s->fsize*2*67/100);s->fsize=fs_mul(s->fsize,200);s->bold=1;break;case T_H2:s->m[0]=s->m[2]=PX(s->fsize*3/2*83/100);s->fsize=fs_mul(s->fsize,150);s->bold=1;break;
  case T_H3:s->m[0]=s->m[2]=PX(s->fsize*117/100);s->fsize=fs_mul(s->fsize,117);s->bold=1;break;case T_H4:s->m[0]=s->m[2]=PX(s->fsize*133/100);s->bold=1;break;
  case T_H5:s->m[0]=s->m[2]=PX(s->fsize*83/100*167/100);s->fsize=fs_mul(s->fsize,83);s->bold=1;break;case T_H6:s->m[0]=s->m[2]=PX(s->fsize*67/100*233/100);s->fsize=fs_mul(s->fsize,67);s->bold=1;break;
  case T_I:case T_EM:case T_CITE:case T_VAR:case T_DFN:case T_ADDRESS:s->ital=1;break;
  case T_SMALL:case T_SUB:case T_SUP:s->fsize=fs_mul(s->fsize,83);break;case T_BIG:s->fsize=fs_mul(s->fsize,120);break;
  case T_UL:case T_OL:case T_MENU:s->m[0]=s->m[2]=PX(8);s->p[3]=PX(28);s->list=t==T_OL?2:1;break;
  case T_DD:s->m[3]=PX(28);break;case T_DL:s->m[0]=s->m[2]=PX(8);break;
  case T_BLOCKQUOTE:s->m[0]=s->m[2]=PX(8);s->m[1]=s->m[3]=PX(28);break;
  case T_PRE:s->m[0]=s->m[2]=PX(8);s->ws=WS_PRE;s->mono=1;break;
  case T_CODE:case T_KBD:case T_SAMP:case T_TT:s->mono=1;break;
  case T_HR:s->m[0]=s->m[2]=PX(8);s->b[0]=PX(1);s->bcol=0xB0B8C0;break;
  case T_FIGURE:s->m[0]=s->m[2]=PX(8);break;
  case T_B:case T_STRONG:case T_TH:case T_DT:case T_SUMMARY:case T_LEGEND:s->bold=1;break;
  case T_U:case T_INS:s->ul=1;break;
  case T_CENTER:s->align=3;break;case T_TABLE:s->align=0;break;
  case T_A:if(has_attr(n,"href")){s->color=0x0B57D0;s->ul=1;}break;
  case T_TD:s->p[0]=s->p[1]=s->p[2]=s->p[3]=PX(2);break;
  case T_FIELDSET:for(u32 i=0;i<4;i++){s->b[i]=PX(1);s->p[i]=PX(6);}s->m[0]=s->m[2]=PX(6);s->bcol=0xC0C8D0;break;
  case T_BUTTON:for(u32 i=0;i<4;i++)s->b[i]=PX(1);s->p[0]=s->p[2]=PX(3);s->p[1]=s->p[3]=PX(8);s->bg=0xEEF1F4;s->bcol=0xC4CCD4;break;
  case T_MARK:s->bg=0xFFF3A0;break;
 }
 if(t==T_TH){s->p[0]=s->p[1]=s->p[2]=s->p[3]=PX(2);s->align=1;}
 #undef PX
}
/* Attributes that are styles: align, bgcolor, width, height, border, hidden... */
static void presentational(u32 n,struct Sty *s,const struct Sty *ps){
 u32 t=N[n].tag;char v[64];u32 pct;s32 x;
 if(has_attr(n,"hidden"))s->disp=D_NONE;
 if(attr(n,"align",v,64)){if(t==T_IMG||t==T_TABLE){if(seq(v,"left"))s->flt=1;else if(seq(v,"right"))s->flt=2;else if(seq(v,"center")&&t==T_TABLE){s->m[1]=s->m[3]=L_AUTO;}}else s->align=seq(v,"center")||seq(v,"middle")?3:seq(v,"right")?2:0;}
 if(attr(n,"bgcolor",v,64)){u32 c;if(color_tok((const u8 *)v,(const u8 *)v+slen(v,64),&c))s->bg=c;}
 if(t==T_FONT||t==T_BODY){if(attr(n,t==T_BODY?"text":"color",v,64)){u32 c;if(color_tok((const u8 *)v,(const u8 *)v+slen(v,64),&c))s->color=c;}}
 if(t==T_FONT&&attr(n,"size",v,8)){s32 k=v[0]=='+'?3+(v[1]-'0'):v[0]=='-'?3-(v[1]-'0'):v[0]-'0';s->fsize=(u8)(k>=6?32:k==5?24:k==4?18:k<=2?13:16);}
 if(t==T_TABLE||t==T_TD||t==T_TH||t==T_IMG||t==T_COL||t==T_HR||t==T_DIV){x=attr_int(n,"width",&pct);if(x>=0)s->w=pct?L(x*10,U_PCT):L(x,U_PX);}
 if(t==T_IMG||t==T_TD||t==T_TR||t==T_TABLE){x=attr_int(n,"height",&pct);if(x>=0&&!pct)s->h=L(x,U_PX);}
 if(t==T_TD||t==T_TH){if(has_attr(n,"nowrap"))s->ws=WS_NOWRAP;}
 if(t==T_TABLE){x=attr_int(n,"border",0);if(x>0){for(u32 i=0;i<4;i++)s->b[i]=L(1,U_PX);s->bcol=0x808080;}}
 if(t==T_HR&&has_attr(n,"noshade")){s->bcol=0x808080;}
 if(t==T_UL||t==T_OL){if(attr(n,"type",v,16)&&(seq(v,"none")))s->list=0;}
 (void)ps;
}
/* A variable as an element sees it: its frame, its ancestors' frames, then the page's root variables. */
static int var_get(u32 fr,u32 h,const u8 **v,u32 *vn){
 for(u32 f=fr,hops=0;f&&f<NVFR&&hops<200;f=VFR[f].parent,hops++){const struct VFr *F=&VFR[f];
  for(u32 k=F->count;k-->0;){u32 r=EVP[F->first+k];const struct Rule *R_=&RL[r];
   for(u32 i=R_->nvars;i-->0;){const struct RVar *x=&RV[R_->vars+i];if(x->h==h){*v=x->v;*vn=x->n;return 1;}}}}
 for(u32 i=NVR;i-->0;)if(VR[i].h==h){*v=VR[i].v;*vn=VR[i].n;return 1;}
 return 0;
}
/* var(--x, fallback) with the element's variables; nested up to 6 deep. Returns the length, or -1. */
static s32 var_resolve(u32 fr,const u8 *a,const u8 *e,u8 *out,u32 cap,u32 depth_){
 u32 n=0;
 while(a<e){
  if(a+4<e&&a[0]=='v'&&a[1]=='a'&&a[2]=='r'&&a[3]=='('){
   const u8 *q=cskip(a+4,e);const u8 *nb=q;q=ident(q,e);u32 h=hcs(nb,(u32)(q-nb));
   u32 d=1;const u8 *r=a+4,*comma=0;while(r<e){if(*r=='(')d++;else if(*r==')'){if(!--d)break;}else if(*r==','&&d==1&&!comma)comma=r;r++;}
   const u8 *val;u32 vn;
   if(!var_get(fr,h,&val,&vn)){if(!comma)return -1;val=comma+1;vn=(u32)(r-comma-1);}
   if(depth_>=6)return -1;
   s32 k=var_resolve(fr,val,val+vn,out+n,cap-n,depth_+1);if(k<0)return -1;n+=(u32)k;if(n+1>=cap)return -1;out[n++]=' ';
   a=r<e?r+1:e;continue;}
  if(n+1>=cap)return -1;out[n++]=*a++;
 }
 return (s32)n;
}
static u8 VRES[4096];
/* The deferred declarations of one rule, resolved for this element and applied at the rule's priority. */
static void apply_defer(struct Sty *s,const struct Sty *ps,u32 fr,u32 first,u32 count,u64 prio){
 for(u32 i=first;i<first+count;i++){const struct RDef *d=&RD[i];s32 k=var_resolve(fr,d->v,d->v+d->vn,VRES,sizeof(VRES),0);if(k<=0)continue;
  u32 from=NDC;FS=ps?ps->fsize:16;declaration(d->pn,d->nn,VRES,VRES+k);apply_decls(s,ps,from,NDC-from,prio);NDC=from;}
}
static void style_inline(u32 n,struct Sty *s,const struct Sty *ps,u32 rv,u32 rd,u32 fr){
 const u8 *v;u32 vn;if(!attr_raw(n,"style",&v,&vn)||!vn)return;(void)rv;
 u32 from=NDC;FS=ps?ps->fsize:16;u32 d0=NRD;CAP=1;u32 v0=NRV;declarations(v,v+vn);CAP=0;NRV=v0;
 apply_decls(s,ps,from,NDC-from,(u64)1<<61);NDC=from;
 apply_defer(s,ps,fr,d0,NRD-d0,(u64)1<<61);NRD=rd;
}
static u32 *MATCH;static u32 MATCHMAX;
struct Abs{u32 n,cb;};
static struct Abs *ABS;static u32 NABS,ABSMAX;static u8 *HASABS;
static void cascade(u32 n,const struct Sty *ps){
 struct Node *x=&N[n];if(NSS>=SSMAX)return;x->sty=NSS++;struct Sty *s=&SS[x->sty];
 /* Inherited, then the rest at their initial values. */
 if(ps){s->align=ps->align;s->ws=ps->ws;s->vis=ps->vis;s->list=ps->list;s->bold=ps->bold;s->ul=ps->ul;s->fsize=ps->fsize;s->color=ps->color;s->mono=ps->mono;s->fam=ps->fam;s->ital=ps->ital;s->lh=ps->lh;}
 else{s->fsize=16;s->color=0x1A1A1A;s->fam=FU_SERIF;}
 s->disp=D_INLINE;s->bg=MQ_NONE;s->bcol=CUR;s->shrink=1;s->maxw=L_NONE;s->maxh=L_NONE;s->w=s->h=s->minw=L_AUTO;s->basis=L_AUTO;s->left=s->top=s->right=s->bottom=L_AUTO;
 for(u32 i=0;i<4;i++){s->m[i]=s->p[i]=s->b[i]=L(0,U_PX);}s->gap=s->rgap=L(0,U_PX);
 ua(n,s);presentational(n,s,ps);
 /* Author rules: candidates from the buckets, then a full match. */
 for(u32 i=0;i<P_COUNT;i++)PRIO[i]=0;
 u32 nm=0;
 #define CAND(T_,K_) for(u32 h_=T_[(K_)&(HB-1)];h_&&nm<MATCHMAX;h_=HE[h_].next){if(HE[h_].key==(K_))MATCH[nm++]=HE[h_].sel;}
 for(u32 h_=UNIV;h_&&nm<MATCHMAX;h_=HE[h_].next)MATCH[nm++]=HE[h_].sel;
 CAND(HTG,x->h);if(x->idh){CAND(HID,x->idh);}for(u32 i=0;i<x->ncls;i++){CAND(HCL,CLS[x->cls+i]);}
 #undef CAND
 /* In cascade order: specificity, then order in the sheets. */
 for(u32 i=1;i<nm;i++){u32 v=MATCH[i];u64 kv=((u64)SL[v].spec<<32)|SL[v].order;s32 j=(s32)i-1;while(j>=0&&(((u64)SL[MATCH[j]].spec<<32)|SL[MATCH[j]].order)>kv){MATCH[j+1]=MATCH[j];j--;}MATCH[j+1]=v;}
 /* Matched rules once; those that define variables make this element's frame (its style="" too, as a rule of its own). */
 u32 nok=0;for(u32 i=0;i<nm;i++){if(i&&MATCH[i]==MATCH[i-1])continue;if(sel_ok(&SL[MATCH[i]],n))MATCH[nok++]=MATCH[i];}nm=nok;
 {u32 pf=x->parent!=NO&&EVF?EVF[x->parent]:0;u32 nv=0;for(u32 i=0;i<nm;i++)if(RL[SL[MATCH[i]].rule].nvars)nv++;
  u32 ir=NO;{const u8 *sv;u32 svn;if(attr_raw(n,"style",&sv,&svn)&&svn){for(u32 q=0;q+2<svn;q++)if(sv[q]=='-'&&sv[q+1]=='-'&&(q==0||sv[q-1]==';'||sp(sv[q-1]))){ir=0;break;}
   if(!ir&&NRL<RLMAX){u32 r=NRL;RL[r].decl=NDC;RL[r].ndecl=0;RL[r].vars=NRV;RL[r].defer=NRD;CAP=1;u32 dn=NDC;declarations(sv,sv+svn);CAP=0;NDC=dn;RL[r].nvars=NRV-RL[r].vars;RL[r].ndefer=0;NRD=RL[r].defer;if(RL[r].nvars){NRL++;ir=r;nv++;}else ir=NO;}}}
  if(EVF){EVF[n]=pf;
   if(nv&&NVFR<VFRMAX&&NEVP+nv<=EVPMAX){u32 f=NVFR++;VFR[f].parent=pf;VFR[f].first=NEVP;VFR[f].count=0;
    for(u32 i=0;i<nm;i++){u32 r=SL[MATCH[i]].rule;if(RL[r].nvars){EVP[NEVP++]=r;VFR[f].count++;}}
    if(ir!=NO){EVP[NEVP++]=ir;VFR[f].count++;}
    EVF[n]=f;}}}
 for(u32 i=0;i<nm;i++){const struct Sel *sl=&SL[MATCH[i]];const struct Rule *r=&RL[sl->rule];
  /* font-size first: em values of the same rule were already turned into px at 16. */
  apply_decls(s,ps?ps:s,r->decl,r->ndecl,((u64)sl->spec<<24)|sl->order);
  if(r->ndefer)apply_defer(s,ps?ps:s,EVF[n],r->defer,r->ndefer,((u64)sl->spec<<24)|sl->order);}
 style_inline(n,s,ps?ps:s,NRV,NRD,EVF[n]);
 if(s->bcol==CUR)s->bcol=s->color;if(s->bg==CUR)s->bg=s->color;
 /* Hidden in practice: visibility, screen-reader-only boxes, collapsed menus. */
 if(s->vis)s->hide|=1;
 if((s->pos==2||s->pos==3)&&((lu(s->w)==U_PX&&lv(s->w)<=1)||(lu(s->h)==U_PX&&lv(s->h)<=1)||(lu(s->left)==U_PX&&lv(s->left)<=-999)||(lu(s->top)==U_PX&&lv(s->top)<=-999)||(s->hide&2)))s->hide|=4;
 if(s->ovf&&((lu(s->h)==U_PX&&lv(s->h)==0)||(lu(s->maxh)==U_PX&&lv(s->maxh)==0)))s->hide|=4;
 if(s->hide&5)s->disp=D_NONE;
 if(s->flt&&(s->disp==D_INLINE||s->disp==D_LIST))s->disp=D_BLOCK;
 if(s->pos==2||s->pos==3){s->flt=0;}
 if(s->disp==D_NONE)return;
 if(!(n&255))yield();
 for(u32 c=x->first;c!=NO;c=N[c].next)if(!N[c].text)cascade(c,s);
 /* absolute and fixed leave the flow: every walk over children skips them as if hidden, and their
  * containing block (the nearest positioned ancestor, else the page) places them when it ends. */
 if((s->pos==2||s->pos==3)&&n!=ROOT&&ABS&&NABS<ABSMAX){
  u32 cb=ROOT;if(s->pos==2)for(u32 a=x->parent;a!=NO;a=N[a].parent){if(N[a].sty<NSS&&SS[N[a].sty].pos){cb=a;break;}}
  ABS[NABS].n=n;ABS[NABS].cb=cb;NABS++;HASABS[cb]=1;s->odisp=s->disp;s->disp=D_NONE;}
}

/* ================= Layout ================= */
static struct MqItem *IT;
static struct Sty NONE_STY={.disp=D_NONE};
static struct Sty *S(u32 n){u32 k=N[n].text?N[N[n].parent].sty:N[n].sty;return k<NSS?&SS[k]:&NONE_STY;}
static s32 bw(const struct Sty *s,u32 i){return lpx(s->b[i],0,0)>0?lpx(s->b[i],0,0):0;}
static s32 pw(const struct Sty *s,u32 i,s32 cb){s32 v=lpx(s->p[i],cb,0);return v>0?v:0;}
static s32 mw(const struct Sty *s,u32 i,s32 cb){return lpx(s->m[i],cb,0);}
static s32 edges_h(const struct Sty *s,s32 cb){return bw(s,1)+bw(s,3)+pw(s,1,cb)+pw(s,3,cb);}
static u32 scale_of(const struct Sty *s){return s->fsize>=24?2:1;}
/* ---- Items ---- */
static struct MqItem *item(u32 flags,s32 x,s32 y,u32 w,u32 h){if(J->nitems>=J->max_items)return 0;struct MqItem *t=&IT[J->nitems++];memset(t,0,sizeof(*t));t->x=x;t->y=y;t->w=w;t->h=h;t->flags=(u8)flags;t->scale=1;return t;}
static void shift(u32 i0,u32 i1,s32 dx,s32 dy){for(u32 i=i0;i<i1&&i<J->nitems;i++){IT[i].x+=dx;IT[i].y+=dy;}}
static u32 box_item(const struct Sty *s,s32 x,s32 y,s32 w){
 u32 bg=s->bg;s32 b=0;u32 sides=0;for(u32 i=0;i<4;i++){s32 v=bw(s,i);if(v>0){sides|=1u<<i;if(v>b)b=v;}}
 if(bg==MQ_NONE&&!sides)return NO;
 if(w<=0)return NO;
 struct MqItem *t=item(MQ_BOX,x,y,(u32)w,0);if(!t)return NO;t->off=bg;t->len=sides?(MQ_HAS_BORDER|(s->bcol&0xFFFFFF)):0;t->img=(u16)sides;t->scale=(u8)(b>8?8:b);return J->nitems-1;
}
/* ---- Pictures and fields, as NAV keeps them ---- */
static int ends(const char *s,u32 e,const char *x){u32 n=slen(x,16);if(e<n)return 0;for(u32 i=0;i<n;i++)if(lo((u8)s[e-n+i])!=(u8)x[i])return 0;return 1;}
static u32 pic_find(const char *url){
 char clean[192];scopy(clean,url,192);u32 e=0;while(clean[e]&&clean[e]!='?'&&clean[e]!='#')e++;
 if(e>9&&ends(clean,e,".webp")&&(ends(clean,e-5,".jpg")||ends(clean,e-5,".png"))){u32 k=e;while(clean[k]){clean[k-5]=clean[k];k++;}clean[k-5]=0;e-=5;}
 for(u32 i=0;i<J->npics;i++)if(seq(J->pics[i].url,clean))return i;if(J->npics>=J->max_pics)return NO;
 struct MqPicture *p=&J->pics[J->npics];scopy(p->url,clean,192);p->state=MQ_P_PENDING;p->w=p->h=p->tries=0;p->px=0;
 if(ends(clean,e,".svg")||ends(clean,e,".webp")||ends(clean,e,".avif")||ends(clean,e,".ico"))p->state=MQ_P_FAILED;
 return J->npics++;
}
static u32 hexd(u8 c){return c>='0'&&c<='9'?c-'0':(u32)(c|32)-'a'+10;}
static void shown(const char *s,char *out,u32 cap){
 u32 n=0;for(u32 i=0;s[i]&&n+1<cap;i++){u32 c=(u8)s[i];
  if(c=='%'&&s[i+1]&&s[i+2]){c=hexd((u8)s[i+1])*16+hexd((u8)s[i+2]);i+=2;u32 extra=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0;c&=extra==3?7:extra==2?15:extra?31:255;for(;extra&&s[i+1]=='%'&&s[i+2]&&s[i+3];extra--,i+=3)c=(c<<6)|((hexd((u8)s[i+2])*16+hexd((u8)s[i+3]))&63);c=cp437(c);if(!c)continue;}
  out[n++]=(char)c;}
 out[n]=0;
}
static u32 FORM; /* current form + 1 */
static struct MqField *field(u32 kind,const char *name,const char *value){
 if(J->nfields>=J->max_fields)return 0;u32 id=J->nfields++;struct MqField *f=&J->fields[id];
 if(!(id<J->known&&f->keep)){memset(f,0,sizeof(*f));scopy(f->name,name,48);if(kind==MQ_F_HIDDEN)scopy(f->value,value,192);else shown(value,f->value,192);}
 f->form=(u16)(FORM-1);f->kind=(u8)kind;return f;
}
/* ---- Floats of the current block formatting context ---- */
struct Fl{s32 x0,x1,y0,y1;u8 side;};
static struct Fl FL[64];static u32 NFL,FLBASE;
static void range_at(s32 y,s32 h,s32 X0,s32 X1,s32 *a,s32 *b){*a=X0;*b=X1;for(u32 i=FLBASE;i<NFL;i++){const struct Fl *f=&FL[i];if(f->y1<=y||f->y0>=y+h)continue;if(f->side==1){if(f->x1>*a)*a=f->x1;}else{if(f->x0<*b)*b=f->x0;}}}
static s32 floats_bottom(u32 from,u32 side){s32 b=-0x7FFFFFFF;for(u32 i=from;i<NFL;i++)if(side&FL[i].side)if(FL[i].y1>b)b=FL[i].y1;return b;}
/* ---- Lines ---- */
struct Piece{u32 i0,i1;s32 h;u8 text;};
static struct Piece PC[2048];static u32 NPC;
struct IFC{s32 X0,X1,y,x,lx0,lx1;u32 p0;u8 align,space,ws;s32 mpend,top;u32 lines;};
static void ifc_range(struct IFC *f){range_at(f->y,18,f->X0,f->X1,&f->lx0,&f->lx1);if(f->lx1<f->lx0+16){f->lx1=f->lx0+16;}f->x=f->lx0;}
static void ifc_init(struct IFC *f,s32 X0,s32 X1,s32 y,u8 align,u8 ws){memset(f,0,sizeof(*f));f->X0=X0;f->X1=X1;f->y=y;f->top=y;f->align=align;f->ws=ws;f->p0=NPC;ifc_range(f);}
static void ifc_begin(struct IFC *f){if(f->mpend){f->y+=f->mpend;f->mpend=0;ifc_range(f);}}
static void ifc_newline(struct IFC *f,u32 forced){
 if(NPC>f->p0){
  s32 lh=0;for(u32 i=f->p0;i<NPC;i++)if(PC[i].h>lh)lh=PC[i].h;
  for(u32 i=f->p0;i<NPC;i++){struct Piece *p=&PC[i];s32 target=p->text?f->y+lh-p->h+(p->h-(s32)IT[p->i0].h)/2:f->y+lh-p->h;s32 cur=p->text?IT[p->i0].y:f->y;shift(p->i0,p->i1,0,target-cur);}
  if(f->align){s32 used=f->x-f->lx0,room=f->lx1-f->lx0,dx=(f->align&1)?(room-used)/2:room-used;if(dx>0)shift(PC[f->p0].i0,PC[NPC-1].i1,dx,0);}
  f->y+=lh;NPC=f->p0;f->lines++;
 }else if(forced){ifc_begin(f);f->y+=18;}
 ifc_range(f);f->space=0;
}
static void piece(u32 i0,u32 i1,s32 h,u32 text){if(NPC>=2048)return;struct Piece *p=&PC[NPC++];p->i0=i0;p->i1=i1;p->h=h;p->text=(u8)text;}
static u16 LINK;
/* Letters (js/fuente.h): face, widths and heights of a style. */
static u32 FACE(const struct Sty *s){return fu_face(s->mono?FU_MONO:s->fam,s->bold,s->ital);}
static s32 wlen(const struct Sty *s,const u8 *w,u32 n){return (fu_len64(FACE(s),s->fsize,w,n)+32)>>6;}
static s32 spw(const struct Sty *s){return fu_adv(FACE(s),s->fsize,' ');}
static s32 chh(const struct Sty *s){return fu_height(FACE(s),s->fsize);}
static s32 lineh(const struct Sty *s){s32 c=chh(s);if(!s->lh)return c;if(s->lh>0)return s->lh;return (s32)s->fsize*(-s->lh)/100;}
/* Whole letters only: a Cyrillic or Greek letter is two bytes (js/fuente.h). */
static u32 fit(const struct Sty *s,const u8 *w,u32 n,s32 room){u32 k=0;for(;;){u32 step=k+1<n&&fu_is_pre(w[k])?2:1;if(k+step>n||wlen(s,w,k+step)>room)return k;k+=step;}}
static void put_text(struct IFC *f,const struct Sty *s,const u8 *w,u32 n,u32 glue){
 u32 px=s->fsize;u8 tag=(u8)(1u|FU_ITEM|FACE(s)<<2);s32 ww=wlen(s,w,n),gw=glue?spw(s):0;
 u32 flags=(s->bold?MQ_BOLD:0)|(LINK?MQ_LINK:0)|(s->ul?MQ_ULINE:0);
 if(NPC>f->p0){struct Piece *p=&PC[NPC-1];struct MqItem *t=&IT[p->i0];
  if(p->text&&p->i1==J->nitems&&p->i0==J->nitems-1&&t->flags==flags&&t->link==LINK&&t->scale==px&&t->pad[1]==tag&&t->off+t->len==J->ntext&&J->ntext+n+1<J->max_text&&(t->img|(u32)t->pad[0]<<16)==(s->color&0xFFFFFF)){
   if(glue){J->text[J->ntext++]=' ';t->len++;t->w+=(u32)gw;f->x+=gw;}
   memcpy(J->text+J->ntext,w,n);J->ntext+=n;t->len+=n;t->w+=(u32)ww;f->x+=ww;return;}}
 if(glue)f->x+=gw;if(J->ntext+n+1>=J->max_text)return;
 struct MqItem *t=item(flags,f->x,f->y,(u32)ww,(u32)chh(s));if(!t)return;t->scale=(u8)px;t->link=LINK;t->off=J->ntext;t->len=n;memcpy(J->text+J->ntext,w,n);J->ntext+=n;
 t->img=(u16)(s->color&0xFFFF);t->pad[0]=(u8)(s->color>>16);t->pad[1]=tag;
 piece(J->nitems-1,J->nitems,lineh(s),1);f->x+=ww;
}
static void ifc_word(struct IFC *f,const struct Sty *s,const u8 *w,u32 n){
 if(!n)return;ifc_begin(f);s32 sw=spw(s);u32 wrap=f->ws!=WS_NOWRAP&&f->ws!=WS_PRE;
 for(u32 guard=0;guard<10000;guard++){
  u32 on=NPC>f->p0;s32 glue=f->space&&on?sw:0;s32 room=f->lx1-f->x;s32 ww=wlen(s,w,n);
  if(on&&glue+ww>room&&wrap){ifc_newline(f,0);continue;}
  s32 avail=f->lx1-f->lx0;
  if(!on&&ww>avail&&wrap){u32 k=fit(s,w,n,avail);if(!k)k=n>1&&fu_is_pre(w[0])?2:1;put_text(f,s,w,k,0);ifc_newline(f,0);w+=k;n-=k;if(!n)break;continue;}
  put_text(f,s,w,n,glue!=0);break;
 }
 f->space=0;
}
/* An atom (image, field, inline-block): its items [i0,i1) were laid out at (x,f->y). */
static s32 atom_place(struct IFC *f,s32 w){
 ifc_begin(f);u32 on=NPC>f->p0;s32 glue=f->space&&on?8:0;
 if(on&&f->x+glue+w>f->lx1&&f->ws!=WS_NOWRAP)ifc_newline(f,0),glue=0;
 f->space=0;return f->x+glue;
}
/* ---- Intrinsic widths ---- */
static s32 *MNW,*MXW;
static void measure(u32 n,s32 *mn,s32 *mx);
static void text_widths(u32 n,const struct Sty *s,s32 *run,s32 *mn,s32 *mx){
 const u8 *h=J->html,*p=h+N[n].a,*e=h+N[n].e;s32 cw=spw(s);u8 wb[256];u32 k=0;u32 pre=s->ws==WS_PRE||s->ws==WS_PREWRAP,nowrap=s->ws==WS_NOWRAP||s->ws==WS_PRE;u32 space=0;
 #define WORD() (k?wlen(s,wb,k):0)
 while(p<e){u32 v=next_char(&p,e);
  if(v<128&&sp((u8)v)){
   if(pre&&v=='\n'){s32 word=WORD();k=0;*run+=word;if(*run>*mx)*mx=*run;*run=0;if(word>*mn)*mn=word;continue;}
   if(pre){if(k<255)wb[k++]=' ';continue;}
   if(k){s32 word=WORD();k=0;if(!nowrap&&word>*mn)*mn=word;*run+=word+(space?cw:0);space=1;}else if(*run)space=1;continue;}
  u8 cb[2];u32 cn=v==0xA0?(cb[0]=' ',1):fu_encode(v,cb);if(!cn)continue;if(k+cn<=255){for(u32 q=0;q<cn;q++)wb[k++]=cb[q];}else{s32 word=WORD();k=0;*run+=word;if(word>*mn)*mn=word;for(u32 q=0;q<cn;q++)wb[k++]=cb[q];}}
 if(k){s32 word=WORD();*run+=word+(space?cw:0);if(word>*mn)*mn=word;}
 #undef WORD
 if(nowrap&&*run>*mn)*mn=*run;
 if(*run>*mx)*mx=*run;
}
static int is_atom(u32 n,const struct Sty *s){u32 t=N[n].tag;return t==T_IMG||t==T_INPUT||t==T_TEXTAREA||t==T_BUTTON||s->disp==D_IBLOCK||s->disp==D_IFLEX||s->disp==D_ITABLE;}
static int is_block(const struct Sty *s){return s->disp==D_BLOCK||s->disp==D_LIST||s->disp==D_FLEX||s->disp==D_GRID||s->disp==D_TABLE||s->disp==D_ROWGROUP||s->disp==D_ROW||s->disp==D_CELL||s->disp==D_CAPTION;}
static s32 img_w(u32 n,const struct Sty *s,s32 cb,s32 *hout);
static void inline_widths(u32 n,s32 *run,s32 *mn,s32 *mx){
 for(u32 c=N[n].first;c!=NO;c=N[c].next){
  if(N[c].text){text_widths(c,S(c),run,mn,mx);continue;}
  const struct Sty *s=S(c);if(s->disp==D_NONE)continue;
  if(N[c].tag==T_BR){if(*run>*mx)*mx=*run;*run=0;continue;}
  if(is_block(s)&&!s->flt){if(*run>*mx)*mx=*run;*run=0;s32 a,b;measure(c,&a,&b);s32 m=mw(s,1,0)+mw(s,3,0);if(a+m>*mn)*mn=a+m;if(b+m>*mx)*mx=b+m;continue;}
  if(is_atom(c,s)||s->flt){s32 a,b;measure(c,&a,&b);s32 m=mw(s,1,0)+mw(s,3,0);*run+=b+m+(s->flt?0:4);if(a+m>*mn)*mn=a+m;if(*run>*mx)*mx=*run;continue;}
  *run+=mw(s,1,0)+mw(s,3,0)+pw(s,1,0)+pw(s,3,0);inline_widths(c,run,mn,mx);
 }
}
static void measure(u32 n,s32 *mn,s32 *mx){
 if(N[n].text){*mn=*mx=0;return;}
 if(MNW[n]>=0){*mn=MNW[n];*mx=MXW[n];return;}
 const struct Sty *s=S(n);s32 a=0,b=0;u32 t=N[n].tag;
 if(s->disp==D_NONE){MNW[n]=MXW[n]=0;*mn=*mx=0;return;}
 s32 ed=edges_h(s,0);
 if(t==T_IMG){s32 hh;a=b=img_w(n,s,0,&hh);if(lu(s->w)==U_PCT||lu(s->maxw)==U_PCT)a=16;}
 else if(t==T_INPUT||t==T_TEXTAREA){a=b=t==T_TEXTAREA?298:298;char ty[12];if(t==T_INPUT&&attr(n,"type",ty,12)&&(seq(ty,"submit")||seq(ty,"button"))){char v[64];a=b=(attr(n,"value",v,64)?(s32)slen(v,64):6)*8+16;}else if(t==T_INPUT){s32 sz=attr_int(n,"size",0);a=b=(sz>=20?sz:36)*8+10;}if(lu(s->w)==U_PX)a=b=lv(s->w);}
 else if(lu(s->w)==U_PX){a=b=lv(s->w)+(s->bbox?0:ed);ed=0;}
 else if(s->disp==D_FLEX||s->disp==D_IFLEX){
  if(s->fdir){for(u32 c=N[n].first;c!=NO;c=N[c].next){if(N[c].text){s32 r=0;text_widths(c,S(c),&r,&a,&b);continue;}const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;s32 x,y;measure(c,&x,&y);s32 m=mw(cs,1,0)+mw(cs,3,0);if(x+m>a)a=x+m;if(y+m>b)b=y+m;}}
  else{s32 g=lpx(s->gap,0,0);u32 k=0;for(u32 c=N[n].first;c!=NO;c=N[c].next){if(N[c].text){s32 r=0,x=0,y=0;text_widths(c,S(c),&r,&x,&y);b+=y;if(x>a)a=x;continue;}const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;s32 x,y;measure(c,&x,&y);s32 m=mw(cs,1,0)+mw(cs,3,0);b+=y+m+(k?g:0);if(s->fwrap){if(x+m>a)a=x+m;}else a+=x+m+(k?g:0);k++;}}
 }
 else if(s->disp==D_TABLE||s->disp==D_ITABLE||s->disp==D_ROWGROUP){
  /* The widest row, and its cells' minimums. */
  u32 rows[64];u32 nr=0;for(u32 c=N[n].first;c!=NO&&nr<64;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_CELL){if(!(nr&&rows[nr-1]==n))rows[nr++]=n;}else if(cs->disp==D_ROW)rows[nr++]=c;else if(cs->disp==D_ROWGROUP)for(u32 r=N[c].first;r!=NO&&nr<64;r=N[r].next)if(!N[r].text&&S(r)->disp==D_ROW)rows[nr++]=r;}
  for(u32 i=0;i<nr;i++){s32 ra=0,rb=0;for(u32 c=N[rows[i]].first;c!=NO;c=N[c].next){if(N[c].text||S(c)->disp==D_NONE)continue;s32 x,y;measure(c,&x,&y);ra+=x+2;rb+=y+2;}if(ra>a)a=ra;if(rb>b)b=rb;}
 }
 else if(s->disp==D_GRID&&(s->gcols>1||s->gauto)){u32 k=s->gcols>1?s->gcols:1;for(u32 c=N[n].first;c!=NO;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;s32 x,y;measure(c,&x,&y);if(x>a)a=x;if(y>b)b=y;}b=b*(s32)k+lpx(s->gap,0,0)*(s32)(k-1);}
 else{s32 run=0;inline_widths(n,&run,&a,&b);if(run>b)b=run;}
 a+=ed;b+=ed;
 if(lu(s->maxw)==U_PX){if(b>lv(s->maxw))b=lv(s->maxw);if(a>b)a=b;}
 if(lu(s->minw)==U_PX){if(a<lv(s->minw))a=lv(s->minw);if(b<a)b=a;}
 if(a>b)b=a;
 MNW[n]=a;MXW[n]=b;*mn=a;*mx=b;
}
/* Width of an element's border box in a container of width cb: its width, else what fills or shrinks. */
static s32 used_width(u32 n,const struct Sty *s,s32 cb,s32 fill,u32 shrink){
 s32 ed=edges_h(s,cb),w;
 if(lu(s->w)==U_PX||lu(s->w)==U_PCT){w=lpx(s->w,cb,0);if(!s->bbox)w+=ed;}
 else if(shrink){s32 a,b;measure(n,&a,&b);w=b<fill?b:fill;if(w<a)w=a;}
 else w=fill;
 s32 mx=lu(s->maxw)==U_NONE||lu(s->maxw)==U_AUTO?0x7FFFFFFF:lpx(s->maxw,cb,0x7FFFFFFF)+(s->bbox?0:ed);if(w>mx)w=mx;
 s32 mn=lpx(s->minw,cb,0)+(lu(s->minw)==U_AUTO?0:(s->bbox?0:ed));if(w<mn)w=mn;
 if(w<ed)w=ed;return w;
}
/* ---- Images and fields ---- */
static s32 img_w(u32 n,const struct Sty *s,s32 cb,s32 *hout){
 char src[2048],res[192];u32 ok=attr(n,"data-src",src,2048)||attr(n,"data-lazy-src",src,2048);
 if(!ok)ok=attr(n,"src",src,2048)&&!spre(src,"data:");
 if(!ok&&attr(n,"srcset",src,2048)){u32 k=0;while(src[k]&&!sp((u8)src[k]))k++;src[k]=0;ok=k&&!spre(src,"data:");}
 s32 w=lpx(s->w,cb,-1),h=lpx(s->h,0,-1);if(lu(s->w)==U_PCT&&cb<=0)w=-1;
 u32 id=NO;if(ok&&burl(J->base,src,res))id=pic_find(res);
 const struct MqPicture *p=id!=NO?&J->pics[id]:0;
 if(p&&p->state==MQ_P_READY&&p->w&&p->h){if(w<0&&h<0){w=(s32)p->w;h=(s32)p->h;}else if(h<0)h=(s32)((s64)p->h*w/p->w);else if(w<0)w=(s32)((s64)p->w*h/p->h);}
 if(w<0||h<0){*hout=0;return 0;}
 s32 mx=lpx(s->maxw,cb,0x7FFFFFFF);if(lu(s->maxw)==U_NONE||lu(s->maxw)==U_AUTO)mx=0x7FFFFFFF;if(cb>0&&mx>cb&&lu(s->maxw)!=U_PX)mx=0x7FFFFFFF;
 if(w>mx){h=(s32)((s64)h*mx/w);w=mx;}
 *hout=h;return w;
}
static s32 lay_block(u32 n,s32 x,s32 y,s32 w);
/* The picture of an <img> (src, data-src or the first of srcset), NO when there is none. */
static u32 img_id(u32 n){
 char src[2048],res[192];u32 ok=attr(n,"data-src",src,2048)||attr(n,"data-lazy-src",src,2048)||(attr(n,"src",src,2048)&&!spre(src,"data:"));
 if(!ok&&attr(n,"srcset",src,2048)){u32 k=0;while(src[k]&&!sp((u8)src[k]))k++;src[k]=0;ok=k&&!spre(src,"data:");}
 return ok&&burl(J->base,src,res)?pic_find(res):NO;
}
static void lay_flow(u32 n,struct IFC *f,const struct Sty *ps);
/* An atom laid out on the line: returns its border-box height, items written at (x, f->y). */
static void atom(struct IFC *f,u32 n,const struct Sty *s){
 u32 t=N[n].tag;s32 cb=f->X1-f->X0;s32 ml=mw(s,3,cb),mr=mw(s,1,cb),mt=mw(s,0,cb),mb=mw(s,2,cb);
 if(t==T_IMG){
  s32 h,w=img_w(n,s,cb,&h);if(w<=0||h<=0){char alt[64];if(attr(n,"alt",alt,64)){char sh[64];shown(alt,sh,64);u32 k=slen(sh,64);if(k){ifc_word(f,s,(const u8 *)sh,k);f->space=1;}}return;}
  if(w>cb&&cb>16){h=(s32)((s64)h*cb/w);w=cb;if(!h)h=1;}
  s32 x=atom_place(f,w+ml+mr);u32 i0=J->nitems;struct MqItem *it=item(MQ_IMAGE,x+ml,f->y+mt,(u32)w,(u32)h);if(!it)return;
  char src[2048],res[192];u32 ok=attr(n,"data-src",src,2048)||attr(n,"data-lazy-src",src,2048)||(attr(n,"src",src,2048)&&!spre(src,"data:"));if(!ok&&attr(n,"srcset",src,2048)){u32 k=0;while(src[k]&&!sp((u8)src[k]))k++;src[k]=0;ok=k;}
  u32 id=ok&&burl(J->base,src,res)?pic_find(res):NO;if(id==NO){J->nitems--;return;}it->img=(u16)id;it->link=LINK;
  piece(i0,J->nitems,h+mt+mb,0);f->x=x+ml+w+mr+2;return;
 }
 if(t==T_INPUT||t==T_TEXTAREA||(t==T_BUTTON&&FORM)){
  char ty[12],name[48],value[192];name[0]=value[0]=0;u32 id=J->nfields;s32 w=0;struct MqField *fd=0;
  if(t==T_TEXTAREA){if(!FORM||!attr(n,"name",name,48))return;fd=field(MQ_F_TEXT,name,"");w=298;}
  else if(t==T_BUTTON){char ty2[12];if(attr(n,"type",ty2,12)&&!seq(ty2,"submit"))goto plain;
   char lab[32];u32 k=0;for(u32 c=N[n].first;c!=NO&&k<31;c=N[c].next)if(N[c].text){const u8 *p=J->html+N[c].a,*e=J->html+N[c].e;while(p<e&&k<31){u32 v=next_char(&p,e);if(v<128&&sp((u8)v)){if(k&&lab[k-1]!=' ')lab[k++]=' ';continue;}u8 ch=cp437(v);if(ch)lab[k++]=(char)ch;}}
   while(k&&lab[k-1]==' ')k--;lab[k]=0;fd=field(MQ_F_SUBMIT,"",k?lab:"Enviar");if(fd)w=(s32)slen(fd->value,192)*8+16;}
  else{
   if(!FORM)return;if(!attr(n,"type",ty,12))scopy(ty,"text",12);attr(n,"name",name,48);attr(n,"value",value,192);
   if(seq(ty,"hidden")){if(name[0])field(MQ_F_HIDDEN,name,value);return;}
   if(seq(ty,"submit")){fd=field(MQ_F_SUBMIT,"",value[0]?value:"Enviar");if(fd)w=(s32)slen(fd->value,192)*8+16;}
   else{if(!name[0]||!(seq(ty,"text")||seq(ty,"search")||seq(ty,"email")||seq(ty,"url")||seq(ty,"tel")||seq(ty,"number")))return;s32 sz=attr_int(n,"size",0);fd=field(MQ_F_TEXT,name,value);w=(sz>=20?sz:36)*8+10;}
  }
  if(!fd)return;if(lu(s->w)==U_PX||lu(s->w)==U_PCT){s32 v=lpx(s->w,cb,w);if(v>=32)w=v;}if(w>cb)w=cb>32?cb:32;
  s32 x=atom_place(f,w+ml+mr);u32 i0=J->nitems;struct MqItem *it=item(MQ_INPUT,x+ml,f->y+mt,(u32)w,24);if(!it)return;it->img=(u16)id;
  piece(i0,J->nitems,24+mt+mb,0);f->x=x+ml+w+mr+4;return;
 }
plain:;
 /* inline-block and friends: shrink to fit, then laid out as a block at the pen. */
 s32 avail=f->lx1-f->lx0-ml-mr;if(avail<16)avail=16;
 s32 w=used_width(n,s,cb,avail,1);
 s32 x=atom_place(f,w+ml+mr);u32 i0=J->nitems;u32 keep=NPC;
 s32 h=lay_block(n,x+ml,f->y+mt,w);NPC=keep;
 piece(i0,J->nitems,h+mt+mb,0);f->x=x+ml+w+mr;
}
/* ---- Text into lines ---- */
static void flow_text(struct IFC *f,u32 n,const struct Sty *s){
 const u8 *h=J->html,*p=h+N[n].a,*e=h+N[n].e;u8 w[256];u32 k=0;u32 pre=s->ws==WS_PRE||s->ws==WS_PREWRAP;
 u8 save=f->ws;f->ws=s->ws;
 while(p<e){u32 v=next_char(&p,e);
  if(v<128&&sp((u8)v)){
   if(pre&&v=='\n'){ifc_word(f,s,w,k);k=0;ifc_newline(f,1);continue;}
   if(pre&&v!='\r'){if(k<255)w[k++]=' ';continue;}
   if(k){ifc_word(f,s,w,k);k=0;}if(NPC>f->p0||f->x>f->lx0)f->space=1;continue;}
  u8 cb[2];u32 cn=v==0xA0?(cb[0]=' ',1):fu_encode(v,cb);if(!cn)continue;
  if(k+cn>255){ifc_word(f,s,w,k);k=0;}for(u32 q=0;q<cn;q++)w[k++]=cb[q];
 }
 if(k){ifc_word(f,s,w,k);}
 f->ws=save;
}
/* List markers sit left of the first line. */
static void marker(u32 n,const struct Sty *s,s32 x,s32 y,u32 no){
 if(!s->list)return;u8 m[8];u32 k=0;if(s->list==2){u32 v=no,d=0;u8 r[6];do{r[d++]=(u8)('0'+v%10);v/=10;}while(v&&d<5);while(d)m[k++]=r[--d];m[k++]='.';}else m[k++]=7;
 u32 sc=scale_of(s);s32 w=(s32)(k*8*sc);struct MqItem *t=item(s->bold?MQ_BOLD:0,x-w-8,y+2,(u32)w,16*sc);if(!t)return;
 if(J->ntext+k>=J->max_text){J->nitems--;return;}t->scale=(u8)sc;t->off=J->ntext;t->len=k;memcpy(J->text+J->ntext,m,k);J->ntext+=k;t->img=(u16)(s->color&0xFFFF);t->pad[0]=(u8)(s->color>>16);t->pad[1]=1;(void)n;
}
/* ---- Floats ---- */
#ifdef MQ_HOST
/* Host test only (js/host/mq_host.c): every block with its place and width. */
void mq_trace(u32 depth,const char *tag,const char *id,const char *cls,s32 x,s32 y,s32 w,u32 disp);
static const char *tag_name(u32 t){static char b[16];u32 i=0,k=0;const char *s=TAGS;while(k<t-1&&s[i]){if(s[i]==' ')k++;i++;}u32 j=0;while(s[i]&&s[i]!=' '&&j<15)b[j++]=s[i++];b[j]=0;return t?b:"?";}
#endif
static void place_float(struct IFC *f,u32 n,const struct Sty *s){
 s32 cb=f->X1-f->X0;s32 ml=mw(s,3,cb),mr=mw(s,1,cb),mt=mw(s,0,cb),mb=mw(s,2,cb);
 s32 w=used_width(n,s,cb,cb-ml-mr,1);
 if(N[n].tag==T_IMG){s32 h;w=img_w(n,s,cb,&h);if(w<=0)return;if(w>cb)w=cb;}
 s32 y=f->y+f->mpend;if(NPC>f->p0){/* after this line */}
 s32 a,b;for(u32 g=0;g<16;g++){range_at(y,8,f->X0,f->X1,&a,&b);if(b-a>=w+ml+mr||(a==f->X0&&b==f->X1))break;s32 nb=0x7FFFFFFF;for(u32 i=FLBASE;i<NFL;i++)if(FL[i].y1>y&&FL[i].y1<nb)nb=FL[i].y1;if(nb==0x7FFFFFFF)break;y=nb;}
 s32 x=s->flt==1?a+ml:b-mr-w;
 s32 h;
 if(N[n].tag==T_IMG){s32 ih;w=img_w(n,s,cb,&ih);if(w>cb){ih=(s32)((s64)ih*cb/w);w=cb;}u32 i0=J->nitems;(void)i0;
  char src[2048],res[192];u32 ok=attr(n,"data-src",src,2048)||(attr(n,"src",src,2048)&&!spre(src,"data:"));u32 id=ok&&burl(J->base,src,res)?pic_find(res):NO;if(id==NO)return;
  struct MqItem *it=item(MQ_IMAGE,x,y+mt,(u32)w,(u32)ih);if(!it)return;it->img=(u16)id;it->link=LINK;h=ih;}
 else{u32 keep=NPC;h=lay_block(n,x,y+mt,w);NPC=keep;}
 if(NFL<64){struct Fl *fl=&FL[NFL++];fl->x0=x-ml;fl->x1=x+w+mr;fl->y0=y;fl->y1=y+mt+h+mb;fl->side=s->flt==1?1:2;}
#ifdef MQ_HOST
 {char id[64],cl[160];if(!attr(n,"id",id,64))id[0]=0;if(!attr(n,"class",cl,160))cl[0]=0;mq_trace(900+s->flt,tag_name(N[n].tag),id,cl,x-ml,y,w+ml+mr,(u32)(mt+h+mb));}
#endif
 if(NPC==f->p0){ifc_range(f);}
 else{range_at(f->y,18,f->X0,f->X1,&a,&b);if(s->flt==1&&a>f->lx0){shift(PC[f->p0].i0,PC[NPC-1].i1,a-f->lx0,0);f->x+=a-f->lx0;f->lx0=a;}if(s->flt==2&&b<f->lx1)f->lx1=b;}
}
/* ---- Blocks ---- */
static u32 LISTNO[64];static u32 LDEPTH;
/* A link or a form starts here: what is inside belongs to it. */
static void open_el(u32 c){
 char v[2048],res[192];
 if(N[c].tag==T_A){if(J->nlinks<J->max_links&&attr(c,"href",v,2048)&&burl(J->base,v,res)){scopy(J->links[J->nlinks],res,192);LINK=(u16)++J->nlinks;}return;}
 if(N[c].tag==T_FORM){FORM=0;if(J->nforms<J->max_forms&&!(attr(c,"method",v,12)&&!seq(v,"get"))){if(!attr(c,"action",v,2048)||v[0]=='#'||!burl_form(J->base,v,res)){if(!burl_form(J->base,"",res))scopy(res,J->base,192);}scopy(J->forms[J->nforms],res,192);FORM=++J->nforms;}}
}
static void flow_child(struct IFC *f,u32 c,const struct Sty *ps);
static void block_child(struct IFC *f,u32 c,const struct Sty *s){
 ifc_newline(f,0);
 s32 cb=f->X1-f->X0;s32 mt=mw(s,0,cb),mb=mw(s,2,cb);
 s32 y=f->y;s32 gap=f->mpend>mt?f->mpend:mt;if(f->mpend<0||mt<0)gap=f->mpend+mt;y+=gap;f->mpend=0;
 if(s->clr){s32 fb=floats_bottom(FLBASE,s->clr==3?3:s->clr);if(fb>y)y=fb;}
 s32 X0=f->X0,X1=f->X1;
 /* A box that starts its own context (flex, table, overflow) goes beside the floats. */
 if(NFL>FLBASE&&(s->disp==D_FLEX||s->disp==D_GRID||s->disp==D_TABLE||s->ovf)){range_at(y,8,f->X0,f->X1,&X0,&X1);}
 s32 avail=X1-X0;
 s32 ml=lpx(s->m[3],cb,0),mr=lpx(s->m[1],cb,0);
 u32 shrink=s->disp==D_TABLE&&lu(s->w)==U_AUTO;
 s32 w=used_width(c,s,cb,avail-ml-mr,shrink);
 s32 x=X0+ml;
 if(lu(s->m[3])==U_AUTO&&lu(s->m[1])==U_AUTO)x=X0+(avail-w)/2;else if(lu(s->m[3])==U_AUTO)x=X1-mr-w;
 /* <center> and align="center" also centre the boxes inside (-webkit-center). */
 else if(f->align==3&&w<avail-ml-mr)x=X0+(avail-w)/2;
  if(s->disp==D_LIST){u32 no=LDEPTH?++LISTNO[LDEPTH-1]:1;marker(c,s,x+bw(s,3)+pw(s,3,cb),y+bw(s,0)+pw(s,0,cb),no);}
 s32 h=lay_block(c,x,y,w);
 f->y=y+h;f->mpend=mb;ifc_range(f);
}
static void flow_child(struct IFC *f,u32 c,const struct Sty *ps){
 if(N[c].text){flow_text(f,c,ps);return;}
 const struct Sty *s=S(c);if(s->disp==D_NONE)return;u32 t=N[c].tag;
 if(!(J->nitems&511))yield();
 if(t==T_BR){ifc_newline(f,1);return;}
 if(t==T_WBR)return;
 if(s->flt){place_float(f,c,s);return;}
 if(s->disp==D_CONTENTS){for(u32 k=N[c].first;k!=NO;k=N[k].next)flow_child(f,k,s);return;}
 if((t==T_FORM||t==T_A)&&!is_block(s)){u32 kf=FORM;u16 kl=LINK;
  if(is_atom(c,s))atom(f,c,s);else{open_el(c);for(u32 k=N[c].first;k!=NO;k=N[k].next)flow_child(f,k,s);}
  FORM=kf;LINK=kl;return;}
 if(t==T_HR&&s->disp==D_BLOCK){ifc_newline(f,0);s32 cb=f->X1-f->X0;s32 y=f->y+(f->mpend>8?f->mpend:8);f->mpend=0;s32 w=used_width(c,s,cb,cb,0);s32 x=f->X0+(lu(s->m[3])==U_AUTO?(cb-w)/2:0);
  if(s->bg!=MQ_NONE&&lu(s->h)==U_PX&&lv(s->h)>1){struct MqItem *it=item(MQ_BOX,x,y,(u32)w,(u32)lv(s->h));if(it){it->off=s->bg;}f->y=y+lv(s->h)+8;}
  else{struct MqItem *it=item(MQ_RULE,x,y,(u32)w,2);(void)it;f->y=y+2+8;}
  ifc_range(f);return;}
 if(is_atom(c,s)&&!is_block(s)){atom(f,c,s);return;}
 if(t==T_IMG||t==T_INPUT||t==T_BUTTON||t==T_TEXTAREA){/* display:block replaced elements: alone on a line */
  ifc_newline(f,0);u8 al=f->align;s32 cb=f->X1-f->X0;if(lu(s->m[3])==U_AUTO&&lu(s->m[1])==U_AUTO)f->align=1;atom(f,c,s);ifc_newline(f,0);f->align=al;(void)cb;return;}
 if(is_block(s)){block_child(f,c,s);return;}
 /* Inline: its children in the same lines, with its side spacing. */
 s32 cb=f->X1-f->X0;s32 lsp=mw(s,3,cb)+pw(s,3,cb)+bw(s,3),rsp=mw(s,1,cb)+pw(s,1,cb)+bw(s,1);
 if(lsp>0){ifc_begin(f);if(f->space&&NPC>f->p0){f->x+=8;f->space=0;}f->x+=lsp;}
 for(u32 k=N[c].first;k!=NO;k=N[k].next)flow_child(f,k,s);
 if(rsp>0)f->x+=rsp;
}
static void lay_flow(u32 n,struct IFC *f,const struct Sty *ps){
 u32 lst=N[n].tag==T_OL||N[n].tag==T_UL||N[n].tag==T_MENU;if(lst&&LDEPTH<64){LISTNO[LDEPTH++]=0;s32 st=attr_int(n,"start",0);if(st>0)LISTNO[LDEPTH-1]=(u32)st-1;}
 for(u32 c=N[n].first;c!=NO;c=N[c].next)flow_child(f,c,ps);
 if(lst&&LDEPTH)LDEPTH--;
}
/* ---- Flex ---- */
struct FItem{u32 n;s32 base,mn,w,ml,mr,mt,mb,h;u8 grow,shrink;u32 i0,i1,box;};
static s32 lay_flex(u32 n,const struct Sty *s,s32 x,s32 y,s32 w){
 struct FItem it[64];u32 k=0;
 s32 gap=lpx(s->gap,w,0),rgap=lpx(s->rgap,w,0);if(gap<0)gap=0;if(rgap<0)rgap=0;
 for(u32 c=N[n].first;c!=NO&&k<64;c=N[c].next){
  if(N[c].text){const u8 *p=J->html+N[c].a,*e=J->html+N[c].e;u32 any=0;while(p<e){if(!sp(*p)){any=1;break;}p++;}if(!any)continue;}
  else{const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;}
  struct FItem *f=&it[k++];memset(f,0,sizeof(*f));f->n=c;
  if(N[c].text){s32 r=0,a=0,b=0;text_widths(c,S(c),&r,&a,&b);f->base=b;f->mn=a;f->grow=0;f->shrink=1;continue;}
  const struct Sty *cs=S(c);f->ml=mw(cs,3,w);f->mr=mw(cs,1,w);f->mt=mw(cs,0,w);f->mb=mw(cs,2,w);f->grow=cs->grow;f->shrink=cs->shrink;
  s32 a,b;measure(c,&a,&b);f->mn=a;
  if(lu(cs->basis)==U_PX||lu(cs->basis)==U_PCT){f->base=lpx(cs->basis,w,0);if(!cs->bbox&&lpx(cs->basis,w,0)>0)f->base+=edges_h(cs,w);if(lu(cs->basis)==U_PX&&lv(cs->basis)==0&&f->grow==0)f->base=b;}
  else if(lu(cs->w)==U_PX||lu(cs->w)==U_PCT)f->base=used_width(c,cs,w,w,0);
  else f->base=b;
  if(lu(cs->w)==U_PX||lu(cs->w)==U_PCT){f->mn=f->base<a?f->base:a;if(lu(cs->w)==U_PX)f->mn=f->base;}
  s32 mx=lu(cs->maxw)==U_PX||lu(cs->maxw)==U_PCT?lpx(cs->maxw,w,0x7FFFFFFF)+(cs->bbox?0:edges_h(cs,w)):0x7FFFFFFF;if(f->base>mx)f->base=mx;
  if(f->ml<0&&lu(cs->m[3])==U_AUTO)f->ml=0;if(lu(cs->m[3])==U_AUTO)f->ml=0;if(lu(cs->m[1])==U_AUTO)f->mr=0;
 }
 s32 cy=y;u32 i=0;
 while(i<k){
  /* One line: as many as fit when wrapping, all otherwise. */
  u32 j=i;s32 sum=0;
  while(j<k){s32 add=it[j].base+it[j].ml+it[j].mr+(j>i?gap:0);if(s->fwrap&&j>i&&sum+add>w)break;sum+=add;j++;}
  s32 free=w-sum;u32 tg=0;for(u32 q=i;q<j;q++)tg+=it[q].grow;
  for(u32 q=i;q<j;q++)it[q].w=it[q].base;
  if(free>0&&tg){s32 left=free;for(u32 q=i;q<j;q++){if(!it[q].grow)continue;s32 add=(s32)((s64)free*it[q].grow/tg);it[q].w+=add;left-=add;}for(u32 q=j;q>i;q--)if(it[q-1].grow){it[q-1].w+=left;break;}free=0;}
  for(u32 q=i;q<j;q++)if(it[q].w<it[q].mn&&it[q].grow)it[q].w=it[q].mn;
  else if(free<0){
   for(u32 round=0;round<4&&free<0;round++){s64 ts=0;for(u32 q=i;q<j;q++)if(it[q].shrink&&it[q].w>it[q].mn)ts+=(s64)it[q].shrink*it[q].base;if(!ts)break;s32 need=-free;
    for(u32 q=i;q<j;q++){if(!it[q].shrink||it[q].w<=it[q].mn)continue;s32 cut=(s32)((s64)need*it[q].shrink*it[q].base/ts);if(it[q].w-cut<it[q].mn)cut=it[q].w-it[q].mn;it[q].w-=cut;free+=cut;}}
  }
  /* Auto margins and justify-content share what is left. */
  s32 lead=0,between=0;u32 cnt=j-i;
  if(free>0){u32 autos=0;for(u32 q=i;q<j;q++){const struct Sty *cs=N[it[q].n].text?0:S(it[q].n);if(cs){if(lu(cs->m[3])==U_AUTO)autos++;if(lu(cs->m[1])==U_AUTO)autos++;}}
   if(autos){s32 each=free/(s32)autos;for(u32 q=i;q<j;q++){const struct Sty *cs=N[it[q].n].text?0:S(it[q].n);if(cs){if(lu(cs->m[3])==U_AUTO)it[q].ml=each;if(lu(cs->m[1])==U_AUTO)it[q].mr=each;}}free=0;}
   else switch(s->just){case J_CENTER:lead=free/2;break;case J_END:lead=free;break;case J_BETWEEN:between=cnt>1?free/(s32)(cnt-1):0;break;case J_AROUND:between=free/(s32)cnt;lead=between/2;break;case J_EVENLY:between=free/(s32)(cnt+1);lead=between;break;}}
  s32 cx=x+lead,lh=0;
  for(u32 q=i;q<j;q++){struct FItem *f=&it[q];cx+=f->ml;f->i0=J->nitems;
   if(N[f->n].text){struct IFC t;ifc_init(&t,cx,cx+f->w,cy,0,WS_NORMAL);u32 keep=NPC;t.p0=NPC;flow_text(&t,f->n,S(f->n));ifc_newline(&t,0);NPC=keep;f->h=t.y-cy;}
   else{const struct Sty *cs=S(f->n);
    if(is_atom(f->n,cs)&&(N[f->n].tag==T_IMG||N[f->n].tag==T_INPUT||N[f->n].tag==T_BUTTON||N[f->n].tag==T_TEXTAREA)){struct IFC t;ifc_init(&t,cx,cx+f->w,cy+f->mt,0,WS_NORMAL);u32 keep=NPC;t.p0=NPC;atom(&t,f->n,cs);ifc_newline(&t,0);NPC=keep;f->h=t.y-cy-f->mt;}
    else{u32 keep=NPC;f->box=J->nitems;f->h=lay_block(f->n,cx,cy+f->mt,f->w);NPC=keep;}}
   f->i1=J->nitems;s32 oh=f->h+f->mt+f->mb;if(oh>lh)lh=oh;cx+=f->w+f->mr+gap+between;}
  /* Cross axis: centre or end; boxes stretch to the line by default. */
  for(u32 q=i;q<j;q++){struct FItem *f=&it[q];s32 oh=f->h+f->mt+f->mb;
   const struct Sty *cs=N[f->n].text?0:S(f->n);
   if(s->ai==1&&oh<lh)shift(f->i0,f->i1,0,(lh-oh)/2);else if(s->ai==2&&oh<lh)shift(f->i0,f->i1,0,lh-oh);
   else if(s->ai==0&&cs&&f->i1>f->i0&&lu(cs->h)==U_AUTO){struct MqItem *b=&IT[f->i0];if(b->flags==MQ_BOX&&b->x==IT[f->i0].x&&(s32)b->h==f->h)b->h=(u32)(lh-f->mt-f->mb);}}
  cy+=lh+(j<k?rgap:0);i=j;
 }
 return cy-y;
}
static s32 lay_column(u32 n,const struct Sty *s,s32 x,s32 y,s32 w){
 s32 gap=lpx(s->rgap,w,0);if(gap<0)gap=0;s32 cy=y;u32 any=0;
 for(u32 c=N[n].first;c!=NO;c=N[c].next){
  if(N[c].text){const u8 *p=J->html+N[c].a,*e=J->html+N[c].e;u32 vis=0;while(p<e){if(!sp(*p)){vis=1;break;}p++;}if(!vis)continue;
   struct IFC t;ifc_init(&t,x,x+w,cy,s->align,WS_NORMAL);u32 keep=NPC;t.p0=NPC;flow_text(&t,c,s);ifc_newline(&t,0);NPC=keep;cy=t.y+gap;any=1;continue;}
  const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;
  s32 ml=mw(cs,3,w),mr=mw(cs,1,w),mt=mw(cs,0,w),mb=mw(cs,2,w);if(lu(cs->m[3])==U_AUTO)ml=0;if(lu(cs->m[1])==U_AUTO)mr=0;
  u32 shrink=s->ai==1||s->ai==2||s->ai==3;s32 cw=used_width(c,cs,w,w-ml-mr,shrink);
  s32 cx=x+ml;if(s->ai==1||(lu(cs->m[3])==U_AUTO&&lu(cs->m[1])==U_AUTO))cx=x+(w-cw)/2;else if(s->ai==2)cx=x+w-mr-cw;
  if(N[c].tag==T_IMG||N[c].tag==T_INPUT||N[c].tag==T_BUTTON){struct IFC t;ifc_init(&t,cx,cx+cw,cy+mt,0,WS_NORMAL);u32 keep=NPC;t.p0=NPC;atom(&t,c,cs);ifc_newline(&t,0);NPC=keep;cy=t.y+mb+gap;any=1;continue;}
  u32 keep=NPC;s32 h=lay_block(c,cx,cy+mt,cw);NPC=keep;cy+=mt+h+mb+gap;any=1;
 }
 if(any)cy-=gap;return cy-y;
}
/* ---- Grid: equal or fixed tracks, items in order ---- */
/* A grid with named areas: every child with a grid-area goes to its rectangle; rows take the height of
 * what starts and ends in them, and an area over several rows stretches the last one if it needs more.
 * Children without an area follow below, one per row. */
static s32 lay_areas(u32 n,const struct Sty *s,s32 x,s32 y,s32 w,u32 k,const s32 *tw0,s32 gap,s32 rgap){
 const struct GArea *g=&GAT[s->gat];u32 R_=g->rows,C=g->cols;if(C>GA_N)C=GA_N;
 s32 tw[GA_N];(void)tw0;
 s32 rh[GA_N];for(u32 i=0;i<GA_N;i++)rh[i]=0;
 struct {u32 c;u32 r0,r1,c0,c1;s32 h;} it[64];u32 ni=0;
 for(u32 c=N[n].first;c!=NO&&ni<64;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE||!cs->garea)continue;
  u32 r0=99,r1=0,c0=99,c1=0;for(u32 r=0;r<R_;r++)for(u32 q=0;q<C;q++)if(g->h[r*GA_N+q]==cs->garea){if(r<r0)r0=r;if(r>r1)r1=r;if(q<c0)c0=q;if(q>c1)c1=q;}
  if(r0==99)continue;it[ni].c=c;it[ni].r0=r0;it[ni].r1=r1;it[ni].c0=c0;it[ni].c1=c1;ni++;}
 /* Track widths: fixed, then content (the widest thing alone in that column), then fr shares the rest. */
 {s32 fixed=0,fr=0;u32 kk=k==C?k:0;
  for(u32 i=0;i<C;i++){s16 t=kk?TRK(s,i):L(1,U_NONE);tw[i]=0;
   if(lu(t)==U_AUTO){s32 best=0;for(u32 j=0;j<ni;j++)if(it[j].c0==i&&it[j].c1==i){s32 a,b;measure(it[j].c,&a,&b);const struct Sty *cs=S(it[j].c);s32 v=b+mw(cs,1,w)+mw(cs,3,w);if(v>best)best=v;}if(best>w/2)best=w/2;tw[i]=best;fixed+=best;}
   else if(lu(t)==U_NONE)fr+=lv(t)>0?lv(t):1;else{tw[i]=lpx(t,w,0);fixed+=tw[i];}}
  s32 rest=w-fixed-gap*(s32)(C-1);if(rest<0)rest=0;
  for(u32 i=0;i<C;i++){s16 t=kk?TRK(s,i):L(1,U_NONE);if(lu(t)==U_NONE)tw[i]=fr?(s32)((s64)rest*(lv(t)>0?lv(t):1)/fr):0;}}
 /* A column with nothing in it closes, and its gap with it. */
 s32 colgap[GA_N];for(u32 i=0;i<C;i++){u32 used=0;for(u32 j=0;j<ni;j++)if(it[j].c0<=i&&it[j].c1>=i)used=1;colgap[i]=used?gap:0;if(!used&&tw[i]&&lu(k==C?TRK(s,i):L(1,U_NONE))==U_AUTO)tw[i]=0;}
 /* Heights at the final widths, measured where they will be drawn: rows first, then the items. */
 for(u32 pass=0;pass<2;pass++){
  s32 ry[GA_N+1];ry[0]=y;for(u32 r=0;r<R_;r++)ry[r+1]=ry[r]+rh[r]+(rh[r]?rgap:0);
  /* The measuring pass leaves nothing behind: items, text, links, fields, forms and floats. */
  u32 mark=J->nitems,mtext=J->ntext,mlinks=J->nlinks,mfields=J->nfields,mforms=J->nforms,mfl=NFL;
  for(u32 i=0;i<ni;i++){u32 c=it[i].c;const struct Sty *cs=S(c);
   s32 cx=x;for(u32 q=0;q<it[i].c0;q++)cx+=tw[q]+(tw[q]?colgap[q]:0);s32 cw=0;for(u32 q=it[i].c0;q<=it[i].c1;q++)cw+=tw[q]+(q>it[i].c0&&tw[q]?colgap[q]:0);
   s32 ml=mw(cs,3,cw),mr=mw(cs,1,cw),mt=mw(cs,0,cw),mb=mw(cs,2,cw);if(lu(cs->m[3])==U_AUTO)ml=0;if(lu(cs->m[1])==U_AUTO)mr=0;
   s32 iw=lu(cs->w)==U_PX||lu(cs->w)==U_PCT?used_width(c,cs,cw-ml-mr,cw-ml-mr,0):cw-ml-mr;
   u32 keep=NPC;s32 h=lay_block(c,cx+ml,ry[it[i].r0]+mt,iw)+mt+mb;NPC=keep;it[i].h=h;}
  if(pass==1)break;
  J->nitems=mark;J->ntext=mtext;J->nlinks=mlinks;J->nfields=mfields;J->nforms=mforms;NFL=mfl;
  for(u32 i=0;i<ni;i++)if(it[i].r0==it[i].r1&&it[i].h>rh[it[i].r0])rh[it[i].r0]=it[i].h;
  for(u32 i=0;i<ni;i++)if(it[i].r1>it[i].r0){s32 have=0;for(u32 r=it[i].r0;r<=it[i].r1;r++)have+=rh[r]+(r>it[i].r0?rgap:0);if(it[i].h>have)rh[it[i].r1]+=it[i].h-have;}
 }
 s32 cy=y;for(u32 r=0;r<R_;r++)cy+=rh[r]+(rh[r]&&r+1<R_?rgap:0);
 for(u32 c=N[n].first;c!=NO;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE||cs->garea)continue;
  u32 keep=NPC;cy+=lay_block(c,x,cy,w);NPC=keep;}
 return cy-y;
}
static s32 lay_grid(u32 n,const struct Sty *s,s32 x,s32 y,s32 w){
 s32 gap=lpx(s->gap,w,0),rgap=lpx(s->rgap,w,0);if(gap<0)gap=0;if(rgap<0)rgap=0;
 u32 k=s->gcols;s32 tw[24];
 if(s->gauto||k<1){s32 mn=lpx(s->gmin,w,200);if(mn<40)mn=40;k=(u32)((w+gap)/(mn+gap));if(k<1)k=1;if(k>24)k=24;for(u32 i=0;i<k;i++)tw[i]=(w-gap*(s32)(k-1))/(s32)k;}
 else{if(k>24)k=24;s32 fixed=0,fr=0;for(u32 i=0;i<k;i++){s16 t=TRK(s,i);if(lu(t)==U_NONE||lu(t)==U_AUTO)fr+=lv(t)>0?lv(t):1;else fixed+=lpx(t,w,0);}
  s32 rest=w-fixed-gap*(s32)(k-1);if(rest<0)rest=0;for(u32 i=0;i<k;i++){s16 t=TRK(s,i);tw[i]=lu(t)==U_NONE||lu(t)==U_AUTO?(fr?(s32)((s64)rest*(lv(t)>0?lv(t):1)/fr):0):lpx(t,w,0);}}
 if(s->gat&&s->gat<=NGAT)return lay_areas(n,s,x,y,w,k,tw,gap,rgap);
 s32 cy=y,lh=0;u32 col=0;u32 row0=J->nitems;(void)row0;
 for(u32 c=N[n].first;c!=NO;c=N[c].next){
  if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;
  u32 span=cs->gspan==255?k:cs->gspan?cs->gspan:1;if(span>k)span=k;
  if(col+span>k){cy+=lh+rgap;lh=0;col=0;}
  s32 cx=x;for(u32 i=0;i<col;i++)cx+=tw[i]+gap;s32 cw=0;for(u32 i=col;i<col+span;i++)cw+=tw[i]+(i>col?gap:0);
  s32 ml=mw(cs,3,cw),mr=mw(cs,1,cw),mt=mw(cs,0,cw),mb=mw(cs,2,cw);if(lu(cs->m[3])==U_AUTO)ml=0;if(lu(cs->m[1])==U_AUTO)mr=0;
  s32 iw=lu(cs->w)==U_PX||lu(cs->w)==U_PCT?used_width(c,cs,cw-ml-mr,cw-ml-mr,0):cw-ml-mr;
  u32 keep=NPC;s32 h;
  if(N[c].tag==T_IMG){struct IFC t;ifc_init(&t,cx+ml,cx+ml+iw,cy+mt,0,WS_NORMAL);t.p0=NPC;atom(&t,c,cs);ifc_newline(&t,0);h=t.y-cy-mt;}
  else h=lay_block(c,cx+ml,cy+mt,iw);
  NPC=keep;if(h+mt+mb>lh)lh=h+mt+mb;col+=span;if(col>=k){cy+=lh+rgap;lh=0;col=0;}
 }
 if(col)cy+=lh;else if(cy>y)cy-=rgap;
 return cy-y;
}
/* ---- Tables ---- */
#define TCOLS 32u
static s32 lay_table(u32 n,const struct Sty *s,s32 x,s32 y,s32 w){
 u32 rows[512];u32 nr=0;u32 caps[4];u32 nc=0;
 for(u32 c=N[n].first;c!=NO;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);
  if(cs->disp==D_ROW&&nr<512)rows[nr++]=c;else if(cs->disp==D_CELL){if(!(nr&&rows[nr-1]==n)&&nr<512)rows[nr++]=n;}else if(cs->disp==D_ROWGROUP)for(u32 r=N[c].first;r!=NO;r=N[r].next){if(!N[r].text&&S(r)->disp==D_ROW&&nr<512)rows[nr++]=r;}
  else if(cs->disp==D_CAPTION&&nc<4)caps[nc++]=c;}
 s32 sp_=2;char v[16];if(attr(n,"cellspacing",v,16)){s32 q=attr_int(n,"cellspacing",0);if(q>=0)sp_=q;}
 s32 cpad=attr_int(n,"cellpadding",0);
 /* Column widths from the cells that span one column. */
 s32 cmn[TCOLS],cmx[TCOLS];u32 ncol=0;for(u32 i=0;i<TCOLS;i++){cmn[i]=cmx[i]=0;}
 for(u32 r=0;r<nr;r++){u32 col=0;for(u32 c=N[rows[r]].first;c!=NO&&col<TCOLS;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;s32 cs_=attr_int(c,"colspan",0);u32 span=cs_>1?(u32)cs_:1;
   s32 a,b;measure(c,&a,&b);if(cpad>0){a+=2*cpad;b+=2*cpad;}
   if(span==1){if(a>cmn[col])cmn[col]=a;if(b>cmx[col])cmx[col]=b;}
   col+=span;if(col>ncol)ncol=col>TCOLS?TCOLS:col;}
  if(!(r&31))yield();}
 /* Cells over several columns: what they need beyond those columns is shared out among them. */
 for(u32 r=0;r<nr;r++){u32 col=0;for(u32 c=N[rows[r]].first;c!=NO&&col<TCOLS;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;s32 cs_=attr_int(c,"colspan",0);u32 span=cs_>1?(u32)cs_:1;
   if(span>1&&col<ncol){u32 e=col+span>ncol?ncol:col+span;u32 k=e-col;s32 a,b;measure(c,&a,&b);if(cpad>0){a+=2*cpad;b+=2*cpad;}
    s32 sn=0,sx=0;for(u32 i=col;i<e;i++){sn+=cmn[i];sx+=cmx[i];}s32 sps=sp_*(s32)(k-1);
    if(a>sn+sps){s32 d=a-sn-sps;for(u32 i=col;i<e;i++)cmn[i]+=sn?(s32)((s64)d*cmn[i]/sn):d/(s32)k;}
    if(b>sx+sps){s32 d=b-sx-sps;for(u32 i=col;i<e;i++)cmx[i]+=sx?(s32)((s64)d*cmx[i]/sx):d/(s32)k;}}
   col+=span;}}
 s32 cy=y;
 for(u32 i=0;i<nc;i++){u32 keep=NPC;s32 h=lay_block(caps[i],x,cy,w);NPC=keep;cy+=h;}
 if(!ncol)return cy-y;
 s32 room=w-sp_*(s32)(ncol+1);if(room<(s32)ncol*8)room=(s32)ncol*8;
 s32 smn=0,smx=0;for(u32 i=0;i<ncol;i++){if(!cmx[i])cmx[i]=cmn[i];smn+=cmn[i];smx+=cmx[i];}
 s32 cw[TCOLS];
 u32 fixedw=lu(s->w)!=U_AUTO;
 if(smx<=room&&!fixedw){for(u32 i=0;i<ncol;i++)cw[i]=cmx[i];room=smx;}
 else if(smx<=room){s32 extra=room-smx;for(u32 i=0;i<ncol;i++)cw[i]=cmx[i]+(smx?(s32)((s64)extra*cmx[i]/smx):extra/(s32)ncol);}
 else if(smn<room){s32 extra=room-smn,d=smx-smn;for(u32 i=0;i<ncol;i++)cw[i]=cmn[i]+(d?(s32)((s64)extra*(cmx[i]-cmn[i])/d):0);}
 else{for(u32 i=0;i<ncol;i++)cw[i]=smn?(s32)((s64)room*cmn[i]/smn):room/(s32)ncol;}
 for(u32 r=0;r<nr;r++){
  u32 rw=rows[r];const struct Sty *rs=S(rw);s32 rx=x+sp_;u32 rbox=box_item(rs,x,cy+sp_,w);
  u32 col=0;s32 rh=0;struct{u32 i0,i1,box;s32 h;}cells[TCOLS];u32 nk=0;
  for(u32 c=N[rw].first;c!=NO&&col<ncol;c=N[c].next){if(N[c].text)continue;const struct Sty *cs=S(c);if(cs->disp==D_NONE)continue;s32 q=attr_int(c,"colspan",0);u32 span=q>1?(u32)q:1;if(col+span>ncol)span=ncol-col;
   s32 width=0;for(u32 i=col;i<col+span;i++)width+=cw[i]+(i>col?sp_:0);
   u32 keep=NPC;u32 i0=J->nitems;s32 h=lay_block(c,rx,cy+sp_,width);NPC=keep;
   if(nk<TCOLS){cells[nk].i0=i0;cells[nk].i1=J->nitems;cells[nk].h=h;nk++;}
   if(h>rh)rh=h;rx+=width+sp_;col+=span;}
  if(lu(rs->h)==U_PX&&lv(rs->h)>rh)rh=lv(rs->h);
  for(u32 i=0;i<nk;i++){if(cells[i].i1>cells[i].i0){struct MqItem *b=&IT[cells[i].i0];if(b->flags==MQ_BOX&&(s32)b->h==cells[i].h)b->h=(u32)rh;}}
  if(rbox!=NO)IT[rbox].h=(u32)rh;
  cy+=rh+sp_;if(!(r&15))yield();
 }
 return cy+sp_-y;
}
/* The block box of n: border-box at (x,y), width w. Returns its height. */
static u32 DEPTH;
static s32 *BX,*BY;
static void place_abs(u32 cb,s32 cbx,s32 cby,s32 cbw,s32 cbh);
static s32 lay_block(u32 n,s32 x,s32 y,s32 w){
 const struct Sty *s=S(n);if(DEPTH>150)return 0;DEPTH++;
 u32 i0=J->nitems;if(BX&&n<NN){BX[n]=x;BY[n]=y;}
#ifdef MQ_HOST
 {char id[64],cl[160];if(!attr(n,"id",id,64))id[0]=0;if(!attr(n,"class",cl,160))cl[0]=0;mq_trace(DEPTH,tag_name(N[n].tag),id,cl,x,y,w,s->disp);}
#endif
 u32 kf=FORM;u16 kl=LINK;if(N[n].tag==T_A||N[n].tag==T_FORM)open_el(n);
 u32 box=box_item(s,x,y,w);
 s32 bt=bw(s,0),bb=bw(s,2),bl=bw(s,3),br=bw(s,1);s32 pt=pw(s,0,w),pb=pw(s,2,w),pl=pw(s,3,w),pr=pw(s,1,w);
 if(N[n].tag==T_TD||N[n].tag==T_TH){u32 tb=N[n].parent;while(tb!=NO&&N[tb].tag!=T_TABLE)tb=N[tb].parent;if(tb!=NO){s32 cp=attr_int(tb,"cellpadding",0);if(cp>=0&&lu(s->p[0])==U_PX&&lv(s->p[0])==2){pt=pb=pl=pr=cp;}}}
 s32 cx=x+bl+pl,cw=w-bl-br-pl-pr,cy=y+bt+pt;if(cw<8)cw=8;
 s32 ch;
 u32 bfc=s->disp==D_CELL||s->disp==D_IBLOCK||s->disp==D_IFLEX||s->ovf||s->flt||n==ROOT;
 u32 fbase=FLBASE,fn=NFL;if(bfc){FLBASE=NFL;}
 if(s->disp==D_FLEX||s->disp==D_IFLEX)ch=s->fdir?lay_column(n,s,cx,cy,cw):lay_flex(n,s,cx,cy,cw);
 else if(s->disp==D_GRID&&(s->gcols>1||s->gauto))ch=lay_grid(n,s,cx,cy,cw);
 else if(s->disp==D_TABLE||s->disp==D_ITABLE)ch=lay_table(n,s,cx,cy,cw);
 else{
  struct IFC f;u32 keep=NPC;ifc_init(&f,cx,cx+cw,cy,s->align,s->ws);f.p0=NPC;
  lay_flow(n,&f,s);ifc_newline(&f,0);NPC=keep;
  s32 end=f.y+(f.mpend>0?f.mpend:0);
  /* A box grows to hold the floats that started inside it (what clearfix does). */
  s32 fb=floats_bottom(fn,3);if(fb>end)end=fb;
  ch=end-cy;
 }
 if(bfc){NFL=fn;FLBASE=fbase;}
 if(lu(s->h)==U_PX&&lv(s->h)>0){s32 hh=lv(s->h)-(s->bbox?bt+bb+pt+pb:0);if(hh>ch)ch=hh;}
 if(lu(s->minw)==U_AUTO){}
 s32 total=bt+pt+ch+pb+bb;if(total<0)total=0;
 if(box!=NO)IT[box].h=(u32)total;
 /* Out-of-flow children of this box, then relative offsets of the whole box. */
 if(HASABS&&n<NN&&HASABS[n]){if(n==ROOT)place_abs(n,0,0,w,VPH);else place_abs(n,x+bl,y+bt,w-bl-br,total-bt-bb);}
 if(s->pos==1&&(lu(s->left)!=U_AUTO||lu(s->top)!=U_AUTO||lu(s->right)!=U_AUTO||lu(s->bottom)!=U_AUTO)){
  s32 dx=lu(s->left)!=U_AUTO?lpx(s->left,w,0):lu(s->right)!=U_AUTO?-lpx(s->right,w,0):0,dy=lu(s->top)!=U_AUTO?lpx(s->top,0,0):lu(s->bottom)!=U_AUTO?-lpx(s->bottom,0,0):0;
  if(dx||dy)shift(i0,J->nitems,dx,dy);}
 FORM=kf;LINK=kl;DEPTH--;
 return total;
}
/* absolute and fixed boxes of one containing block (its padding box), as CSS 2 §10.3.7 and §10.6.4:
 * left/right/width and top/bottom/height, auto margins centre, the rest sizes to its content.
 * fixed goes against the first screen of the page. Drawn after the flow, so on top of it. */
static void place_abs(u32 cb,s32 cbx,s32 cby,s32 cbw,s32 cbh){
 for(u32 i=0;i<NABS;i++){if(ABS[i].cb!=cb)continue;u32 c=ABS[i].n;if(N[c].sty>=NSS)continue;struct Sty *cs=&SS[N[c].sty];
  s32 X0=cbx,Y0=cby,CW=cbw,CH=cbh;if(cs->pos==3){X0=0;Y0=0;CW=(s32)VPW-16;CH=VPH;}
  u8 keep=cs->disp;cs->disp=cs->odisp;if(cs->disp==D_INLINE)cs->disp=D_BLOCK;
  int L=lu(cs->left)!=U_AUTO,Rt=lu(cs->right)!=U_AUTO,T=lu(cs->top)!=U_AUTO,B=lu(cs->bottom)!=U_AUTO;
  s32 l=L?lpx(cs->left,CW,0):0,r=Rt?lpx(cs->right,CW,0):0,t=T?lpx(cs->top,CH,0):0,b=B?lpx(cs->bottom,CH,0):0;
  int mla=lu(cs->m[3])==U_AUTO,mra=lu(cs->m[1])==U_AUTO;s32 ml=mla?0:mw(cs,3,CW),mr=mra?0:mw(cs,1,CW),mt=mw(cs,0,CW),mb=mw(cs,2,CW);
  int wset=lu(cs->w)==U_PX||lu(cs->w)==U_PCT;s32 w;
  if(wset)w=used_width(c,cs,CW,CW,0);
  else if(L&&Rt){w=CW-l-r-ml-mr;s32 mx=lu(cs->maxw)==U_NONE||lu(cs->maxw)==U_AUTO?0x7FFFFFFF:lpx(cs->maxw,CW,0x7FFFFFFF);if(w>mx)w=mx;}
  else{s32 room=CW-l-r-ml-mr;if(room<8)room=8;w=used_width(c,cs,CW,room,1);}
  if(w<1)w=1;
  u32 p=N[c].parent;s32 sx=p<NN&&BX[p]!=-0x7FFFFFFF?BX[p]:X0,sy=p<NN&&BY[p]!=-0x7FFFFFFF?BY[p]:Y0;
  s32 x;if(L&&Rt&&mla&&mra&&wset)x=X0+l+(CW-l-r-w)/2;else if(L)x=X0+l+ml;else if(Rt)x=X0+CW-r-mr-w;else x=sx+ml;
  s32 y=T?Y0+t+mt:sy+mt;
  u32 j0=J->nitems,kp=NPC;s32 h;
  /* A positioned <img> is its picture (2026-11-13: the globe of www.wikipedia.org never showed). */
  if(N[c].tag==T_IMG){s32 ih,iw=img_w(c,cs,CW,&ih);u32 id=img_id(c);h=0;
   if(iw>0&&ih>0&&id!=NO){if(!wset&&!(L&&Rt)){if(Rt&&!L)x+=w-iw;w=iw;}else ih=(s32)((s64)ih*w/iw);struct MqItem *it=item(MQ_IMAGE,x,y,(u32)w,(u32)ih);if(it){it->img=(u16)id;it->link=LINK;h=ih;}}}
  else h=lay_block(c,x,y,w);NPC=kp;
  if(!T&&B)shift(j0,J->nitems,0,(Y0+CH-b-mb-h)-y);
  cs->disp=keep;}
}

/* ================= The door ================= */
static u32 GEN;static u64 TREE_MU;
static void reset_tree(void){
 MU=0;NN=0;NCLS=0;SCSSN=0;NSS=0;NDC=0;NCP=0;NSL=0;NRL=0;NHE=1;NVR=0;ORDER=0;UNIV=0;
 NMAX=60000;N=take((u64)NMAX*sizeof(struct Node));CLSMAX=60000;CLS=take((u64)CLSMAX*4);SCSSMAX=1u<<20;SCSS=take(SCSSMAX);
 SSMAX=30000;SS=take((u64)SSMAX*sizeof(struct Sty));DCMAX=120000;DC=take((u64)DCMAX*sizeof(struct Decl));CPMAX=40000;CP=take((u64)CPMAX*sizeof(struct Comp));
 SLMAX=40000;SL=take((u64)SLMAX*sizeof(struct Sel));RLMAX=30000;RL=take((u64)RLMAX*sizeof(struct Rule));HEMAX=30000;HE=take((u64)HEMAX*sizeof(struct Hent));
 HID=take(HB*4);HCL=take(HB*4);HTG=take(HB*4);VR=take(NVAR*sizeof(struct Var));PRIO=take(P_COUNT*8);MATCHMAX=4096;MATCH=take(MATCHMAX*4);
 GATMAX=512;NGAT=0;GAT=take((u64)GATMAX*sizeof(struct GArea));
 ABSMAX=8192;NABS=0;ABS=take((u64)ABSMAX*sizeof(struct Abs));HASABS=take(NMAX);
 ATTMAX=20000;NATT=0;ATT=take((u64)ATTMAX*sizeof(struct Att));ATVMAX=1u<<18;NATV=0;ATV=take(ATVMAX);
 RVMAX=30000;NRV=0;RV=take((u64)RVMAX*sizeof(struct RVar));RDMAX=20000;NRD=0;RD=take((u64)RDMAX*sizeof(struct RDef));
 EVPMAX=40000;NEVP=0;EVP=take((u64)EVPMAX*4);VFRMAX=20000;NVFR=1;VFR=take((u64)VFRMAX*sizeof(struct VFr));EVF=take((u64)NMAX*4);
}
__attribute__((used,noinline)) u32 mq_layout_impl(struct MqJob *job){
 if(!job||job->magic!=MQ_MAGIC||job->size!=sizeof(struct MqJob))return 0;
 J=job;ticks=0;IT=job->items;
 M=(u8 *)JS_UVA(MQ_ARENA_OFF);MC=MQ_ARENA_BYTES;
 VPW=job->width?job->width:1024;
 if(job->n&&!(job->items&&job->text&&job->links&&job->pics&&job->fields&&job->forms))return 0;
 /* Tree, styles and cascade only when the page or its sheets changed. */
 u32 gen=2166136261u^job->css_len;for(u32 i=0;i<job->n;i++){gen^=job->html[i];gen*=16777619u;}gen^=job->n;
 if(gen!=GEN||!TREE_MU){
  GEN=gen;tags_init();if(J->error)return 0;reset_tree();if(!N||!CLS||!SCSS||!SS||!DC||!CP||!SL||!RL||!HE||!HID||!HCL||!HTG||!VR||!PRIO||!MATCH||!GAT||!ABS||!HASABS||!ATT||!ATV||!RV||!RD||!EVP||!VFR||!EVF){GEN=0;J->error=3;return 0;}
  if(!N||!SS||!MATCH){J->error=2;return 0;}
  job->nsheets=0;if(job->title)job->title[0]=0;
  parse_html();
  for(u32 pass=0;pass<2;pass++){ORDER=0;if(job->css&&job->css_len)sheet(job->css,job->css+job->css_len,pass,0);sheet(SCSS,SCSS+SCSSN,pass,0);}
  cascade(ROOT,0);
  TREE_MU=MU;
 }
 MU=TREE_MU;
 MNW=take((u64)NN*4);MXW=take((u64)NN*4);BX=take((u64)NN*4);BY=take((u64)NN*4);if(!MNW||!MXW||!BX||!BY){J->error=3;return 0;}
 for(u32 i=0;i<NN;i++)BX[i]=BY[i]=-0x7FFFFFFF;
 for(u32 i=0;i<NN;i++)MNW[i]=MXW[i]=-1;
 job->nitems=job->ntext=job->nlinks=job->nfields=job->nforms=0;
 NFL=FLBASE=0;NPC=0;LINK=0;FORM=0;LDEPTH=0;DEPTH=0;
 /* The canvas colour: the root's, else the body's. */
 struct MqItem *canvas=item(MQ_BOX,0,0,job->width,0);if(canvas){canvas->off=MQ_NONE;}
 u32 bgsrc=SS[N[ROOT].sty].bg!=MQ_NONE?ROOT:(BODY!=NO&&N[BODY].sty!=NO&&SS[N[BODY].sty].bg!=MQ_NONE)?BODY:NO;
 s32 W=(s32)job->width-16;if(W<200)W=200;
 s32 h=lay_block(ROOT,0,0,W);
 s32 maxy=h;for(u32 i=0;i<job->nitems;i++){s32 b=IT[i].y+(s32)IT[i].h;if(b>maxy)maxy=b;}
 job->doc_h=(u32)maxy+24;
 if(canvas&&bgsrc!=NO){IT[0].off=SS[N[bgsrc].sty].bg;IT[0].h=job->doc_h;}
 job->elements=NSS;job->rules=NSL;
 return 1;
}
