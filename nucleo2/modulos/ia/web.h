/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The AI goes out to read: HTTPS through the kernel's own client (the same door the browser uses),
 * a library on the data disk, and the search over it that feeds the answers.
 * What comes from the network is data. Nothing here runs it, the model has no tool that acts, and
 * the notes reach the model marked as data. A question only leaves the machine with "ia investiga".
 * The body lands in the arena, not in the shared sink, because the Asistente window keeps the
 * screen there. The library is kept in the arena too, and goes to disk through BUF.
 * On the data disk it is the AI's own folder, so anyone can see what it keeps and what it looks up:
 *   IA/Investigado/TEMA.txt   one file per topic: 0x01 title TAB url LF, then the text. UTF-8.
 *   IA/Registro/consultas.txt one line per address read: date, what for, address. */
#define WEB_BODY_BYTES (4ull<<20)
#define SAB_BYTES (64ull<<20) /* About 2,500 articles; the HP has 16 GB (user, 2026-11-10). */
#define SAB_DIR "IA/Investigado/"
#define LOG_NAME "IA/Registro/consultas.txt"
#define LOG_BYTES (256u<<10)
#define WEB_ARTICLE_MAX 65536u
#define WEB_RESULTS 3u
#define WEB_SECONDS 30u
#define NOTE_BYTES 1200u
#define NOTE_PARAGRAPH 500u
static u8 *web_body(void){if(!S->web)S->web=raw_alloc(WEB_BODY_BYTES);return S->web;}
static int web_engine(void);
static int web_fetch(const char *url,u32 *got,u32 *status,u32 *error,int *stopped);
static int web_get_once(const char *url,u32 *got,int quiet);
static void web_say(const char *m);
/* Why the last download failed: web_st 0 means it ran out of time, ~0 means it never left. */
static void web_report(void){
 if(S->web_st==~0u)return;text("IA: la descarga falla (");
 if(!S->web_st)text("tiempo agotado");else{text("estado ");num(S->web_st);text(", error ");num(S->web_err);text(", HTTP ");num(S->web_status);}
 text(")\n");
}
/* 1: finished with a body; 0: failed, already said why; -1: a key stopped it.
 * A failed secure connection is tried once more: some servers drop the first one now and then. */
static void web_log(const char *why,const char *url);
static int web_get_why(const char *url,u32 *got,const char *why);
static int web_get(const char *url,u32 *got){return web_get_why(url,got,"descarga");}
static int web_get_why(const char *url,u32 *got,const char *why){
 int r=web_get_once(url,got,1);if(r>0)web_log(why,url);if(r)return r;
 /* An answer from the server (404, 429...) is not tried again; a failed connection is. */
 if(S->web_st==~0u||S->web_status){web_report();S->web_fails++;return 0;}
 u64 until=CLOCK+100;while(CLOCK<until)LET_IN(__asm__ volatile("hlt"));
 r=web_get_once(url,got,0);if(r>0)web_log(why,url);
 /* Counted, so the study by itself can tell a network failure from a topic that does not exist. */
 if(!r)S->web_fails++;
 return r;
}
/* One download through the browser's engine (ia.c web_fetch), into S->web. */
static int web_get_once(const char *url,u32 *got,int quiet){
 *got=0;S->web_st=~0u;S->web_err=0;S->web_status=0;u8 *body=web_body();if(!body){text("IA: no queda memoria para descargar\n");return 0;}
 u32 n=0;while(url[n])n++;if(n>190){text("IA: direccion demasiado larga\n");return 0;}
 if(!web_engine()){text("IA: no hay red (falta el motor o el servicio de red)\n");return 0;}
 u32 status=0,error=0;int stopped=0;int r=web_fetch(url,got,&status,&error,&stopped);
 if(stopped)return -1;
 if(r)return 1;
 S->web_st=r==0&&error==7?0:8;S->web_err=error;S->web_status=status;
 if(!quiet)web_report();return 0;
}
/* ---- JSON: only finding a key and reading a string or a number ---- */
static u32 js_find(const u8 *b,u32 n,u32 from,const char *key){
 u32 k=0;while(key[k])k++;
 for(u32 i=from;i+k+3<n;i++){if(b[i]!='"')continue;u32 j=0;while(j<k&&b[i+1+j]==(u8)key[j])j++;if(j<k||b[i+1+k]!='"')continue;u32 a=i+k+2;while(a<n&&b[a]==' ')a++;if(a<n&&b[a]==':'){a++;while(a<n&&b[a]==' ')a++;return a;}}
 return n;
}
static u32 js_hex4(const u8 *b){u32 v=0;for(u32 i=0;i<4;i++){u8 c=b[i];v=v<<4|(c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0);}return v;}
/* The string at b[at] into o; stops at cap, and the rest of the string is dropped. */
static u32 js_string(const u8 *b,u32 n,u32 at,u8 *o,u32 cap){
 if(at>=n||b[at]!='"')return 0;u32 k=0;
 for(u32 i=at+1;i<n&&b[i]!='"';i++){
  u32 c=b[i];
  if(c=='\\'&&i+1<n){u8 e=b[++i];
   if(e=='n')c='\n';else if(e=='t')c=' ';else if(e=='r')continue;else if(e=='b'||e=='f')continue;
   else if(e=='u'&&i+4<n){c=js_hex4(b+i+1);i+=4;
    if(c>=0xd800&&c<0xdc00&&i+6<n&&b[i+1]=='\\'&&b[i+2]=='u'){u32 d=js_hex4(b+i+3);i+=6;c=0x10000+((c-0xd800)<<10)+(d-0xdc00);}
    if(k+4>=cap)break;k+=u8_put((char *)o+k,c);continue;}
   else c=e;}
  if(k+1>=cap)break;o[k++]=(u8)c;
 }
 return k;
}
static u64 js_number(const u8 *b,u32 n,u32 at){u64 v=0;while(at<n&&b[at]>='0'&&b[at]<='9')v=v*10+b[at++]-'0';return v;}
/* ---- The library ---- */
static u8 *sab_area(void){if(!S->sab)S->sab=raw_alloc(SAB_BYTES);return S->sab;}
static int has_prefix(const char *n,const char *p){while(*p)if(*n++!=*p++)return 0;return 1;}
/* A file of the data disk into memory, through BUF. */
static int file_get(struct Disk *d,u32 k,u8 *to,u64 bytes){
 const u32 per=BUF_BYTES/512;u64 lba=DIR[k].lba;
 for(u64 done=0;done<bytes;){u64 left=(bytes-done+511)/512;u32 c=left>per?per:(u32)left;if(!blk(d,BUF,lba+done/512,c,0))return 0;u64 m=(u64)c*512;if(m>bytes-done)m=bytes-done;memcpy(to+done,BUF,m);done+=m;}
 return 1;
}
/* Every topic of the folder, one after the other. */
/* 2026-11-28: one file per topic had filled the data disk's directory (2,798 of its 4,096 entries on the HP).
 * The topics now go together in parts of up to 2 MiB, IA/Investigado/saber_000.txt, saber_001.txt...; each topic
 * starts with its 0x01 mark, so a part holds whole topics and their order does not matter. The old one-topic
 * files are gathered into parts the first time the library is read, each deleted only after its part is written. */
#define SAB_PART "IA/Investigado/saber_"
#define PART_BYTES (2u<<20)
static int sab_part=-1;static u32 sab_part_len;static u8 *part_buf;
#define PART_LIST 4096u   /* old files gathered into one part at most; the rest go in the next */
static u32 part_list[PART_LIST];
static void part_name(char *o,u32 i){u32 k=0;const char *p=SAB_PART;while(*p)o[k++]=*p++;o[k++]=(char)('0'+i/100%10);o[k++]=(char)('0'+i/10%10);o[k++]=(char)('0'+i%10);o[k++]='.';o[k++]='t';o[k++]='x';o[k++]='t';o[k]=0;}
static u32 part_num(const char *n){const char *p=n;u32 k=0;while(SAB_PART[k])k++;p+=k;u32 v=0;while(*p>='0'&&*p<='9')v=v*10+(u32)(*p++-'0');return v;}
static int part_write(struct Disk *d,u32 cl,u32 nl){
 char name[64];part_name(name,(u32)(sab_part+1));
 if(!file_put(d,name,part_buf,cl))return 0;
 sab_part++;sab_part_len=cl;
 for(u32 i=0;i<nl;i++){char nm[96];u32 k=part_list[i];for(u32 z=0;z<96;z++)nm[z]=DIR[k].name[z];DS->borrar(nm);}
 return 1;
}
static void sab_gather(struct Disk *d){
 if(!part_buf)part_buf=raw_alloc(PART_BYTES);if(!part_buf)return;
 u32 cl=0,nl=0,moved=0;
 for(u32 k=0;k<DS->total;k++){
  if(!DIR[k].used||!has_prefix(DIR[k].name,SAB_DIR)||has_prefix(DIR[k].name,SAB_PART))continue;
  u64 bytes=DIR[k].bytes;if(!bytes||bytes+1>PART_BYTES)continue;
  if(cl+bytes+1>PART_BYTES||nl==PART_LIST){if(!part_write(d,cl,nl))return;moved+=nl;cl=0;nl=0;}
  if(!file_get(d,k,part_buf+cl,bytes))return;
  cl+=(u32)bytes;if(part_buf[cl-1]!='\n')part_buf[cl++]='\n';part_list[nl++]=k;
 }
 if(nl&&part_write(d,cl,nl))moved+=nl;
 if(moved){text("IA: he juntado ");num(moved);text(" temas investigados en ");num((u64)(sab_part+1));text(" archivos\n");}
}
static int sab_load(void){
 if(S->sab_ok)return 1;if(!sab_area())return 0;S->sab_len=0;
 struct Disk d;if(!disk_open(&d))return 0;
 int ok=0,skipped=0;u32 old=0;sab_part=-1;sab_part_len=0;
 if(super_ok(&d)&&dir_load(&d)){ok=1;
  for(u32 k=0;k<DS->total&&ok;k++){if(!DIR[k].used||!has_prefix(DIR[k].name,SAB_DIR))continue;u64 bytes=DIR[k].bytes;
   if(has_prefix(DIR[k].name,SAB_PART)){int p=(int)part_num(DIR[k].name);if(p>sab_part){sab_part=p;sab_part_len=(u32)bytes;}}else old++;
   if(!bytes)continue;if(S->sab_len+bytes+1>SAB_BYTES){skipped=1;continue;}if(!file_get(&d,k,S->sab+S->sab_len,bytes)){ok=0;break;}
   S->sab_len+=(u32)bytes;if(S->sab[S->sab_len-1]!='\n')S->sab[S->sab_len++]='\n';}
  /* Gathered only when everything was read: what did not fit in memory stays where it is. */
  if(ok&&old&&!skipped)sab_gather(&d);}
 disk_close(&d);S->sab_ok=(u32)ok;return ok;
}
/* file_put: plat.h (DISCO.MOD). */
static u8 fold_at(const u8 *p,u32 left,u32 *step);
/* The topic's file name: its title without accents or signs, so the console can name it too. */
static u32 topic_name(char *o,const u8 *title,u32 tn){
 u32 k=0;const char *p=SAB_DIR;while(*p)o[k++]=*p++;u32 start=k,space=0;
 for(u32 i=0;i<tn&&k<86;){u32 step;u8 c=fold_at(title+i,tn-i,&step);i+=step;
  if(!c){space=k>start;continue;}if(space){o[k++]='_';space=0;}o[k++]=(char)c;}
 if(k==start)o[k++]='x';o[k++]='.';o[k++]='t';o[k++]='x';o[k++]='t';o[k]=0;return k;
}
/* A new topic goes at the end of the last part, or starts the next one. */
static int sab_save(const u8 *title,u32 tn,u32 at,u32 len){
 (void)title;(void)tn;
 if(!part_buf)part_buf=raw_alloc(PART_BYTES);if(!part_buf||len>PART_BYTES)return 0;
 struct Disk d;if(!disk_open(&d))return 0;int ok=0;
 if(super_ok(&d)&&dir_load(&d)){
  char name[64];u32 k=DISCO_NADA,have=0;
  if(sab_part>=0&&sab_part_len+len<=PART_BYTES){part_name(name,(u32)sab_part);k=dir_find(name);}
  if(k!=DISCO_NADA&&DIR[k].bytes+len<=PART_BYTES&&file_get(&d,k,part_buf,DIR[k].bytes))have=(u32)DIR[k].bytes;
  else{sab_part++;part_name(name,(u32)sab_part);}
  memcpy(part_buf+have,S->sab+at,len);
  ok=file_put(&d,name,part_buf,have+len);if(ok)sab_part_len=have+len;
 }
 disk_close(&d);return ok;
}
/* ---- The log: what it read, when and why ---- */
static u32 two(char *o,u32 k,u32 v){o[k++]=(char)('0'+v/10%10);o[k++]=(char)('0'+v%10);return k;}
static void web_log(const char *why,const char *url){
 if(!S->logb)S->logb=raw_alloc(LOG_BYTES);if(!S->logb)return;
 struct Disk d;if(!disk_open(&d))return;
 if(super_ok(&d)&&dir_load(&d)){
  u32 have=0,k=dir_find(LOG_NAME);
  if(k!=DISCO_NADA&&DIR[k].bytes<=LOG_BYTES&&file_get(&d,k,S->logb,DIR[k].bytes))have=(u32)DIR[k].bytes;
  /* Full: the older half goes, from a line start. */
  if(have+400>LOG_BYTES){u32 cut=have/2;while(cut<have&&S->logb[cut-1]!='\n')cut++;memcpy(S->logb,S->logb+cut,have-cut);have-=cut;}
  char *o=(char *)S->logb+have;u32 n=0;
  n=stamp(o,n);
  o[n++]=' ';n=fmt_s(o,n,why);o[n++]=' ';for(u32 i=0;url[i]&&i<190;i++)o[n++]=url[i];o[n++]='\n';
  file_put(&d,LOG_NAME,S->logb,have+n);
 }
 disk_close(&d);
}
/* ---- Every question and its answer, for the user to read later or send to the Lenovo (user, 2026-11-12) ---- */
#define CONV_NAME "IA/Registro/conversaciones.txt"
#define CONV_BYTES (256u<<10)
#define REPLY_BYTES 16384u
static void conv_start(void){if(!S->convb)S->convb=raw_alloc(CONV_BYTES+REPLY_BYTES);S->conv_len=0;}
static void conv_add(const char *o,u32 n){if(!S->convb)return;u8 *r=S->convb+CONV_BYTES;for(u32 i=0;i<n&&S->conv_len<REPLY_BYTES;i++)r[S->conv_len++]=(u8)o[i];}
static void conv_save(const char *q){
 if(!S->convb||!S->conv_len)return;
 struct Disk d;if(!disk_open(&d))return;
 if(super_ok(&d)&&dir_load(&d)){
  u8 *b=S->convb;u32 have=0,k=dir_find(CONV_NAME);
  if(k!=DISCO_NADA&&DIR[k].bytes<=CONV_BYTES&&file_get(&d,k,b,DIR[k].bytes))have=(u32)DIR[k].bytes;
  /* Full: the older half goes, from a line start. */
  if(have+S->conv_len+1600>CONV_BYTES){u32 cut=have/2;while(cut<have&&b[cut-1]!='\n')cut++;memcpy(b,b+cut,have-cut);have-=cut;}
  char *o=(char *)b+have;u32 n=0;
  n=stamp(o,n);
  n=fmt_s(o,n," - ");{const char *mn=S->cur==&S->mc?S->code_name:S->name;for(u32 i=0;i<40&&mn[i];i++)o[n++]=mn[i];}
 /* How long it took (2026-11-13: the user finds it slow; read from the Lenovo with "lenovo.py leer"). */
  n=fmt_s(o,n," - leida en ");n=fmt(o,n,S->last_read/100);o[n++]=',';n=fmt(o,n,S->last_read/10%10);n=fmt_s(o,n," s, ");n=fmt(o,n,S->last_gen/100);o[n++]=',';n=fmt(o,n,S->last_gen/10%10);n=fmt_s(o,n," palabras/s");
  n=fmt_s(o,n,"\n> ");n+=line_utf8(q,o+n,1300);o[n++]='\n';
  memcpy(o+n,S->convb+CONV_BYTES,S->conv_len);n+=S->conv_len;o[n++]='\n';o[n++]='\n';
  file_put(&d,CONV_NAME,b,have+n);
 }
 disk_close(&d);
}
static int sab_has(const char *url){u32 n=0;while(url[n])n++;
 for(u32 i=0;i+n<S->sab_len;i++)if(S->sab[i]=='\t'){u32 j=0;while(j<n&&S->sab[i+1+j]==(u8)url[j])j++;if(j==n&&S->sab[i+1+n]=='\n')return 1;}
 return 0;
}
/* The lists at the end of an article say nothing a reader needs. */
static u32 sab_trim(const u8 *t,u32 n){
 static const char ends[][22]={"\n== Referencias","\n== V\303\251ase tambi","\n== Enlaces externos","\n== Notas","\n== Bibliograf","\n== Fuentes","\n== References","\n== See also","\n== External links"};
 for(u32 i=0;i<n;i++)if(t[i]=='\n'&&i+2<n&&t[i+1]=='=')for(u32 e=0;e<sizeof(ends)/sizeof(ends[0]);e++){u32 k=0;while(ends[e][k]&&i+k<n&&t[i+k]==(u8)ends[e][k])k++;if(!ends[e][k])return i;}
 return n;
}
/* Adds a topic in memory and writes its file. 0 when it does not fit. */
static int sab_add(const u8 *title,u32 tn,const char *url,const u8 *t,u32 n){
 u32 un=0;while(url[un])un++;n=sab_trim(t,n);if((u64)S->sab_len+tn+un+n+4>SAB_BYTES)return 0;
 u32 at=S->sab_len;u8 *o=S->sab+at;u32 k=0;o[k++]=1;memcpy(o+k,title,tn);k+=tn;o[k++]='\t';memcpy(o+k,url,un);k+=un;o[k++]='\n';memcpy(o+k,t,n);k+=n;o[k++]='\n';S->sab_len+=k;
 if(!sab_save(title,tn,at,k))text("IA: no se ha podido guardar el tema en el disco\n");
 return 1;
}
/* ---- The search: paragraphs that hold the words of the question ---- */
#define Q_WORDS 8u
#define Q_LEN 24u
/* Lower case without accents, one letter at a time. Anything else is 0. */
static u8 fold_at(const u8 *p,u32 left,u32 *step){
 u8 c=p[0];*step=1;
 if(c>='a'&&c<='z')return c;if(c>='A'&&c<='Z')return (u8)(c+32);if(c>='0'&&c<='9')return c;
 if(c==0xc3&&left>1){*step=2;static const char map[]="aaaaaaaceeeeiiiidnooooo/ouuuuypy";u8 x=p[1];if(x>=0x80&&x<=0xbf){u8 m=(u8)map[(x-0x80)&31];return m=='/'||m=='p'?0:m;}}
 else if(c>=0x80){u32 s=(c&0xe0)==0xc0?2:(c&0xf0)==0xe0?3:(c&0xf8)==0xf0?4:1;*step=s>left?left:s;}
 return 0;
}
static int q_common(const char *w){
 static const char list[][10]={"buenas","saludos","como","para","pero","porque","cual","cuales","donde","cuando","esta","este","esto","estas","estos","sobre","tiene","tienen","hace","hacer","quien","quienes","dime","sabes","saber","puedes","puede","hola","gracias","vale","explica","aprendido","buenos","dias","tardes","noches","adios","cuentame","chiste","poema","escribe","traduce","calcula","resume","quiero","necesito","hemos","tengo","eres","algo","cosa","cosas","mucho","muy","desde","entre","hasta","tambien","ahora","what","which","where","when","that","this","with","from","dame","lista","listas","otra","otro","otras","otros","ponme","favor","ejemplo","ejemplos","elegir","opcion","opciones","resto","demas"};
 for(u32 i=0;i<sizeof(list)/sizeof(list[0]);i++)if(same(list[i],w))return 1;return 0;
}
static u32 q_words(const u8 *q,u32 n,char w[Q_WORDS][Q_LEN]){
 u32 count=0;for(u32 i=0;i<n&&count<Q_WORDS;){u32 k=0,step;
  while(i<n){u8 c=fold_at(q+i,n-i,&step);if(!c)break;if(k<Q_LEN-1)w[count][k++]=(char)c;i+=step;}
  w[count][k]=0;if(k>=4&&!q_common(w[count]))count++;
  while(i<n&&!fold_at(q+i,n-i,&step))i+=step;}
 return count;
}
static int w_at(const u8 *t,u32 left,const char *w){u32 i=0,step;for(u32 k=0;w[k];k++){if(i>=left)return 0;if(fold_at(t+i,left-i,&step)!=(u8)w[k])return 0;i+=step;}return 1;}
/* Hits in text, as a bit for each word. */
static u32 q_hits(const u8 *t,u32 n,char w[Q_WORDS][Q_LEN],u32 count){
 u32 hits=0,full=(1u<<count)-1;
 for(u32 i=0;i<n&&hits!=full;i++){u8 c=t[i];if(c>='A'&&c<='Z')c=(u8)(c+32);if(c>=0x80&&c!=0xc3)continue;
  for(u32 k=0;k<count;k++)if(!(hits>>k&1)&&w_at(t+i,n-i,w[k]))hits|=1u<<k;}
 return hits;
}
static u32 bits(u32 v){u32 n=0;while(v){n+=v&1;v>>=1;}return n;}
/* Is this title just what was asked, no more and no less? "Historia de Espana" for "cuentame la historia de Espana", not
 * "Real Academia de la Historia" (2026-12-22, on the laptop: the answer spoke of the Academy). */
static int title_is(const u8 *t,u32 n,char w[Q_WORDS][Q_LEN],u32 count){char tw[Q_WORDS][Q_LEN];return q_words(t,n,tw)==count&&q_hits(t,n,w,count)==(1u<<count)-1;}
struct Note {u32 at,len,head,score;};
/* The best three paragraphs for the question, with where each came from, into o. */
static u32 sab_notes(const char *q,char *o,u32 cap){
 if(!sab_load()||!S->sab_len)return 0;
 u8 uq[512];u32 un=line_utf8(q,(char *)uq,sizeof(uq));char w[Q_WORDS][Q_LEN];u32 count=q_words(uq,un,w);if(!count)return 0;
 struct Note best[3];for(u32 i=0;i<3;i++)best[i].score=0;
 u32 need=(count+1)/2,head=0,title_hits=0,exact=0,intro=0;const u8 *t=S->sab;u32 n=S->sab_len;
 for(u32 i=0;i<n;){u32 e=i;while(e<n&&t[e]!='\n')e++;
  if(t[i]==1){head=i;u32 tab=i;while(tab<e&&t[tab]!='\t')tab++;title_hits=q_hits(t+i+1,tab-i-1,w,count);exact=(u32)title_is(t+i+1,tab-i-1,w,count);intro=1;}
  else if(t[i]=='=')intro=0;
  else if(e-i>=60&&t[i]!='='){u32 hits=q_hits(t+i,e-i,w,count);u32 both=bits(hits|title_hits);
   if(hits&&both>=need){u32 score=bits(hits)*4+both*2+exact*(intro?40:20);   /* the very article asked for, and its opening, first */
   for(u32 b=0;b<3;b++)if(score>best[b].score){for(u32 m=2;m>b;m--)best[m]=best[m-1];best[b]=(struct Note){i,e-i,head,score};break;}}}
  i=e+1;}
 u32 k=0;
 for(u32 b=0;b<3&&best[b].score;b++){const u8 *h=t+best[b].head+1;u32 tab=0;while(h[tab]!='\t'&&h[tab]!='\n')tab++;u32 end=tab;while(h[end]!='\n')end++;
  u32 len=best[b].len>NOTE_PARAGRAPH?NOTE_PARAGRAPH:best[b].len;
  while(len<best[b].len&&(t[best[b].at+len]&0xc0)==0x80)len--;
  if(k+tab+(end-tab)+len+24>cap)break;
  o[k++]='[';memcpy(o+k,h,tab);k+=tab;o[k++]=']';o[k++]=' ';memcpy(o+k,t+best[b].at,len);k+=len;
  k=fmt_s(o,k," (Fuente: ");memcpy(o+k,h+tab+1,end-tab-1);k+=end-tab-1;o[k++]=')';o[k++]='\n';}
 return k;
}
/* ---- Commands ---- */
static u32 url_topic(char *o,u32 k,const u8 *t,u32 n){
 for(u32 i=0;i<n&&k<186;i++){u8 c=t[i];
  if((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='-'||c=='_'||c=='.')o[k++]=(char)c;
  else if(c==' ')o[k++]='+';
  else{o[k++]='%';o[k++]="0123456789ABCDEF"[c>>4];o[k++]="0123456789ABCDEF"[c&15];}}
 o[k]=0;return k;
}
struct Result {u64 id;u32 tn;u8 title[120];};
static void show_title(const u8 *t,u32 n){S->utf_need=0;show_utf8((const char *)t,n);}
/* Results of a search in one Wikipedia; 0 when it fails or finds nothing. */
static u32 wiki_search(const char *lang,const u8 *uq,u32 un,struct Result *r,int *stop){
 char url[200];u32 k=fmt_s(url,0,"https://");k=fmt_s(url,k,lang);k=fmt_s(url,k,".wikipedia.org/w/api.php?action=query&format=json&formatversion=2&list=search&srprop=&srlimit=3&srsearch=");
 k=url_topic(url,k,uq,un);u32 got;int ok=web_get_why(url,&got,"busca en Wikipedia");if(ok<0)*stop=1;if(ok<=0)return 0;
 const u8 *b=S->web;u32 found=0,at=js_find(b,got,0,"search");
 while(found<WEB_RESULTS){u32 a=js_find(b,got,at,"title");if(a>=got)break;r[found].tn=js_string(b,got,a,r[found].title,sizeof(r[found].title));u32 p=js_find(b,got,a,"pageid");if(p>=got)break;r[found].id=js_number(b,got,p);if(r[found].id&&r[found].tn)found++;at=p;}
 return found;
}
/* Reads up to limit articles on the words given and keeps them. Returns how many it could count on. */
static u32 wiki_learn(const u8 *uq,u32 un,u32 limit,char sources[][96],int *stop){
 const char *lang="es";struct Result r[WEB_RESULTS];u32 found=wiki_search(lang,uq,un,r,stop);
 if(!found&&!*stop){lang="en";found=wiki_search(lang,uq,un,r,stop);}
 if(*stop||!found)return 0;
 {char w[Q_WORDS][Q_LEN];u32 count=q_words(uq,un,w);if(count)for(u32 i=1;i<found;i++)if(title_is(r[i].title,r[i].tn,w,count)){if(!title_is(r[0].title,r[0].tn,w,count)){struct Result x=r[0];r[0]=r[i];r[i]=x;}break;}}
 if(found>limit)found=limit;
 u32 kept=0;
 for(u32 i=0;i<found;i++){
  char url[192];u32 k=fmt_s(url,0,"https://");k=fmt_s(url,k,lang);k=fmt_s(url,k,".wikipedia.org/w/api.php?action=query&format=json&formatversion=2&prop=extracts&explaintext=1&pageids=");k=fmt(url,k,r[i].id);url[k]=0;
  char src[96];u32 j=fmt_s(src,0,"https://");j=fmt_s(src,j,lang);j=fmt_s(src,j,".wikipedia.org/?curid=");j=fmt(src,j,r[i].id);src[j]=0;
  move(sources[kept],src,j+1);
  if(S->sink==TO_CONSOLE){text("Leyendo: ");show_title(r[i].title,r[i].tn);put('\n');}
  if(sab_has(src)){kept++;continue;}
  u32 got;int ok=web_get_why(url,&got,"lee un articulo");if(ok<0){*stop=1;break;}if(!ok)continue;
  u32 at=js_find(S->web,got,0,"extract");
  /* Decoding in place is safe: the text never grows. */
  u32 n=js_string(S->web,got,at,S->web,got<WEB_ARTICLE_MAX?got:WEB_ARTICLE_MAX);
  if(n<60)continue;
  if(!sab_add(r[i].title,r[i].tn,src,S->web,n)){text("IA: la biblioteca esta llena\n");break;}
  kept++;
 }
 return kept;
}
static void cmd_investiga(const char *topic){
 calibrate();S->sink=TO_CONSOLE;if(!sab_load()||!web_body()){text("IA: no puedo abrir la biblioteca del disco de datos\n");return;}
 u8 uq[300];u32 un=line_utf8(topic,(char *)uq,sizeof(uq));int stop=0;char sources[WEB_RESULTS][96];
 text("Buscando en Internet...\n");u32 kept=wiki_learn(uq,un,WEB_RESULTS,sources,&stop);
 if(stop){text("IA: detenido\n");return;}
 if(!kept){text("IA: no he encontrado nada, o no he podido consultarlo\n");return;}
 text("Guardado en la carpeta IA/Investigado (");num(S->sab_len/1024);text(" KB en total)\n");
 if(any_loaded()){
  char q[300];u32 k=fmt_s(q,0,"Explica lo que has aprendido sobre ");u32 t=0;while(topic[t]&&k<280)q[k++]=topic[t++];q[k]=0;
  model_set_pos(&S->m,S->sys_pos);if(!S->loaded)model_set_pos(&S->mc,S->code_sys);S->no_net=1;ask(q,TO_CONSOLE);S->no_net=0;
 }else text("Sin modelo cargado: lo aprendido queda guardado para cuando lo haya\n");
 text("Fuentes:\n");for(u32 i=0;i<kept;i++){text("  ");text(sources[i]);put('\n');}
}
/* ---- Going out by itself, while answering a question ---- */
static void web_say(const char *m){if(S->sink==TO_WINDOW)w_status(m);else{text(m);put('\n');}}
/* Does the text hold this piece of a word? Accents and case do not count. */
static int has_piece(const u8 *t,u32 n,const char *w){
 for(u32 i=0;i<n;){u32 at=i,k=0,step;for(;w[k];k++){if(at>=n)break;if(w[k]==' '){if(t[at]!=' ')break;at++;continue;}if(fold_at(t+at,n-at,&step)!=(u8)w[k])break;at+=step;}
  if(!w[k])return 1;fold_at(t+i,n-i,&step);i+=step;}
 return 0;
}
static int asks_weather(const u8 *t,u32 n){
 /* Also in the other languages of the flags (2026-12-09: "was weter macht in torrevieja" read nothing and the
  * AI said it had no Internet): German (with its usual slip "weter"), English, French, Italian, Portuguese,
  * Russian and Chinese, in UTF-8. */
 static const char list[][14]={"llov","lluvi","nevar","nieve","tormenta","temperatur","pronostico","prevision","clima","grados","el tiempo","que tiempo","viento","weather",
  "wetter","weter","regnet","schnee"," rain","rain ","snow","forecast","quel temps","pleut","pleuv","che tempo","pioggia","piove","chuva","chover","previsao"};
 for(u32 i=0;i<sizeof(list)/sizeof(list[0]);i++)if(has_piece(t,n,list[i]))return 1;
 /* погод..., 天气: fold_at only reads Latin letters, these are found byte by byte. */
 static const char raw[][12]={"\xd0\xbf\xd0\xbe\xd0\xb3\xd0\xbe\xd0\xb4","\xd0\x9f\xd0\xbe\xd0\xb3\xd0\xbe\xd0\xb4","\xe5\xa4\xa9\xe6\xb0\x94"};
 for(u32 r=0;r<sizeof(raw)/sizeof(raw[0]);r++){u32 m=0;while(raw[r][m])m++;for(u32 i=0;i+m<=n;i++){u32 j=0;while(j<m&&t[i+j]==(u8)raw[r][j])j++;if(j==m)return 1;}}
 return 0;
}
static int asks_current(const u8 *t,u32 n){
 static const char list[][12]={" hoy"," manana"," ayer"," ahora","actual","ultima","ultimo","noticia","precio","cuesta","cuanto vale","cotiza","resultado","partido","presidente","elecciones","esta semana","este mes","este ano"};
 u8 b[316];b[0]=' ';u32 m=n<314?n:314;memcpy(b+1,t,m);
 for(u32 i=0;i<sizeof(list)/sizeof(list[0]);i++)if(has_piece(b,m+1,list[i]))return 1;return 0;
}
/* The n-th value of the JSON array at b[at], as text. */
static u32 js_nth(const u8 *b,u32 n,u32 at,u32 index,char *o,u32 cap){
 if(at>=n||b[at]!='[')return 0;at++;for(u32 i=0;i<index&&at<n;at++){if(b[at]==',')i++;else if(b[at]==']')return 0;}
 if(at<n&&b[at]=='"')at++;
 u32 k=0;while(at<n&&k+1<cap&&b[at]!=','&&b[at]!=']'&&b[at]!='"'&&b[at]!='}')o[k++]=(char)b[at++];o[k]=0;return k;
}
/* A coordinate with four decimals: keeps the address short. */
static u32 js_coord(const u8 *b,u32 n,u32 at,char *o){u32 k=0,dec=0,point=0;while(at<n&&k<11&&(b[at]=='-'||b[at]=='.'||(b[at]>='0'&&b[at]<='9'))){if(point&&++dec>4)break;if(b[at]=='.')point=1;o[k++]=(char)b[at++];}o[k]=0;return k;}
/* Where to look: a place the question names, or else where this connection comes out. */
static int weather_place(const u8 *uq,u32 un,char *place,char *lat,char *lon,int *by_ip,int *stop){
 /* The place after "en" (or "in", 2026-12-09: German, English, Italian). */
 u32 at=un;for(u32 i=0;i+4<un;i++)if(uq[i]==' '&&(uq[i+1]=='e'||uq[i+1]=='E'||uq[i+1]=='i'||uq[i+1]=='I')&&uq[i+2]=='n'&&uq[i+3]==' ')at=i+4;
 if(at<un){u32 e=at;while(e<un&&uq[e]!='?'&&uq[e]!='.'&&uq[e]!=','&&uq[e]!='!')e++;while(e>at&&uq[e-1]==' ')e--;
  if(e>at){char url[192];u32 k=fmt_s(url,0,"https://geocoding-api.open-meteo.com/v1/search?count=1&language=es&format=json&name=");k=url_topic(url,k,uq+at,e-at);
   u32 got;int ok=web_get_why(url,&got,"busca el lugar");if(ok<0){*stop=1;return 0;}
   if(ok){const u8 *b=S->web;u32 a=js_find(b,got,0,"latitude"),o=js_find(b,got,0,"longitude"),p=js_find(b,got,0,"name");
    if(a<got&&o<got&&p<got&&js_coord(b,got,a,lat)&&js_coord(b,got,o,lon)){u32 c=js_string(b,got,p,(u8 *)place,47);place[c]=0;*by_ip=0;return 1;}}}}
 *by_ip=1;
 if(!S->ip_lat[0]){u32 got;int ok=web_get("https://ipwho.is/?fields=city,latitude,longitude",&got);if(ok<0){*stop=1;return 0;}if(!ok)return 0;
  const u8 *b=S->web;u32 a=js_find(b,got,0,"latitude"),o=js_find(b,got,0,"longitude"),p=js_find(b,got,0,"city");if(a>=got||o>=got||p>=got)return 0;
  if(!js_coord(b,got,a,S->ip_lat)||!js_coord(b,got,o,S->ip_lon)){S->ip_lat[0]=0;return 0;}u32 c=js_string(b,got,p,(u8 *)S->ip_place,47);S->ip_place[c]=0;}
 for(u32 i=0;i<48;i++)place[i]=S->ip_place[i];for(u32 i=0;i<12;i++){lat[i]=S->ip_lat[i];lon[i]=S->ip_lon[i];}
 return 1;
}
static int weather_notes(const u8 *uq,u32 un,char *o,u32 cap){
 char place[48],lat[12],lon[12];int by_ip=0,stop=0;web_say("Consultando el tiempo en Internet...");
 if(!weather_place(uq,un,place,lat,lon,&by_ip,&stop))return stop?-1:0;
 char url[192];u32 k=fmt_s(url,0,"https://api.open-meteo.com/v1/forecast?latitude=");k=fmt_s(url,k,lat);k=fmt_s(url,k,"&longitude=");k=fmt_s(url,k,lon);k=fmt_s(url,k,"&timezone=auto&daily=precipitation_probability_max,precipitation_sum,temperature_2m_max,temperature_2m_min");url[k]=0;
 u32 got;int ok=web_get_why(url,&got,"consulta el tiempo");if(ok<=0)return ok;
 const u8 *b=S->web;u32 d=js_find(b,got,0,"daily");if(d>=got)return 0;
 u32 day=js_find(b,got,d,"time"),prob=js_find(b,got,d,"precipitation_probability_max"),mm=js_find(b,got,d,"precipitation_sum"),hi=js_find(b,got,d,"temperature_2m_max"),lo=js_find(b,got,d,"temperature_2m_min");
 if(day>=got||prob>=got||mm>=got||hi>=got||lo>=got)return 0;
 u32 w=fmt_s(o,0,"Prevision del tiempo en ");u32 pn=0;while(place[pn]&&w<cap-400)o[w++]=place[pn++];
 w=fmt_s(o,w,by_ip?" (lugar deducido de la conexion a Internet, puede no ser exacto):\n":":\n");
 static const char names[3][16]={"Hoy","Ma\303\261ana","Pasado ma\303\261ana"};
 for(u32 i=0;i<3;i++){char v[24];w=fmt_s(o,w,names[i]);w=fmt_s(o,w," (");js_nth(b,got,day,i,v,24);w=fmt_s(o,w,v);w=fmt_s(o,w,"): probabilidad de lluvia ");js_nth(b,got,prob,i,v,24);w=fmt_s(o,w,v);w=fmt_s(o,w," %, lluvia ");js_nth(b,got,mm,i,v,24);w=fmt_s(o,w,v);w=fmt_s(o,w," mm, de ");js_nth(b,got,lo,i,v,24);w=fmt_s(o,w,v);w=fmt_s(o,w," a ");js_nth(b,got,hi,i,v,24);w=fmt_s(o,w,v);w=fmt_s(o,w," grados.\n");}
 return (int)fmt_s(o,w,"(Fuente: open-meteo.com)\n");
}
/* HTML to one clean line: no tags, the usual entities, single spaces. */
static u32 html_line(const u8 *s,u32 n,char *o,u32 k,u32 cap){
 u32 space=0;
 for(u32 i=0;i<n&&k+2<cap;i++){u8 c=s[i];
  if(c=='<'){while(i<n&&s[i]!='>')i++;continue;}
  if(c=='&'){u32 e=i+1;while(e<n&&e-i<8&&s[e]!=';')e++;
   if(e<n&&s[e]==';'){u32 l=e-i-1;const u8 *x=s+i+1;c=l==3&&x[0]=='a'&&x[1]=='m'&&x[2]=='p'?'&':l==4&&x[0]=='q'?'"':l==2&&x[0]=='l'?'<':l==2&&x[0]=='g'?'>':l==4&&x[0]=='n'?' ':l>1&&x[0]=='#'?'\'':'?';i=e;}}
  if(c==' '||c=='\n'||c=='\r'||c=='\t'){space=1;continue;}
  if(space&&k){o[k++]=' ';}space=0;o[k++]=(char)c;
 }
 return k;
}
static u32 find_text(const u8 *b,u32 n,u32 from,const char *w){u32 k=0;while(w[k])k++;for(u32 i=from;i+k<=n;i++){u32 j=0;while(j<k&&b[i+j]==(u8)w[j])j++;if(j==k)return i;}return n;}
static u32 pct_value(u8 c){return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:0;}
/* What a search engine says today: the snippets of its first results, each with its address. */
static int search_notes(const u8 *uq,u32 un,char *o,u32 cap){
 web_say("Buscando en Internet...");
 char url[192];u32 k=fmt_s(url,0,"https://lite.duckduckgo.com/lite/?q=");k=url_topic(url,k,uq,un);
 u32 got;int ok=web_get_why(url,&got,"busca en la web");if(ok<=0)return ok;
 const u8 *b=S->web;u32 w=0,at=0,shown=0;
 while(shown<3){
  u32 link=find_text(b,got,at,"result-link");if(link>=got)break;
  u32 start=link;while(start>at&&!(b[start]=='<'&&b[start+1]=='a'))start--;
  u32 close=find_text(b,got,link,">"),end=find_text(b,got,close,"</a>");if(end>=got)break;
  u32 snip=find_text(b,got,end,"result-snippet");if(snip>=got)break;
  u32 s0=find_text(b,got,snip,">"),s1=find_text(b,got,s0,"</td>");if(s1>=got)break;at=s1;
  /* The real address travels in uddg=; a link without it is an advertisement. */
  u32 u=find_text(b,start<got?got:got,start,"uddg=");if(u>=close)continue;u+=5;
  char src[96];u32 sn=0;for(;u<close&&b[u]!='&'&&b[u]!='"'&&b[u]!='\''&&sn<95;u++){u8 c=b[u];if(c=='%'&&u+2<close){c=(u8)(pct_value(b[u+1])<<4|pct_value(b[u+2]));u+=2;}if(c>=33&&c<127)src[sn++]=(char)c;}src[sn]=0;
  if(w+sn+80>=cap)break;
  o[w++]='[';w=html_line(b+close+1,end-close-1,o,w,w+100);o[w++]=']';o[w++]=' ';
  u32 room=cap-w-sn-16;if(room>300)room=300;w=html_line(b+s0+1,s1-s0-1,o,w,w+room);
  w=fmt_s(o,w," (Fuente: ");for(u32 i=0;i<sn;i++)o[w++]=src[i];o[w++]=')';o[w++]='\n';shown++;
 }
 return (int)w;
}
/* What to tell the model on this question. Over 0: the bytes written. 0: nothing to add.
 * -1: a key stopped it. -2: it had to look and could not, so the model must say so. */
/* "buenas tardes", "hola", "gracias", "que tal": a greeting is answered at once, with nothing read first
 * (2026-11-13 on the HP: "buenas tardes" searched Wikipedia for "buenas" and read two articles, 23,7 s).
 * Up to four words, one of them a greeting or thanks, also misspelt ("bunas"). */
static int small_talk(const u8 *q,u32 n){
 static const char g[][9]={"hola","buenas","bunas","buenos","buenas","tardes","noches","dias","gracias","adios","saludos","hey","que","tal","vale","ok","okay","perfecto","genial","bien","muy","hasta","luego","pronto","manana","chao","bye","hello","hi","thanks","nada","de","y","tu","usted","como","estas","esta","va","el","la","pues","si","no"};
 static const char key[][9]={"hola","buenas","bunas","buenos","gracias","adios","saludos","hey","tal","vale","ok","okay","perfecto","genial","luego","chao","bye","hello","hi","thanks","estas"};
 u32 words=0,greet=0,i=0,step;
 while(i<n){while(i<n&&!fold_at(q+i,n-i,&step))i+=step;if(i>=n)break;char wd[16];u32 k=0;
  while(i<n){u8 c=fold_at(q+i,n-i,&step);if(!c)break;if(k<15)wd[k++]=(char)c;i+=step;}wd[k]=0;words++;
  int known=0;for(u32 j=0;j<sizeof(g)/sizeof(g[0]);j++)if(same(g[j],wd))known=1;if(!known)return 0;
  for(u32 j=0;j<sizeof(key)/sizeof(key[0]);j++)if(same(key[j],wd))greet=1;}
 return words&&words<=4&&greet;
}
/* 2026-12-24 ("cuentame un cuento" brought Wikipedia's article on tales; "¡Ah!" read again the notes of the question
 * before): nothing is looked up to invent something, 1, nor for one or two words with no topic, 2. */
static int web_no_need(const char *cp){
 static const char verb[][11]={"cuentame","cuentanos","cuenta","contar","dime","dinos","escribe","escribeme","inventa","inventame","inventate","haz","hazme","quiero","recita","canta","cantame","otro","otra"};
 static const char noun[][13]={"cuento","cuentos","cuentecito","chiste","chistes","poema","poemas","poesia","adivinanza","adivinanzas","acertijo","trabalenguas","fabula","cancion","rima"};
 u8 q[300];u32 n=line_utf8(cp,(char *)q,sizeof(q)),i=0,step,words=0,longw=0;int v=0,o=0;
 while(i<n){while(i<n&&!fold_at(q+i,n-i,&step))i+=step;if(i>=n)break;char wd[16];u32 k=0;
  while(i<n){u8 c=fold_at(q+i,n-i,&step);if(!c)break;if(k<15)wd[k++]=(char)c;i+=step;}wd[k]=0;words++;if(k>=4)longw++;
  for(u32 j=0;j<sizeof(verb)/sizeof(verb[0]);j++)if(same(verb[j],wd))v=1;for(u32 j=0;j<sizeof(noun)/sizeof(noun[0]);j++)if(same(noun[j],wd))o=1;}
 return v&&o?1:words<3&&!longw?2:0;
}
static int web_lookup(const char *q,char *o,u32 cap){
 {u8 sq[300];u32 sn=line_utf8(q,(char *)sq,sizeof(sq));if(small_talk(sq,sn))return 0;}
 if(S->sink==TO_PANEL||S->no_net)return (int)sab_notes(q,o,cap);
 u8 uq[300];u32 un=line_utf8(q,(char *)uq,sizeof(uq));int r;
 if(asks_weather(uq,un)){r=weather_notes(uq,un,o,cap);return r?r:-2;}
 if(asks_current(uq,un)){r=search_notes(uq,un,o,cap);if(r)return r;r=(int)sab_notes(q,o,cap);return r?r:-2;}
 r=(int)sab_notes(q,o,cap);if(r)return r;
 if(hw_asked(q))return 0;
 char w[Q_WORDS][Q_LEN];u32 count=q_words(uq,un,w);if(!count)return 0;
 u8 terms[Q_WORDS*Q_LEN];u32 tn=0;for(u32 i=0;i<count;i++){if(tn)terms[tn++]=' ';for(u32 j=0;w[i][j];j++)terms[tn++]=(u8)w[i][j];}
 /* As it was typed, from the first word that counts to the last: "historia de Espa\303\261a" finds what "historia espana" does not. */
 {u32 from=un,to=0;for(u32 i=0;i<un;){u32 k=0,step,a=i;char x[Q_LEN];while(i<un){u8 c=fold_at(uq+i,un-i,&step);if(!c)break;if(k<Q_LEN-1)x[k++]=(char)c;i+=step;}
   x[k]=0;if(k>=4&&!q_common(x)){if(from==un)from=a;to=i;}while(i<un&&!fold_at(uq+i,un-i,&step))i+=step;}
  u32 enc=0;for(u32 i=from;i<to;i++)enc+=uq[i]>=0x80?3:1;
  if(to>from&&enc<=64&&to-from<=sizeof(terms)){tn=to-from;memcpy(terms,uq+from,tn);}}
 web_say("Buscando en Internet...");
 if(!sab_load()||!web_body())return 0;
 int stop=0;char sources[2][96];u32 kept=wiki_learn(terms,tn,2,sources,&stop);if(stop)return -1;
 if(kept){r=(int)sab_notes(q,o,cap);if(r)return r;}
 r=search_notes(uq,un,o,cap);return r?r:-2;
}
static void cmd_saber(void){
 if(!sab_load()){text("IA: no puedo abrir la biblioteca\n");return;}
 if(!S->sab_len){text("La biblioteca esta vacia. Usa: ia investiga TEMA\n");return;}
 u32 count=0;const u8 *t=S->sab;u32 n=S->sab_len;
 for(u32 i=0;i<n;i++)if(t[i]==1&&(!i||t[i-1]=='\n')){u32 tab=i+1;while(tab<n&&t[tab]!='\t')tab++;u32 e=tab;while(e<n&&t[e]!='\n')e++;
  count++;if(count<=18){show_title(t+i+1,tab-i-1);text("  ");show_title(t+tab+1,e-tab-1);put('\n');}}
 num(count);text(count==1?" tema, ":" temas, ");num(n/1024);text(" KB, en la carpeta IA/Investigado\n");
}
/* Plain download, to see what a server answers. */
static void cmd_web(const char *url){
 u32 got;int ok=web_get(url,&got);if(ok<0){text("IA: detenido\n");return;}if(!ok)return;
 num(got);text(" bytes\n");S->utf_need=0;show_utf8((const char *)S->web,got<600?got:600);put('\n');
}
