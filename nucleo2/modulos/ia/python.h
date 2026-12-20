/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ---- Python (2026-12-19, user: "python ... para que coder pueda") ----
 * Exercises "Programa Python: ..." in IA/Programacion/programas_py.txt: title, tab, what to write, tab, the cases as a
 * Python list: [("media([1, 2])", 1.5), ...]. The code it writes, with the cases and PY_RUN behind, goes to the disk and
 * Python 3.12 for Linux (python/py, linux/hacer_python.py) runs it under LINUX.MOD, 20 s at most. Included by programa.h. */
#define PROG_PY_LIST "IA/Programacion/programas_py.txt"
#define PY_SRC "IA/Lab/prog.py"
#define PY_OUT "IA/Lab/salida_py.txt"
static const char PY_RUN[]="\n_mal=0\nfor _t,_e in _casos:\n    try: _r=eval(_t)\n    except Exception as _x:\n"
 "        _mal+=1;print('FALLO',_t,'da error',type(_x).__name__+':',_x);continue\n"
 "    if _r!=_e or isinstance(_r,bool)!=isinstance(_e,bool):\n"
 "        _mal+=1;print('FALLO',_t,'debia dar',repr(_e),'y dio',repr(_r))\n"
 "print('CASOS MAL' if _mal else 'CASOS BIEN')\n";
/* The end of what it wrote is kept: there are the cases and the error. 0: no Python on the disk, or LINUX.MOD busy. */
static int py_run(const char *code,u32 cn,const char *cases,u32 xn,char *res,u32 cap,u32 *rn){
 *rn=0;res[0]=0;if(!au_has("python/py"))return 0;
 for(u32 w=0;K->find("linux.ocupado");w++){if(w>=600)return 0;LET_IN(K->dormir(100));}
 static char all[66000];if(cn>PROG_OUT)cn=PROG_OUT;if(xn>8000)xn=8000;
 u32 n=cn;memcpy(all,code,cn);n=fmt_s(all,n,"\n\n_casos=");memcpy(all+n,cases,xn);n+=xn;n=fmt_s(all,n,PY_RUN);
 au_write(PY_SRC,all,n);au_write(PY_OUT,"",0);
 LET_IN(K->run("linux",">" PY_OUT " !20 python/py " PY_SRC));
 n=au_read(PY_OUT,all,sizeof(all)-1);
 if(!n)n=fmt_s(all,0,"(no salio nada: LINUX.MOD no pudo ejecutar Python)");
 u32 at=n>cap-1?n-(cap-1):0;while(at<n&&at&&(all[at]&0xc0)==0x80)at++;
 memcpy(res,all+at,n-at);res[n-at]=0;*rn=n-at;return 1;
}
static int py_good(const char *res,u32 rn){return has_text(res,rn,"CASOS BIEN")&&!has_text(res,rn,"FALLO ")&&has_text(res,rn,"[programa terminado, codigo 0]");}
/* The first ```python (```python3, ```py) block of r. */
static int py_block(const char *r,u32 rl,u32 *st,u32 *en){
 u32 s=0;
 for(u32 i=0;i+5<rl&&!s;i++)if(r[i]=='`'&&r[i+1]=='`'&&r[i+2]=='`'){u32 j=i+3;
  if(j+6<rl&&(same_n(r+j,"python",6)||same_n(r+j,"Python",6)))j+=6;else if(j+2<rl&&same_n(r+j,"py",2))j+=2;else continue;
  if(j<rl&&r[j]=='3')j++;while(j<rl&&r[j]==' ')j++;
  if(j<rl&&r[j]=='\r')j++;if(j<rl&&r[j]=='\n')s=j+1;}
 if(!s)return 0;u32 e=s;while(e+2<rl&&!(r[e]=='`'&&r[e+1]=='`'&&r[e+2]=='`'))e++;
 if(e+2>=rl||e<=s)return 0;*st=s;*en=e;return 1;
}
/* As prog_one_cp: 1 solved, 2 not solved, 3 no Python / LINUX.MOD busy, -1 stopped. */
static int prog_one_py(const char *title,u32 tn,const char *task,u32 sn,const char *cases,u32 xn,const char *notes,u32 nn,char *prompt,char *out,char *res){
 u32 base=fmt_s(prompt,0,"Escribe en Python ");memcpy(prompt+base,task,sn);base+=sn;
 base=fmt_s(prompt,base,".\nSe comprobara con estos casos (la llamada y lo que tiene que dar):\n");{u32 w=xn<900?xn:900;memcpy(prompt+base,cases,w);base+=w;}
 base=fmt_s(prompt,base,"\nTrabaja con cuidado: 1) di en una o dos frases como lo vas a hacer y que casos especiales hay; 2) sigue a mano uno de los casos y comprueba que da lo esperado; 3) da el codigo completo en un bloque ```python, con el nombre exacto que se pide, sin ejemplos de uso, sin input() y solo con la biblioteca estandar.\n");
 if(nn){base=fmt_s(prompt,base,"Apuntes que te pueden servir:\n");memcpy(prompt+base,notes,nn);base+=nn;}
 prompt[base]=0;
 const char *last_code="(sin bloque de codigo)";u32 last_cn=22,last_rn=0;res[0]=0;
 for(u32 tries=0;tries<PROG_TRIES;tries++){prog_vary=prog_round||tries>=PROG_FRESH;
  if(tries==PROG_FRESH){u32 k=fmt_s(prompt,base,"\nYa lo has intentado varias veces corrigiendo el mismo codigo y no sale. Empieza de cero con otra forma distinta y mas sencilla.\n");prompt[k]=0;}
  u32 on=0;int r=prog_gen(prompt,out,PROG_OUT,&on);if(r<=0)return r<0?-1:0;
  u32 st,en,k;
  if(!py_block(out,on,&st,&en)){
   last_code=on?out:"(respuesta vacia)";last_cn=on?on:17;last_rn=fmt_s(res,0,"sin bloque ```python");res[last_rn]=0;prog_now(title,tn,tries,on,res,last_rn);
   k=fmt_s(prompt,base,S->prog_cut?"\nTu respuesta se corto por larga. Da solo el codigo en un bloque ```python, corto y sin explicaciones.\n":"\nNo has dado el codigo en un bloque ```python. Hazlo asi.\n");prompt[k]=0;continue;}
  u32 cn=en-st,rn=0;
  if(!py_run(out+st,cn,cases,xn,res,1200,&rn))return 3;
  last_code=out+st;last_cn=cn;last_rn=rn;prog_now(title,tn,tries,on,res,rn);
  if(py_good(res,rn)){prog_keep(title,tn,task,sn,"Python","python",out+st,cn);return 1;}
  k=fmt_s(prompt,base,"\nTu codigo anterior era:\n```python\n");u32 keep=cn<3000?cn:3000;memcpy(prompt+k,out+st,keep);k+=keep;
  k=fmt_s(prompt,k,"```\nAl ejecutarlo con los casos salio:\n");u32 rk=rn<700?rn:700;memcpy(prompt+k,res+rn-rk,rk);k+=rk;
  k=fmt_s(prompt,k,"\nPiensa por que sale eso (sigue tu codigo a mano con ese caso), di en una frase cual es el fallo y corrigelo.\n");prompt[k]=0;
  if(tries+1==PROG_FRESH){k=fmt_s(prompt,base,"\n");prompt[k]=0;}
 }
 prog_log(title,tn,last_code,last_cn,res,last_rn);
 return 2;
}
/* "ia tcc python": a right and a wrong program through it, without the model. */
static int py_test(char *res,u32 cap){
 static const char good[]="def media(l):\n    return sum(l) / len(l) if l else 0\n",bad[]="def media(l):\n    return sum(l) / len(l)\n",cases[]="[(\"media([1, 2])\", 1.5), (\"media([])\", 0)]";
 static char b[1200];u32 rn=0;if(!py_run(good,sizeof(good)-1,cases,sizeof(cases)-1,b,sizeof(b),&rn))return 0;
 u32 n=fmt_s(res,0,py_good(b,rn)?"Python bien hecho: aceptado\n":"Python bien hecho: RECHAZADO\n");if(n+rn+80<cap){memcpy(res+n,b,rn);n+=rn;res[n]=0;}
 if(!py_run(bad,sizeof(bad)-1,cases,sizeof(cases)-1,b,sizeof(b),&rn))return 0;
 n=fmt_s(res,n,py_good(b,rn)?"\nPython con fallo: ACEPTADO\n":"\nPython con fallo: rechazado\n");if(n+rn+1<cap){memcpy(res+n,b,rn);n+=rn;}
 res[n]=0;return 1;
}
