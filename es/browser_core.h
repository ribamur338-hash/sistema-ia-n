/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
#define DOC_ROWS 96
#define DOC_COLS 96
struct BrowserDocument {char line[DOC_ROWS][DOC_COLS],href[24][192],title[24];uint32_t row_link[DOC_ROWS];uint8_t style[DOC_ROWS];uint32_t row,col,links,blocked,truncated;};
static uint32_t blen(const char *s,uint32_t cap){uint32_t n=0;while(n<cap&&s[n])n++;return n;}
static void bzero(void *p,uint32_t n){volatile uint8_t *d=p;while(n--)*d++=0;}
static void bcopy(void *p,const void *q,uint32_t n){volatile uint8_t *d=p;const uint8_t *s=q;while(n--)*d++=*s++;}
static void bstr(char *d,const char *s,uint32_t cap){uint32_t i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static uint8_t blower(uint8_t c){return c>='A'&&c<='Z'?c+32:c;}
static int beq(const char *a,const char *b){while(*a&&blower((uint8_t)*a)==blower((uint8_t)*b)){a++;b++;}return !*a&&!*b;}
static int bprefix(const char *s,const char *p){while(*p)if(blower((uint8_t)*s++)!=blower((uint8_t)*p++))return 0;return 1;}
static int bappend(char *d,const char *s,uint32_t cap){uint32_t n=blen(d,cap),k=blen(s,cap);if(n+k>=cap)return 0;bcopy(d+n,s,k+1);return 1;}
static int burl(const char *base,const char *input,char *out){
 if(bprefix(input,"http://")||bprefix(input,"https://")){if(blen(input,192)>=192)return 0;bstr(out,input,192);return 1;}
 for(uint32_t i=0;input[i];i++)if(input[i]==':'||input[i]=='\\'||(uint8_t)input[i]<=32)return 0;
 if(!(bprefix(base,"http://")||bprefix(base,"https://")))return 0;uint32_t begin=bprefix(base,"https://")?8:7,end=begin;while(base[end]&&base[end]!='/'&&base[end]!='?'&&base[end]!='#')end++;
 if(input[0]=='/'&&input[1]=='/'){bstr(out,bprefix(base,"https://")?"https:":"http:",192);return bappend(out,input,192);}
 if(input[0]=='/'){if(end>=192)return 0;bcopy(out,base,end);out[end]=0;return bappend(out,input,192);}
 uint32_t stop=end;while(base[stop]&&base[stop]!='?'&&base[stop]!='#')stop++;uint32_t slash=stop;while(slash>end&&base[slash-1]!='/')slash--;if(slash==end){bcopy(out,base,end);out[end]=0;if(!bappend(out,"/",192))return 0;}else{bcopy(out,base,slash);out[slash]=0;}return bappend(out,input,192);
}
/* Code page 437 letter typed by the user to its Latin-1 code, for UTF-8 in search queries. */
static uint32_t blatin(uint8_t c){static const uint8_t m[]={0xA0,0xE1,0x82,0xE9,0xA1,0xED,0xA2,0xF3,0xA3,0xFA,0xA4,0xF1,0xA5,0xD1,0x81,0xFC,0x9A,0xDC,0x90,0xC9,0xA8,0xBF,0xAD,0xA1,0x87,0xE7,0x80,0xC7,0xA7,0xBA,0xA6,0xAA,0xFA,0xB7};for(uint32_t i=0;i<sizeof(m);i+=2)if(m[i]==c)return m[i+1];return 0;}
static int baddress(const char *input,char *out){
 if(bprefix(input,"http://")||bprefix(input,"https://")){if(blen(input,192)>=192)return 0;bstr(out,input,192);return 1;}
 uint32_t dot=0,space=0;for(uint32_t i=0;input[i];i++){if(input[i]=='.')dot=1;if(input[i]==' ')space=1;if(input[i]==':'&&!dot)return 0;}
 if(dot&&!space){bstr(out,"https://",192);return bappend(out,input,192);}bstr(out,"https://duckduckgo.com/html/?q=",192);uint32_t n=blen(out,192);
 static const char hex[]="0123456789ABCDEF";for(uint32_t i=0;input[i];i++){uint8_t c=(uint8_t)input[i];if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'){if(n+1>=192)return 0;out[n++]=(char)c;}else{uint32_t u=blatin(c);if(u){if(n+3>=192)return 0;out[n++]='%';out[n++]='C';out[n++]=u>=0xC0?'3':'2';c=(uint8_t)(u>=0xC0?u-0x40:u);}if(n+3>=192)return 0;out[n++]='%';out[n++]=hex[c>>4];out[n++]=hex[c&15];}}out[n]=0;return n>29;
}
static void bnewline(struct BrowserDocument *d){if(!d->col)return;if(d->row+1<DOC_ROWS){d->row++;d->col=0;}else d->truncated=1;}
static void bchar(struct BrowserDocument *d,uint8_t c,uint32_t link,uint8_t style){if(c<=32)c=' ';if(c==' '&&(!d->col||d->line[d->row][d->col-1]==' '))return;if(d->col>=DOC_COLS-1)bnewline(d);if(d->truncated)return;d->line[d->row][d->col++]=(char)c;d->row_link[d->row]=link;d->style[d->row]=link?1:style;}
static int battr(const char *tag,const char *name,char *value,uint32_t cap){
 uint32_t i=0;while(tag[i]&&tag[i]!=' ')i++;
 while(tag[i]){while(tag[i]==' '||tag[i]=='\t'||tag[i]=='/'||tag[i]=='\r'||tag[i]=='\n')i++;uint32_t start=i;while(tag[i]&&tag[i]!='='&&tag[i]!=' '&&tag[i]!='\t')i++;uint32_t end=i;while(tag[i]==' '||tag[i]=='\t')i++;if(tag[i]!='='){if(tag[i])i++;continue;}i++;while(tag[i]==' '||tag[i]=='\t')i++;char quote=tag[i]=='\''||tag[i]=='"'?tag[i++]:0;uint32_t first=i;while(tag[i]&&(quote?tag[i]!=quote:tag[i]!=' '&&tag[i]!='\t'))i++;uint32_t last=i;if(quote&&tag[i])i++;
  uint32_t k=0;while(name[k]&&start+k<end&&blower((uint8_t)tag[start+k])==(uint8_t)name[k])k++;if(!name[k]&&start+k==end){if(last-first>=cap)return 0;bcopy(value,tag+first,last-first);value[last-first]=0;return 1;}
 }return 0;
}
static void bparse(struct BrowserDocument *d,const char *body,uint32_t length,const char *url){
 bzero(d,sizeof(*d));uint32_t at=0,link=0,skip=0,title=0;uint8_t style=0;
 while(at<length){uint8_t c=(uint8_t)body[at++];
  if(c=='<'){char tag[256],name[24];uint32_t n=0;char quote=0;while(at<length){char x=body[at++];if(x=='>'&&!quote)break;if((x=='\''||x=='"')&&(!quote||quote==x))quote=quote?0:x;if(n+1<sizeof(tag))tag[n++]=x;}tag[n]=0;uint32_t closing=tag[0]=='/',i=closing;for(n=0;tag[i]&&tag[i]!=' '&&tag[i]!='/'&&n+1<sizeof(name);i++)name[n++]=(char)blower((uint8_t)tag[i]);name[n]=0;
   if(skip){if(closing&&((skip==1&&beq(name,"script"))||(skip==2&&beq(name,"style"))||(skip==3&&beq(name,"iframe"))||(skip==4&&beq(name,"object"))))skip=0;continue;}
   if(beq(name,"script")||beq(name,"style")||beq(name,"iframe")||beq(name,"object")){if(!closing){skip=beq(name,"script")?1:beq(name,"style")?2:beq(name,"iframe")?3:4;d->blocked++;}continue;}
   if(beq(name,"img")||beq(name,"link")||beq(name,"video")||beq(name,"audio")||beq(name,"source")){if(!closing)d->blocked++;continue;}
   if(beq(name,"title")){title=!closing;continue;}if(beq(name,"head")||beq(name,"html")||beq(name,"body")||bprefix(name,"!--"))continue;
   if(beq(name,"a")){if(closing){link=0;bnewline(d);}else{char href[192],resolved[192];if(d->links<24&&battr(tag,"href",href,sizeof(href))&&burl(url,href,resolved)){bnewline(d);bstr(d->href[d->links],resolved,192);link=++d->links;}}continue;}
   if(beq(name,"h1")||beq(name,"h2")||beq(name,"h3")){bnewline(d);style=closing?0:2;continue;}
   if(beq(name,"p")||beq(name,"div")||beq(name,"br")||beq(name,"li")||beq(name,"tr")||beq(name,"section")){bnewline(d);continue;}continue;
  }
  if(skip)continue;if(title){uint32_t n=blen(d->title,24);if(n<23&&c>=32)d->title[n]=(char)c;continue;}
  if(c=='&'){char entity[12];uint32_t n=0,save=at;while(at<length&&n<11&&body[at]!=';'&&body[at]!='<'&&body[at]!=' ')entity[n++]=body[at++];entity[n]=0;if(at<length&&body[at]==';'){at++;c=beq(entity,"amp")?'&':beq(entity,"lt")?'<':beq(entity,"gt")?'>':beq(entity,"quot")?'"':beq(entity,"apos")?'\'':beq(entity,"nbsp")?' ':'?';if(entity[0]=='#'){uint32_t v=0,k=1,base=10;if(entity[k]=='x'||entity[k]=='X'){k++;base=16;}for(;entity[k];k++){uint32_t x=(uint8_t)entity[k];x=x>='0'&&x<='9'?x-'0':blower((uint8_t)x)>='a'&&blower((uint8_t)x)<='f'?blower((uint8_t)x)-'a'+10:99;if(x>=base){v=0;break;}v=v*base+x;if(v>126){v=0;break;}}c=v>=32?(uint8_t)v:'?';}}else at=save;}
  bchar(d,c,link,style);
 }
}
