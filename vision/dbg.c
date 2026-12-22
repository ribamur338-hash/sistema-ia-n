/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
static void *pal_alloc(unsigned long long bytes);
static void pal_parallel(void (*fn)(void *, unsigned, unsigned), void *arg);
#include "../nucleo2/modulos/ia/motor.h"
static void *pal_alloc(u64 b){return calloc(1,b?b:1);}
static void pal_parallel(void (*fn)(void *, u32, u32), void *arg){fn(arg,0,1);}
int main(int c,char**v){FILE*h=fopen(v[1],"rb");_fseeki64(h,0,SEEK_END);u64 n=_ftelli64(h);_fseeki64(h,0,SEEK_SET);u8*f=malloc(n);fread(f,1,n,h);static struct Model m;const char*e;if(!model_load(&m,f,n,64,1,&e)){printf("%s\n",e);return 1;}
 float y[8192];row_floats(&m.layer[0].qkvz,0,y);printf("qkvz r0: %g %g %g %g type %u rows %llu cols %llu\n",y[0],y[1],y[2],y[3],m.layer[0].qkvz.type,m.layer[0].qkvz.rows,m.layer[0].qkvz.cols);
 row_floats(&m.layer[0].qkvz,6144,y);printf("qkvz r6144: %g %g\n",y[0],y[1]);row_floats(&m.embed,100,y);printf("emb r100: %g %g\n",y[0],y[1]);
 row_floats(&m.layer[0].ssm_ba,16,y);printf("ba r16: %g %g\n",y[0],y[1]);printf("lin0=%u qkv=%p\n",m.layer[0].lin,(void*)m.layer[0].qkv.data);return 0;}
