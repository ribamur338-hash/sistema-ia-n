/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
static uint32_t blen(const char *s,uint32_t cap){uint32_t n=0;while(n<cap&&s[n])n++;return n;}
static void bzero(void *p,uint32_t n){uint8_t *d=p;uint64_t c=n;__asm__ volatile("rep stosb":"+D"(d),"+c"(c):"a"(0):"memory");}
static void bcopy(void *p,const void *q,uint32_t n){uint8_t *d=p;const uint8_t *s=q;uint64_t c=n;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(c)::"memory");}
void *memset(void *p,int v,uint64_t n){uint8_t *d=p;__asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(v):"memory");return p;}
void *memcpy(void *p,const void *q,uint64_t n){uint8_t *d=p;const uint8_t *s=q;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");return p;}
static void bstr(char *d,const char *s,uint32_t cap){uint32_t i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static uint8_t blower(uint8_t c){return c>='A'&&c<='Z'?c+32:c;}
static int beq(const char *a,const char *b){while(*a&&blower((uint8_t)*a)==blower((uint8_t)*b)){a++;b++;}return !*a&&!*b;}
static int bprefix(const char *s,const char *p){while(*p)if(blower((uint8_t)*s++)!=blower((uint8_t)*p++))return 0;return 1;}
static int bappend(char *d,const char *s,uint32_t cap){uint32_t n=blen(d,cap),k=blen(s,cap);if(n+k>=cap)return 0;bcopy(d+n,s,k+1);return 1;}
static int burl(const char *base,const char *input,char *out){
 if(bprefix(input,"http://")||bprefix(input,"https://")){if(blen(input,192)>=192)return 0;bstr(out,input,192);return 1;}
 uint32_t path=0;for(uint32_t i=0;input[i];i++){char c=input[i];if(c=='/'||c=='?'||c=='#')path=1;if((c==':'&&!path)||c=='\\'||(uint8_t)c<=32)return 0;}
 if(!(bprefix(base,"http://")||bprefix(base,"https://")))return 0;uint32_t begin=bprefix(base,"https://")?8:7,end=begin;while(base[end]&&base[end]!='/'&&base[end]!='?'&&base[end]!='#')end++;
 if(input[0]=='/'&&input[1]=='/'){bstr(out,bprefix(base,"https://")?"https:":"http:",192);return bappend(out,input,192);}
 if(input[0]=='/'){if(end>=192)return 0;bcopy(out,base,end);out[end]=0;return bappend(out,input,192);}
 uint32_t stop=end;while(base[stop]&&base[stop]!='?'&&base[stop]!='#')stop++;uint32_t slash=stop;while(slash>end&&base[slash-1]!='/')slash--;if(slash==end){bcopy(out,base,end);out[end]=0;if(!bappend(out,"/",192))return 0;}else{bcopy(out,base,slash);out[slash]=0;}return bappend(out,input,192);
}
/* Code page 437 letter typed by the user to its Latin-1 code, for UTF-8 in search queries. */
static uint32_t blatin(uint8_t c){static const uint8_t m[]={0xA0,0xE1,0x82,0xE9,0xA1,0xED,0xA2,0xF3,0xA3,0xFA,0xA4,0xF1,0xA5,0xD1,0x81,0xFC,0x9A,0xDC,0x90,0xC9,0xA8,0xBF,0xAD,0xA1,0x87,0xE7,0x80,0xC7,0xA7,0xBA,0xA6,0xAA,0xFA,0xB7};for(uint32_t i=0;i<sizeof(m);i+=2)if(m[i]==c)return m[i+1];return 0;}
/* Appends typed text (code page 437) to a URL, percent-encoded as UTF-8; 0 when it does not fit. */
static int bquery(const char *input,char *out,uint32_t *at){
 static const char hex[]="0123456789ABCDEF";uint32_t n=*at;
 for(uint32_t i=0;input[i];i++){uint8_t c=(uint8_t)input[i];if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.'){if(n+1>=192)return 0;out[n++]=(char)c;}else{uint32_t u=blatin(c);if(u){if(n+3>=192)return 0;out[n++]='%';out[n++]='C';out[n++]=u>=0xC0?'3':'2';c=(uint8_t)(u>=0xC0?u-0x40:u);}if(n+3>=192)return 0;out[n++]='%';out[n++]=hex[c>>4];out[n++]=hex[c&15];}}
 out[n]=0;*at=n;return 1;
}
static int baddress(const char *input,char *out){
 if(bprefix(input,"http://")||bprefix(input,"https://")){if(blen(input,192)>=192)return 0;bstr(out,input,192);return 1;}
 uint32_t dot=0,space=0;for(uint32_t i=0;input[i];i++){if(input[i]=='.')dot=1;if(input[i]==' ')space=1;if(input[i]==':'&&!dot)return 0;}
 if(dot&&!space){bstr(out,"https://",192);return bappend(out,input,192);}bstr(out,"https://duckduckgo.com/html/?q=",192);uint32_t n=blen(out,192);
 if(!bquery(input,out,&n))return 0;return n>29;
}
