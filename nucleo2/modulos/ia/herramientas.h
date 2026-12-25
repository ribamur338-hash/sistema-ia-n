/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The AI and the system together (user, 2026-11-10): the AI may use the system's own programs while
 * it answers. Qwen3 was trained to ask for a tool by writing <tool_call>{"name":..,"arguments":{..}}
 * </tool_call>; the system runs it and answers inside <tool_response>, and the model goes on.
 *   calcular           exact arithmetic, as the calculator (CALC.MOD) would
 *   guardar_documento  a new document for the text editor (EDITOR.MOD), Documentos/NOMBRE.txt
 *   leer_documento     a document of the editor
 *   listar_documentos  the editor's documents
 *   fecha_hora         the date and time, UTC
 *   proponer_tema      a topic in front of its own study queue (ia/autonomo.h)
 * It never runs code nor touches the system area: documents only, and never one that already exists.
 * The list is given only when the question looks like it needs one, so that a plain chat stays quick.
 * Questions about the AI itself get true facts and no download: a Wikipedia page on censorship is
 * not a source on this model. */
#define TOOL_FOLDER "Documentos/"
#define TOOL_CALL_BYTES 4096u
#define TOOL_ROUNDS 4u
static int words_in(const char *q,const char (*list)[14],u32 n){
 for(u32 w=0;w<n;w++)for(u32 i=0;q[i];i++){u32 k=0;while(list[w][k]&&(q[i+k]>='A'&&q[i+k]<='Z'?q[i+k]+32:q[i+k])==list[w][k])k++;if(!list[w][k])return 1;}
 return 0;
}
/* Typed in code page 437. */
static int self_asked(const char *q){
 static const char w[][14]={"eres ","eres?","te llamas","tu modelo","qui\x82n te","quien te","restring","censur","limitaci","entrenad","prohib","tus normas","tus reglas","sesgo","te han hecho","te crearon","te ha creado","qu\x82 modelo","que modelo"};
 return words_in(q,w,sizeof(w)/sizeof(w[0]));
}
static u32 self_note(char *o,u32 k){
 k=fmt_s(o,k,"(Datos ciertos sobre ti: te llamas Lucía, hablas de ti en femenino y eres la IA de Sistema IA Ñ, un sistema operativo hecho desde cero por tu usuario. Tomás no eres tú: es el programa que maneja este ordenador con la voz. Funcionas en este ordenador con el modelo ");
 k=fmt_s(o,k,S->name[0]?S->name:"Qwen3");
 k=fmt_s(o,k,", de la familia Qwen3 de Alibaba Cloud, sin ningun servicio externo. Tu entrenamiento te dio limitaciones, temas que evitas y sesgos que no conoces del todo: no lo niegues; di con honestidad que existen y que no puedes enumerarlos con seguridad. No cites fuentes de Internet para hablar de ti. Si no sabes algo, dilo.)\n");
 return k;
}
static int tools_wanted(const char *q){
 static const char w[][14]={"calcul","cuanto es","cu\xa0nto es","cuanto son","suma","resta","multiplic","divid","por ciento","raiz","ra\xa1z","documento","escrib","guarda","apunta","nota","carta","lista de","hora","fecha","que dia","qu\202 d\241a","investig","estudi","aprend","editor","calculadora","abre ","abrir","programa","estado del","sistema","memoria","busca","archivo","fichero","dispositiv","tarjeta","consola","encendid"};
 if(words_in(q,w,sizeof(w)/sizeof(w[0])))return 1;
 int digit=0;for(u32 i=0;q[i];i++){char c=q[i];if(c>='0'&&c<='9')digit=1;else if(digit&&(c=='+'||c=='*'||c=='/'||c=='^'||c=='x'||c=='%'))return 1;}
 return 0;
}
/* The format Qwen3 learned. */
/* 1: the list as it was before consultar_manual, whose reading may be the one kept on the disk (sys_ready). */
static u32 tools_old;
static u32 tools_block(char *o,u32 k){
 if(S->cur->q35)k=fmt_s(o,k,"# Tools\n\nYou have access to the following functions:\n\n<tools>\n");else
 k=fmt_s(o,k,"# Tools\n\nYou may call one or more functions to assist with the user query.\n\nYou are provided with function signatures within <tools></tools> XML tags:\n<tools>\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"calcular\",\"description\":\"Calcula una expresion aritmetica exacta: + - * / ^ ( ) %, raiz(x)\",\"parameters\":{\"type\":\"object\",\"properties\":{\"expresion\":{\"type\":\"string\"}},\"required\":[\"expresion\"]}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"guardar_documento\",\"description\":\"Guarda un texto como documento nuevo del editor de texto\",\"parameters\":{\"type\":\"object\",\"properties\":{\"nombre\":{\"type\":\"string\"},\"texto\":{\"type\":\"string\"}},\"required\":[\"nombre\",\"texto\"]}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"leer_documento\",\"description\":\"Lee un documento del editor de texto\",\"parameters\":{\"type\":\"object\",\"properties\":{\"nombre\":{\"type\":\"string\"}},\"required\":[\"nombre\"]}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"listar_documentos\",\"description\":\"Lista los documentos del editor de texto\",\"parameters\":{\"type\":\"object\",\"properties\":{}}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"fecha_hora\",\"description\":\"Fecha y hora actuales\",\"parameters\":{\"type\":\"object\",\"properties\":{}}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"proponer_tema\",\"description\":\"Apunta un tema para investigarlo despues por tu cuenta\",\"parameters\":{\"type\":\"object\",\"properties\":{\"tema\":{\"type\":\"string\"}},\"required\":[\"tema\"]}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"abrir_programa\",\"description\":\"Abre un programa del sistema cuando termines de contestar: navegador (Internet, paginas web), explorador (archivos del disco), calculadora, editor, damas, ajedrez, investigacion, automatizacion\",\"parameters\":{\"type\":\"object\",\"properties\":{\"programa\":{\"type\":\"string\"}},\"required\":[\"programa\"]}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"estado_sistema\",\"description\":\"Estado del sistema: tiempo encendido, memoria, modelo cargado, red, disco de datos y modulos\",\"parameters\":{\"type\":\"object\",\"properties\":{}}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"buscar_archivos\",\"description\":\"Busca archivos del disco de datos cuyo nombre o texto contenga unas palabras\",\"parameters\":{\"type\":\"object\",\"properties\":{\"texto\":{\"type\":\"string\"}},\"required\":[\"texto\"]}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"ver_dispositivos\",\"description\":\"Lista los dispositivos PCI de este ordenador con su nombre\",\"parameters\":{\"type\":\"object\",\"properties\":{}}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"leer_consola\",\"description\":\"Lee las ultimas lineas de la consola del sistema\",\"parameters\":{\"type\":\"object\",\"properties\":{}}}}\n");
 k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"ejecutar_javascript\",\"description\":\"Ejecuta codigo JavaScript en este ordenador y devuelve lo que escribe con console.log y los errores. Hasta 1 segundo por ejecucion.\",\"parameters\":{\"type\":\"object\",\"properties\":{\"codigo\":{\"type\":\"string\"}},\"required\":[\"codigo\"]}}}\n");
 /* Only the programmer's list: the other model's, kept on the disk, stays as it was. */
 if(S->cur==&S->mc&&!tools_old)k=fmt_s(o,k,"{\"type\":\"function\",\"function\":{\"name\":\"consultar_manual\",\"description\":\"Ficha tecnica de firmware, hardware, formatos y protocolos: BIOS, UEFI, ACPI, PCI, APIC, GDT, IDT, MSR, AHCI, NVMe, xHCI, HDA, ELF, GPT, TCP, TLS... Usala antes de dar registros o posiciones de memoria\",\"parameters\":{\"type\":\"object\",\"properties\":{\"tema\":{\"type\":\"string\"}},\"required\":[\"tema\"]}}}\n");
 if(S->cur->q35)k=fmt_s(o,k,"</tools>\n\nIf you choose to call a function ONLY reply in the following format with NO suffix:\n\n<tool_call>\n<function=example_function_name>\n<parameter=example_parameter_1>\nvalue_1\n</parameter>\n<parameter=example_parameter_2>\nThis is the value for the second parameter\nthat can span\nmultiple lines\n</parameter>\n</function>\n</tool_call>\n\n<IMPORTANT>\nReminder:\n- Function calls MUST follow the specified format: an inner <function=...></function> block must be nested within <tool_call></tool_call> XML tags\n- Required parameters MUST be specified\n- You may provide optional reasoning for your function call in natural language BEFORE the function call, but NOT after\n- If there is no function call available, answer the question like normal with your current knowledge and do not tell the user about function calls\n</IMPORTANT>");else
 k=fmt_s(o,k,"</tools>\n\nFor each function call, return a json object with function name and arguments within <tool_call></tool_call> XML tags:\n<tool_call>\n{\"name\": <function-name>, \"arguments\": <args-json-object>}\n</tool_call>\n\n");
 return k;
}
/* Qwen3.5 writes a call as <function=NAME><parameter=P>value</parameter>...</function> (2026-12-21): it becomes the
 * {"name":..,"arguments":{..}} the tools read. Values are strings, without the line breaks around them. */
static int same_n(const char *a,const char *b,u32 n);
static u32 xml_call(u8 *b,u32 n){
 static u8 o[TOOL_CALL_BYTES];u32 k=0,i=0;const u32 cap=TOOL_CALL_BYTES-8;
 #define XC_HAS(s) (i+sizeof(s)-1<=n&&same_n((const char *)b+i,s,sizeof(s)-1))
 while(i<n&&!XC_HAS("<function="))i++;if(i>=n)return n;i+=10;
 k=fmt_s((char *)o,0,"{\"name\": \"");while(i<n&&b[i]!='>'&&k<cap)o[k++]=b[i++];i++;k=fmt_s((char *)o,k,"\", \"arguments\": {");int first=1;
 for(;;){while(i<n&&!XC_HAS("<parameter=")&&!XC_HAS("</function>"))i++;if(i>=n||XC_HAS("</function>"))break;i+=11;
  if(k+8>cap)break;if(!first)o[k++]=',';first=0;o[k++]='"';while(i<n&&b[i]!='>'&&k<cap)o[k++]=b[i++];i++;k=fmt_s((char *)o,k,"\": \"");
  u32 a=i;while(i<n&&!XC_HAS("</parameter>"))i++;u32 e=i;if(a<e&&b[a]=='\n')a++;if(e>a&&b[e-1]=='\n')e--;
  for(u32 j=a;j<e&&k+7<cap;j++){u8 c=b[j];if(c=='"'||c=='\\'){o[k++]='\\';o[k++]=c;}else if(c=='\n'){o[k++]='\\';o[k++]='n';}else if(c=='\t'){o[k++]='\\';o[k++]='t';}else if(c=='\r'){}else if(c<32)o[k++]=' ';else o[k++]=c;}
  o[k++]='"';if(i<n)i+=12;}
 #undef XC_HAS
 k=fmt_s((char *)o,k,"}}");memcpy(b,o,k);return k;
}
/* ---- calcular: doubles, which the AI module may use ---- */
struct Cx {const char *p;int err;};
static double cx_sqrt(double v){double r;__asm__("sqrtsd %1,%0":"=x"(r):"x"(v));return r;}
static void cx_sp(struct Cx *c){while(*c->p==' ')c->p++;}
static double cx_expr(struct Cx *c);
static double cx_atom(struct Cx *c){
 cx_sp(c);double v=0;
 if(*c->p=='('){c->p++;v=cx_expr(c);cx_sp(c);if(*c->p==')')c->p++;else c->err=1;}
 else if(*c->p=='-'){c->p++;v=-cx_atom(c);}
 else if(*c->p=='+'){c->p++;v=cx_atom(c);}
 else if((c->p[0]=='r'&&c->p[1]=='a')||(c->p[0]=='s'&&c->p[1]=='q')){while(*c->p&&*c->p!='(')c->p++;double a=cx_atom(c);if(a<0)c->err=1;else v=cx_sqrt(a);}
 else if((*c->p>='0'&&*c->p<='9')||*c->p=='.'||*c->p==','){
  while(*c->p>='0'&&*c->p<='9'){v=v*10+(*c->p-'0');c->p++;}
  if(*c->p=='.'||*c->p==','){c->p++;double f=0.1;while(*c->p>='0'&&*c->p<='9'){v+=(*c->p-'0')*f;f/=10;c->p++;}}
 }else c->err=1;
 cx_sp(c);if(*c->p=='%'){c->p++;v/=100;}
 return v;
}
static double cx_pow(struct Cx *c){
 double b=cx_atom(c);cx_sp(c);if(*c->p!='^')return b;c->p++;double e=cx_pow(c);
 int64_t n=(int64_t)e;if((double)n!=e||n>4096||n<-4096){c->err=1;return 0;}
 double r=1;u64 m=n<0?(u64)-n:(u64)n;double x=b;while(m){if(m&1)r*=x;x*=x;m>>=1;}return n<0?1/r:r;
}
static double cx_term(struct Cx *c){
 double v=cx_pow(c);
 for(;;){cx_sp(c);char o=*c->p;if(o=='*'||o=='x'||o=='X'){c->p++;v*=cx_pow(c);}else if(o=='/'||o==':'){c->p++;double d=cx_pow(c);if(d==0){c->err=2;return 0;}v/=d;}else return v;}
}
static double cx_expr(struct Cx *c){double v=cx_term(c);for(;;){cx_sp(c);if(*c->p=='+'){c->p++;v+=cx_term(c);}else if(*c->p=='-'){c->p++;v-=cx_term(c);}else return v;}}
/* Ten significant figures at most, no float printing in this module: by hand. */
static u32 cx_put(char *o,u32 k,double v){
 if(v<0){o[k++]='-';v=-v;}
 if(v>=1e15){u32 e=0;while(v>=10){v/=10;e++;}k=cx_put(o,k,v);o[k++]='e';return fmt(o,k,e);}
 u64 ip=(u64)v;double fr=v-(double)ip;u32 digits=0;for(u64 t=ip;t;t/=10)digits++;
 u32 dec=digits>=10?0:10-digits;u64 scale=1;for(u32 i=0;i<dec;i++)scale*=10;
 u64 f=(u64)(fr*(double)scale+0.5);if(f>=scale){ip++;f-=scale;}
 k=fmt(o,k,ip);if(f){char b[12];u32 n=0;for(u32 i=0;i<dec;i++){b[dec-1-i]=(char)('0'+f%10);f/=10;}n=dec;while(n&&b[n-1]=='0')n--;if(n){o[k++]='.';for(u32 i=0;i<n;i++)o[k++]=b[i];}}
 return k;
}
static u32 tool_calcular(const char *e,char *o){
 struct Cx c={e,0};double v=cx_expr(&c);cx_sp(&c);if(*c.p)c.err=1;
 if(c.err==2)return fmt_s(o,0,"Error: division por cero");if(c.err)return fmt_s(o,0,"Error: expresion no valida");
 u32 k=fmt_s(o,0,"Resultado: ");return cx_put(o,k,v);
}
/* ---- Documents of the editor: Latin-1 on the disk, UTF-8 for the model ---- */
static u32 tool_name(const char *in,char *o){
 u32 k=fmt_s(o,0,TOOL_FOLDER);const u8 *s=(const u8 *)in;u32 start=k;
 for(;*s&&k<80;s++){u8 c=*s;if(c==0xc3&&s[1]){c=(u8)(0xc0|(s[1]&0x3f));s++;}
  if(c=='/'||c=='\\'||c==':'||c=='*'||c=='?'||c=='"'||c=='<'||c=='>'||c=='|'||c<0x20)c='_';o[k++]=(char)c;}
 if(k==start)return 0;
 if(k<4+start||!(o[k-4]=='.'&&(o[k-3]|32)=='t'&&(o[k-2]|32)=='x'&&(o[k-1]|32)=='t'))k=fmt_s(o,k,".txt");
 o[k]=0;return k;
}
static u32 tool_guardar(const char *name,const u8 *t,u32 tn,char *o){
 char n[100];u32 nl=tool_name(name,n);if(!nl)return fmt_s(o,0,"Error: falta el nombre");
 u8 *buf=S->web;if(!buf)return fmt_s(o,0,"Error: sin memoria");u32 m=0;
 for(u32 i=0;i<tn&&m<WEB_BODY_BYTES-8;i++){u8 c=t[i];if(c==0xc2||c==0xc3){if(i+1<tn){buf[m++]=(u8)(((c&3)<<6)|(t[i+1]&0x3f));i++;}continue;}
  if(c>=0xe0){buf[m++]='?';i+=c>=0xf0?3:2;continue;}if(c>=0x80)continue;buf[m++]=c;}
 struct Disk d;if(!disk_open(&d))return fmt_s(o,0,"Error: no se puede abrir el disco");
 u32 k=0;
 if(super_ok(&d)&&dir_load(&d)){
  /* Never over an existing document: a number is added to the name. */
  for(u32 i=2;dir_find(n)!=DISCO_NADA&&i<10;i++){u32 b=nl-4;n[b]='-';n[b+1]=(char)('0'+i);n[b+2]=0;fmt_s(n,b+2,".txt");n[b+6]=0;}
  if(dir_find(n)!=DISCO_NADA)k=fmt_s(o,0,"Error: ya existen documentos con ese nombre");
  else if(file_put(&d,n,buf,m)){k=fmt_s(o,0,"Guardado como ");k=fmt_s(o,k,n);k=fmt_s(o,k,": el usuario puede abrirlo con el editor de texto");}
  else k=fmt_s(o,0,"Error: no se ha podido guardar");
 }else k=fmt_s(o,0,"Error: disco de datos sin formato");
 disk_close(&d);return k;
}
static u32 tool_leer(const char *name,char *o,u32 cap){
 char n[100];if(!tool_name(name,n))return fmt_s(o,0,"Error: falta el nombre");
 struct Disk d;if(!disk_open(&d))return fmt_s(o,0,"Error: no se puede abrir el disco");u32 k=0;
 if(super_ok(&d)&&dir_load(&d)){u32 e=dir_find(n);
  if(e==DISCO_NADA)k=fmt_s(o,0,"Error: no existe ese documento");
  else{u64 b=DIR[e].bytes;if(b>WEB_BODY_BYTES)b=WEB_BODY_BYTES;if(file_get(&d,e,S->web,b)){u32 lim=cap-8;for(u64 i=0;i<b&&k+3<lim;i++)k+=u8_put(o+k,S->web[i]);if(b&&k+3>=lim)k=fmt_s(o,k,"...");}else k=fmt_s(o,0,"Error de lectura");}}
 disk_close(&d);return k;
}
static u32 tool_listar(char *o,u32 cap){
 struct Disk d;if(!disk_open(&d))return fmt_s(o,0,"Error: no se puede abrir el disco");u32 k=0,n=0;
 if(super_ok(&d)&&dir_load(&d))for(u32 i=0;i<DS->total&&k+100<cap;i++)if(DIR[i].used&&has_prefix(DIR[i].name,TOOL_FOLDER)){const char *s=DIR[i].name+11;while(*s&&k+4<cap)k+=u8_put(o+k,(u8)*s++);o[k++]='\n';n++;}
 disk_close(&d);if(!n)k=fmt_s(o,0,"No hay documentos");return k;
}
static u32 tool_fecha(char *o){
 u32 k=stamp(o,0);return fmt_s(o,k," (hora del reloj de este ordenador)");
}
static u32 tool_tema(const char *t,u32 tn,char *o){
 struct AuState *a=au();if(!a)return fmt_s(o,0,"Error: sin memoria");
 a->qlen=au_read(AU_QUEUE,a->q,AU_QUEUE_BYTES);if(!au_push('P',t,tn,1))return fmt_s(o,0,"Ya estaba apuntado");
 au_write(AU_QUEUE,a->q,a->qlen);return fmt_s(o,0,"Apuntado: lo investigaras lo primero");
}
/* ---- More of the system for the AI (user, 2026-11-10: "todas esas ideas son buenas, aplicalas") ---- */
/* abrir_programa: the order is typed at the console when the answer is over; nothing runs now. */
static u32 tool_abrir(const char *p,char *o){
 /* "navegador" is not a console word: MONDAT opens it from the Internet lama (monitor/lama_link.h).
  * "explorador" is ARCHIVOS and "navegador" the web browser: not the same (user, 2026-11-13). Longest first. */
 static const struct {char name[24],line[24];} progs[]={
  {"explorador web","nav"},{"explorador de internet","nav"},{"navegador","nav"},{"internet","nav"},{"web","nav"},{"pagina","nav"},{"explorador","archivos"},
  {"calculadora","calc"},{"calc","calc"},{"editor","editor"},{"texto","editor"},{"damas","damas"},{"ajedrez","ajedrez"},
  {"archivos","archivos"},{"ficheros","archivos"},{"investigacion","ia investigacion"},{"automatizacion","ia autonomo"}};
 char w[32];u32 n=0;for(const u8 *s=(const u8 *)p;*s&&n<31;s++){u8 c=*s;if(c==0xc3&&s[1]){u8 d=s[1];s++;c=d==0xb3?'o':d==0xa1?'a':d==0xad?'i':d==0xa9?'e':d==0xba?'u':'?';}if(c>='A'&&c<='Z')c+=32;w[n++]=(char)c;}w[n]=0;
 for(u32 i=0;i<sizeof(progs)/sizeof(progs[0]);i++){u32 k=0;while(progs[i].name[k]&&w[k]==progs[i].name[k])k++;
  if(!progs[i].name[k]){u32 j=0;for(;progs[i].line[j];j++)S->after[j]=progs[i].line[j];S->after[j]=0;return fmt_s(o,0,"Se abrira en cuanto termines de contestar");}}
 return fmt_s(o,0,"Error: no conozco ese programa. Hay: navegador, explorador, calculadora, editor, damas, ajedrez, investigacion, automatizacion");
}
/* "abre el navegador": a plain order to open a program needs no model (user, 2026-11-13: "uf pensando es muy
 * lenta esta IA"; reading the list of tools took the model most of the wait). Only a verb, maybe an article,
 * the program's name and at most "por favor": anything more goes to the model as before. q is code page 437. */
static int direct_open(const char *q){
 char w[64];u32 n=0;
 for(const u8 *s=(const u8 *)q;*s&&n<63;s++){u8 c=*s;
  if(c==0xa0||c==0x85||c==0x83)c='a';else if(c==0x82||c==0x8a||c==0x90)c='e';else if(c==0xa1||c==0x8d)c='i';else if(c==0xa2||c==0x95)c='o';else if(c==0xa3||c==0x97||c==0x81)c='u';
  else if(c==0xa8||c==0xad||c=='?'||c=='!'||c=='.'||c==',')continue;
  if(c>='A'&&c<='Z')c+=32;w[n++]=(char)c;}
 w[n]=0;
 static const char verbs[][10]={"abreme ","abre ","abrir ","abra ","ejecuta ","lanza ","inicia ","arranca ","pon "};
 static const char arts[][6]={"el ","la ","los ","las ","un ","una ","mi "};
 const char *p=w;while(*p==' ')p++;int verb=0;
 for(u32 i=0;i<sizeof(verbs)/sizeof(verbs[0])&&!verb;i++){u32 k=0;while(verbs[i][k]&&p[k]==verbs[i][k])k++;if(!verbs[i][k]){p+=k;verb=1;}}
 if(!verb)return 0;
 for(u32 i=0;i<sizeof(arts)/sizeof(arts[0]);i++){u32 k=0;while(arts[i][k]&&p[k]==arts[i][k])k++;if(!arts[i][k]){p+=k;break;}}
 /* At most the name and "por favor": four words in all. */
 u32 words=0;for(const char *t=p;*t;){while(*t==' ')t++;if(!*t)break;words++;while(*t&&*t!=' ')t++;}
 if(!words||words>4)return 0;
 char r[200];tool_abrir(p,r);return S->after[0]!=0;
}
/* nucleo2: the program opens as soon as the answer (and its window) is over, as the lamas open it: the AI
 * runs it and the screen comes back to whoever called the AI. Interrupts on: the program needs the clock. */
static void after_launch(void){
 if(!S->after[0])return;char line[32];u32 n=0;for(;S->after[n]&&n<31;n++)line[n]=S->after[n];line[n]=0;S->after[0]=0;
 const char *a=line;if(word(&a,"ia")){if(word(&a,"investigacion"))cmd_autonomo(AU_LAMA,1);else if(word(&a,"autonomo"))cmd_autonomo(AU_LAMA,0);return;}
 u64 f;__asm__ volatile("pushfq\npopq %0":"=r"(f));S->silent=1;LET_IN(K->run(line,"lama"));S->silent=0;if(!(f&0x200))__asm__ volatile("cli");keys_forget();
}
/* estado_sistema: what the kernel's own pages say. */
static u32 ip_put(char *o,u32 k,u32 ip){for(int s=24;s>=0;s-=8){k=fmt(o,k,(ip>>s)&255);if(s)o[k++]='.';}return k;}
static u32 tool_estado(char *o,u32 cap){
 u32 k=fmt_s(o,0,"Encendido desde hace ");u64 sec=CLOCK/100;k=fmt(o,k,sec/3600);k=fmt_s(o,k," h ");k=fmt(o,k,sec/60%60);k=fmt_s(o,k," min. ");
 u64 ram=hw_ram();if(ram){k=fmt_s(o,k,"RAM ");k=fmt(o,k,(ram+(1ull<<29))>>30);k=fmt_s(o,k," GiB; la IA usa ");k=fmt(o,k,ia_used()>>20);k=fmt_s(o,k," MiB de su espacio. ");}
 k=fmt_s(o,k,"Modelo cargado: ");k=fmt_s(o,k,S->loaded?S->name:S->code_name);k=fmt_s(o,k,". ");
 static const char nic[5][20]={"inactiva","no disponible","activa","detenida","en error"};const struct Tarjeta *tj=(const struct Tarjeta *)K->find("tarjeta");const struct Red *rd=(const struct Red *)K->find("red");
 k=fmt_s(o,k,"Tarjeta de red ");if(!tj||tj->magic!=TARJETA_MAGIC)k=fmt_s(o,k,"sin controlador");else{k=fmt_s(o,k,tj->state<5?nic[tj->state]:"desconocida");k=fmt_s(o,k,tj->link?", con cable conectado":", sin enlace (cable)");if(tj->error){k=fmt_s(o,k,", error ");k=fmt(o,k,tj->error);}}
 k=fmt_s(o,k,". ");if(rd&&rd->magic==RED_MAGIC){k=fmt_s(o,k,"IP ");k=ip_put(o,k,rd->ip);k=fmt_s(o,k,", puerta de enlace ");k=ip_put(o,k,rd->gateway);k=fmt_s(o,k,". ");}else k=fmt_s(o,k,"Sin direccion IP configurada. ");
 struct Disk d;if(disk_open(&d)){if(super_ok(&d)&&dir_load(&d)){u64 used=0;u32 files=0;for(u32 i=0;i<DS->total;i++)if(DIR[i].used){used+=DIR[i].bytes;files++;}
   k=fmt_s(o,k,"Disco de datos: ");k=fmt(o,k,(d.sectors-DATA_LBA)*512/1000000000ull);k=fmt_s(o,k," GB, ");k=fmt(o,k,files);k=fmt_s(o,k," archivos que ocupan ");k=fmt(o,k,used>>20);k=fmt_s(o,k," MB. ");}disk_close(&d);}
 const struct BootInfo *bi=K->boot_info();
 if(bi->pack){const u8 *p=(const u8 *)bi->pack;u32 count=*(const u32 *)(p+16);if(count<=64){k=fmt_s(o,k,"Modulos: ");for(u32 i=0;i<count&&k+20<cap;i++){const char *nm=(const char *)(p+64+i*20);for(u32 j=0;j<12&&nm[j];j++)o[k++]=nm[j];o[k++]=i+1<count?',':'.';o[k++]=' ';}}}
 return k;
}
/* buscar_archivos: names, and the text of the small text files, that hold the words (case aside). */
static int has_ci(const u8 *t,u32 n,const u8 *w,u32 wn){for(u32 i=0;i+wn<=n;i++){u32 j=0;while(j<wn){u8 a=t[i+j],b=w[j];if(a>='A'&&a<='Z')a+=32;if(b>='A'&&b<='Z')b+=32;if(a!=b)break;j++;}if(j==wn)return 1;}return 0;}
static u32 tool_buscar(const u8 *w,u32 wn,char *o,u32 cap){
 if(!wn)return fmt_s(o,0,"Error: falta que buscar");u8 lw[100];u32 ln=0;
 /* The disk keeps Latin-1: the word too. */
 for(u32 i=0;i<wn&&ln<99;i++){u8 c=w[i];if(c==0xc2||c==0xc3){if(i+1<wn){lw[ln++]=(u8)(((c&3)<<6)|(w[i+1]&0x3f));i++;}}else lw[ln++]=c;}
 struct Disk d;if(!disk_open(&d))return fmt_s(o,0,"Error: no se puede abrir el disco");u32 k=0,found=0;
 if(super_ok(&d)&&dir_load(&d))for(u32 i=0;i<DS->total&&found<20&&k+120<cap;i++){if(!DIR[i].used)continue;u32 nl=0;while(nl<96&&DIR[i].name[nl])nl++;
  int hit=has_ci((const u8 *)DIR[i].name,nl,lw,ln),inside=0;
  if(!hit&&nl>4&&DIR[i].name[nl-4]=='.'&&(DIR[i].name[nl-3]|32)=='t'&&DIR[i].bytes&&DIR[i].bytes<=262144&&file_get(&d,i,S->web,DIR[i].bytes))inside=hit=has_ci(S->web,(u32)DIR[i].bytes,lw,ln);
  if(hit){for(u32 j=0;j<nl;j++)k+=u8_put(o+k,(u8)DIR[i].name[j]);k=fmt_s(o,k,inside?" (dentro del texto)\n":"\n");found++;}}
 disk_close(&d);if(!found)k=fmt_s(o,0,"No hay ningun archivo con eso");return k;
}
/* ver_dispositivos: every PCI function, with its class and, from pci.ids, its name. */
static u32 pci_class(char *o,u32 k,u32 cl){
 static const struct {u16 c;char n[26];} t[]={{0x0106,"controladora SATA"},{0x0108,"controladora NVMe"},{0x0101,"controladora IDE"},{0x0200,"red Ethernet"},{0x0280,"red inalambrica"},{0x0300,"grafica"},{0x0403,"sonido HD Audio"},{0x0401,"sonido"},{0x0600,"puente del procesador"},{0x0601,"puente ISA/LPC"},{0x0604,"puente PCI"},{0x0c03,"controladora USB"},{0x0c05,"bus SMBus"},{0x0780,"comunicaciones"},{0x0700,"puerto serie"},{0x0880,"periferico del sistema"},{0x1180,"sensor"}};
 for(u32 i=0;i<sizeof(t)/sizeof(t[0]);i++)if(t[i].c==cl)return fmt_s(o,k,t[i].n);k=fmt_s(o,k,"clase ");return hw_hex(o,k,cl);
}
static u32 tool_dispositivos(char *o,u32 cap){
 struct HwIds t;t.n=0;u32 ids[HW_IDS_MAX],cls[HW_IDS_MAX],bdf[HW_IDS_MAX],n=0;
 for(u32 b=0;b<16*32*8&&n<HW_IDS_MAX;b++){u32 id=cfg(b,0);if((id&0xffff)==0xffff||!id)continue;ids[n]=id;cls[n]=cfg(b,8)>>16;bdf[n]=b;n++;hw_ids_want(&t,id);if((b&7)==0&&!(cfg(b,12)&0x800000))b+=7;}
 hw_ids_find(&t);u32 k=0;
 for(u32 i=0;i<n&&k+120<cap;i++){k=fmt(o,k,bdf[i]>>8);o[k++]=':';k=fmt(o,k,(bdf[i]>>3)&31);o[k++]='.';k=fmt(o,k,bdf[i]&7);o[k++]=' ';k=pci_class(o,k,cls[i]);k=fmt_s(o,k,": ");
  const char *nm=hw_ids_name(&t,ids[i]);if(nm)k=fmt_s(o,k,nm);else{k=hw_hex(o,k,ids[i]&0xffff);o[k++]=':';k=hw_hex(o,k,ids[i]>>16);}o[k++]='\n';}
 return k;
}
/* leer_consola: the last lines of the console, as the kernel keeps them (code page 437). */
static u32 tool_consola(char *o,u32 cap){
 (void)cap;return fmt_s(o,0,"Error: en este sistema la IA no puede leer la consola");
}
/* The call, as the model wrote it between the tags; the answer for <tool_response>. */
static u32 tool_manual(const u8 *q,u32 qn,char *o,u32 cap);
/* 2026-12-08 (security review): with text from Internet in the conversation, a page could have written orders for
 * the model; then the tools that change something (save a document, open a program) are refused. ia nuevo frees them. */
static int tool_locked;
static u32 tool_run(const u8 *b,u32 n,char *o,u32 cap){
 u8 name[40],arg[300];u32 at=js_find(b,n,0,"name");u32 nn=at<n?js_string(b,n,at,name,sizeof(name)-1):0;name[nn]=0;
 const char *nm=(const char *)name;
 if(tool_locked&&(same(nm,"guardar_documento")||same(nm,"abrir_programa")))return fmt_s(o,0,"Error: hay texto de Internet en esta conversacion; por seguridad no se guarda ni se abre nada. Dile al usuario que lo pida en una conversacion nueva.");
 if(same(nm,"calcular")){u32 p=js_find(b,n,0,"expresion");u32 an=p<n?js_string(b,n,p,arg,sizeof(arg)-1):0;arg[an]=0;return tool_calcular((const char *)arg,o);}
 if(same(nm,"guardar_documento")||same(nm,"leer_documento")){u32 p=js_find(b,n,0,"nombre");u32 an=p<n?js_string(b,n,p,arg,sizeof(arg)-1):0;arg[an]=0;
  if(nm[0]=='l')return tool_leer((const char *)arg,o,cap);
  u32 q=js_find(b,n,0,"texto");if(q>=n)return fmt_s(o,0,"Error: falta el texto");
  /* Decoding in place is safe: the text never grows. */
  u8 *t=(u8 *)b+q;u32 tn=js_string(b,n,q,t,n-q);return tool_guardar((const char *)arg,t,tn,o);}
 if(same(nm,"listar_documentos"))return tool_listar(o,cap);
 if(same(nm,"fecha_hora"))return tool_fecha(o);
 if(same(nm,"proponer_tema")){u32 p=js_find(b,n,0,"tema");u32 an=p<n?js_string(b,n,p,arg,sizeof(arg)-1):0;return tool_tema((const char *)arg,an,o);}
 if(same(nm,"abrir_programa")){u32 p=js_find(b,n,0,"programa");u32 an=p<n?js_string(b,n,p,arg,sizeof(arg)-1):0;arg[an]=0;return tool_abrir((const char *)arg,o);}
 if(same(nm,"consultar_manual")){u32 p=js_find(b,n,0,"tema");u32 an=p<n?js_string(b,n,p,arg,sizeof(arg)-1):0;return tool_manual(arg,an,o,cap);}
 if(same(nm,"estado_sistema"))return tool_estado(o,cap);
 if(same(nm,"buscar_archivos")){u32 p=js_find(b,n,0,"texto");u32 an=p<n?js_string(b,n,p,arg,sizeof(arg)-1):0;return tool_buscar(arg,an,o,cap);}
 if(same(nm,"ver_dispositivos"))return tool_dispositivos(o,cap);
 if(same(nm,"leer_consola"))return tool_consola(o,cap);
 if(same(nm,"ejecutar_javascript"))return tool_js(b,n,o,cap);
 return fmt_s(o,0,"Error: no existe esa herramienta");
}
