/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Programming: the AI's own library and practice (user, 2026-11-19: "dale bibliotecas de programacion y que vaya
 * aprendiendo"). Files on the data disk:
 *   IA/Programacion/*.txt           notes: byte 1, title, tab, source, newline, text (biblioteca_programacion/)
 *   IA/Programacion/ejercicios.txt  one exercise a line: title, tab, what to write, tab, a JavaScript test that
 *                                   prints OK when the code is right
 *   IA/Programacion/Ejemplos/*.txt  what it solved by itself: the exercise, its code, the test it passed
 * A programming question gets the closest notes and solved examples before it is answered. Practice ("ia practica",
 * and a few exercises each time it studies by itself) has the programming model write each exercise, runs it with
 * the browser's JavaScript engine against the test, and keeps what passes; what fails gets two more tries with the
 * error in view. Nothing it writes is ever run outside that engine. */
#define PROG_DIR "IA/Programacion/"
#define PROG_EXAMPLES "IA/Programacion/Ejemplos/"
#define PROG_LIST "IA/Programacion/ejercicios.txt"
#define PROG_BYTES (8u << 20)
#define PROG_NOTE 2400u
#define PROG_LISTS "IA/Programacion/ejercicios" /* ejercicios.txt, then ejercicios2.txt ... ejercicios1000.txt: each new
                                                      level is a new number, so nothing on the HP is ever overwritten */
#define PROG_LAST_LIST 1000u     /* 2026-12-18 (user: "hazle que lea hasta mil"); were 9 */
#define PROG_LIST_BYTES (4u << 20)   /* 2026-12-18: all the lists together, taken from the AI's memory (were 512 KiB) */
#define PROG_OUT 8192u
#define PROG_PER_SESSION 5u
#define PROG_LOG "IA/Registro/practica.txt"
#define PROG_LOG_BYTES 65536u
#define PROG_TRIES 8u   /* tries per exercise (2026-12-01; were 5) */
#define PROG_FRESH 4u   /* after these, a fresh start with another way */
/* What failed and why, for whoever improves the library: the exercise, its last code and what the test said. */
static void prog_log(const char *title,u32 tn,const char *code,u32 cn,const char *res,u32 rn){
 static char lg[PROG_LOG_BYTES];u32 n=au_read(PROG_LOG,lg,sizeof(lg));if(n>PROG_LOG_BYTES-12000)n=0;
 n=fmt_s(lg,n,"== No resuelto: ");memcpy(lg+n,title,tn);n+=tn;n=fmt_s(lg,n,"\n");
 u32 c=cn<6000?cn:6000;memcpy(lg+n,code,c);n+=c;n=fmt_s(lg,n,"\n-- Resultado: ");u32 r=rn<1500?rn:1500;memcpy(lg+n,res,r);n+=r;n=fmt_s(lg,n,"\n\n");
 au_write(PROG_LOG,lg,n);
}

/* The programming model could not load: why, in the practice log, where it can be read by servicio. */
static void prog_why(void){
 static u32 said;if(said>=3)return;said++;
 static char lg[PROG_LOG_BYTES];u32 n=au_read(PROG_LOG,lg,sizeof(lg));if(n>PROG_LOG_BYTES-600)n=0;
 n=fmt_s(lg,n,"== Sin modelo de programacion: ");n=fmt_s(lg,n,code_why[0]?code_why:"esta apagado (boton Coder de Inicio)");
 n=fmt_s(lg,n,"\n   memoria de la IA ");n=fmt(lg,n,ia_reserved()>>20);n=fmt_s(lg,n," MiB, en uso ");n=fmt(lg,n,ia_used()>>20);n=fmt_s(lg,n," MiB; principal ");n=fmt_s(lg,n,S->loaded?S->name:"ninguno");n=fmt_s(lg,n," (");n=fmt(lg,n,S->file_bytes>>20);n=fmt_s(lg,n," MiB)\n\n");
 au_write(PROG_LOG,lg,n);
}
/* 2026-12-02 ("Cambiar de base" kept as solved with parseInt, which its task forbids; the test cannot see it): the word of
 * "sin usar A ni B" that the code uses, into w (its length; 0 if none). Methods (sort, indexOf, toString with a base)
 * count only after a dot, the rest only called, after new or with a dot behind; // comments do not count. */
static int prog_idc(char c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='$';}
static int prog_is(const char *a,u32 n,const char *w){u32 m=0;while(w[m])m++;return m==n&&same_n(a,w,n);}
static u32 prog_banned(const char *t,u32 tn,const char *c,u32 cn,char *w){
 for(u32 i=0;i+9<tn;i++)if(same_n(t+i,"sin usar ",9)){
  for(u32 j=i+9;j<tn&&t[j]!=','&&t[j]!=';'&&t[j]!=')';){
   u32 s=j;while(j<tn&&(prog_idc(t[j])||(t[j]=='.'&&j+1<tn&&prog_idc(t[j+1]))))j++;u32 n=j-s;
   if(!n){j++;continue;}
   if(prog_is(t+s,n,"y"))break;
   if(j<tn&&t[j]=='('){while(j<tn&&t[j]!=')')j++;j++;}
   if(n>40||prog_is(t+s,n,"ni")||prog_is(t+s,n,"con")||prog_is(t+s,n,"base")||prog_is(t+s,n,"la")||prog_is(t+s,n,"expresiones")||prog_is(t+s,n,"regulares"))continue;
   int pot=prog_is(t+s,n,"potencias"),str=prog_is(t+s,n,"toString"),met=str||prog_is(t+s,n,"sort")||prog_is(t+s,n,"indexOf");
   for(u32 k=0;k+1<cn;k++){
    if(c[k]=='/'&&c[k+1]=='/'&&(!k||c[k-1]!=':')){while(k<cn&&c[k]!='\n')k++;continue;}
    int hit=0;
    if(pot)hit=(c[k]=='*'&&c[k+1]=='*'&&(!k||c[k-1]!='/'))||(k+9<cn&&same_n(c+k,"Math.pow(",9));
    else if(k+n<cn&&same_n(c+k,t+s,n)&&!prog_idc(c[k+n])&&(!k||!prog_idc(c[k-1]))){
     u32 e=k+n;while(e<cn&&c[e]==' ')e++;int call=e<cn&&c[e]=='(';
     if(met){hit=k&&c[k-1]=='.'&&call;if(str&&hit){e++;while(e<cn&&c[e]==' ')e++;hit=e<cn&&c[e]!=')';}}
     else hit=call||(e<cn&&c[e]=='.')||(k>=4&&same_n(c+k-4,"new ",4));}
    if(hit){memcpy(w,t+s,n);w[n]=0;return n;}}
  }}
 return 0;
}
/* Kept examples that break their own task are taken out of the memory: not shown as notes, and practised again. */
static void prog_clean(void){
 char *t=(char *)S->prog;u32 n=S->prog_len,o=0;char w[44];
 for(u32 i=0;i<n;){u32 e=i+1;while(e<n&&t[e]!=1)e++;u32 bad=0;
  if(t[i]==1&&e-i>21&&same_n(t+i+1,"Ejercicio resuelto: ",20)){
   u32 a=i;while(a+16<e&&!same_n(t+a,"\nEn JavaScript, ",16))a++;
   if(a+16<e){a+=16;u32 z=a;while(z+16<e&&!same_n(t+z,":\n```javascript\n",16))z++;if(z+16<e)bad=prog_banned(t+a,z-a,t+z+16,e-z-16,w);}}
  if(!bad){for(u32 k=i;k<e;k++)t[o++]=t[k];}
  i=e;}
 S->prog_len=o;
}
/* 2026-12-13: a guide (plain text, not notes: IA/Programacion/qbasic_guia.txt, qbasic_avanzada.txt) is read as one note
 * per chapter (lines starting "# ", "== " or "--- "), titled "NOMBRE: chapter", so a question finds the chapter it needs.
 * The file was just read at S->prog+S->prog_len; it is moved to the end of the buffer and copied back with the titles. */
static void prog_guide(const char *name,u32 b){
 u8 *t=S->prog;u32 at=S->prog_len;u32 nb=0;while(name[nb])nb++;
 u32 st=0;for(u32 i=0;i<nb;i++)if(name[i]=='/')st=i+1;u32 en=nb;if(en>st+4&&name[en-4]=='.')en-=4;
 /* the exercise lists are not notes */
 if((en-st==7&&same_n(name+st,"modulos",7))||(en-st>=10&&same_n(name+st,"programas_",10)))return;
 if(PROG_BYTES-at<2*b+8192)return;          /* no room: the guide is left out */
 u32 src=PROG_BYTES-b;for(u32 i=b;i-->0;)t[src+i]=t[at+i];
 u32 o=at;int head=0;
 for(u32 i=0;i<b;){u32 e=i;while(e<b&&t[src+e]!='\n')e++;const u8 *l=t+src+i;u32 ln=e-i;if(ln&&l[ln-1]=='\r')ln--;
  u32 h=ln>2&&l[0]=='#'&&l[1]==' '?2:ln>3&&l[0]=='='&&l[1]=='='&&l[2]==' '?3:ln>4&&l[0]=='-'&&l[1]=='-'&&l[2]=='-'&&l[3]==' '?4:0;
  if(o+ln+nb+16>src)break;
  if(h||!head){t[o++]=1;for(u32 j=st;j<en;j++)t[o++]=(u8)name[j];t[o++]=':';t[o++]=' ';
   if(h)for(u32 j=h;j<ln;j++)t[o++]=l[j];else{const char *x="principio";while(*x)t[o++]=(u8)*x++;}
   t[o++]='\t';for(u32 j=st;j<en;j++)t[o++]=(u8)name[j];t[o++]='\n';head=1;if(h){i=e+1;continue;}}
  for(u32 j=0;j<ln;j++)t[o++]=l[j];t[o++]='\n';i=e+1;}
 S->prog_len=o;
}
static int prog_load(void){
 if(S->prog_ok)return 1;if(!S->prog)S->prog=raw_alloc(PROG_BYTES);if(!S->prog)return 0;S->prog_len=0;
 struct Disk d;if(!disk_open(&d))return 0;int ok=0;
 if(super_ok(&d)&&dir_load(&d)){ok=1;
  for(u32 k=0;k<DS->total&&ok;k++){if(!DIR[k].used||!has_prefix(DIR[k].name,PROG_DIR)||has_prefix(DIR[k].name,PROG_LISTS))continue;u64 b=DIR[k].bytes;
   if(!b||S->prog_len+b+1>PROG_BYTES)continue;if(!file_get(&d,k,S->prog+S->prog_len,b)){ok=0;break;}
   if(S->prog[S->prog_len]!=1){prog_guide(DIR[k].name,(u32)b);continue;}
   S->prog_len+=(u32)b;if(S->prog[S->prog_len-1]!='\n')S->prog[S->prog_len++]='\n';}}
 disk_close(&d);if(ok)prog_clean();S->prog_ok=(u32)ok;return ok;
}
/* The two entries that best match the question, whole (code does not split into paragraphs), into o. */
/* ---- The manuals (user, 2026-12-02: "es importante que le des posibilidad de consultar cuestiones tecnicas complejas
 * como manuales de firmware") ---- Cards of the library titled "Manual: NAMES (other words)". prog_notes leaves out the words
 * under 4 letters, and here they are the names (PCI, MSR, GDT): its own search, by whole words. A name counts 8, another
 * word of the title 3, the body 1. The best card with at least "need", into o. */
static u32 man_words(const u8 *t,u32 n,const char *w,u32 wn){
 for(u32 i=0,st;i<n;){u32 k=0,ok=1;while(i<n){u8 c=fold_at(t+i,n-i,&st);if(!c)break;if(k>=wn||(u8)w[k]!=c)ok=0;k++;i+=st;}if(k==wn&&ok)return 1;while(i<n&&!fold_at(t+i,n-i,&st))i+=st;}
 return 0;
}
static u32 man_find(const u8 *q,u32 qn,u32 need,char *o,u32 cap){
 static const char stop[]=" de la el en un los las que con por una del al es se para como su no si mi me lo le ya yo tu and the to of is in on ";
 char w[12][16];u32 wl[12],c=0;if(!prog_load())return 0;
 for(u32 i=0,st;i<qn&&c<12;){u32 k=0;while(i<qn){u8 x=fold_at(q+i,qn-i,&st);if(!x)break;if(k<15)w[c][k++]=(char)x;i+=st;}
  if(k>=2){u32 skip=0;for(u32 s=0;stop[s+k+1]&&!skip;s++)if(stop[s]==' '&&same_n(stop+s+1,w[c],k)&&stop[s+k+1]==' ')skip=1;if(!skip)wl[c++]=k;}
  while(i<qn&&!fold_at(q+i,qn-i,&st))i+=st;}
 const u8 *t=S->prog;u32 n=S->prog_len,at=0,end=0,best=0;
 for(u32 i=0;i<n;){u32 e=i+1;while(e<n&&t[e]!=1)e++;
  if(t[i]==1&&e-i>12&&same_n((const char *)t+i+1,"Manual: ",8)){u32 a=i+9,p=a,z;while(p<e&&t[p]!='('&&t[p]!='\t')p++;z=p;while(z<e&&t[z]!='\t')z++;
   u32 s=0;for(u32 k=0;k<c;k++)s+=man_words(t+a,p-a,w[k],wl[k])?8:man_words(t+p,z-p,w[k],wl[k])?3:man_words(t+z,e-z,w[k],wl[k])?1:0;
   if(s>best){best=s;at=i+1;end=e;}}
  i=e;}
 if(!best||best<need)return 0;u32 k=end-at;if(k>cap)k=cap;memcpy(o,t+at,k);return k;
}
static u32 tool_manual(const u8 *q,u32 qn,char *o,u32 cap){u32 k=man_find(q,qn,3,o,cap);return k?k:fmt_s(o,0,"No hay ficha de manual sobre eso. No inventes los datos: di que no los tienes.");}
static u32 prog_notes(const char *q,char *o,u32 cap){
 if(!prog_load()||!S->prog_len)return 0;
 u8 uq[512];u32 un=line_utf8(q,(char *)uq,sizeof(uq));char w[Q_WORDS][Q_LEN];u32 count=q_words(uq,un,w);if(!count)return 0;
 u32 bat[2]={0,0},bend[2]={0,0},bsc[2]={0,0};const u8 *t=S->prog;u32 n=S->prog_len,need=(count+1)/2;
 for(u32 i=0;i<n;){if(t[i]!=1){i++;continue;}u32 e=i+1;while(e<n&&t[e]!=1)e++;if(e-i>12&&same_n((const char *)t+i+1,"Manual: ",8)){i=e;continue;}u32 nl=i;while(nl<e&&t[nl]!='\n')nl++;
  u32 th=q_hits(t+i+1,nl-i-1,w,count),bh=q_hits(t+i,e-i,w,count),score=bits(th)*3+bits(bh)*2;
  if(bits(bh)>=need&&score){for(u32 b=0;b<2;b++)if(score>bsc[b]){if(!b){bat[1]=bat[0];bend[1]=bend[0];bsc[1]=bsc[0];}bat[b]=i;bend[b]=e;bsc[b]=score;break;}}
  i=e;}
 u32 k=0;
 for(u32 b=0;b<2&&bsc[b];b++){const u8 *h=t+bat[b]+1;u32 tab=0;while(h[tab]!='\t'&&h[tab]!='\n')tab++;u32 nl=tab;while(h[nl]!='\n')nl++;
  u32 body=bend[b]-(bat[b]+1+nl+1),room=cap/2>tab+8?cap/2-tab-8:0;if(body>room)body=room;
  while(body&&(h[nl+1+body]&0xc0)==0x80)body--;
  if(k+tab+body+8>cap)break;
  o[k++]='[';memcpy(o+k,h,tab);k+=tab;o[k++]=']';o[k++]='\n';memcpy(o+k,h+nl+1,body);k+=body;o[k++]='\n';}
 return k;
}
/* Asked about itself as a programmer ("en que lenguajes programas"): the programming model gets who it is. */
static int prog_self(const char *q){
 static const char w[][14]={"programas","sabes program","puedes progra","lenguajes sab","lenguajes con","que lenguajes","qu\x82 lenguajes","lenguajes usa","lenguajes dom"};
 return words_in(q,w,sizeof(w)/sizeof(w[0]));
}
static u32 prog_self_note(char *o,u32 k){
 return fmt_s(o,k,"(Datos ciertos sobre ti: eres la IA de programacion de Sistema IA Ñ, un sistema operativo hecho desde cero por tu usuario, y funcionas en este ordenador con el modelo Qwen2.5-Coder. Escribes codigo en cualquier lenguaje comun (JavaScript, Python, C, C++, Java, C#, HTML, CSS, SQL y otros). El JavaScript que escribas en un bloque ```javascript se ejecuta aqui mismo y su resultado aparece debajo; practicas tambien modulos de Sistema IA Ñ en C, que se compilan y se prueban en una maquina virtual del ordenador Lenovo; practicas tambien Python, que se ejecuta aqui con Python 3.12 para Linux (en la consola: linux python/py ARCHIVO). Contesta sobre ti con esto.)\n");
}
/* The first ```javascript (or ```js) block of r: its start and end. */
/* 2026-12-01 (Agenda: its first block was only the usage example, "Agenda is not defined"): the first block that
 * defines something (function, class or =>); the first block of all when none does. */
/* 2: a named function or a class; 1: only arrows (a usage example passes "function(v)" or "v=>" callbacks). */
static int js_defines(const char *r,u32 s,u32 e){
 int best=0;
 for(u32 i=s;i<e;i++){
  if(i+10<=e&&same_n(r+i,"function ",9)&&((r[i+9]|32)>='a'&&(r[i+9]|32)<='z'))return 2;
  if(i+7<=e&&same_n(r+i,"class ",6)&&(i==s||r[i-1]=='\n'||r[i-1]==' '||r[i-1]==';'))return 2;
  if(i+2<=e&&r[i]=='='&&r[i+1]=='>')best=1;}
 return best;
}
static int js_block(const char *r,u32 rl,u32 *st,u32 *en){
 int got=0,score=0;
 for(u32 i=0;i+5<rl;i++)if(r[i]=='`'&&r[i+1]=='`'&&r[i+2]=='`'){u32 j=i+3,s=0;
  if(j+10<rl&&same_n(r+j,"javascript",10))j+=10;else if(j+2<rl&&same_n(r+j,"js",2))j+=2;else continue;
  if(j<rl&&r[j]=='\r')j++;if(j<rl&&r[j]=='\n')s=j+1;if(!s)continue;
  u32 e=s;while(e+2<rl&&!(r[e]=='`'&&r[e+1]=='`'&&r[e+2]=='`'))e++;
  /* Cut before its end (2026-12-02): if it was the code, the test quoted above it is not taken in its place. */
  if(e+2>=rl){if(js_defines(r,s,rl)>score)return 0;break;}
  if(e<=s)break;
  int d=js_defines(r,s,e);
  if(!got||d>score){*st=s;*en=e;got=1;score=d;}
  if(d==2)return 1;
  i=e+2;}
 return got;
}
/* ---- The lab on the Lenovo (2026-11-28, user: "que la ia coder se pueda conectar al lenovo y practicar con qemu") ----
 * A C module is sent to nucleo2/laboratorio/laboratorio.py on the Lenovo, which compiles it, boots it in QEMU (no
 * network, no service key) and gives back what it wrote. Exercises "C: ..." (IA/Programacion/modulos.txt): title,
 * tab, what to write, tab, the text its output must hold. */
#define LAB_HOST "192.168.1.41"
#define LAB_PORT 8770u
#define PROG_C_LIST "IA/Programacion/modulos.txt"
/* 1 answered (res holds it), 0 the lab does not answer. */
static char lab_host[20]=LAB_HOST;   /* "ia laboratorio IP" changes it (in QEMU: 192.168.1.1, the host) */
static int lab_run(const char *code,u32 cn,char *res,u32 cap,u32 *rn){
 *rn=0;struct Red *r=red_service();if(!r)return 0;
 int s;LET_IN(s=r->conectar(lab_host,LAB_PORT));if(s<0)return 0;
 static char req[PROG_OUT+256];u32 k=fmt_s(req,0,"POST /modulo HTTP/1.0\r\nHost: laboratorio\r\nContent-Length: ");k=fmt(req,k,cn);k=fmt_s(req,k,"\r\n\r\n");
 if(cn>PROG_OUT)cn=PROG_OUT;memcpy(req+k,code,cn);k+=cn;
 u32 sent=0;u64 t=CLOCK;
 while(sent<k){int q;LET_IN(q=r->enviar(s,(const u8 *)req+sent,k-sent));if(q<0)break;sent+=(u32)q;if(!q){if(CLOCK-t>3000){break;}LET_IN(K->dormir(5));}}
 static char ans[8192];u32 got=0;t=CLOCK;
 for(;;){int q;LET_IN(q=r->recibir(s,(u8 *)ans+got,sizeof(ans)-1-got));if(q<0)break;if(q>0){got+=(u32)q;t=CLOCK;if(got>=sizeof(ans)-1)break;}else{if(CLOCK-t>9000)break;LET_IN(K->dormir(10));}}
 LET_IN(r->cerrar(s));ans[got]=0;
 u32 b=0;while(b+3<got&&!(ans[b]=='\r'&&ans[b+1]=='\n'&&ans[b+2]=='\r'&&ans[b+3]=='\n'))b++;if(b+3>=got)return 0;b+=4;
 u32 n=got-b;if(n>cap-1)n=cap-1;memcpy(res,ans+b,n);res[n]=0;*rn=n;return 1;
}
/* "ia laboratorio": a fixed module through the lab, to see the link work. */
static void cmd_lab(const char *a){
 if(*a){u32 n=0;while(a[n]&&a[n]!=' '&&n<19){lab_host[n]=a[n];n++;}lab_host[n]=0;}
 static const char code[]="u64 mod_main(const struct Kapi *k, const char *args) {\n (void)args; u64 s = 0;\n for (u64 i = 1; i <= 100; i++) s += i;\n k->print(\"Laboratorio: suma de 1 a 100 = \"); k->print_dec(s); k->print(\"\\n\");\n return 0;\n}\n";
 static char res[1300];u32 rn=0;text("IA: probando el laboratorio del Lenovo (");text(lab_host);text(")...\n");
 if(!lab_run(code,sizeof(code)-1,res,sizeof(res),&rn)){text("IA: el laboratorio no contesta (en el Lenovo: python laboratorio.py)\n");return;}
 text(res);text("\n");
}
/* ---- The C lab on the HP itself (2026-12-13, user: "ponerle un laboratorio de c en el hp") ----
 * tcc (TinyCC, on the data disk as tcc/...) through LINUX.MOD: "linux >ARCHIVO !SEGUNDOS tcc/tcc -run prog.c" compiles
 * and runs the program in memory and leaves all it wrote, its compile errors and "[programa terminado, codigo N]" in
 * ARCHIVO. Exercises "Programa C: ..." (IA/Programacion/programas_c.txt): title, tab, what to write, tab, the text its
 * output must hold. */
#define PROG_CP_LIST "IA/Programacion/programas_c.txt"
#define TCC_SRC "IA/Lab/prog.c"
#define TCC_OUT "IA/Lab/salida.txt"
static int au_has(const char *name){struct Disk d;int k=0;if(!disk_open(&d))return 0;if(super_ok(&d)&&dir_load(&d))k=dir_find(name)!=DISCO_NADA;disk_close(&d);return k;}
/* 1 ran (res holds what came out, cut to cap), 0 no tcc on the disk or LINUX.MOD busy for a minute. */
static int tcc_run(const char *code,u32 cn,char *res,u32 cap,u32 *rn){
 *rn=0;res[0]=0;if(!au_has("tcc/tcc"))return 0;
 for(u32 w=0;K->find("linux.ocupado");w++){if(w>=600)return 0;LET_IN(K->dormir(100));}
 au_write(TCC_SRC,code,cn);au_write(TCC_OUT,"",0);
 LET_IN(K->run("linux",">" TCC_OUT " !10 tcc/tcc -run " TCC_SRC));
 static char all[66000];u32 n=au_read(TCC_OUT,all,sizeof(all)-1);
 if(!n){n=fmt_s(all,0,"(no salio nada: LINUX.MOD no pudo ejecutar tcc)");}
 if(n>cap-1)n=cap-1;memcpy(res,all,n);res[n]=0;*rn=n;return 1;
}
/* "ia tcc": a fixed program through tcc in a task of its own (as the practice runs it), to see the link work. */
static volatile u32 tcc_test_done;static char tcc_test_res[2600];
static int modlab_run(const char *code,u32 cn,char *res,u32 cap,u32 *rn);
static u32 tcc_test_mod;   /* "ia tcc modulo": a fixed module through the module lab (2026-12-14) */
static int py_test(char *res,u32 cap);
static void tcc_test_task(void *arg){(void)arg;
 if(tcc_test_mod==2){if(!py_test(tcc_test_res,sizeof(tcc_test_res)))fmt_s(tcc_test_res,0,"IA: no hay Python en el disco de datos (python/py), o LINUX.MOD esta ocupado\n");tcc_test_done=1;return;}
 static const char code[]="#include <stdio.h>\nint main(void){int s=0;for(int i=1;i<=100;i++)s+=i;printf(\"tcc en el HP: suma de 1 a 100 = %d\\n\",s);return 0;}\n";
 static const char mod[]="u64 mod_main(const struct Kapi *k, const char *args) {\n (void)args; u64 s = 0;\n for (u64 i = 1; i <= 100; i++) s += i;\n k->print(\"Laboratorio de modulos del HP: suma de 1 a 100 = \"); k->print_dec(s); k->print(\"\\n\");\n return 0;\n}\n";
 u32 rn=0;if(!(tcc_test_mod?modlab_run(mod,sizeof(mod)-1,tcc_test_res,sizeof(tcc_test_res),&rn):tcc_run(code,sizeof(code)-1,tcc_test_res,sizeof(tcc_test_res),&rn)))fmt_s(tcc_test_res,0,"IA: no hay tcc en el disco de datos (tcc/tcc), o LINUX.MOD esta ocupado\n");
 tcc_test_done=1;}
static void cmd_tcc(const char *a){
 tcc_test_mod=a&&a[0]=='m'?1:a&&a[0]=='p'?2:0;tcc_test_done=0;tcc_test_res[0]=0;text("IA: probando tcc en una tarea aparte...\n");
 if(K->tarea(tcc_test_task,0,16)<0){text("IA: no hay tareas libres\n");return;}
 u64 t=CLOCK;while(!tcc_test_done&&CLOCK-t<3000)LET_IN(K->dormir(50));
 text(tcc_test_done?tcc_test_res:"IA: tcc no ha terminado en 30 s\n");text("\n");
}
/* The first ```c (or ```cpp) block of r. */
static int c_block(const char *r,u32 rl,u32 *st,u32 *en){
 u32 s=0;
 for(u32 i=0;i+5<rl&&!s;i++)if(r[i]=='`'&&r[i+1]=='`'&&r[i+2]=='`'){u32 j=i+3;
  if(j+3<rl&&same_n(r+j,"cpp",3))j+=3;else if(j+1<rl&&(r[j]=='c'||r[j]=='C')&&(r[j+1]=='\n'||r[j+1]=='\r'))j+=1;else continue;
  if(j<rl&&r[j]=='\r')j++;if(j<rl&&r[j]=='\n')s=j+1;}
 if(!s)return 0;u32 e=s;while(e+2<rl&&!(r[e]=='`'&&r[e+1]=='`'&&r[e+2]=='`'))e++;
 if(e+2>=rl||e<=s)return 0;*st=s;*en=e;return 1;
}
static int c_mode;   /* the exercise being practised is a C module */
static int cp_mode;  /* ... or a C program, run with tcc on the HP (2026-12-13) */
static int qb_mode;  /* ... or a QBASIC program, run with QBASIC.MOD (2026-12-13) */
/* The programming model writes, from a fresh conversation, what prompt asks; nothing is shown. 1 done, -1 stopped. */
/* 2026-12-02: always the likeliest word gave the same answer to the same question, so trying a failed exercise again
 * changed nothing. From the fresh start on, and from the second round of the list, one of the 8 likeliest, each with
 * about exp(-2 x its distance to the best). */
static int py_mode;  /* ... or a Python program, run with Python for Linux (2026-12-19, python.h) */
static u32 prog_vary,prog_round;
static u32 prog_pick(const struct Model *m){
 if(!prog_vary)return pick_greedy(m);
 u32 id[8],n=0;float v[8];
 for(u32 i=0;i<m->v.count;i++){float x=m->logits[i];if(n==8&&x<=v[7])continue;u32 j=n<8?n++:7;while(j&&v[j-1]<x){v[j]=v[j-1];id[j]=id[j-1];j--;}v[j]=x;id[j]=i;}
 float w[8],sum=0;for(u32 i=0;i<n;i++){float g=v[0]-v[i],y=g<8.0f?1.0f-g/8.0f:0.0f;y*=y;y*=y;y*=y;y*=y;w[i]=y;sum+=y;}
 static u64 s;s^=tsc();s^=s<<13;s^=s>>7;s^=s<<17;float r=(float)(u32)((s>>40)&0xffffff)/16777216.0f*sum;
 for(u32 i=0;i<n;i++){if(r<w[i])return id[i];r-=w[i];}
 return id[0];
}
/* 2026-12-02: each try read the whole question again (instructions, test and notes), the same as in the try before. The
 * tokens both start with are still in the model's memory, so only the rest is read. prog_seen=0 at each exercise. */
static u32 prog_seen;
static u32 prog_same(const u32 *a,u32 an,const u32 *b,u32 bn){u32 i=0;while(i<an&&i<bn&&a[i]==b[i])i++;return i==bn&&i?i-1:i;}
static int prog_feed(const char *s){
 static u32 was[3072],now[3072];u32 n=tokenize(&S->cur->v,s,m_len(s),now,3072);
 if(!n||n+64>S->cur->n_ctx){prog_seen=0;S->cur->pos=0;return feed(s);}
 u32 at=prog_same(was,prog_seen,now,n);prog_seen=0;S->cur->pos=at;
 for(u32 i=at;i<n;){u32 k=n-i>NB?NB:n-i;if(!forward_batch(S->cur,now+i,k,i+k==n))return bg_mode&&bg_stop?-1:0;i+=k;if(key_pressed())return -1;}
 memcpy(was,now,n*sizeof(u32));prog_seen=n;return 1;
}
static int prog_gen(const char *prompt,char *out,u32 cap,u32 *on){
 /* Its own short system message, not the list of tools: with it, the exercise and up to 1200 tokens of answer did
  * not fit in the 4096 of context and the answer was cut before closing its block (2026-11-20: all of level 2 "sin
  * bloque"). The tools part of the model's memory is overwritten here; code_sys=0 makes sys_ready take it back
  * (from IA/Cache) the next time the programmer answers a question. */
 S->cur=&S->mc;S->cursys=&S->code_sys;calibrate();
 S->cur->pos=0;S->code_sys=0;*on=0;S->prog_cut=0;
 static char p[PROG_OUT+PROG_NOTE+2048];u32 k=fmt_s(p,0,py_mode?
  "<|im_start|>system\nEres un programador experto en Python 3.12. Escribes funciones y clases completas y sencillas, solo con la biblioteca estandar, compruebas los casos limite (listas vacias, ceros, textos vacios) y cuidas el sangrado con 4 espacios. Escribes codigo correcto y completo.<|im_end|>\n<|im_start|>user\n":qb_mode?
  "<|im_start|>system\nEres un programador experto en QBasic (el QBASIC de Sistema IA Ñ, igual que QBasic 1.1 de MS-DOS). Escribes programas completos: variables con sufijo de tipo (% entero, & largo, ! sencillo, # doble, $ cadena) o DIM AS, SUB y FUNCTION declaradas con DECLARE, PRINT con ; y , como en QBasic (los numeros positivos llevan un espacio delante y otro detras). No usas INPUT ni INKEY$: los datos van en el propio programa (variables o DATA). Escribes codigo correcto y completo.<|im_end|>\n<|im_start|>user\n":cp_mode?
  "<|im_start|>system\nEres un programador experto en C estandar (C99). Escribes programas completos con main, usando la biblioteca estandar "
  "(stdio.h, stdlib.h, string.h, math.h, ctype.h...). Compruebas los casos limite, liberas la memoria que pides y no lees de la entrada: los datos van en el propio programa. "
  "Escribes codigo correcto y completo.<|im_end|>\n<|im_start|>user\n":c_mode?
  "<|im_start|>system\nEres un programador experto en C que escribe modulos para Sistema IA Ñ, un sistema operativo de 64 bits hecho desde cero. "
  "Un modulo es un solo archivo C sin biblioteca estandar (no hay printf, malloc, string.h ni #include: los tipos u8 u16 u32 u64 s32 s64 y struct Kapi ya estan definidos). "
  "Su entrada es: u64 mod_main(const struct Kapi *k, const char *args) y devuelve 0. Funciones de k: k->print(const char *texto), k->putc(int c), "
  "k->print_dec(u64 v), k->print_hex(u64 v), k->alloc(u64 paginas) da memoria de paginas de 4096 bytes a cero (0 si no hay), k->free(void *p, u64 paginas), "
  "k->ticks() milisegundos desde el arranque, k->dormir(u64 ms), k->publish(const char *nombre, u64 valor), k->find(const char *nombre). "
  "Escribes codigo correcto y completo.<|im_end|>\n<|im_start|>user\n":
  "<|im_start|>system\nEres un programador experto en JavaScript. Escribes codigo correcto, completo y probado mentalmente antes de darlo.<|im_end|>\n<|im_start|>user\n");
 for(u32 i=0;prompt[i]&&k+64<sizeof(p);i++)p[k++]=prompt[i];
 k=fmt_s(p,k,"<|im_end|>\n<|im_start|>assistant\n");p[k]=0;
 int r=prog_feed(p);if(r<=0)return r<0?-1:0;
 u32 n=0;char o[256];
 for(u32 got=0;got<1200;got++){if(S->cur->pos+2>=S->cur->n_ctx){S->prog_cut=1;break;}if(got==1199)S->prog_cut=1;u32 t=prog_pick(S->cur);if(t==S->cur->v.eos)break;u32 m=detoken(&S->cur->v,t,o,sizeof(o),0);
  if(n+m<cap){memcpy(out+n,o,m);n+=m;}
  if(!forward(S->cur,t,1))break;if(key_pressed())return -1;}
 out[n]=0;*on=n;return 1;
}
static int has_text(const char *t,u32 n,const char *w){u32 m=0;while(w[m])m++;for(u32 i=0;i+m<=n;i++)if(same_n(t+i,w,m))return 1;return 0;}
/* Solved before: its example is in the library already. */
static int prog_solved(const char *title,u32 tn){
 const u8 *t=S->prog;u32 n=S->prog_len;const char *h="\x01" "Ejercicio resuelto: ";u32 hn=0;while(h[hn])hn++;
 for(u32 i=0;i+hn+tn<n;i++)if(same_n((const char *)t+i,h,hn)&&same_n((const char *)t+i+hn,title,tn)&&t[i+hn+tn]=='\t')return 1;
 return 0;
}
/* A solved exercise, kept: in the library on the disk and in memory now. */
static void prog_keep(const char *title,u32 tn,const char *task,u32 sn,const char *lang,const char *fence,const char *code,u32 cn){
 static char ex[PROG_OUT+1500];u32 e=fmt_s(ex,0,"\x01" "Ejercicio resuelto: ");memcpy(ex+e,title,tn);e+=tn;e=fmt_s(ex,e,"\tpractica con ");e=fmt_s(ex,e,S->code_name);e=fmt_s(ex,e,"\nEn ");e=fmt_s(ex,e,lang);e=fmt_s(ex,e,", ");
 memcpy(ex+e,task,sn);e+=sn;e=fmt_s(ex,e,":\n```");e=fmt_s(ex,e,fence);e=fmt_s(ex,e,"\n");if(cn>PROG_OUT)cn=PROG_OUT;memcpy(ex+e,code,cn);e+=cn;e=fmt_s(ex,e,"```\n");
 char name[96];u32 nk=fmt_s(name,0,PROG_EXAMPLES);for(u32 i=0;i<tn&&nk<88;i++){char c=title[i];if(c>='A'&&c<='Z')c=(char)(c+32);name[nk++]=(c>='a'&&c<='z')||(c>='0'&&c<='9')?c:'_';}nk=fmt_s(name,nk,".txt");name[nk]=0;
 au_write(name,ex,e);
 if(S->prog&&S->prog_len+e+1<PROG_BYTES){memcpy(S->prog+S->prog_len,ex,e);S->prog_len+=e;}
}
/* "\\n" in the list (one exercise a line) is a newline (2026-12-13, the C programs' outputs of several lines). */
static const char *want_text(const char *w,u32 n){static char b[320];u32 k=0;for(u32 i=0;i<n&&k<319;i++){if(w[i]=='\\'&&i+1<n&&w[i+1]=='n'){b[k++]='\n';i++;}else b[k++]=w[i];}while(k&&(b[k-1]=='\r'||b[k-1]==' '))k--;b[k]=0;return b;}
#include "modlab.h"
/* A C module through tcc on the HP (modlab.h): 1 ran (res holds what came out), 0 no tcc / LINUX.MOD busy. */
static int modlab_run(const char *code,u32 cn,char *res,u32 cap,u32 *rn){
 for(u32 i=0;i+8<=cn;i++)if(code[i]=='#'){u32 j=i+1;while(j<cn&&(code[j]==' '||code[j]=='\t'))j++;
  if(j+7<=cn&&same_n(code+j,"include",7)){*rn=fmt_s(res,0,"modulo.c: error: no se admite #include: los tipos u8..u64 y struct Kapi ya van delante\n[programa terminado, codigo 1]\n");res[*rn]=0;return 1;}}
 static char all[sizeof(MODLAB_PRE)+PROG_OUT+sizeof(MODLAB_POST)];
 u32 a=sizeof(MODLAB_PRE)-1,b=sizeof(MODLAB_POST)-1;if(cn>PROG_OUT)cn=PROG_OUT;
 memcpy(all,MODLAB_PRE,a);memcpy(all+a,code,cn);memcpy(all+a+cn,MODLAB_POST,b);
 return tcc_run(all,a+cn+b,res,cap,rn);
}
/* A C module exercise, tried in the module lab on the HP (until 2026-12-14 in the Lenovo's QEMU lab). 1 solved, 2 not
 * solved, 3 no tcc / LINUX.MOD busy, -1 stopped. */
static void prog_now(const char *title,u32 tn,u32 tries,u32 on,const char *res,u32 rn);
static int prog_one_c(const char *title,u32 tn,const char *task,u32 sn,const char *want,u32 wn,const char *notes,u32 nn,char *prompt,char *out,char *res,char *run){
 (void)run;
 u32 base=fmt_s(prompt,0,"Escribe un modulo de Sistema IA Ñ en C que ");memcpy(prompt+base,task,sn);base+=sn;
 base=fmt_s(prompt,base,".\nSe compilara y se ejecutara aparte en el laboratorio del HP; lo que escriba con k->print debe contener:");{u32 w=wn<300?wn:300;memcpy(prompt+base,want,w);base+=w;}
 base=fmt_s(prompt,base,"\nPrimero escribe en una o dos frases como lo vas a hacer. Luego da el modulo completo en un bloque ```c, sin #include. Si te falta un dato tecnico (registros, puertos, formatos), contesta solo con una linea CONSULTAR: tema, y te doy la ficha del manual.\n");
 if(nn){base=fmt_s(prompt,base,"Apuntes que te pueden servir:\n");memcpy(prompt+base,notes,nn);base+=nn;}
 prompt[base]=0;
 const char *last_code="(sin bloque de codigo)";u32 last_cn=22,last_rn=0,asks=0;res[0]=0;
 for(u32 tries=0;tries<PROG_TRIES;tries++){prog_vary=prog_round||tries>=PROG_FRESH;
  if(tries==PROG_FRESH){u32 k=fmt_s(prompt,base,"\nYa lo has intentado varias veces corrigiendo el mismo modulo y no sale. Empieza de cero con otra forma distinta y mas sencilla.\n");prompt[k]=0;}
  u32 on=0;int r=prog_gen(prompt,out,PROG_OUT,&on);if(r<=0)return r<0?-1:0;
  u32 st,en,k;
  if(!c_block(out,on,&st,&en)){
   /* It asked for a card: it stays in the question, and this was not a try. Twice at most. */
   u32 a=0;while(a+10<on&&!same_n(out+a,"CONSULTAR:",10))a++;
   if(a+10<on&&asks<2){asks++;a+=10;u32 z=a;while(z<on&&out[z]!='\n')z++;static char card[1300];u32 m=tool_manual((const u8 *)out+a,z-a,card,sizeof(card));
    base=fmt_s(prompt,base,"\nHas consultado el manual:\n");memcpy(prompt+base,card,m);base+=m;base=fmt_s(prompt,base,"\nAhora da el modulo completo en un bloque ```c.\n");prompt[base]=0;tries--;continue;}
   last_code=on?out:"(respuesta vacia)";last_cn=on?on:17;last_rn=fmt_s(res,0,"sin bloque ```c");res[last_rn]=0;prog_now(title,tn,tries,on,res,last_rn);
   k=fmt_s(prompt,base,"\nNo has dado el modulo en un bloque ```c. Hazlo asi.\n");prompt[k]=0;continue;}
  u32 cn=en-st,rn=0;
  if(!modlab_run(out+st,cn,res,1200,&rn))return 3;
  last_code=out+st;last_cn=cn;last_rn=rn;prog_now(title,tn,tries,on,res,rn);
  if(has_text(res,rn,want_text(want,wn))&&has_text(res,rn,"[programa terminado, codigo 0]")){prog_keep(title,tn,task,sn,"C (modulo de Sistema IA Ñ)","c",out+st,cn);return 1;}
  k=fmt_s(prompt,base,"\nTu modulo anterior era:\n```c\n");u32 keep=cn<3000?cn:3000;memcpy(prompt+k,out+st,keep);k+=keep;
  k=fmt_s(prompt,k,"```\nAl compilarlo y ejecutarlo salio: ");u32 rk=rn<600?rn:600;memcpy(prompt+k,res,rk);k+=rk;k=fmt_s(prompt,k,"\nPiensa por que sale eso, di en una frase cual es el fallo y corrigelo.\n");prompt[k]=0;
 }
 prog_log(title,tn,last_code,last_cn,res,last_rn);
 return 2;
}
/* A C program exercise, compiled and run with tcc on the HP. 1 solved, 2 not solved, 3 no tcc / LINUX.MOD busy, -1 stopped. */
static int prog_one_cp(const char *title,u32 tn,const char *task,u32 sn,const char *want,u32 wn,const char *notes,u32 nn,char *prompt,char *out,char *res){
 u32 base=fmt_s(prompt,0,"Escribe un programa en C que ");memcpy(prompt+base,task,sn);base+=sn;
 base=fmt_s(prompt,base,".\nSe compilara con tcc y se ejecutara (sin entrada de teclado, maximo 10 segundos); lo que escriba con printf debe contener: ");{u32 w=wn<300?wn:300;memcpy(prompt+base,want,w);base+=w;}
 base=fmt_s(prompt,base,"\nTrabaja con cuidado: 1) di en una o dos frases como lo vas a hacer; 2) sigue a mano el caso y comprueba que escribe lo pedido, con los mismos espacios y saltos de linea; 3) da el programa completo, con sus #include y su main que devuelve 0, en un bloque ```c.\n");
 if(nn){base=fmt_s(prompt,base,"Apuntes que te pueden servir:\n");memcpy(prompt+base,notes,nn);base+=nn;}
 prompt[base]=0;
 const char *last_code="(sin bloque de codigo)";u32 last_cn=22,last_rn=0;res[0]=0;
 for(u32 tries=0;tries<PROG_TRIES;tries++){prog_vary=prog_round||tries>=PROG_FRESH;
  if(tries==PROG_FRESH){u32 k=fmt_s(prompt,base,"\nYa lo has intentado varias veces corrigiendo el mismo programa y no sale. Empieza de cero con otra forma distinta y mas sencilla.\n");prompt[k]=0;}
  u32 on=0;int r=prog_gen(prompt,out,PROG_OUT,&on);if(r<=0)return r<0?-1:0;
  u32 st,en,k;
  if(!c_block(out,on,&st,&en)){
   last_code=on?out:"(respuesta vacia)";last_cn=on?on:17;last_rn=fmt_s(res,0,"sin bloque ```c");res[last_rn]=0;prog_now(title,tn,tries,on,res,last_rn);
   k=fmt_s(prompt,base,S->prog_cut?"\nTu respuesta se corto por larga. Da solo el programa en un bloque ```c, corto y sin explicaciones.\n":"\nNo has dado el programa en un bloque ```c. Hazlo asi.\n");prompt[k]=0;continue;}
  u32 cn=en-st,rn=0;
  if(!tcc_run(out+st,cn,res,1200,&rn))return 3;
  last_code=out+st;last_cn=cn;last_rn=rn;prog_now(title,tn,tries,on,res,rn);
  if(has_text(res,rn,want_text(want,wn))&&has_text(res,rn,"[programa terminado, codigo 0]")){prog_keep(title,tn,task,sn,"C","c",out+st,cn);return 1;}
  k=fmt_s(prompt,base,"\nTu programa anterior era:\n```c\n");u32 keep=cn<3000?cn:3000;memcpy(prompt+k,out+st,keep);k+=keep;
  k=fmt_s(prompt,k,"```\nAl compilarlo con tcc y ejecutarlo salio:\n");u32 rk=rn<600?rn:600;memcpy(prompt+k,res,rk);k+=rk;
  k=fmt_s(prompt,k,"\nY tenia que salir: ");{u32 w=wn<300?wn:300;memcpy(prompt+k,want,w);k+=w;}
  k=fmt_s(prompt,k,"\nPiensa por que sale eso, di en una frase cual es el fallo y corrigelo.\n");prompt[k]=0;
  if(tries+1==PROG_FRESH){k=fmt_s(prompt,base,"\n");prompt[k]=0;}
 }
 prog_log(title,tn,last_code,last_cn,res,last_rn);
 return 2;
}
/* Trained to work as a careful programmer would (user, 2026-12-01: "tiene que aprender a programar como tu aunque
 * sea mas lento"): the teacher's note for this very exercise whole and first (prog_notes cut it in half and the
 * reference code was lost), each failing case of the test with what it gave and what it should give, more tries,
 * and after half of them a fresh start with another way instead of patching the same code. */
/* The newest "Apunte: TITLE" of the library, whole (up to cap). */
static u32 prog_apunte(const char *title,u32 tn,char *o,u32 cap){
 if(!S->prog_len)return 0;const u8 *t=S->prog;u32 n=S->prog_len,at=n;const char *h="\x01" "Apunte: ";
 for(u32 i=0;i+9+tn<n;i++)if(same_n((const char *)t+i,h,9)&&same_n((const char *)t+i+9,title,tn)&&(t[i+9+tn]==' '||t[i+9+tn]=='\t'))at=i;
 if(at==n)return 0;u32 e=at+1;while(e<n&&t[e]!=1)e++;u32 tab=at+1;while(tab<e&&t[tab]!='\t')tab++;u32 nl=tab;while(nl<e&&t[nl]!='\n')nl++;
 u32 k=0;o[k++]='[';u32 hn=tab-at-1;if(hn>120)hn=120;memcpy(o+k,t+at+1,hn);k+=hn;o[k++]=']';o[k++]='\n';
 u32 body=e>nl+1?e-nl-1:0;if(k+body+2>cap)body=cap>k+2?cap-k-2:0;while(body&&(t[nl+1+body]&0xc0)==0x80)body--;
 memcpy(o+k,t+nl+1,body);k+=body;o[k++]='\n';return k;
}
static u32 prog_all_notes(const char *title,u32 tn,const char *q,char *o,u32 cap){
 if(!prog_load())return 0;u32 k=prog_apunte(title,tn,o,cap*2/3);
 if(k+200<cap)k+=prog_notes(q,o+k,cap-k);return k;
}
/* Each case of the test "var r=[A===B, C, ...];" that fails, as "Caso 2: f(x) dio 5 y tenia que dar 7". */
static u32 js_quote(char *o,u32 k,const char *s,u32 n){o[k++]='\'';for(u32 i=0;i<n;i++){char c=s[i];if(c=='\\'||c=='\''){o[k++]='\\';}if(c=='\n'||c=='\r')c=' ';o[k++]=c;}o[k++]='\'';return k;}
static u32 prog_diag(const char *code,u32 cn,const char *test,u32 xn,char *res,u32 cap){
 static char run[PROG_OUT+9000];
 u32 s=0;while(s+7<=xn&&!same_n(test+s,"var r=[",7))s++;if(s+7>xn)return 0;s+=7;
 u32 m=0;if(cn>PROG_OUT)cn=PROG_OUT;memcpy(run,code,cn);m=cn;m=fmt_s(run,m,"\n;");
 /* What the test sets up before its cases ("var c=new Contador(); ..."), in the same order. */
 if(s-7<4000){memcpy(run+m,test,s-7);m+=s-7;m=fmt_s(run,m,"\n");}
 u32 caso=0,i=s;
 while(i<xn&&caso<12&&m+1200<sizeof(run)){
  u32 st=i,d=0,eq=0;char qc=0;
  for(;i<xn;i++){char c=test[i];
   if(qc){if(c=='\\')i++;else if(c==qc)qc=0;continue;}
   if(c=='\''||c=='"'||c=='`'){qc=c;continue;}
   if(c=='('||c=='['||c=='{')d++;else if(c==')'||c=='}')d--;else if(c==']'){if(!d)break;d--;}
   else if(c==','&&!d)break;else if(!d&&!eq&&c=='='&&i+2<xn&&test[i+1]=='='&&test[i+2]=='=')eq=i;}
  u32 en=i;caso++;if(en<=st)break;
  if(eq&&eq-st<500&&en-eq<500){
   m=fmt_s(run,m,"try{var _a=(");memcpy(run+m,test+st,eq-st);m+=eq-st;m=fmt_s(run,m,"),_b=(");memcpy(run+m,test+eq+3,en-eq-3);m+=en-eq-3;
   m=fmt_s(run,m,");if(JSON.stringify(_a)!==JSON.stringify(_b))console.log('Caso ");m=fmt(run,m,caso);m=fmt_s(run,m,": '+");m=js_quote(run,m,test+st,eq-st);
   m=fmt_s(run,m,"+' dio '+JSON.stringify(_a)+' y tenia que dar '+JSON.stringify(_b));}catch(_e){console.log('Caso ");m=fmt(run,m,caso);m=fmt_s(run,m,": '+");m=js_quote(run,m,test+st,eq-st);m=fmt_s(run,m,"+' da error: '+_e);}\n");
  }else if(en-st<500){
   m=fmt_s(run,m,"try{if(!(");memcpy(run+m,test+st,en-st);m+=en-st;m=fmt_s(run,m,"))console.log('Caso ");m=fmt(run,m,caso);m=fmt_s(run,m,": no se cumple '+");m=js_quote(run,m,test+st,en-st);
   m=fmt_s(run,m,");}catch(_e){console.log('Caso ");m=fmt(run,m,caso);m=fmt_s(run,m,": error '+_e);}\n");}
  if(i>=xn||test[i]==']')break;i++;}
 return js_run((const u8 *)run,m,res,cap);
}
/* One exercise: 1 solved (and kept), 2 not solved, 3 the lab does not answer, -1 stopped, 0 the model could not run. */
/* Where the practice is, to see it from outside: IA/Registro/practicando.txt, one line per try of this exercise. */
static void prog_now(const char *title,u32 tn,u32 tries,u32 on,const char *res,u32 rn){
 static char b[3000];static u32 n;if(!tries){n=0;memcpy(b,title,tn);n=tn;n=fmt_s(b,n," (apuntes leidos: ");n=fmt(b,n,S->prog_len);n=fmt_s(b,n," bytes)\n");}
 if(n>2600)return;n=fmt(b,n,CLOCK/100);n=fmt_s(b,n," s, intento ");n=fmt(b,n,tries+1);n=fmt_s(b,n,", ");n=fmt(b,n,on);n=fmt_s(b,n,S->prog_cut?" bytes cortada: ":" bytes: ");
 u32 k=rn<200?rn:200;memcpy(b+n,res,k);n+=k;b[n++]='\n';au_write("IA/Registro/practicando.txt",b,n);
}
/* ---- QBASIC programs (2026-12-13, user: "enviale a coder ejercicios de qbasic") ----
 * "qbasic correr IA/Lab/prog.bas >IA/Lab/salida_qb.txt -t 10" runs it without a screen and leaves what it wrote, its
 * error and "[fin, codigo N]" in the file. Exercises "Programa QBASIC: ..." in IA/Programacion/programas_qb.txt: title,
 * tab, what to write, tab, the text its output must hold (\n for a new line). */
#define PROG_QB_LIST "IA/Programacion/programas_qb.txt"
#define QB_SRC "IA/Lab/prog.bas"
#define QB_OUT "IA/Lab/salida_qb.txt"
static int qb_prog_run(const char *code,u32 cn,char *res,u32 cap,u32 *rn){
 *rn=0;res[0]=0;au_write(QB_SRC,code,cn);au_write(QB_OUT,"",0);
 LET_IN(K->run("qbasic","correr " QB_SRC " >" QB_OUT " -t 10"));
 static char all[66000];u32 n=au_read(QB_OUT,all,sizeof(all)-1);
 if(!n)n=fmt_s(all,0,"(no salio nada: QBASIC no pudo ejecutarlo)");
 if(n>cap-1)n=cap-1;memcpy(res,all,n);res[n]=0;*rn=n;return 1;
}
/* The first ```qbasic (```basic, ```qb, ```bas, ```vb) block of r. */
static int qb_block(const char *r,u32 rl,u32 *st,u32 *en){
 static const char *tag[]={"qbasic","basic","qb","bas","vb"};u32 s=0;
 for(u32 i=0;i+5<rl&&!s;i++)if(r[i]=='`'&&r[i+1]=='`'&&r[i+2]=='`'){u32 j=i+3;
  for(u32 t=0;t<5;t++){u32 n=0;while(tag[t][n])n++;int ok=j+n<rl;for(u32 q=0;ok&&q<n;q++){char c=r[j+q];if(c>='A'&&c<='Z')c=(char)(c+32);if(c!=tag[t][q])ok=0;}
   if(ok&&(r[j+n]=='\n'||r[j+n]=='\r')){j+=n;if(j<rl&&r[j]=='\r')j++;if(j<rl&&r[j]=='\n')s=j+1;break;}}}
 if(!s)return 0;u32 e=s;while(e+2<rl&&!(r[e]=='`'&&r[e+1]=='`'&&r[e+2]=='`'))e++;
 if(e+2>=rl||e<=s)return 0;*st=s;*en=e;return 1;
}
static int prog_one_qb(const char *title,u32 tn,const char *task,u32 sn,const char *want,u32 wn,const char *notes,u32 nn,char *prompt,char *out,char *res){
 u32 base=fmt_s(prompt,0,"Escribe un programa en QBasic que ");memcpy(prompt+base,task,sn);base+=sn;
 base=fmt_s(prompt,base,".\nSe ejecutara con el QBASIC de Sistema IA Ñ (sin teclado, maximo 10 segundos); lo que escriba con PRINT debe contener: ");{u32 w=wn<300?wn:300;memcpy(prompt+base,want,w);base+=w;}
 base=fmt_s(prompt,base,"\nTrabaja con cuidado: 1) di en una o dos frases como lo vas a hacer; 2) sigue a mano el programa y comprueba que escribe exactamente lo pedido, con los mismos espacios (PRINT pone un espacio delante de los numeros positivos y otro detras; usa LTRIM$(STR$(n)) si no los quieres) y saltos de linea; 3) da el programa completo en un bloque ```qbasic.\n"
  "Es QBasic 1.1, no FreeBASIC ni Visual Basic: no existen FOR i AS INTEGER, DIM x AS INTEGER = 5, AS BOOLEAN, TRUE ni FALSE (usa -1 y 0). Las variables y matrices del programa principal que use un SUB o FUNCTION se declaran con DIM SHARED.\n");
 if(nn){base=fmt_s(prompt,base,"Apuntes que te pueden servir:\n");memcpy(prompt+base,notes,nn);base+=nn;}
 prompt[base]=0;
 const char *last_code="(sin bloque de codigo)";u32 last_cn=22,last_rn=0;res[0]=0;
 for(u32 tries=0;tries<PROG_TRIES;tries++){prog_vary=prog_round||tries>=PROG_FRESH;
  if(tries==PROG_FRESH){u32 k=fmt_s(prompt,base,"\nYa lo has intentado varias veces corrigiendo el mismo programa y no sale. Empieza de cero con otra forma distinta y mas sencilla.\n");prompt[k]=0;}
  u32 on=0;int r=prog_gen(prompt,out,PROG_OUT,&on);if(r<=0)return r<0?-1:0;
  u32 st,en,k;
  if(!qb_block(out,on,&st,&en)){
   last_code=on?out:"(respuesta vacia)";last_cn=on?on:17;last_rn=fmt_s(res,0,"sin bloque ```qbasic");res[last_rn]=0;prog_now(title,tn,tries,on,res,last_rn);
   k=fmt_s(prompt,base,S->prog_cut?"\nTu respuesta se corto por larga. Da solo el programa en un bloque ```qbasic, corto y sin explicaciones.\n":"\nNo has dado el programa en un bloque ```qbasic. Hazlo asi.\n");prompt[k]=0;continue;}
  u32 cn=en-st,rn=0;
  if(!qb_prog_run(out+st,cn,res,1200,&rn))return 3;
  last_code=out+st;last_cn=cn;last_rn=rn;prog_now(title,tn,tries,on,res,rn);
  if(has_text(res,rn,want_text(want,wn))&&has_text(res,rn,"[fin, codigo 0]")){prog_keep(title,tn,task,sn,"QBASIC","qbasic",out+st,cn);return 1;}
  k=fmt_s(prompt,base,"\nTu programa anterior era:\n```qbasic\n");u32 keep=cn<3000?cn:3000;memcpy(prompt+k,out+st,keep);k+=keep;
  k=fmt_s(prompt,k,"```\nAl ejecutarlo salio:\n");u32 rk=rn<600?rn:600;memcpy(prompt+k,res,rk);k+=rk;
  k=fmt_s(prompt,k,"\nY tenia que salir: ");{u32 w=wn<300?wn:300;memcpy(prompt+k,want,w);k+=w;}
  k=fmt_s(prompt,k,"\nPiensa por que sale eso, di en una frase cual es el fallo y corrigelo.\n");prompt[k]=0;
  if(tries+1==PROG_FRESH){k=fmt_s(prompt,base,"\n");prompt[k]=0;}
 }
 prog_log(title,tn,last_code,last_cn,res,last_rn);
 return 2;
}
#include "python.h"
static int prog_one(const char *title,u32 tn,const char *task,u32 sn,const char *test,u32 xn){
 prog_seen=0;static char prompt[PROG_OUT+PROG_NOTE+800],out[PROG_OUT],res[1200],run[PROG_OUT+1200],diag[500];
 char q[300];u32 qn=sn<299?sn:299;memcpy(q,task,qn);q[qn]=0;
 static char notes[PROG_NOTE];u32 nn=prog_all_notes(title,tn,q,notes,sizeof(notes));
 c_mode=tn>3&&title[0]=='C'&&title[1]==':'&&title[2]==' ';
 cp_mode=tn>12&&same_n(title,"Programa C: ",12);
 qb_mode=tn>17&&same_n(title,"Programa QBASIC: ",17);
 py_mode=tn>17&&same_n(title,"Programa Python: ",17);
 if(py_mode)return prog_one_py(title,tn,task,sn,test,xn,notes,nn,prompt,out,res);
 if(qb_mode)return prog_one_qb(title,tn,task,sn,test,xn,notes,nn,prompt,out,res);
 if(cp_mode)return prog_one_cp(title,tn,task,sn,test,xn,notes,nn,prompt,out,res);
 if(c_mode)return prog_one_c(title,tn,task,sn,test,xn,notes,nn,prompt,out,res,run);
 u32 base=fmt_s(prompt,0,"Escribe en JavaScript ");memcpy(prompt+base,task,sn);base+=sn;
 /* Reinforced (2026-11-22, user: "refuerzale"): it sees the test from the first try, as a programmer would, and
  * writes its idea in a sentence or two before the code. */
 base=fmt_s(prompt,base,".\nSe comprobara con esta prueba, que debe escribir OK:\n");{u32 tk=xn<700?xn:700;memcpy(prompt+base,test,tk);base+=tk;}
 base=fmt_s(prompt,base,"\nTrabaja con cuidado, como un buen programador: 1) di en una o dos frases como lo vas a resolver y que casos especiales hay; 2) sigue a mano un caso de la prueba con tu idea y comprueba que da lo esperado; 3) da el codigo completo en un bloque ```javascript, sin ejemplos de uso. No uses module.exports, export, require ni import: aqui no existen. Si hay un apunte para este ejercicio, siguelo.\n");
 if(nn){base=fmt_s(prompt,base,"Apuntes que te pueden servir:\n");memcpy(prompt+base,notes,nn);base+=nn;}
 prompt[base]=0;
 const char *last_code="(sin bloque de codigo)";u32 last_cn=22,last_rn=0;res[0]=0;
 for(u32 tries=0;tries<PROG_TRIES;tries++){prog_vary=prog_round||tries>=PROG_FRESH;   /* 8 tries (2026-12-01; were 5) */
  if(tries==PROG_FRESH){u32 k=fmt_s(prompt,base,"\nYa lo has intentado varias veces corrigiendo el mismo codigo y no sale. Empieza de cero con otra forma distinta y mas sencilla de resolverlo.\n");prompt[k]=0;}
  u32 on=0;int r=prog_gen(prompt,out,sizeof(out),&on);if(r<=0)return r<0?-1:0;
  u32 st,en;u32 k=base;
  if(!js_block(out,on,&st,&en)){
   /* What it answered instead, for the log (2026-11-20: 16 exercises "sin bloque de codigo" and nothing to see). */
   last_code=on?out:"(respuesta vacia)";last_cn=on?on:17;last_rn=fmt_s(res,0,"sin bloque ```javascript; respuesta de ");last_rn=fmt(res,last_rn,on);last_rn=fmt_s(res,last_rn,S->prog_cut?" bytes, cortada por largo":" bytes");res[last_rn]=0;
   k=fmt_s(prompt,base,S->prog_cut?"\nTu respuesta se corto por larga. Da solo el codigo en un bloque ```javascript, corto y sin explicaciones.\n":"\nNo has dado el codigo en un bloque ```javascript. Hazlo asi.\n");prompt[k]=0;prog_now(title,tn,tries,on,res,last_rn);continue;}
  u32 cn=en-st,m=0;memcpy(run,out+st,cn);m=cn;run[m++]='\n';run[m++]=';';memcpy(run+m,test,xn);m+=xn;
  u32 rn=js_run((const u8 *)run,m,res,sizeof(res)-1);res[rn]=0;last_code=out+st;last_cn=cn;last_rn=rn;
  if(has_text(res,rn,"OK")&&!has_text(res,rn,"FALLO")&&!has_text(res,rn,"ERROR")){char w[44];
   if(prog_banned(task,sn,out+st,cn,w)){rn=fmt_s(res,0,"FALLO: la prueba sale bien, pero usas ");rn=fmt_s(res,rn,w);rn=fmt_s(res,rn,", que el enunciado prohibe. Hazlo sin eso.");res[rn]=0;last_rn=rn;}}
  prog_now(title,tn,tries,on,res,rn);
  if(has_text(res,rn,"OK")&&!has_text(res,rn,"FALLO")&&!has_text(res,rn,"ERROR")){
   /* Kept as an example: in the library on the disk and in memory now. */
   static char ex[PROG_OUT+1500];u32 e=fmt_s(ex,0,"\x01" "Ejercicio resuelto: ");memcpy(ex+e,title,tn);e+=tn;e=fmt_s(ex,e,"\tpractica con ");e=fmt_s(ex,e,S->code_name);e=fmt_s(ex,e,"\nEn JavaScript, ");
   memcpy(ex+e,task,sn);e+=sn;e=fmt_s(ex,e,":\n```javascript\n");memcpy(ex+e,out+st,cn);e+=cn;e=fmt_s(ex,e,"```\n");
   char name[96];u32 nk=fmt_s(name,0,PROG_EXAMPLES);for(u32 i=0;i<tn&&nk<88;i++){char c=title[i];if(c>='A'&&c<='Z')c=(char)(c+32);name[nk++]=(c>='a'&&c<='z')||(c>='0'&&c<='9')?c:'_';}nk=fmt_s(name,nk,".txt");name[nk]=0;
   au_write(name,ex,e);
   if(S->prog&&S->prog_len+e+1<PROG_BYTES){memcpy(S->prog+S->prog_len,ex,e);S->prog_len+=e;}
   return 1;
  }
  /* The error back to it, with its own code, for the next try. */
  k=fmt_s(prompt,base,"\nTu codigo anterior era:\n```javascript\n");u32 keep=cn<3000?cn:3000;memcpy(prompt+k,out+st,keep);k+=keep;
  k=fmt_s(prompt,k,"```\nAl probarlo con ");u32 tk=xn<600?xn:600;memcpy(prompt+k,test,tk);k+=tk;
  k=fmt_s(prompt,k," salio: ");u32 rk=rn<400?rn:400;memcpy(prompt+k,res,rk);k+=rk;
  u32 dn=prog_diag(out+st,cn,test,xn,diag,sizeof(diag)-1);
  if(dn&&has_text(diag,dn,"Caso ")){k=fmt_s(prompt,k,"\nLos casos que fallan:\n");memcpy(prompt+k,diag,dn);k+=dn;}
  k=fmt_s(prompt,k,"\nPiensa por que da eso (sigue tu codigo a mano con ese caso), di en una frase cual es el fallo y corrigelo.\n");prompt[k]=0;
  if(tries+1==PROG_FRESH){k=fmt_s(prompt,base,"\n");prompt[k]=0;}   /* the next try starts fresh (above) */
 }
 prog_log(title,tn,last_code,last_cn,res,last_rn);
 return 2;
}
/* Practice: on the same screen as its studying. most: exercises this time. Returns the key that stopped it (1 Esc,
 * more a function key), or 0 when it finished its turn. */
/* All the exercise lists, one after another, in number order. */
static u32 prog_lists(char *list,u32 cap){
 /* Python first (2026-12-19): "Programa Python: ". */
 u32 ln=au_read(PROG_PY_LIST,list,cap);if(ln&&list[ln-1]!='\n'&&ln<cap)list[ln++]='\n';
 if(ln<cap)ln+=au_read(PROG_LIST,list+ln,cap-ln);struct Disk d;
 if(disk_open(&d)){if(super_ok(&d)&&dir_load(&d))for(u32 n=2;n<=PROG_LAST_LIST;n++){   /* one look at the directory for them all */
  char nm[48];u32 q=fmt_s(nm,0,PROG_LISTS);q=fmt(nm,q,n);q=fmt_s(nm,q,".txt");nm[q]=0;u32 k=dir_find(nm);if(k==DISCO_NADA)continue;
  if(ln&&list[ln-1]!='\n'&&ln<cap)list[ln++]='\n';if(DIR[k].bytes<=cap-ln&&file_get(&d,k,(u8 *)list+ln,DIR[k].bytes))ln+=(u32)DIR[k].bytes;}
  disk_close(&d);}
 /* The C modules, tried in the lab on the Lenovo (their titles start "C: "). */
 if(ln&&list[ln-1]!='\n'&&ln<cap)list[ln++]='\n';if(ln<cap)ln+=au_read(PROG_C_LIST,list+ln,cap-ln);
 /* C programs, with tcc on the HP (2026-12-13; their titles start "Programa C: "). */
 if(ln&&list[ln-1]!='\n'&&ln<cap)list[ln++]='\n';if(ln<cap)ln+=au_read(PROG_CP_LIST,list+ln,cap-ln);
 /* QBASIC programs, with QBASIC.MOD (2026-12-13; "Programa QBASIC: "). */
 if(ln&&list[ln-1]!='\n'&&ln<cap)list[ln++]='\n';if(ln<cap)ln+=au_read(PROG_QB_LIST,list+ln,cap-ln);
 return ln;
}
static u8 prog_failed[8192];   /* 2026-12-18: were 1024; the data disk holds 4096 files, one for each solved exercise */
/* 2026-12-23: the failed ones kept on the disk too, a title a line. They were only in memory, so every restart began again
 * with the same failed exercises and the ones after them were never reached. They wait until the rest is gone through. */
#define PROG_FAILED "IA/Registro/fallados.txt"
static char pf_t[32768];static u32 pf_n,pf_ok;
static int pf_has(const char *t,u32 tn){for(u32 i=0;i<pf_n;){u32 e=i;while(e<pf_n&&pf_t[e]!='\n'&&pf_t[e]!='\r')e++;if(e-i==tn&&same_n(pf_t+i,t,tn))return 1;while(e<pf_n&&(pf_t[e]=='\n'||pf_t[e]=='\r'))e++;i=e;}return 0;}
static void pf_add(const char *t,u32 tn){if(!tn||pf_has(t,tn)||pf_n+tn+2>sizeof(pf_t))return;if(pf_n&&pf_t[pf_n-1]!='\n')pf_t[pf_n++]='\n';memcpy(pf_t+pf_n,t,tn);pf_n+=tn;pf_t[pf_n++]='\n';au_write(PROG_FAILED,pf_t,pf_n);}
static void pf_clear(void){memset(prog_failed,0,sizeof(prog_failed));if(pf_n){pf_t[0]='\n';au_write(PROG_FAILED,pf_t,1);pf_n=0;}}
static u64 py_down;    /* when there was no Python, or LINUX.MOD was busy (CLOCK), 0 never: its exercises wait 30 min */
static u64 lab_down;   /* when the Lenovo's lab last did not answer (CLOCK), 0 never */
static u32 cmd_practica(u32 most){
 if(!code_ready()){prog_why();if(S->sink==TO_CONSOLE)text("IA: Coder esta apagado (boton de Inicio, o: ia encender coder)\n");return 0;}
 if(!w_memory())return 0;calibrate();struct AuState *a=au();
 if(!a||!prog_load()||!web_engine()){if(S->sink==TO_CONSOLE)text("IA: no puedo abrir la biblioteca de programacion\n");return 0;}
 static char *list;if(!list)list=raw_alloc(PROG_LIST_BYTES);if(!list){if(S->sink==TO_CONSOLE)text("IA: sin memoria para las listas de ejercicios\n");return 0;}
 u32 ln=prog_lists(list,PROG_LIST_BYTES-1);list[ln]=0;
 u32 pending=0,idx=0;int first=!pf_ok;if(first){pf_n=au_read(PROG_FAILED,pf_t,sizeof(pf_t));pf_ok=1;}
 for(u32 i=0;i<ln;){u32 e=i;while(e<ln&&list[e]!='\n')e++;u32 t1=i;while(t1<e&&list[t1]!='\t')t1++;
  if(first&&pf_n&&t1<e&&idx<sizeof(prog_failed)&&pf_has(list+i,t1-i))prog_failed[idx]=1;
  if(t1<e&&idx<sizeof(prog_failed)&&!prog_failed[idx]&&!prog_solved(list+i,t1-i))pending++;idx++;i=e+1;}
 /* All day (2026-12-01): with the list gone through, the background practice tries the failed ones again. */
 if(!pending&&bg_mode){pf_clear();prog_round++;return 0;}
 if(!pending){if(S->sink==TO_CONSOLE){u32 f=0,at=0;for(u32 i=0;i<ln;){u32 e=i;while(e<ln&&list[e]!='\n')e++;u32 q=i;while(q<e&&list[q]!='\t')q++;if(q<e&&at<sizeof(prog_failed)&&prog_failed[at]&&!prog_solved(list+i,q-i))f++;at++;i=e+1;}
  if(f){pf_clear();prog_round++;text("IA: me quedan ");num(f);text(" ejercicios que no me han salido; los vuelvo a intentar desde ahora (por que fallan: \"IA/Registro/practica.txt\")\n");}else text("IA: he resuelto todos los ejercicios de programacion\n");}return 0;}
 a->nrows=0;a->stopk=0;a->shift=a->dead=0;
 u32 was=S->sink;S->silent=1;S->sink=TO_WINDOW;S->au_on=1;
 struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=MOUSE&&MOUSE->ready?(u32)MOUSE->x:V->width/2;p->y=MOUSE&&MOUSE->ready?(u32)MOUSE->y:V->height/2;
 if(!bg_mode){scan_drop();w_screen(0);w_rect(0,0,V->width,V->height,W_BG);}
 if(!bg_mode){const char *hd="Practico programaci\xc3\xb3n: escribo cada ejercicio, lo ejecuto y guardo lo que funciona.";au_row(hd,m_len(hd));char mm[140];u32 q=fmt_s(mm,0,"Modelo que practica: ");q=fmt_s(mm,q,S->code_name);au_row(mm,q);}
 u32 stop=0,done=0,good=0;idx=0;
 for(u32 i=0;i<ln&&done<most&&!stop;){u32 e=i;while(e<ln&&list[e]!='\n')e++;u32 t1=i;while(t1<e&&list[t1]!='\t')t1++;u32 t2=t1+1;while(t2<e&&list[t2]!='\t')t2++;
  u32 my=idx++;const char *ti=list+i;u32 tn=t1-i;
  int lab_off=lab_down&&CLOCK-lab_down<180000&&tn>3&&ti[0]=='C'&&ti[1]==':'&&ti[2]==' ';
  if(py_down&&CLOCK-py_down<180000&&tn>17&&same_n(ti,"Programa Python: ",17))lab_off=1;   /* no tcc for the module lab: its modules wait 30 min */
  if(!lab_off&&t2<e&&my<sizeof(prog_failed)&&!prog_failed[my]&&!prog_solved(ti,tn)){
   char now[140];u32 k=fmt_s(now,0,"Practicando: ");memcpy(now+k,ti,tn<100?tn:100);k+=tn<100?tn:100;now[k]=0;if(!bg_mode)au_paint(now);
   int r=prog_one(ti,tn,list+t1+1,t2-t1-1,list+t2+1,e-t2-1);done++;
   char row[160];u32 m;
   if(r<0){stop=a->stopk?a->stopk:1;break;}
   if(r==3){static u32 said;if(!said++){if(py_mode)prog_log(ti,tn,"(python)",8,"No hay Python en el disco de datos (python/py) o LINUX.MOD esta ocupado",71);else if(qb_mode)prog_log(ti,tn,"(qbasic)",8,"No hay QBASIC.MOD",17);else if(cp_mode||c_mode)prog_log(ti,tn,"(tcc)",5,"No hay tcc en el disco de datos (tcc/tcc) o LINUX.MOD esta ocupado",65);else prog_log(ti,tn,"(laboratorio)",13,"El laboratorio del Lenovo no contesta (laboratorio.py, puerto 8770)",67);}
    /* 2026-12-13: a C module with the Lenovo's lab shut no longer stops the C programs after it: skip it this time. */
    if(c_mode){lab_down=CLOCK|1;i=e+1;continue;}
    if(py_mode){py_down=CLOCK|1;i=e+1;continue;}
    break;}   /* tried again next time */
   if(r==1){good++;m=fmt_s(row,0,"Resuelto y guardado: ");}else{prog_failed[my]=1;if(r==2)pf_add(ti,tn);m=fmt_s(row,0,r==2?"Todav\xc3\xad" "a no me sale: ":"No he podido probarlo: ");}
   memcpy(row+m,ti,tn<100?tn:100);m+=tn<100?tn:100;if(!bg_mode){au_row(row,m);au_paint(0);}
  }
  i=e+1;}
 if(!bg_mode){w_screen(1);keys_forget();}S->silent=0;S->sink=was;S->au_on=0;use_main();
 /* 2026-12-14: in the background the summary went to the console after every exercise; only "ia practica" shows it. */
 if(was==TO_CONSOLE&&!bg_mode){text("IA: practica de programacion: ");num(good);text(" de ");num(done);text(" ejercicios resueltos\n");}
 return stop;
}
