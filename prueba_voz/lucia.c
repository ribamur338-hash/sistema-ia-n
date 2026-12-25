/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* lucia.h on the Lenovo: each line of a file, CASE|TEXT; case: - nothing, P stop, D only the name, else what is for her. */
#include <stdio.h>
#include <string.h>
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned int u32;typedef unsigned long long u64;
#define main man_main
#include "man.c"
#undef main
#include "lucia.h"
int main(int c,char**v){static char l[600];FILE*f=fopen(v[1],"rb");int bad=0,n=0;while(fgets(l,600,f)){l[strcspn(l,"\r\n")]=0;char*t=strchr(l,'|');if(!t)continue;*t++=0;int q;int busy=l[0]=='!';static char rr[600];const char*w=l+busy,*a=a_quien(t,&q),*r=es_para(t,busy)?"P":!a?"-":!*a?"D":a;if(a&&q==1&&r==(*a?a:(const char*)"D")){}if(a&&q==1&&strcmp(r,"P")){sprintf(rr,"T:%s",r);r=rr;}n++;if(strcmp(r,w)){bad++;printf("MAL «%s»: %s (esperado %s)\n",t,r,w);}}printf("%d frases, %d mal\n",n,bad);return bad;}
