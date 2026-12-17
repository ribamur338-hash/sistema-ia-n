/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The layout engine (maqueta.c) on Windows, with the same mini libc: reads a saved page and its style
 * sheets, prints the items NAV would draw. mq_host.exe PAGE.html CSS.txt BASE WIDTH  (CSS.txt may be "-").
 * Lines: "S url" for each external sheet the page asks for; "I flags x y w h color text" for each item;
 * "D doc_h elements rules error" at the end. scripts/maqueta_host.py draws them. */
#include <stddef.h>
#include <stdint.h>
#include "../jsmapa.h"
#include "../maqueta.h"
#include "../red/url.h"
#define WINAPI __attribute__((stdcall))
__declspec(dllimport) void *WINAPI GetStdHandle(unsigned long);
__declspec(dllimport) int WINAPI WriteFile(void *,const void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) void WINAPI ExitProcess(unsigned);
__declspec(dllimport) void *WINAPI CreateFileA(const char *,unsigned long,unsigned long,void *,unsigned long,unsigned long,void *);
__declspec(dllimport) int WINAPI ReadFile(void *,void *,unsigned long,unsigned long *,void *);
__declspec(dllimport) char *WINAPI GetCommandLineA(void);
__declspec(dllimport) void *WINAPI VirtualAlloc(void *,size_t,unsigned long,unsigned long);
uint32_t mq_layout_impl(struct MqJob *job);
static char ob[1<<16];static unsigned on;
static void flush(void){unsigned long w;WriteFile(GetStdHandle((unsigned long)-11),ob,on,&w,0);on=0;}
static void put(char c){if(on==sizeof(ob))flush();ob[on++]=c;}
static void s(const char *t){while(*t)put(*t++);}
static void n(int64_t v){if(v<0){put('-');v=-v;}char b[24];int k=0;do{b[k++]=(char)('0'+v%10);v/=10;}while(v);while(k)put(b[--k]);}
static unsigned rd(const char *name,uint8_t *buf,unsigned cap){void *h=CreateFileA(name,0x80000000ul,1,0,3,0,0);if(h==(void *)-1)return 0;unsigned long got=0,all=0;while(all<cap&&ReadFile(h,buf+all,cap-all,&got,0)&&got)all+=got;return all;}
static char *arg(char **c,char *o){while(**c==' ')(*c)++;int q=0,k=0;while(**c&&(q||**c!=' ')){if(**c=='"'){q=!q;(*c)++;continue;}o[k++]=*(*c)++;}o[k]=0;return o;}
static struct MqItem items[200000];static uint8_t text[8u<<20];static char links[20000][192];static struct MqPicture pics[4000];static struct MqField fields[2000];static char forms[200][192];
static char title[256];
void entry(void){
 /* JS.BIN's memory at its own addresses: the arena and the long-address table. */
 if(!VirtualAlloc((void *)JS_UVA(JS_HEAP_OFF),JS_HEAP_BYTES,0x3000,4)){s("sin memoria\n");flush();ExitProcess(1);}
 char *c=GetCommandLineA();char a0[300],page[300],css[300],base[2048],wid[16];arg(&c,a0);arg(&c,page);arg(&c,css);arg(&c,base);arg(&c,wid);
 static uint8_t html[8u<<20];unsigned hn=rd(page,html,sizeof(html));
 uint8_t *cssb=(uint8_t *)JS_UVA(MQ_CSS_OFF+4096);unsigned cn=css[0]&&css[0]!='-'?rd(css,cssb,MQ_CSS_BYTES-8192):0;
 uint32_t w=0;for(char *p=wid;*p;p++)w=w*10+(uint32_t)(*p-'0');
 struct MqJob *j=(struct MqJob *)JS_UVA(MQ_CSS_OFF+MQ_JOB_AT);
 for(unsigned i=0;i<sizeof(*j);i++)((uint8_t *)j)[i]=0;
 j->magic=MQ_MAGIC;j->size=sizeof(*j);j->html=html;j->n=hn;j->width=w;j->base=base;j->title=title;
 j->items=items;j->max_items=200000;j->text=text;j->max_text=sizeof(text);j->links=links;j->max_links=20000;j->pics=pics;j->max_pics=4000;
 j->fields=fields;j->max_fields=2000;j->forms=forms;j->max_forms=200;j->css=cssb;j->css_len=cn;
 uint32_t ok=mq_layout_impl(j);
 for(unsigned i=0;i<j->nsheets;i++){static char full[URL_MAX];s("S ");s(url_expand(j->sheets[i],full)?full:j->sheets[i]);put('\n');}
 for(unsigned i=0;i<j->nitems;i++){struct MqItem *t=&items[i];s("I ");n(t->flags);put(' ');n(t->x);put(' ');n(t->y);put(' ');n(t->w);put(' ');n(t->h);put(' ');
  uint32_t col=t->pad[1]==1?((uint32_t)t->img|((uint32_t)t->pad[0]<<16)):0x1A1A1A;
  if((t->flags&MQ_BOX)==MQ_BOX){n(t->off==MQ_NONE?-1:(int64_t)t->off);put(' ');n(t->len&MQ_HAS_BORDER?(int64_t)(t->len&0xFFFFFF):-1);put(' ');n(t->scale);}
  else{n(col);put(' ');n(t->scale);put(' ');if(!(t->flags&(MQ_RULE|MQ_IMAGE|MQ_INPUT)))for(uint32_t k=0;k<t->len&&k<200;k++){char ch=(char)text[t->off+k];put(ch=='\n'?' ':ch);}}
  put('\n');}
 s("D ");n(j->doc_h);put(' ');n(j->elements);put(' ');n(j->rules);put(' ');n(j->error);put(' ');n(ok);put('\n');s("T ");s(title);put('\n');flush();ExitProcess(0);
}
void mq_trace(uint32_t depth,const char *tag,const char *id,const char *cls,int32_t x,int32_t y,int32_t w,uint32_t disp){
 s("B ");n(depth);put(' ');s(tag);put(' ');n(x);put(' ');n(y);put(' ');n(w);put(' ');n(disp);put(' ');s(id[0]?id:"-");put(' ');s(cls);put('\n');}
