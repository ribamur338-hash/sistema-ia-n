/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Host test: decodes a file with the browser's decoders and writes raw PPM (P6) to compare. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../apps/img.h"
static unsigned char *arena,*top;
static void *img_alloc(u32 n){n=(n+15)&~15u;if(top+n>arena+(256u<<20))return 0;void *p=top;top+=n;return p;}
static u64 img_mark(void){return (u64)top;}
static void img_release(u64 m){top=(unsigned char *)m;}
static void img_yield(void){}
int main(int c,char **v){
 if(c<3)return 2;arena=top=malloc(256u<<20);FILE *f=fopen(v[1],"rb");if(!f)return 3;fseek(f,0,SEEK_END);long n=ftell(f);fseek(f,0,SEEK_SET);u8 *d=malloc(n);fread(d,1,n,f);fclose(f);
 struct Image im;int ok=image_decode(d,(u32)n,&im);printf("%s ok=%d %ux%u used=%llu\n",v[1],ok,im.w,im.h,(unsigned long long)(top-arena));if(!ok)return 1;
 f=fopen(v[2],"wb");fprintf(f,"P6\n%u %u\n255\n",im.w,im.h);for(u32 i=0;i<im.w*im.h;i++){u32 p=im.px[i];fputc(p>>16,f);fputc((p>>8)&255,f);fputc(p&255,f);}fclose(f);return 0;
}
