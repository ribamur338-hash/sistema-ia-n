/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Incremental octet parser: strict CRLF, bounded headers/body and chunk decoder. */
#include "http47_internal.h"
#include "http47_filter.h"
static u8 lower(u8 x){return x>='A'&&x<='Z'?x+32:x;}
static int eq(const volatile u8 *p,u32 n,const char *s){u32 i=0;while(s[i]){if(i>=n||lower(p[i])!=lower(s[i]))return 0;i++;}return i==n;}
static int token(u8 x){if((x>='a'&&x<='z')||(x>='A'&&x<='Z')||(x>='0'&&x<='9'))return 1;const char *p="!#$%&'*+-.^_`|~";while(*p)if(x==*p++)return 1;return 0;}
static u32 endline(const volatile u8 *p,u32 from,u32 len){for(u32 i=from;i+1<len;i++)if(p[i]=='\r'&&p[i+1]=='\n')return i;return 0xffffffffu;}
static int field(const volatile u8 *p,u32 len,u32 *colon,u32 *value,u32 *end){
 u32 k=0;while(k<len&&p[k]!=':'){if(!token(p[k]))return 0;k++;}if(!k||k==len)return 0;*colon=k;
 u32 a=k+1,b=len;for(u32 i=a;i<b;i++)if((p[i]<32&&p[i]!='\t')||p[i]==127)return 0;
 while(a<b&&(p[a]==' '||p[a]=='\t'))a++;while(b>a&&(p[b-1]==' '||p[b-1]=='\t'))b--;*value=a;*end=b;return 1;
}
static int headers(void){
 volatile struct Http47 *c=http47();const volatile u8 *h=c->headers;u32 len=c->n.header_length,first=endline(h,0,len);
 if(first<13||first==0xffffffffu||!(equal44(h,(const u8 *)"HTTP/1.1",8)||equal44(h,(const u8 *)"HTTP/1.0",8))||h[8]!=' '||h[9]<'1'||h[9]>'5'||h[10]<'0'||h[10]>'9'||h[11]<'0'||h[11]>'9'||h[12]!=' '){http47_error(H47_STATUS);return 0;}
 for(u32 i=13;i<first;i++)if(h[i]<32||h[i]==127){http47_error(H47_STATUS);return 0;}
 u32 status=(h[9]-'0')*100+(h[10]-'0')*10+h[11]-'0',cl=0,te=0,content=0,off=first+2;c->field_count=0;
 while(off+2<len){u32 end=endline(h,off,len),colon,value,stop;if(end==0xffffffffu||end==off||++c->field_count>64||!field(h+off,end-off,&colon,&value,&stop)){http47_error(H47_HEADER_ERROR);return 0;}
  const volatile u8 *p=h+off;
  if(eq(p,colon,"Content-Length")){
   if(cl++||value==stop){http47_error(H47_FRAMING);return 0;}content=0;
   for(u32 i=value;i<stop;i++){u8 ch=p[i];if(ch<'0'||ch>'9'||content>(0xffffffffu-(ch-'0'))/10){http47_error(H47_FRAMING);return 0;}content=content*10+ch-'0';}
  }else if(eq(p,colon,"Transfer-Encoding")){
   if(te++||!eq(p+value,stop-value,"chunked")||h[7]=='0'){http47_error(H47_ENCODING);return 0;}
  }else if(eq(p,colon,"Content-Encoding")&&!eq(p+value,stop-value,"identity")){http47_error(H47_ENCODING);return 0;}
  off=end+2;
 }
 if(off+2!=len||h[off]!='\r'||h[off+1]!='\n'){http47_error(H47_HEADER_ERROR);return 0;}
 if(cl&&te){http47_error(H47_FRAMING);return 0;}c->n.status=status;
 if(status<200){
  if(status==101){http47_error(H47_STATUS);return 0;}if(cl||te){http47_error(H47_FRAMING);return 0;}
  if(++c->interim_count>4){http47_error(H47_LIMIT);return 0;}c->n.flags|=H47_INTERIM;c->n.header_length=0;return 1;
 }
 c->stop_send=1;c->n.content_length=cl?content:0xffffffffu;c->seen=c->f_state=c->f_skip=c->f_space=0;
 if(cl)c->n.flags|=H47_HAS_LENGTH;if(te)c->n.flags|=H47_CHUNKED;
 if(c->download.mode&&status!=200){http47_error(H47_STATUS);return 0;}
 if(status==204||status==304){if(status==204&&(cl||te)){http47_error(H47_FRAMING);return 0;}c->framed=1;return 1;}
 if(c->download.mode&&cl&&content>download57_limit()){http47_error(H47_LIMIT);return 0;}
 c->n.state=H47_BODY;if(te){c->chunk_phase=0;c->line_length=c->line_cr=0;}
 else if(!cl)c->n.flags|=H47_UNTIL_EOF;else if(!content)c->framed=1;return 1;
}
static int hex(u8 x){if(x>='0'&&x<='9')return x-'0';x=lower(x);return x>='a'&&x<='f'?x-'a'+10:-1;}
static int chunk_size(void){
 volatile struct Http47 *c=http47();const volatile u8 *p=c->request;u32 n=c->line_length,k=0,size=0;int digit;
 while(k<n&&(digit=hex(p[k]))>=0){if(size>(0xffffffffu-(u32)digit)/16)return 0;size=size*16+digit;k++;}if(!k)return 0;
 while(k<n){while(k<n&&(p[k]==' '||p[k]=='\t'))k++;if(k==n)break;if(p[k++]!=';')return 0;
  while(k<n&&(p[k]==' '||p[k]=='\t'))k++;u32 begin=k;while(k<n&&token(p[k]))k++;if(k==begin)return 0;
  while(k<n&&(p[k]==' '||p[k]=='\t'))k++;
  if(k<n&&p[k]=='='){k++;while(k<n&&(p[k]==' '||p[k]=='\t'))k++;
   if(k<n&&p[k]=='"'){k++;int closed=0;while(k<n){u8 ch=p[k++];if(ch=='"'){closed=1;break;}if(ch=='\\'){if(k==n)return 0;ch=p[k++];}if((ch<32&&ch!='\t')||ch==127)return 0;}if(!closed)return 0;}
   else {begin=k;while(k<n&&token(p[k]))k++;if(k==begin)return 0;}
  }
 }
 if(c->download.mode&&(++c->chunk_count>1048576u||size>download57_limit()-c->n.body_length)){http47_error(H47_LIMIT);return 0;}
 c->chunk_remaining=size;c->chunk_phase=size?1:4;return 1;
}
static int trailer(void){
 volatile struct Http47 *c=http47();u32 colon,value,end,n=c->line_length;
 if(!n){c->framed=1;return 1;}
 if(++c->field_count>32||!field(c->request,n,&colon,&value,&end))return 0;
 const volatile u8 *p=c->request;
 if(eq(p,colon,"Content-Length")||eq(p,colon,"Transfer-Encoding")||eq(p,colon,"Host")||eq(p,colon,"Connection")||eq(p,colon,"Trailer")||eq(p,colon,"Content-Encoding"))return 0;
 if(n+2>SYSAI_HTTP47_HEADERS-c->n.header_length)return 1;
 copy44(c->headers+c->n.header_length,p,n);c->n.header_length+=n;c->headers[c->n.header_length++]='\r';c->headers[c->n.header_length++]='\n';c->n.flags|=H47_TRAILERS;return 1;
}
static int body_byte(u8 ch){
 volatile struct Http47 *c=http47();
 if(c->download.mode){if(!download57_byte(ch)){http47_error(H47_STORAGE);return 0;}}
 else {c->seen++;f_byte(ch);}
 return 1;
}
static void byte(u8 ch){
 volatile struct Http47 *c=http47();
 if(c->framed){http47_error(H47_EXTRA);return;}
 if(c->n.state==H47_HEADERS){
  u32 n=c->n.header_length;if(!n){c->h_line=0;c->h_skip=0;}if(c->h_skip){if(ch==10){c->h_skip=0;}return;}if(n>=SYSAI_HTTP47_HEADERS-4&&!(n-c->h_line<=1&&(ch==13||ch==10))){c->n.header_length=c->h_line;c->h_skip=ch!=10;return;}
  if((ch=='\n'&&(!n||c->headers[n-1]!='\r'))||(n&&c->headers[n-1]=='\r'&&ch!='\n')||(ch<32&&ch!='\r'&&ch!='\n'&&ch!='\t')||ch==127){http47_error(H47_HEADER_ERROR);return;}
  c->headers[n]=ch;c->n.header_length=n+1;if(ch==10){if(c->h_line&&n+1-c->h_line>160&&!(lower(c->headers[c->h_line])==108&&lower(c->headers[c->h_line+1])==111)){c->n.header_length=c->h_line;return;}c->h_line=c->n.header_length;n=c->n.header_length-1;}if(n>=3&&ch=='\n'&&c->headers[n-1]=='\r'&&c->headers[n-2]=='\n'&&c->headers[n-3]=='\r')headers();return;
 }
 if(c->n.state!=H47_BODY){http47_error(H47_FRAMING);return;}
 if(c->n.flags&H47_CHUNKED){
  if(c->chunk_phase==0||c->chunk_phase==4){
   if(c->line_cr){if(ch!='\n'){http47_error(H47_FRAMING);return;}int ok=c->chunk_phase==0?chunk_size():trailer();c->line_length=c->line_cr=0;if(!ok&&c->n.state!=H47_FAILED)http47_error(H47_FRAMING);return;}
   if(ch=='\r'){c->line_cr=1;return;}if(ch=='\n'||(ch<32&&ch!='\t')||ch==127||c->line_length>=sizeof(c->request)-1){http47_error(H47_FRAMING);return;}c->request[c->line_length++]=ch;return;
  }
  if(c->chunk_phase==2){if(ch!='\r'){http47_error(H47_FRAMING);return;}c->chunk_phase=3;return;}
  if(c->chunk_phase==3){if(ch!='\n'){http47_error(H47_FRAMING);return;}c->chunk_phase=0;return;}
  if(!body_byte(ch))return;if(!--c->chunk_remaining)c->chunk_phase=2;return;
 }
 if(!body_byte(ch))return;
 if((c->n.flags&H47_HAS_LENGTH)&&(c->download.mode?c->n.body_length:c->seen)==c->n.content_length)c->framed=1;
}
void http47_feed(const u8 *p,u32 n){volatile struct Http47 *c=http47();for(u32 i=0;i<n&&c->n.state!=H47_FAILED;i++){if(++c->n.wire_rx>(c->download.mode?(u64)download57_limit()*8+8192:(u64)0x4000000)){http47_error(H47_LIMIT);return;}byte(p[i]);}}
int http47_eof(void){volatile struct Http47 *c=http47();if(c->framed)return 1;if(c->n.state==H47_BODY&&(c->n.flags&H47_UNTIL_EOF)){c->framed=1;return 1;}http47_error(H47_TRUNCATED);return 0;}
