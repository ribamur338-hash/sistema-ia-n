/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The page's scripts (phase 2 of JavaScript in the browser): every inline <script> runs in order, and
 * what it writes with document.write takes its place in the HTML; <noscript> goes, as in any browser with
 * JavaScript. Scripts from other files (src=) are not fetched yet, and there is no live DOM yet: document,
 * window, navigator, storage and timers are there so that ordinary scripts do not fail, but changes to
 * elements are not shown. Everything the page sends is data run inside the engine: it reaches nothing
 * outside the browser (user's exception of 2026-11-11). */
#include <string.h>
#include <stdlib.h>
#include "quickjs.h"
#include "libc/libc.h"
#include "pagina.h"

static struct {JSRuntime *rt;JSContext *ctx;char *out;unsigned cap,len,writes_on;long long deadline,page_deadline;SysaiNow now;unsigned scripts,errors,skipped;} P;

static void out_add(const char *t,size_t n){if(!P.writes_on)return;for(size_t i=0;i<n&&P.len<P.cap;i++)P.out[P.len++]=t[i];}
/* document.cookie: the browser's jar (js/red/red.c), as any browser that accepts cookies. */
int red_page_cookie(char *out,unsigned cap);
void red_page_set_cookie(const char *line);
unsigned red_page_url(char *out,unsigned cap);
static JSValue js_cookie_get(JSContext *ctx,JSValueConst this_val,int argc,JSValueConst *argv){(void)this_val;(void)argc;(void)argv;static char b[4096];red_page_cookie(b,sizeof(b));return JS_NewString(ctx,b);}
static JSValue js_cookie_set(JSContext *ctx,JSValueConst this_val,int argc,JSValueConst *argv){(void)this_val;if(argc<1)return JS_UNDEFINED;const char *v=JS_ToCString(ctx,argv[0]);if(v){if(strlen(v)<760)red_page_set_cookie(v);JS_FreeCString(ctx,v);}return JS_UNDEFINED;}
static JSValue js_write(JSContext *ctx,JSValueConst this_val,int argc,JSValueConst *argv){
 (void)this_val;for(int i=0;i<argc;i++){size_t n;const char *s=JS_ToCStringLen(ctx,&n,argv[i]);if(!s)return JS_EXCEPTION;out_add(s,n);JS_FreeCString(ctx,s);}
 return JS_UNDEFINED;
}
static int interrupt(JSRuntime *rt,void *opaque){(void)rt;(void)opaque;return P.now&&P.deadline&&P.now()>P.deadline;}
static void dbg(const char *t,size_t n){(void)t;(void)n;}

/* What a page expects to find; written in JavaScript, run once per opening. */
static const char PRELUDE[]=
 "(function(){var g=globalThis;g.window=g;g.self=g;g.top=g;g.parent=g;var noop=function(){};"
 "function El(t){this.tagName=String(t).toUpperCase();this.style={};this.children=[];this.attributes={};this.dataset={};this.innerHTML='';this.textContent='';"
 "this.classList={add:noop,remove:noop,toggle:noop,contains:function(){return false}};}"
 "El.prototype={setAttribute:function(k,v){this.attributes[k]=String(v)},getAttribute:function(k){return k in this.attributes?this.attributes[k]:null},"
 "removeAttribute:function(k){delete this.attributes[k]},hasAttribute:function(k){return k in this.attributes},"
 "appendChild:function(c){this.children.push(c);return c},removeChild:function(c){return c},insertBefore:function(c){return c},replaceChild:function(c){return c},"
 "addEventListener:noop,removeEventListener:noop,dispatchEvent:function(){return true},focus:noop,blur:noop,click:noop,"
 "querySelector:function(){return null},querySelectorAll:function(){return []},getElementsByTagName:function(){return []},getElementsByClassName:function(){return []},"
 "getBoundingClientRect:function(){return {top:0,left:0,right:0,bottom:0,width:0,height:0}}};"
 "var d=g.document={write:function(){for(var i=0;i<arguments.length;i++)__w(String(arguments[i]))},"
 "writeln:function(){d.write.apply(d,arguments);__w('\\n')},title:'',readyState:'loading',referrer:'',characterSet:'UTF-8',"
 "getElementById:function(){return null},querySelector:function(){return null},querySelectorAll:function(){return []},"
 "getElementsByTagName:function(){return []},getElementsByClassName:function(){return []},getElementsByName:function(){return []},"
 "createElement:function(t){return new El(t)},createElementNS:function(n,t){return new El(t)},createTextNode:function(t){return {nodeValue:String(t)}},"
 "createDocumentFragment:function(){return new El('#fragment')},addEventListener:noop,removeEventListener:noop};"
 "d.documentElement=new El('html');d.head=new El('head');d.body=new El('body');"
 "g.navigator={userAgent:'Mozilla/5.0 (SYSTEM AI) Navegador',language:'es-ES',languages:['es-ES','es'],cookieEnabled:true,onLine:true,platform:'SYSTEM AI'};"
 "g.location={href:'',protocol:'https:',host:'',hostname:'',origin:'',pathname:'/',search:'',hash:'',assign:noop,replace:noop,reload:noop,toString:function(){return this.href}};"
 "Object.defineProperty(d,'cookie',{get:function(){return __cg()},set:function(v){__cs(String(v))},configurable:true});"
 "g.__setloc=function(u){var m=/^(https?:)\\/\\/([^\\/?#]+)([^?#]*)(\\?[^#]*)?(#.*)?$/.exec(u);if(!m)return;var L=g.location;L.href=u;L.protocol=m[1];L.host=L.hostname=m[2];L.origin=m[1]+'//'+m[2];L.pathname=m[3]||'/';L.search=m[4]||'';L.hash=m[5]||'';};"
 "var st=function(){var m={};return {getItem:function(k){return k in m?m[k]:null},setItem:function(k,v){m[k]=String(v)},removeItem:function(k){delete m[k]},clear:function(){m={}},key:function(){return null},get length(){return Object.keys(m).length}}};"
 "g.localStorage=st();g.sessionStorage=st();"
 "var q=[],n=0;g.setTimeout=function(f){if(typeof f==='function')q.push(f);return ++n};g.setInterval=function(){return ++n};"
 "g.clearTimeout=noop;g.clearInterval=noop;g.requestAnimationFrame=function(f){if(typeof f==='function')q.push(f);return ++n};g.cancelAnimationFrame=noop;"
 "g.__timers=function(){var k=0;while(q.length&&k<500){var f=q.shift();k++;try{f()}catch(e){}}};"
 "g.addEventListener=noop;g.removeEventListener=noop;g.alert=noop;g.confirm=function(){return false};g.prompt=function(){return null};"
 "g.console={log:noop,warn:noop,error:noop,info:noop,debug:noop,trace:noop};"
 "g.matchMedia=function(){return {matches:false,addListener:noop,removeListener:noop,addEventListener:noop}};"
 "g.getComputedStyle=function(){return {getPropertyValue:function(){return ''}}};"
 "g.innerWidth=1024;g.innerHeight=768;g.devicePixelRatio=1;g.screen={width:1024,height:768};"
 "g.history={length:1,pushState:noop,replaceState:noop,back:noop,forward:noop};"
 "g.performance={now:function(){return Date.now()}};"
 "})();";

int js_page_init(void *heap,size_t bytes,SysaiNow now){
 memset(&P,0,sizeof(P));sysai_libc_init(heap,bytes,dbg,now);P.now=now;
 P.rt=JS_NewRuntime();if(!P.rt)return 0;JS_SetMaxStackSize(P.rt,0);JS_SetInterruptHandler(P.rt,interrupt,0);
 P.ctx=JS_NewContext(P.rt);if(!P.ctx)return 0;
 JSValue g=JS_GetGlobalObject(P.ctx);JS_SetPropertyStr(P.ctx,g,"__w",JS_NewCFunction(P.ctx,js_write,"__w",1));JS_SetPropertyStr(P.ctx,g,"__cg",JS_NewCFunction(P.ctx,js_cookie_get,"__cg",0));JS_SetPropertyStr(P.ctx,g,"__cs",JS_NewCFunction(P.ctx,js_cookie_set,"__cs",1));JS_FreeValue(P.ctx,g);
 JSValue r=JS_Eval(P.ctx,PRELUDE,sizeof(PRELUDE)-1,"<preludio>",JS_EVAL_TYPE_GLOBAL);int ok=!JS_IsException(r);JS_FreeValue(P.ctx,r);
 return ok;
}

/* Case-insensitive search of an ASCII word in the HTML. */
static long find(const unsigned char *h,unsigned len,unsigned from,const char *w){
 unsigned n=(unsigned)strlen(w);for(unsigned i=from;i+n<=len;i++){unsigned k=0;while(k<n){unsigned char c=h[i+k];if(c>='A'&&c<='Z')c+=32;if(c!=(unsigned char)w[k])break;k++;}if(k==n)return i;}
 return -1;
}
/* The value of an attribute inside a tag (between its '<' and '>'), lower case; 0 when absent. */
static int attr(const unsigned char *t,unsigned n,const char *name,char *v,unsigned cap){
 unsigned l=(unsigned)strlen(name);
 for(unsigned i=1;i+l<n;i++){
  unsigned char p=t[i-1];if(p!=' '&&p!='\t'&&p!='\n'&&p!='\r')continue;
  unsigned k=0;while(k<l){unsigned char c=t[i+k];if(c>='A'&&c<='Z')c+=32;if(c!=(unsigned char)name[k])break;k++;}if(k<l)continue;
  unsigned j=i+l;while(j<n&&t[j]==' ')j++;if(j>=n||t[j]!='='){if(cap)v[0]=0;return 1;}j++;while(j<n&&t[j]==' ')j++;
  unsigned char q=j<n&&(t[j]=='"'||t[j]=='\'')?t[j++]:0;unsigned m=0;
  while(j<n&&m+1<cap&&(q?t[j]!=q:(t[j]!=' '&&t[j]!='>'))){unsigned char c=t[j++];if(c>='A'&&c<='Z')c+=32;v[m++]=(char)c;}
  v[m]=0;return 1;
 }
 return 0;
}
static int runnable(const unsigned char *tag,unsigned n){
 char v[64];if(attr(tag,n,"src",v,sizeof(v)))return 0;
 if(!attr(tag,n,"type",v,sizeof(v))||!v[0])return 1;
 return !strcmp(v,"text/javascript")||!strcmp(v,"application/javascript")||!strcmp(v,"text/ecmascript")||!strcmp(v,"application/ecmascript");
}
static void run(const char *src,unsigned n,const char *name){
 /* Each script up to one second, and never past the page's own limit. */
 if(P.now){long long d=P.now()+1000;P.deadline=P.page_deadline&&P.page_deadline<d?P.page_deadline:d;}
 JSValue r=JS_Eval(P.ctx,src,n,name,JS_EVAL_TYPE_GLOBAL);
 if(JS_IsException(r)){P.errors++;JS_FreeValue(P.ctx,JS_GetException(P.ctx));}
 JS_FreeValue(P.ctx,r);JSContext *c;while(JS_ExecutePendingJob(P.rt,&c)>0){}
}
unsigned js_page_core(unsigned char *html,unsigned len,unsigned cap,unsigned ms){
 if(find(html,len,0,"<script")<0&&find(html,len,0,"<noscript")<0)return len;
 char *out=malloc(cap);if(!out)return len;
 P.out=out;P.cap=cap;P.len=0;P.writes_on=1;P.page_deadline=P.now&&ms?P.now()+ms:0;
 /* The page's address for location (the scripts read it to build theirs). */
 {static char u[2048],src[2200];if(red_page_url(u,sizeof(u))){unsigned k=0;const char *a="__setloc('";while(*a)src[k++]=*a++;for(unsigned i=0;u[i]&&k<sizeof(src)-4;i++){if(u[i]=='\''||u[i]=='\\')src[k++]='\\';src[k++]=u[i];}src[k++]='\'';src[k++]=')';src[k]=0;run(src,k,"<loc>");}}
 unsigned at=0;
 for(;;){
  long s=find(html,len,at,"<script"),ns=find(html,len,at,"<noscript");
  long next=s<0?ns:ns<0?s:(s<ns?s:ns);if(next<0)break;
  out_add((const char *)html+at,(size_t)(next-(long)at));
  if(next==ns){long e=find(html,len,(unsigned)ns,"</noscript");if(e<0){at=len;break;}long g=find(html,len,(unsigned)e,">");at=g<0?len:(unsigned)g+1;continue;}
  long tag_end=find(html,len,(unsigned)s,">");if(tag_end<0){at=len;break;}
  long body=tag_end+1,e=find(html,len,(unsigned)body,"</script");if(e<0)e=len;
  long g=e<(long)len?find(html,len,(unsigned)e,">"):-1;
  if(runnable(html+s,(unsigned)(tag_end-s+1))){P.scripts++;
   /* The source is copied: the engine wants it ending in zero, and the page buffer is being rewritten. */
   unsigned n=(unsigned)(e-body);char *src=malloc(n+1);if(src){memcpy(src,html+body,n);src[n]=0;run(src,n,"<script>");free(src);}}
  else P.skipped++;
  at=g<0?len:(unsigned)g+1;
 }
 out_add((const char *)html+at,len-at);
 /* After the last script: the page is complete and the timers run, without writing any more. */
 P.writes_on=0;static const char FIN[]="document.readyState='complete';__timers()";run(FIN,sizeof(FIN)-1,"<fin>");
 unsigned n=P.len;memcpy(html,out,n);free(out);return n;
}
unsigned js_page_scripts(void){return P.scripts;}
unsigned js_page_errors(void){return P.errors;}
unsigned js_page_skipped(void){return P.skipped;}
