/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ojo_reglas.h on the Lenovo with a pretended eye: a rule with "BUENA" adds 4 points to each picture, "MALA" takes 6, others 0;
 * "TRAMPA" adds 40 only to its own picture. Restarts and stops in between must not change the result. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
typedef unsigned char u8;typedef unsigned short u16;typedef unsigned u32;typedef unsigned long long u64;typedef signed char s8;
#define EN_MAX 400u
static u32 en_n=24;static u8 en_has[EN_MAX];static char reg[2400];static u32 regn;static char disk[8192];static u32 disk_n,vueltas,piensas,miradas;
static void zero(void*p,u64 n){memset(p,0,n);}
static u32 eo_clave(void){u32 h=7;for(u32 i=0;i<regn;i++)h=h*31+(u8)reg[i];return h;}
static int eo_lee(void);static void eo_guarda(void);static int eo_mira(u32 i);static int eo_piensa(u32 i,char*o,u32 cap);static int eo_tengo(const char*c);
static int eo_queda(void);static void eo_vuelta(u32 a,u32 d);static void eo_apunta(u32 w,u32 i,u32 c,int k);
#include "../nucleo2/modulos/ia/ojo_reglas.h"
static int corta;
static int eo_lee(void){if(!disk_n)return 0;memcpy(&EO,disk,sizeof EO);return 1;}
static void eo_guarda(void){memcpy(disk,&EO,sizeof EO);disk_n=sizeof EO;}
static int cuenta(const char*t,const char*w){int c=0;while((t=strstr(t,w))){c++;t++;}return c;}
static int eo_mira(u32 i){if(corta&&rand()%5==0)return -1;miradas++;char t[2600];memcpy(t,reg,regn+1);u32 n=regn;if(EO.fase==2)n=eo_mezcla(t,n,EO.cand,EO.tries);
 int s=20+(int)(i*7%25)+4*cuenta(t,"BUENA")-6*cuenta(t,"MALA");if(EO.fase==2&&i==EO.src&&strstr(EO.cand,"TRAMPA"))s+=40;return s<0?0:s;}
static int eo_piensa(u32 i,char*o,u32 cap){if(corta&&rand()%3==0)return -1;piensas++;static const char*T[]={"1. **BUENA** di siempre el entorno exacto y la hora %u\n\notra","MALA inventa todo lo que no se ve claro %u","di algo","TRAMPA repite lo que hay en la foto numero %u","- \"NEUTRA habla con frases cortas y claras %u\""};return snprintf(o,cap,T[EO.tries%5],EO.tries);}
static int eo_tengo(const char*c){return strstr(reg,c)!=0;}
static int eo_queda(void){regn=eo_mezcla(reg,regn,EO.cand,EO.tries);return 1;}
static void eo_vuelta(u32 a,u32 d){vueltas++;printf("  vuelta: %u %% en %u\n",a,d);}
static void eo_apunta(u32 w,u32 i,u32 c,int k){printf("  %u -> %u en %u %s: %s\n",w,i,c,k?"QUEDA":"no",EO.cand);}
int main(int c,char**v){corta=c>1;srand(5);for(u32 i=0;i<en_n;i++)en_has[i]=i!=3;eo_empieza();
 for(int s=0;s<(corta?1600:1000)&&EO.tries<12;s++){if(corta&&s%37==0){zero(&EO,sizeof EO);eo_empieza();}if(!eo_paso()){puts("PARADO");break;}}
 printf("intentos %u, miradas %u, reglas:\n%s",EO.tries,miradas,reg);
 regn=0;for(int i=0;i<12;i++){char t[40];sprintf(t,"regla %d",i);regn=eo_mezcla(reg,regn,t,(u32)i);}printf("tope: %d reglas, %u bytes\n",cuenta(reg,"\n"),(u32)strlen(reg)==regn?regn:0);
 for(u32 i=0;i<en_n;i++)en_has[i]=0;zero(&EO,sizeof EO);disk_n=0;eo_empieza();printf("sin fotos: %d\n",eo_paso());return 0;}
