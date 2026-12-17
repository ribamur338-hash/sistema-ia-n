/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/messages74.h"
#include "demo74_internal.h"
__attribute__((noinline)) static struct Reply74 send74(u32 type,u32 id,int32_t x,int32_t y,u32 buttons,u32 key,u32 phase,u32 captured){
 struct Reply74 no={0,0,0};if(id>=WINDOWS95||type<CREATE74||type>CLOSE74||W71->dispatching74)return no;
 if(type==CREATE74){if(W71->binding74[id])return no;}else if(!W71->binding74[id])return no;
 if(type==DRAW74&&!browser_window(id)&&(x<0||x>=(int32_t)width71(id)-4||y<0||y>=(int32_t)height71(id)-26))return no;
 struct Message74 m={type,id,x,y,buttons,key,phase,W71->focus74==id+1,captured};
 W71->dispatching74=1;W71->messages74[type-1]++;struct Reply74 r=(type==CREATE74?remote_kind75(id):W71->binding74[id]==2)?remote75(&m):demo74(&m);W71->dispatching74=0;
 if(type==CREATE74&&r.handled)W71->binding74[id]=remote_kind75(id)?2:1;if(type==CLOSE74)W71->binding74[id]=0;return r;
}
