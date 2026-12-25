/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned int u32;typedef unsigned long long u64;
#include "../include/libro.h"
#include "calcula.h"
#include "maneja.h"
static u64 T0=1000;static int prog,lib,ley,iaon;static char files[20][96]={"Libros/Don_Quijote.epub","Libros/La isla del tesoro.txt","Documentos/lista de la compra.txt"};static int nf=3;
static void s_di(const char*t){printf("   DICE: %.230s\n",t);}static void s_frase(const char*w,const char*t){printf("   FRASE %s: %.70s\n",w,t);}
static void s_calla(void){puts("   (calla)");}static void s_repite(void){puts("   (repite)");}static void s_tono(u32 h){printf("   (pitido %u)\n",h);}
static void s_abre(const char*w,const char*a){prog=1;lib=!strcmp(w,"libro")&&!strncmp(a,"leer",4);ley=lib;printf("   ABRE %s %s\n",w,a);}
static void s_cierra(void){prog=lib=ley=0;puts("   CIERRA");}static int s_dentro(void){return prog;}static void s_teclas(const char*t){printf("   TECLEA %s\n",t);}static void s_tecla(u32 c,u32 n){printf("   TECLA %x x%u\n",c,n);}
static u32 s_lista(char(*n)[96],u32 m,int d){u32 k=0;for(int i=0;i<nf;i++)if(!d||!strncmp(files[i],"Doc",3))strcpy(n[k++],files[i]);return k;}
static int s_existe(const char*n){for(int i=0;i<nf;i++)if(!strcmp(files[i],n))return 1;return 0;}
static int s_guarda(const char*n,const char*t,u32 k){printf("   GUARDA %s [%.*s]\n",n,(int)k,t);if(!s_existe(n))strcpy(files[nf++],n);return 1;}
static int s_libro(u32 o){if(lib&&o){printf("   LIBRO orden %u\n",o);if(o==1)ley=0;if(o==2)ley=1;}return lib;}static int s_leyendo(void){return ley;}
static void s_hora(void){puts("   HORA");}static void s_fecha(void){puts("   FECHA");}static void s_volumen(int u){printf("   VOLUMEN %d\n",u);}static void s_apaga(void){puts("   APAGA");}
static int s_ia_puesta(void){return iaon;}static int s_ia_hay(void){return 1;}static void s_ia_enciende(void){puts("   ENCIENDE IA");}static void s_ia_apaga(void){puts("   APAGA IA");}
static void s_pregunta(const char*t){printf("   PREGUNTA A LA IA: %s\n",t);}static u64 s_ms(void){return T0;}
int main(int c,char**v){static char l[600];FILE*f=fopen(v[1],"rb");
 while(fgets(l,600,f)){l[strcspn(l,"\r\n")]=0;if(!l[0])continue;if(l[0]=='='){double r;char o[80];char*e=strchr(l,'|');*e++=0;int k=calcula(l+1,0,&r);if(k==1)c_say(o,0,r);else sprintf(o,"#%d",k);if(strcmp(o,e))printf("MAL %s -> %s (esperado %s)\n",l+1,o,e);else printf("bien %s = %s\n",l+1,o);continue;}
  if(l[0]=='+'){T0+=atoi(l+1)*1000;continue;}T0+=3000;printf("> %s\n",l);m_oye(l);}
 return 0;}
