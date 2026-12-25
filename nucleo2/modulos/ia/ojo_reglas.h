/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The eye's practice with no end (2026-12-24, user: "coder y el ojo practicaran horas y horas"; "lo entrenaremos alli y luego
 * le daremos la memoria al portatil"). The same round again gives the same answers, so between rounds it learns something:
 *   0 measure: every taught picture, looked at with the rules it has; 1 think: with one of the worst, its description beside
 *   the right one, it writes ONE general rule; 2 try: the pictures again with that rule too. It is kept only if the others
 *   (not the picture it came from) come out better, by more than one point on average; clearly worse after eight, it is left.
 * Kept rules: IA/Vision/reglas.txt, sent with the question each time it looks at a picture (vista.h, ia.c). What was tried:
 * IA/Vision/reglas_probadas.txt. Where it was, to go on after a restart: IA/Vision/practica_estado.bin.
 * Here only the decisions, one picture each call; eo_*() is the rest (entrena.h; the test, prueba_voz/../oido, stubs). */
#define EO_MAGIC 0x314a4f45u
#define EO_REGLAS 8u
#define EO_LARGO 230u
struct EoEst{u32 magic,key,n,tries,fase,src;s8 base[EN_MAX],now[EN_MAX];char cand[EO_LARGO+30];};
static struct EoEst EO;
/* The rules with one more; full, the one whose turn it is leaves its place. */
static u32 eo_mezcla(char *reg,u32 n,const char *cand,u32 tries){
 u32 lines=0;for(u32 i=0;i<n;i++)lines+=reg[i]=='\n';
 if(lines>=EO_REGLAS){u32 d=tries%lines,i=0;while(d){if(reg[i++]=='\n')d--;}u32 e=i;while(reg[e++]!='\n'){}for(u32 j=e;j<n;j++)reg[i+j-e]=reg[j];n-=e-i;}
 reg[n++]='-';reg[n++]=' ';for(u32 i=0;cand[i];i++)reg[n++]=cand[i];reg[n++]='\n';reg[n]=0;return n;
}
/* What the model wrote, as a rule: its first line without marks; 0 if it is no use. */
static u32 eo_limpia(const char *t,u32 n,char *o){
 u32 i=0,k=0;while(i<n&&(t[i]=='\n'||t[i]==' '||t[i]=='-'||t[i]=='*'||t[i]=='"'||t[i]=='#'||(t[i]>='0'&&t[i]<='9')||t[i]=='.'))i++;
 if(i+1<n&&(u8)t[i]==0xc2&&(u8)t[i+1]==0xab)i+=2;
 for(;i<n&&t[i]!='\n';i++){u8 c=(u8)t[i];if(c=='*'||c=='"'||c=='`'||c=='<'||c=='>')continue;if(c<32)return 0;if(k>=EO_LARGO)return 0;o[k++]=(char)c;}
 while(k&&o[k-1]==' ')k--;o[k]=0;u32 sp=0;for(u32 j=0;j<k;j++)sp+=o[j]==' ';return k>=25&&sp>=4?k:0;
}
/* Σ(now-base) of what is done, without the picture the rule came from. */
static int eo_dif(u32 *c,u32 *was,u32 *is){int d=0;*c=*was=*is=0;for(u32 i=0;i<EO.n;i++)if(en_has[i]&&i!=EO.src&&EO.now[i]>=0&&EO.base[i]>=0){d+=EO.now[i]-EO.base[i];*was+=(u32)EO.base[i];*is+=(u32)EO.now[i];(*c)++;}return d;}
static void eo_nueva(u32 fase){for(u32 i=0;i<EN_MAX;i++)EO.now[i]=-1;EO.fase=fase;if(fase!=2)EO.cand[0]=0;}
static void eo_empieza(void){
 u32 key=eo_clave(),had=0;for(u32 i=0;i<en_n;i++)had+=en_has[i];
 if(!eo_lee()||EO.magic!=EO_MAGIC||EO.key!=key||EO.n!=en_n||EO.fase>2){u32 t=EO.magic==EO_MAGIC?EO.tries:0;zero(&EO,sizeof(EO));EO.magic=EO_MAGIC;EO.key=key;EO.n=en_n;EO.tries=t;for(u32 i=0;i<EN_MAX;i++)EO.base[i]=-1;eo_nueva(0);}
 (void)had;
}
/* The picture for the next rule: the worst, then the second worst... */
static u32 eo_peor(void){
 u32 c=0;for(u32 i=0;i<EO.n;i++)c+=en_has[i]&&EO.base[i]>=0;if(!c)return EN_MAX;u32 r=EO.tries%c;static u8 used[EN_MAX];zero(used,sizeof(used));
 for(;;){u32 b=EN_MAX;for(u32 i=0;i<EO.n;i++)if(!used[i]&&en_has[i]&&EO.base[i]>=0&&(b==EN_MAX||EO.base[i]<EO.base[b]))b=i;if(!r--)return b;used[b]=1;}
}
/* One step: a picture looked at, or a rule thought. 0 = nothing to practise with. Stopped by the user, the same comes again. */
static int eo_paso(void){
 if(EO.fase==1){
  u32 i=eo_peor();if(i==EN_MAX){eo_nueva(0);return 1;}
  static char t[1200];int n=eo_piensa(i,t,sizeof(t));if(n<0)return 1;
  EO.src=i;if(!eo_limpia(t,(u32)n,EO.cand)||eo_tengo(EO.cand)){EO.tries++;eo_nueva(1);eo_guarda();return 1;}
  eo_nueva(2);eo_guarda();return 1;}
 u32 i=0;while(i<EO.n&&(!en_has[i]||EO.now[i]>=0))i++;
 if(i<EO.n){int s=eo_mira(i);if(s<0)return 1;EO.now[i]=(s8)(s>99?99:s);
  u32 c,a,b;if(EO.fase==2){int d=eo_dif(&c,&a,&b);if(c>=8&&d<-3*(int)c){eo_apunta(a/c,b/c,c,0);EO.tries++;eo_nueva(1);}}
  eo_guarda();return 1;}
 u32 done=0,sum=0;for(i=0;i<EO.n;i++)if(en_has[i]){done++;sum+=(u32)EO.now[i];}if(!done)return 0;
 if(EO.fase==0){memcpy(EO.base,EO.now,sizeof(EO.base));eo_vuelta(sum/done,done);eo_nueva(1);eo_guarda();return 1;}
 u32 c,a,b;int d=eo_dif(&c,&a,&b),keep=c&&d>(int)c&&eo_queda();
 if(c)eo_apunta(a/c,b/c,c,keep);
 if(keep){memcpy(EO.base,EO.now,sizeof(EO.base));EO.key=eo_clave();eo_vuelta(sum/done,done);}
 EO.tries++;eo_nueva(1);eo_guarda();return 1;
}
