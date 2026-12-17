/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI's JavaScript engine (phase 1): QuickJS over the mini libc, with no access to anything but the
 * memory it is given and a text output. It runs a script and gives back what console.log wrote, or the
 * error. Exception allowed by the user on 2026-11-11: JavaScript only inside the browser, isolated. */
#include <string.h>
#include "quickjs.h"
#include "libc/libc.h"
#include "motor.h"

static struct {char *out;size_t cap,len;JSRuntime *rt;JSContext *ctx;long long deadline;SysaiNow now;} M;
static void out_add(const char *t,size_t n){for(size_t i=0;i<n&&M.len+1<M.cap;i++)M.out[M.len++]=t[i];if(M.cap)M.out[M.len]=0;}
static void dbg(const char *t,size_t n){out_add(t,n);}

/* console.log: its arguments as text, separated by spaces. */
static JSValue js_log(JSContext *ctx,JSValueConst this_val,int argc,JSValueConst *argv){
 (void)this_val;
 for(int i=0;i<argc;i++){size_t n;const char *s=JS_ToCStringLen(ctx,&n,argv[i]);if(!s)return JS_EXCEPTION;if(i)out_add(" ",1);out_add(s,n);JS_FreeCString(ctx,s);}
 out_add("\n",1);return JS_UNDEFINED;
}
/* A script that never ends stops when its time is up. */
static int interrupt(JSRuntime *rt,void *opaque){(void)rt;(void)opaque;return M.now&&M.deadline&&M.now()>M.deadline;}

int js_motor_init(void *arena,size_t bytes,SysaiNow now){
 sysai_libc_init(arena,bytes,dbg,now);M.now=now;
 M.rt=JS_NewRuntime();if(!M.rt)return 0;
 JS_SetMemoryLimit(M.rt,bytes-bytes/8);JS_SetMaxStackSize(M.rt,0);
 JS_SetInterruptHandler(M.rt,interrupt,0);
 M.ctx=JS_NewContext(M.rt);if(!M.ctx)return 0;
 JSValue g=JS_GetGlobalObject(M.ctx),con=JS_NewObject(M.ctx);
 JS_SetPropertyStr(M.ctx,con,"log",JS_NewCFunction(M.ctx,js_log,"log",1));
 JS_SetPropertyStr(M.ctx,con,"error",JS_NewCFunction(M.ctx,js_log,"error",1));
 JS_SetPropertyStr(M.ctx,g,"console",con);JS_FreeValue(M.ctx,g);
 return 1;
}
int js_motor_run(const char *src,size_t len,char *out,size_t cap,unsigned ms){
 M.out=out;M.cap=cap;M.len=0;if(cap)out[0]=0;
 M.deadline=M.now&&ms?M.now()+ms:0;
 JSValue r=JS_Eval(M.ctx,src,len,"<pagina>",JS_EVAL_TYPE_GLOBAL);int ok=!JS_IsException(r);
 if(!ok){JSValue e=JS_GetException(M.ctx);size_t n;const char *s=JS_ToCStringLen(M.ctx,&n,e);out_add("Error: ",7);if(s){out_add(s,n);JS_FreeCString(M.ctx,s);}out_add("\n",1);JS_FreeValue(M.ctx,e);}
 JS_FreeValue(M.ctx,r);
 /* Promises and async functions finish here. */
 JSContext *c;while(JS_ExecutePendingJob(M.rt,&c)>0){}
 return ok;
}
size_t js_motor_memory(void){return sysai_libc_used();}
