/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* HTML reader and layout for the browser module: one pass over the page builds a list of
 * positioned text runs, image boxes and rules. There is no CSS or JavaScript engine;
 * only the inline display:none / visibility:hidden and the hidden attribute are honoured. */
#define I_BOLD 1
#define I_ULINE 2
#define I_LINK 4
#define I_HEAD 8
#define I_RULE 16
#define I_IMAGE 32
#define I_MONO 64
#define I_INPUT 128
struct Item {s32 x,y;u32 w,h,off,len;u16 link,img;u8 scale,flags;u8 pad[2];};
_Static_assert(sizeof(struct Item)==32,"item layout");
/* frames > 1: an animated GIF (2026-11-13); cur is the frame shown, next the TSC of the change. */
struct Picture {char url[192];u32 state,w,h,tries;u32 *px;u32 frames,cur;u64 next;u16 delay[48];};
enum {P_PENDING,P_READY,P_FAILED};
#define MAX_ITEMS 131000u
#define MAX_TEXT (4u<<20)
#define MAX_LINKS 2048u
#define MAX_IMAGES 128u
#define ITEMS ((struct Item *)(BIG_UVA+BIG_ARENA))
#define TEXT ((u8 *)(BIG_UVA+BIG_ARENA+(4u<<20)))
#define LINKS ((char (*)[192])(BIG_UVA+BIG_ARENA+(8u<<20)))
#define PICS ((struct Picture *)(BIG_UVA+BIG_ARENA+(8u<<20)+(512u<<10)))
#define HTML ((u8 *)(BIG_UVA+BIG_ARENA+(9u<<20)))
/* Forms: GET only, and never password fields, so nothing sensitive ends up in a URL. */
struct Field {char name[48],value[192];u16 form;u8 kind,keep;};
enum {F_HIDDEN,F_TEXT,F_SUBMIT};
#define MAX_FIELDS 192u
#define MAX_FORMS 32u
#define FIELDS ((struct Field *)(BIG_UVA+BIG_ARENA+(8u<<20)+(560u<<10)))
#define FORMS ((char (*)[192])(BIG_UVA+BIG_ARENA+(8u<<20)+(620u<<10)))
_Static_assert(sizeof(struct Picture)*MAX_IMAGES<=(48u<<10)&&sizeof(struct Field)*MAX_FIELDS<=(60u<<10),"forms stay between the pictures and the page");
static int h_lower(u8 c){return c>='A'&&c<='Z'?c+32:c;}
static int h_space(u8 c){return c==' '||c=='\n'||c=='\r'||c=='\t'||c=='\f';}
/* Code point to the font's code page 437; accented capitals it lacks lose the accent. */
static u8 h_cp437(u32 v){
 static const u8 latin[96]={' ',0xAD,0x9B,0x9C,'?',0x9D,'|',0x15,'"','c',0xA6,0xAE,0xAA,'-','r','-',0xF8,0xF1,0xFD,'3','\'',0xE6,0x14,0xFA,',','1',0xA7,0xAF,0xAC,0xAB,'?',0xA8,'A','A','A','A',0x8E,0x8F,0x92,0x80,'E',0x90,'E','E','I','I','I','I','D',0xA5,'O','O','O','O',0x99,'x','O','U','U','U',0x9A,'Y','?',0xE1,0x85,0xA0,0x83,'a',0x84,0x86,0x91,0x87,0x8A,0x82,0x88,0x89,0x8D,0xA1,0x8C,0x8B,'d',0xA4,0x95,0xA2,0x93,'o',0x94,0xF6,'o',0x97,0xA3,0x96,0x81,'y','?',0x98};
 if(v<0x80)return (u8)v;if(v>=0xA0&&v<=0xFF)return latin[v-0xA0];
 return v==0x2013||v==0x2014||v==0x2212?'-':v==0x2018||v==0x2019?'\'':v==0x201C||v==0x201D?'"':v==0x2026?'.':v==0x20AC?'E':v==0x2022?7:v==0x200B||v==0x200C||v==0x200D||v==0xFEFF?0:'?';
}
static void l_line_end(struct Layout *L){
 if(L->nit>L->line_first){
  s32 h=L->lineh,dx=0;if(L->center){s32 used=L->penx-L->x0;dx=(L->x1-L->x0-used)/2;if(dx<0)dx=0;}
  for(u32 i=L->line_first;i<L->nit;i++){struct Item *t=&ITEMS[i];t->y=L->peny+h-(s32)t->h-((t->flags&I_IMAGE)?0:2);t->x+=dx;}
  L->peny+=h;L->gap=0;}
 L->line_first=L->nit;L->penx=L->x0+(s32)L->indent;L->lineh=0;
}
static void l_block(struct Layout *L,u32 gap){l_line_end(L);if(L->gap<gap){L->peny+=(s32)(gap-L->gap);L->gap=gap;}L->space=0;}
static struct Item *l_item(struct Layout *L,u32 flags,u32 w,u32 h){
 if(L->nit>=MAX_ITEMS)return 0;struct Item *t=&ITEMS[L->nit++];t->x=L->penx;t->y=L->peny;t->w=w;t->h=h;t->off=L->ntx;t->len=0;t->link=L->link;t->img=0;t->scale=L->scale;t->flags=(u8)flags;
 if((s32)h+((flags&I_IMAGE)?0:4)>L->lineh)L->lineh=(s32)h+((flags&I_IMAGE)?0:4);return t;
}
static u32 l_flags(struct Layout *L){return (L->bold?I_BOLD:0)|(L->link?I_LINK|I_ULINE:0)|(L->uline?I_ULINE:0)|(L->head?I_HEAD:0)|(L->mono?I_MONO:0);}
static void l_put(struct Layout *L,const u8 *s,u32 n,u32 glue){
 u32 flags=l_flags(L),cw=8u*L->scale;
 struct Item *last=L->nit>L->line_first?&ITEMS[L->nit-1]:0;
 if(last&&last->flags==flags&&last->link==L->link&&last->scale==L->scale&&!(last->flags&I_IMAGE)&&last->off+last->len==L->ntx&&L->ntx+n+1<MAX_TEXT){
  if(glue){TEXT[L->ntx++]=' ';last->len++;last->w+=cw;L->penx+=(s32)cw;}
  for(u32 i=0;i<n;i++)TEXT[L->ntx++]=s[i];last->len+=n;last->w+=n*cw;L->penx+=(s32)(n*cw);return;}
 if(glue)L->penx+=(s32)cw;if(L->ntx+n+1>=MAX_TEXT)return;
 struct Item *t=l_item(L,flags,n*cw,16u*L->scale);if(!t)return;for(u32 i=0;i<n;i++)TEXT[L->ntx++]=s[i];t->len=n;L->penx+=(s32)(n*cw);
}
/* A list marker waits for the first real content, so <li><a><div> keeps it on the same line. */
static void l_marker(struct Layout *L){u32 n=L->marker_len;if(!n)return;L->marker_len=0;u32 link=L->link,bold=L->bold;L->link=0;L->bold=0;l_put(L,L->marker,n,0);L->space=0;L->link=(u16)link;L->bold=bold;}
static void l_flush(struct Layout *L){
 u32 n=L->word,cw=8u*L->scale;if(!n)return;L->word=0;u8 *s=L->wbuf;l_marker(L);
 s32 room=L->x1-L->x0-(s32)L->indent;if(room<(s32)cw)room=(s32)cw;
 u32 empty=L->nit==L->line_first;u32 glue=L->space&&!empty;L->space=0;
 if(L->penx+(s32)((n+glue)*cw)>L->x1&&!empty){l_line_end(L);glue=0;}
 while((s32)(n*cw)>room){u32 k=(u32)room/cw;l_put(L,s,k,glue);glue=0;l_line_end(L);s+=k;n-=k;}
 l_put(L,s,n,glue);
}
static void l_char(struct Layout *L,u8 c){
 if(!c)return;if(L->in_title)return;
 if(h_space(c)){l_flush(L);if(L->pre&&c=='\n'){if(L->nit==L->line_first)L->peny+=18;l_line_end(L);return;}if(c!='\r')L->space=1;return;}
 if(L->word>=sizeof(L->wbuf))l_flush(L);L->wbuf[L->word++]=c;
}
static void l_code(struct Layout *L,u32 v,struct Tab *t){
 u8 c=h_cp437(v);if(L->in_title){if(c>=32&&L->tl<23){t->title[L->tl++]=(char)c;t->title[L->tl]=0;}return;}
 if(v==0xA0){l_flush(L);L->space=1;return;}l_char(L,c);
}
static void l_entity(struct Layout *L,const char *e,u32 n,struct Tab *t){
 static const struct {char name[7];u8 value;} table[]={{"amp",'&'},{"lt",'<'},{"gt",'>'},{"quot",'"'},{"apos",'\''},{"nbsp",0xA0},{"iexcl",0xA1},{"copy",0xA9},{"ordf",0xAA},{"laquo",0xAB},{"reg",0xAE},{"deg",0xB0},{"middot",0xB7},{"ordm",0xBA},{"raquo",0xBB},{"iquest",0xBF},{"Aacute",0xC1},{"Eacute",0xC9},{"Iacute",0xCD},{"Ntilde",0xD1},{"Oacute",0xD3},{"Uacute",0xDA},{"Uuml",0xDC},{"agrave",0xE0},{"aacute",0xE1},{"ccedil",0xE7},{"egrave",0xE8},{"eacute",0xE9},{"iacute",0xED},{"ntilde",0xF1},{"ograve",0xF2},{"oacute",0xF3},{"uacute",0xFA},{"uuml",0xFC}};
 if(n&&e[0]=='#'){u32 v=0,k=1,base=10;if(e[1]=='x'||e[1]=='X'){k=2;base=16;}for(;k<n;k++){u8 x=(u8)e[k];u32 d=x>='0'&&x<='9'?x-'0':(x|32)>='a'&&(x|32)<='f'?(x|32)-'a'+10u:99;if(d>=base)return;v=v*base+d;}l_code(L,v,t);return;}
 for(u32 i=0;i<sizeof(table)/sizeof(table[0]);i++){u32 k=0;while(k<n&&table[i].name[k]==e[k])k++;if(k==n&&!table[i].name[k]){l_code(L,table[i].value,t);return;}}
 if(n==6&&e[0]=='n'&&e[1]=='d')l_code(L,'-',t);else if(n==5&&e[0]=='m'&&e[1]=='d')l_code(L,'-',t);else if(n==6&&e[0]=='h'&&e[1]=='e')l_code(L,0x2026,t);else if(n==4&&e[0]=='e'&&e[1]=='u')l_code(L,0x20AC,t);else{l_code(L,'&',t);for(u32 i=0;i<n;i++)l_code(L,(u8)e[i],t);l_code(L,';',t);}
}
/* Value of an attribute inside the raw tag [p,end): decodes &amp; and escapes bytes the URL grammar rejects. */
static u32 h_attr(const u8 *p,const u8 *end,const char *name,char *out,u32 cap){
 while(p<end&&!h_space(*p))p++;
 while(p<end){
  while(p<end&&(h_space(*p)||*p=='/'))p++;const u8 *a=p;while(p<end&&*p!='='&&!h_space(*p))p++;const u8 *ae=p;while(p<end&&h_space(*p))p++;
  const u8 *v=p,*ve=p;
  if(p<end&&*p=='='){p++;while(p<end&&h_space(*p))p++;u8 q=p<end&&(*p=='"'||*p=='\'')?*p++:0;v=p;while(p<end&&(q?*p!=q:!h_space(*p)))p++;ve=p;if(q&&p<end)p++;}
  u32 k=0;while(name[k]&&a+k<ae&&h_lower(a[k])==(u8)name[k])k++;
  if(!name[k]&&a+k==ae){u32 n=0;for(const u8 *s=v;s<ve;s++){u8 c=*s;if(c=='&'&&ve-s>=5&&s[1]=='a'&&s[2]=='m'&&s[3]=='p'&&s[4]==';')s+=4;
    if(c>=0x80||c==' '){if(n+4>cap)return 0;static const char hex[]="0123456789ABCDEF";out[n++]='%';out[n++]=hex[c>>4];out[n++]=hex[c&15];continue;}
    if(n+2>cap)return 0;out[n++]=(char)c;}out[n]=0;return n?n:1;}
 }
 return 0;
}
static u32 h_int(const char *s){u32 v=0,k=0;while(s[k]>='0'&&s[k]<='9'&&k<6)v=v*10+(u32)(s[k++]-'0');return s[k]=='%'?0:v;}
static int h_has(const char *s,const char *needle){for(u32 i=0;s[i];i++){u32 k=0;while(needle[k]&&h_lower((u8)s[i+k])==(u8)needle[k])k++;if(!needle[k])return 1;}return 0;}
static int h_in(const char *name,const char *list){for(u32 i=0;list[i];){u32 k=0;while(list[i+k]&&list[i+k]!=' '&&name[k]==list[i+k])k++;if(!name[k]&&(!list[i+k]||list[i+k]==' '))return 1;while(list[i]&&list[i]!=' ')i++;if(list[i])i++;}return 0;}
/* Case-insensitive: does s begin with the suffix text p? */
static int beq2(const char *s,const char *p){while(*p)if(blower((u8)*s++)!=(u8)*p++)return 0;return 1;}
static u32 pic_find(const char *url){
 /* CDNs that publish photo.jpg.webp also keep photo.jpg, which does have a decoder here. */
 char clean[192];bstr(clean,url,192);u32 e=0;while(clean[e]&&clean[e]!='?'&&clean[e]!='#')e++;
 if(e>9&&beq2(clean+e-5,".webp")&&(beq2(clean+e-9,".jpg")||beq2(clean+e-9,".png"))){u32 k=e;while(clean[k]){clean[k-5]=clean[k];k++;}clean[k-5]=0;e-=5;}
 else if(e>10&&beq2(clean+e-5,".webp")&&beq2(clean+e-10,".jpeg")){u32 k=e;while(clean[k]){clean[k-5]=clean[k];k++;}clean[k-5]=0;e-=5;}
 for(u32 i=0;i<D->pics;i++)if(beq(PICS[i].url,clean))return i;if(D->pics>=MAX_IMAGES)return ~0u;
 struct Picture *p=&PICS[D->pics];bstr(p->url,clean,192);p->state=P_PENDING;p->w=p->h=p->tries=0;p->px=0;p->frames=1;p->cur=0;p->next=0;
 /* Formats without a decoder are not worth a connection. */
 {char x[8];u32 k=0;for(u32 i=e>5?e-5:0;i<e&&k<7;i++)x[k++]=clean[i];x[k]=0;if(h_has(x,".svg")||h_has(x,".webp")||h_has(x,".avif")||h_has(x,".ico"))p->state=P_FAILED;}
 return D->pics++;
}
/* Alternative text: h_attr left its non-ASCII bytes as %XX; they are UTF-8. */
static u32 h_hex(u8 c){return c>='0'&&c<='9'?c-'0':(u32)(c|32)-'a'+10;}
static void l_alt(struct Layout *L,const char *alt,struct Tab *t){
 l_flush(L);for(u32 i=0;alt[i];i++){u8 c=(u8)alt[i];
  if(c=='%'&&alt[i+1]&&alt[i+2]){u32 v=h_hex((u8)alt[i+1])*16+h_hex((u8)alt[i+2]);i+=2;if(v==0x20){l_char(L,' ');continue;}
   u32 extra=v>=0xF0?3:v>=0xE0?2:v>=0xC0?1:0;v&=extra==3?7:extra==2?15:31;for(;extra&&alt[i+1]=='%'&&alt[i+2]&&alt[i+3];extra--,i+=3)v=(v<<6)|((h_hex((u8)alt[i+2])*16+h_hex((u8)alt[i+3]))&63);l_code(L,v,t);continue;}
  l_code(L,c,t);}
 l_flush(L);L->space=1;}
static void l_image(struct Layout *L,const u8 *a,const u8 *e,const char *base,struct Tab *t){
 char src[192],resolved[192],num[12],alt[64];u32 aw=0,ah=0;alt[0]=0;
 if(h_attr(a,e,"width",num,12))aw=h_int(num);if(h_attr(a,e,"height",num,12))ah=h_int(num);
 if((aw&&aw<=2)||(ah&&ah<=2))return;h_attr(a,e,"alt",alt,64);
 u32 ok=h_attr(a,e,"data-src",src,192)||h_attr(a,e,"data-lazy-src",src,192);
 if(!ok){ok=h_attr(a,e,"src",src,192)&&!bprefix(src,"data:");}
 if(!ok&&h_attr(a,e,"srcset",src,192)){u32 k=0;while(src[k]&&!h_space((u8)src[k]))k++;src[k]=0;ok=k&&!bprefix(src,"data:");}
 if(!ok||!burl(base,src,resolved)){if(alt[0])l_alt(L,alt,t);return;}
 u32 id=pic_find(resolved);if(id==~0u)return;struct Picture *p=&PICS[id];
 if(p->state==P_FAILED){if(alt[0])l_alt(L,alt,t);return;}
 u32 w=aw,h=ah;
 if(p->state==P_READY){if(!w&&!h){w=p->w;h=p->h;}else if(!h)h=p->h*w/p->w;else if(!w)w=p->w*h/p->h;}
 else if(!w||!h)return;
 if(!w||!h)return;
 l_flush(L);l_marker(L);s32 room=L->x1-L->x0-(s32)L->indent;if(room<16)room=16;if((s32)w>room){h=h*(u32)room/w;w=(u32)room;if(!h)h=1;}
 if(L->penx+(s32)w>L->x1&&L->nit>L->line_first)l_line_end(L);
 if(L->space&&L->nit>L->line_first){L->penx+=8;L->space=0;}
 struct Item *it=l_item(L,I_IMAGE,w,h);if(!it)return;it->img=(u16)id;L->penx+=(s32)w+2;
}
/* h_attr leaves spaces and non-ASCII as %XX: back to code page 437 for showing and editing. */
static void h_shown(const char *s,char *out,u32 cap){
 u32 n=0;for(u32 i=0;s[i]&&n+1<cap;i++){u32 c=(u8)s[i];
  if(c=='%'&&s[i+1]&&s[i+2]){c=h_hex((u8)s[i+1])*16+h_hex((u8)s[i+2]);i+=2;
   u32 extra=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0;c&=extra==3?7:extra==2?15:extra?31:255;for(;extra&&s[i+1]=='%'&&s[i+2]&&s[i+3];extra--,i+=3)c=(c<<6)|((h_hex((u8)s[i+2])*16+h_hex((u8)s[i+3]))&63);c=h_cp437(c);if(!c)continue;}
  out[n++]=(char)c;}
 out[n]=0;
}
/* A field keeps what was typed across the relayouts that finished pictures cause. */
static struct Field *l_field(struct Layout *L,u32 kind,const char *name,const char *value){
 if(D->fields>=MAX_FIELDS)return 0;u32 id=D->fields++;struct Field *f=&FIELDS[id];
 if(!(id<D->known&&f->keep)){bzero(f,sizeof(*f));bstr(f->name,name,48);if(kind==F_HIDDEN)bstr(f->value,value,192);else h_shown(value,f->value,192);}
 f->form=(u16)(L->form-1);f->kind=(u8)kind;return f;
}
static void l_box(struct Layout *L,u32 id,u32 w,u32 h){
 l_flush(L);l_marker(L);s32 room=L->x1-L->x0-(s32)L->indent;if(room<32)room=32;if((s32)w>room)w=(u32)room;
 if(L->penx+(s32)w>L->x1&&L->nit>L->line_first)l_line_end(L);
 if(L->nit>L->line_first){L->penx+=8;}L->space=0;
 struct Item *it=l_item(L,I_INPUT,w,h);if(!it)return;it->img=(u16)id;it->link=0;L->penx+=(s32)w+4;
}
static void l_input(struct Layout *L,const u8 *a,const u8 *e){
 if(!L->form)return;char ty[12],name[48],value[192];name[0]=value[0]=0;if(!h_attr(a,e,"type",ty,12))bstr(ty,"text",12);
 h_attr(a,e,"name",name,48);h_attr(a,e,"value",value,192);
 if(beq(ty,"hidden")){if(name[0])l_field(L,F_HIDDEN,name,value);return;}
 u32 id=D->fields;
 if(beq(ty,"submit")){struct Field *f=l_field(L,F_SUBMIT,"",value[0]?value:"Enviar");if(f)l_box(L,id,blen(f->value,192)*8+16,24);return;}
 if(!name[0]||!(beq(ty,"text")||beq(ty,"search")||beq(ty,"email")||beq(ty,"url")||beq(ty,"tel")||beq(ty,"number")))return;
 char size[8];u32 cols=h_attr(a,e,"size",size,8)?h_int(size):0;if(cols<20)cols=36;if(l_field(L,F_TEXT,name,value))l_box(L,id,cols*8+10,24);
}
static void l_cell_end(struct Layout *L){struct TableCtx *c=&L->t[L->tdepth-1];l_flush(L);l_line_end(L);if(L->peny>c->maxy)c->maxy=L->peny;}
/* Column widths follow how much text each cell of the row holds. */
static void l_cell(struct Layout *L){
 struct TableCtx *c=&L->t[L->tdepth-1];if(c->cell)l_cell_end(L);u32 cols=c->cols?c->cols:1,i=c->cell<cols?c->cell:cols-1;
 s32 total=c->sx1-c->sx0;u32 sum=0,before=0;for(u32 k=0;k<cols&&k<16;k++){sum+=c->weight[k];if(k<i)before+=c->weight[k];}if(!sum)sum=1;
 u32 own=i<16?c->weight[i]:1;s32 start=(s32)((u64)before*(u32)total/sum),w=(s32)((u64)own*(u32)total/sum);
 L->x0=c->sx0+start+(cols>1?4:0);L->x1=c->sx0+start+w-(cols>1?4:0);if(L->x1<L->x0+8)L->x1=L->x0+8;L->peny=c->top;L->penx=L->x0;L->indent=0;L->gap=0;L->space=0;c->cell++;
}
static void l_row_end(struct Layout *L){struct TableCtx *c=&L->t[L->tdepth-1];if(!c->cell){l_flush(L);l_line_end(L);if(L->peny>c->maxy)c->maxy=L->peny;}else l_cell_end(L);L->peny=c->maxy;c->top=c->maxy;c->cell=0;L->x0=c->sx0;L->x1=c->sx1;L->penx=L->x0;}
/* Cells of the row starting at p, at this nesting level only, with the text each one holds. */
static u32 h_cols(const u8 *p,const u8 *end,u16 *weight){
 u32 n=0,depth=0,guard=0,chars=0;for(u32 i=0;i<16;i++)weight[i]=0;
 #define H_CELL_DONE() do{if(n&&n<=16){u32 v=chars>60?60:chars;weight[n-1]=(u16)(v+3);}chars=0;}while(0)
 while(p<end&&guard++<60000){
  if(*p!='<'){if(!h_space(*p))chars++;p++;continue;}
  p++;u32 close=p<end&&*p=='/';if(close)p++;char m[6];u32 k=0;while(p<end&&k<5&&!h_space(*p)&&*p!='>'&&*p!='/')m[k++]=(char)h_lower(*p++);m[k]=0;
  u8 quote=0;while(p<end){if(quote){if(*p==quote)quote=0;}else if(*p=='"'||*p=='\'')quote=*p;else if(*p=='>')break;p++;}
  if(beq(m,"table")){if(close){if(!depth)break;depth--;}else depth++;continue;}if(depth)continue;
  if(beq(m,"tr")){if(close||n)break;continue;}
  if(!close&&(beq(m,"td")||beq(m,"th"))){H_CELL_DONE();n++;chars=0;}
 }
 H_CELL_DONE();return n;
}
static void l_tag(struct Layout *L,const u8 *h,struct Tab *t,const char *base){
 u32 at=L->at;const u8 *s=h+at;const u8 *end=h+L->n;u32 close=0;if(s<end&&*s=='/'){close=1;s++;}
 if(s+3<=end&&s[0]=='!'&&s[1]=='-'&&s[2]=='-'){const u8 *q=s+3;while(q+2<end&&!(q[0]=='-'&&q[1]=='-'&&q[2]=='>'))q++;L->at=(u32)(q+3-h);if(L->at>L->n)L->at=L->n;return;}
 char name[12];u32 k=0;while(s+k<end&&k<11&&!h_space(s[k])&&s[k]!='>'&&s[k]!='/'){name[k]=(char)h_lower(s[k]);k++;}name[k]=0;
 const u8 *q=s+k;u8 quote=0;while(q<end){if(quote){if(*q==quote)quote=0;}else if(*q=='"'||*q=='\'')quote=*q;else if(*q=='>')break;q++;}
 const u8 *tag_end=q;L->at=q<end?(u32)(q+1-h):L->n;
 if(L->skip){if(beq(name,L->skip_name)){if(close){if(!--L->skip_depth)L->skip=0;}else if(!(tag_end>s&&tag_end[-1]=='/'))L->skip_depth++;}return;}
 if(!name[0]||name[0]=='!'||name[0]=='?')return;
 if(!close&&h_in(name,"script style")){const char *n=name;u32 nl=blen(n,12);const u8 *p=h+L->at;while(p+nl+2<end){if(p[0]=='<'&&p[1]=='/'){u32 m=0;while(m<nl&&h_lower(p[2+m])==(u8)n[m])m++;if(m==nl)break;}p++;}L->at=(u32)(p-h);return;}
 if(h_in(name,"title")){L->in_title=!close;if(!close){L->tl=0;t->title[0]=0;}return;}
 if(beq(name,"form")){l_flush(L);l_block(L,0);if(close){L->form=0;return;}L->form=0;char v[192],res[192];if(D->forms>=MAX_FORMS||(h_attr(s,tag_end,"method",v,12)&&!beq(v,"get")))return;
  if(!h_attr(s,tag_end,"action",v,192)||v[0]=='#'||!burl(base,v,res)){bstr(res,base,192);}u32 cut=0;while(res[cut]&&res[cut]!='?'&&res[cut]!='#')cut++;res[cut]=0;bstr(FORMS[D->forms],res,192);L->form=(u16)++D->forms;return;}
 if(!close&&beq(name,"textarea")){char nm[48];nm[0]=0;h_attr(s,tag_end,"name",nm,48);u32 id=D->fields;if(L->form&&nm[0]&&l_field(L,F_TEXT,nm,""))l_box(L,id,298,24);bstr(L->skip_name,name,12);L->skip=1;L->skip_depth=1;return;}
 u32 hide=0;if(!close&&h_in(name,"svg template iframe object embed select canvas video audio math map datalist"))hide=1;
 if(!close&&!hide){char st[96];if(h_attr(s,tag_end,"hidden",st,4))hide=1;else if(h_attr(s,tag_end,"style",st,96)&&(h_has(st,"display:none")||h_has(st,"display: none")||h_has(st,"visibility:hidden")))hide=1;}
 if(hide&&!h_in(name,"img br hr input meta link")){bstr(L->skip_name,name,12);L->skip=1;L->skip_depth=1;return;}
 if(hide)return;
 if(!(++L->tags&255))pump_maybe();
 if(beq(name,"input")){if(!close)l_input(L,s,tag_end);return;}
 if(!close&&L->form&&beq(name,"button")){char ty[12];if(h_attr(s,tag_end,"type",ty,12)&&!beq(ty,"submit"))return;char lab[32];u32 k=0;const u8 *b=h+L->at;while(b<end&&*b!='<'&&k<31){if(!h_space(*b)||k)lab[k++]=(char)*b;b++;}lab[k]=0;while(k&&lab[k-1]==' ')lab[--k]=0;u32 id=D->fields;struct Field *f=l_field(L,F_SUBMIT,"",k?lab:"Enviar");if(f)l_box(L,id,blen(f->value,192)*8+16,24);bstr(L->skip_name,name,12);L->skip=1;L->skip_depth=1;return;}
 if(beq(name,"br")){l_flush(L);if(L->nit==L->line_first){L->peny+=18;L->gap=0;}l_line_end(L);L->space=0;return;}
 if(beq(name,"img")){l_image(L,s,tag_end,base,t);return;}
 if(beq(name,"hr")){l_block(L,8);struct Item *r=l_item(L,I_RULE,(u32)(L->x1-L->x0),2);if(r){l_line_end(L);L->peny+=6;}return;}
 if(beq(name,"a")){l_flush(L);if(close){L->link=0;return;}char href[192],res[192];L->link=0;if(D->links<MAX_LINKS&&h_attr(s,tag_end,"href",href,192)&&burl(base,href,res)){bstr(LINKS[D->links],res,192);L->link=(u16)++D->links;}return;}
 if(h_in(name,"b strong")){l_flush(L);L->bold+=close?(L->bold?-1:0):1;return;}
 if(h_in(name,"u ins")){l_flush(L);L->uline=(u8)!close;return;}
 if(h_in(name,"code kbd samp tt")){l_flush(L);return;}
 if(name[0]=='h'&&name[1]>='1'&&name[1]<='6'&&!name[2]){u32 lvl=(u32)(name[1]-'0');l_flush(L);l_block(L,lvl<3?16:12);if(close){L->scale=1;L->bold=0;L->head=0;}else{L->scale=lvl<3?2:1;L->bold=lvl!=2;L->head=1;}return;}
 if(beq(name,"pre")){l_flush(L);l_block(L,8);L->pre=!close;return;}
 if(beq(name,"center")){l_block(L,0);L->center=!close;return;}
 if(h_in(name,"ul ol dl blockquote")){l_block(L,6);if(close){if(L->indent>=24)L->indent-=24;}else{L->indent+=24;L->list_no=beq(name,"ol")?1:0;}L->penx=L->x0+(s32)L->indent;return;}
 if(beq(name,"li")){l_flush(L);l_block(L,2);L->marker_len=0;if(close)return;if(L->list_no){u32 v=L->list_no++,m=0;char r[6];do{r[m++]=(char)('0'+v%10);v/=10;}while(v&&m<5);u32 o=0;while(m)L->marker[o++]=(u8)r[--m];L->marker[o++]='.';L->marker[o++]=' ';L->marker_len=o;}else{L->marker[0]=7;L->marker[1]=' ';L->marker_len=2;}return;}
 if(beq(name,"table")){l_block(L,6);if(close){if(L->tdepth){struct TableCtx *c=&L->t[L->tdepth-1];if(c->cell)l_cell_end(L);l_flush(L);l_line_end(L);if(L->peny>c->maxy)c->maxy=L->peny;L->peny=c->maxy;L->x0=c->x0;L->x1=c->x1;L->tdepth--;L->penx=L->x0;}}else if(L->tdepth<6){struct TableCtx *c=&L->t[L->tdepth++];c->x0=L->x0;c->x1=L->x1;c->sx0=L->x0+(s32)L->indent;c->sx1=L->x1;c->top=L->peny;c->maxy=L->peny;c->cols=1;c->cell=0;L->x0=c->sx0;L->penx=L->x0;}return;}
 if(L->tdepth&&beq(name,"tr")){l_flush(L);if(close||L->t[L->tdepth-1].cell)l_row_end(L);if(!close){L->t[L->tdepth-1].cols=h_cols(h+L->at,end,L->t[L->tdepth-1].weight);L->t[L->tdepth-1].cell=0;}return;}
 if(L->tdepth&&h_in(name,"td th")){l_flush(L);if(close)return;l_cell(L);if(beq(name,"th"))L->bold=1;return;}
 if(h_in(name,"p div section article header footer nav main aside figure figcaption form dd dt address details summary tbody thead tfoot caption")){l_block(L,beq(name,"p")?10:0);return;}
 if(h_in(name,"button option label span font em i small sub sup strike del abbr cite")){return;}
}
/* The layout with CSS in JS.BIN when it is there (js/maqueta.h); the one below stays as the way back. */
#define MQJ ((struct MqJob *)JS_UVA(MQ_CSS_OFF))
#define MQCSS ((u8 *)JS_UVA(MQ_CSS_OFF+4096))
/* Why the engine did not lay out the last page (0: it did), for the status line: 7 not ready, 8 not there,
 * 9 it gave up without saying, else the engine's own error. A layout asked for while one is running (the
 * engine yields to NAV, and a picture that finishes asks again) waits: the running one is kept. */
#define MQ_BUSY D->mq_busy
#define MQ_ERR D->mq_err
#define MQ_PEND D->mq_pend
static int mq(const u8 *h,u32 n,const char *base,struct Tab *t){
 const volatile struct JsInfo *j=(const void *)JS_UVA(JS_INFO_OFF);
 if(MQ_BUSY){MQ_PEND=1;return 1;}
 if(j->ready!=JS_READY||tsc()<j->tsc0){MQ_ERR=7;return 0;}
 if(*(const volatile u64 *)JS_UVA(JS_CODE_OFF+MQ_SIGN_OFF)!=MQ_SIGN){MQ_ERR=8;return 0;}
 struct MqJob *q=MQJ;q->magic=MQ_MAGIC;q->size=sizeof(*q);q->html=h;q->n=n;q->width=D->width;q->base=base;q->title=t->title;
 q->items=(void *)ITEMS;q->max_items=MAX_ITEMS;q->text=TEXT;q->max_text=MAX_TEXT;q->links=LINKS;q->max_links=MAX_LINKS;q->pics=(void *)PICS;q->max_pics=MAX_IMAGES;
 q->fields=(void *)FIELDS;q->max_fields=MAX_FIELDS;q->forms=FORMS;q->max_forms=MAX_FORMS;q->css=MQCSS;q->yield=pump_maybe;q->npics=D->pics;q->known=D->known;
 q->error=0;MQ_BUSY=1;MQ_PEND=0;u32 ok=((MqLayout)JS_UVA(JS_CODE_OFF+MQ_ENTRY_OFF))(q);MQ_BUSY=0;
 if(!ok){MQ_ERR=q->error?q->error:9;return 0;}
 MQ_ERR=0;D->need_draw=1;
 D->items=q->nitems;D->doc_h=q->doc_h;D->links=q->nlinks;D->pics=q->npics;D->fields=q->nfields;D->forms=q->nforms;D->known=D->fields;return 1;
}
/* Rebuilds the whole layout: pictures that finished decoding change their boxes. */
static void layout(const u8 *h,u32 n,const char *base,struct Tab *t){
 if(mq(h,n,base,t))return;
 struct Layout *L=&A->layout;bzero(L,sizeof(*L));L->n=n;L->scale=1;D->links=0;D->fields=0;D->forms=0;
 s32 w=(s32)D->width;s32 margin=w>800?(w-(w>1000?960:w-48))/2:12;L->x0=margin;L->x1=w-margin-16;L->penx=L->x0;L->peny=12;
 while(L->at<n){u8 c=h[L->at++];
  if(c=='<'&&L->at<n&&((h_lower(h[L->at])>='a'&&h_lower(h[L->at])<='z')||h[L->at]=='/'||h[L->at]=='!'||h[L->at]=='?')){l_tag(L,h,t,base);continue;}
  if(L->skip)continue;
  if(c=='&'){char e[10];u32 m=0,save=L->at;while(L->at<n&&m<9&&h[L->at]!=';'&&!h_space(h[L->at])&&h[L->at]!='<'&&h[L->at]!='&')e[m++]=(char)h[L->at++];e[m]=0;if(L->at<n&&h[L->at]==';'&&m){L->at++;l_entity(L,e,m,t);}else{L->at=save;l_code(L,'&',t);}continue;}
  if(c<0x80){if(L->in_title){if(h_space(c)){if(L->tl&&t->title[L->tl-1]!=' ')l_code(L,' ',t);}else l_code(L,c,t);}else l_char(L,c);continue;}
  u32 extra=c>=0xF0?3:c>=0xE0?2:c>=0xC0?1:0,v=c&(extra==3?7:extra==2?15:31),ok=extra&&L->at+extra<=n;if(ok)for(u32 i=0;i<extra;i++)if((h[L->at+i]&0xC0)!=0x80){ok=0;break;}
  if(ok){for(u32 i=0;i<extra;i++)v=(v<<6)|(h[L->at++]&63);l_code(L,v,t);}else l_code(L,c,t);
 }
 l_flush(L);l_line_end(L);while(L->tdepth){if(L->t[L->tdepth-1].maxy>L->peny)L->peny=L->t[L->tdepth-1].maxy;L->tdepth--;}
 D->items=L->nit;D->doc_h=(u32)L->peny+24;D->known=D->fields;
}
