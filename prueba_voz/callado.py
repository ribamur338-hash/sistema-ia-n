# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""callado.py CARPETA CLANG: builds heard() of acceso.c on the Lenovo with man.c's system and says callado.txt to it.
Lines: "+N" seconds; "~TEXT" what she is saying now (heard over it from then on, "~" alone: silence); the rest, what is heard."""
import sys,subprocess
from pathlib import Path
O=Path(sys.argv[1]);H=Path(__file__).parent;N=H.parent/'nucleo2/modulos'
a=(N/'acceso/acceso.c').read_text('utf-8');i=a.index('static void heard(');b=a[i:a.index('\n}\n',i)+3]
c=(H/'callado.c').read_text('utf-8')+r'''
static struct{int boton,ia_manda,cerrar,nuevo;char oido[600],pregunta[600];}X;struct Ia{int version,cargada,respondiendo,parar;};static struct Ia A={4,0,0,0};
static struct Ia*ia(void){return iaon?(A.cargada=1,&A):0;}
static u64 kt(void){return T0;}static struct{u64(*ticks)(void);}KK_={kt},*K=&KK_;
static int dime_q;static u64 dime;static u32 encima;static char dicho[1024];static void e9(const char*t){(void)t;}static void copy(char*d,u32 n,const char*s){snprintf(d,n,"%s",s);}
static int talking(void){return encima==2;}static void cede(void){}static void to437(const char*a,char*b,u32 n){snprintf(b,n,"%s",a);printf("   A LA IA: %s\n",a);}
'''+b+r'''
int main(int c,char**v){static char l[600];FILE*f=fopen(v[1],"rb");while(fgets(l,600,f)){l[strcspn(l,"\r\n")]=0;if(!l[0])continue;
 if(l[0]=='+'){T0+=atoi(l+1)*1000;continue;}if(l[0]=='~'){copy(dicho,1024,l+1);encima=l[1]?2:0;continue;}if(l[0]=='#'){iaon=atoi(l+1);puts(iaon?"== con IA":"== sin IA");X.ia_manda=iaon;continue;}
 T0+=3000;printf("> %s\n",l);heard(l);}return 0;}'''
(O/'callado_.c').write_text(c,'utf-8')
r=subprocess.run([sys.argv[2],'-w','-O1','-I',str(H),'-I',str(N/'acceso'),'-I',str(N),'-o',str(O/'callado.exe'),str(O/'callado_.c')],capture_output=True,text=True);print(r.stderr[:1500])
print(subprocess.run([str(O/'callado.exe'),str(H/'callado.txt')],capture_output=True).stdout.decode('utf-8','replace'))
