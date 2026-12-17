/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Two ways to study, as the user asked on 2026-11-10 (lama IA):
 *   IA > Investigacion, "ia investigacion": only the topics the user proposes, one after the other.
 *   IA > Automatizacion, "ia autonomo": the AI goes through its own queue, the user's topics first.
 * The AI studies by itself (user's rule of 2026-11-04: it learns its own PC and then the Internet, on
 * its own). "ia autonomo" opens a screen where it picks a topic, reads the Wikipedia article, keeps it
 * in IA/Investigado as "ia investiga" does, takes a few topics linked from it, and goes on. MONDAT.BIN
 * starts it after 10 minutes without use on Inicio ("ia autonomo inicio"); IA > Investigacion opens it
 * from the lamas ("ia autonomo lama").
 * The user's own topics go first: typed on that screen (Enter, it does not stop) or "ia propon TEMA".
 * Esc is "deja lo que estas haciendo"; opening it again is "continua", from where it was. Function keys
 * stop it too and go on to the system. Asked what it has studied, it answers from its log, with sources.
 * Files on the data disk:
 *   IA/Registro/pendientes.txt  the queue: one topic per line, "P" (proposed by the user), "Q" (named by
 *                               an article the user proposed) or the depth
 *                               0-2 from the topic it started from, a tab, the title (UTF-8)
 *   IA/Registro/investigado.txt what it learned by itself: date, title, source
 * What it downloads is data: it never runs nor obeys it. */
#define AU_QUEUE "IA/Registro/pendientes.txt"
#define AU_LOG "IA/Registro/investigado.txt"
#define AU_QUEUE_BYTES 32768u
#define AU_LOG_BYTES 65536u
#define AU_DEPTH 2u
#define AU_LINKS 4u
/* A topic the user proposes is studied wide: up to this many of the topics its article names. */
#define AU_LINKS_MINE 8u
#define AU_ROWS 40u
#define AU_COLS 110u
#define AU_PAUSE 300u
struct AuState {char *q;u32 qlen;char *log;u32 loglen;char rows[AU_ROWS][AU_COLS];u32 nrows,learned,known,mine;char typed[100];u32 tn,shift,dead,stopk;char links[80][64];};
/* Kept in the AI's state: a module has no globals. */
static struct AuState *au(void){struct AuState *a=S->aut;if(!a){a=pal_alloc(sizeof(struct AuState));if(a){a->q=raw_alloc(AU_QUEUE_BYTES);a->log=raw_alloc(AU_LOG_BYTES);}S->aut=a;}return a&&a->q&&a->log?a:0;}
/* ---- Files ---- */
static u32 au_read(const char *name,char *to,u32 cap){
 struct Disk d;u32 n=0;if(!disk_open(&d))return 0;
 if(super_ok(&d)&&dir_load(&d)){u32 k=dir_find(name);if(k!=MAX_FILES&&DIR[k].bytes<=cap&&file_get(&d,k,(u8 *)to,DIR[k].bytes))n=(u32)DIR[k].bytes;}
 disk_close(&d);return n;
}
static void au_write(const char *name,const char *from,u32 n){struct Disk d;if(!disk_open(&d))return;if(super_ok(&d)&&dir_load(&d))file_put(&d,name,(const u8 *)from,n);disk_close(&d);}
/* ---- The queue ---- */
static int au_same(const char *a,u32 an,const char *b,u32 bn){if(an!=bn)return 0;for(u32 i=0;i<an;i++){u8 x=(u8)a[i],y=(u8)b[i];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)return 0;}return 1;}
static int au_queued(const char *t,u32 tn){
 struct AuState *a=au();for(u32 i=0;i<a->qlen;){u32 e=i;while(e<a->qlen&&a->q[e]!='\n')e++;if(e>i+2&&au_same(a->q+i+2,e-i-2,t,tn))return 1;i=e+1;}
 return 0;
}
/* Already in the library? Its entries start with 0x01, the title and a tab. */
static int au_known(const char *t,u32 tn){
 for(u32 i=0;i+tn+1<S->sab_len;i++)if(S->sab[i]==1&&au_same((const char *)S->sab+i+1,tn,t,tn)&&S->sab[i+1+tn]=='\t')return 1;
 return 0;
}
/* At the end, or in front for the user's own. */
static int au_push(char mark,const char *t,u32 tn,int front){
 struct AuState *a=au();while(tn&&(t[tn-1]==' '||t[tn-1]=='\r'))tn--;while(tn&&*t==' '){t++;tn--;}
 if(!tn||tn>90||a->qlen+tn+3>AU_QUEUE_BYTES||au_queued(t,tn))return 0;
 if(front){memmove(a->q+tn+3,a->q,a->qlen);a->q[0]=mark;a->q[1]='\t';memcpy(a->q+2,t,tn);a->q[tn+2]='\n';}
 else{char *o=a->q+a->qlen;o[0]=mark;o[1]='\t';memcpy(o+2,t,tn);o[tn+2]='\n';}
 a->qlen+=tn+3;return 1;
}
static u32 au_pop(char *mark,char *t,u32 cap){
 struct AuState *a=au();if(!a->qlen)return 0;u32 e=0;while(e<a->qlen&&a->q[e]!='\n')e++;
 u32 n=e>2?e-2:0;if(n>cap-1)n=cap-1;*mark=a->q[0];memcpy(t,a->q+2,n);t[n]=0;
 u32 cut=e<a->qlen?e+1:a->qlen;memmove(a->q,a->q+cut,a->qlen-cut);a->qlen-=cut;return n;
}
/* The first of the user's own topics, wherever it is in the queue: what was proposed, then what its
 * articles named. */
static u32 au_take(char want,char *mark,char *t,u32 cap){
 struct AuState *a=au();
 for(u32 i=0;i<a->qlen;){u32 e=i;while(e<a->qlen&&a->q[e]!='\n')e++;
  if(a->q[i]==want&&e>i+2){u32 n=e-i-2;if(n>cap-1)n=cap-1;memcpy(t,a->q+i+2,n);t[n]=0;*mark=want;u32 cut=e<a->qlen?e+1:a->qlen;memmove(a->q+i,a->q+cut,a->qlen-cut);a->qlen-=cut-i;return n;}
  i=e+1;}
 return 0;
}
static u32 au_pop_mine(char *mark,char *t,u32 cap){u32 n=au_take('P',mark,t,cap);return n?n:au_take('Q',mark,t,cap);}
/* The first topics: this PC itself, from the hardware note, then what it runs on. */
/* Its own PC and the base topics go in again only if it has not studied them yet, or not found them before:
 * an empty queue made it go through them all again ("Ya lo sabia" each time; user, 2026-11-12). */
static int au_in_log(const char *t,u32 n){struct AuState *a=au();if(!n)return 0;for(u32 i=0;i+n<=a->loglen;i++){u32 k=0;while(k<n&&a->log[i+k]==t[k])k++;if(k==n)return 1;}return 0;}
static void au_seed_one(const char *t,u32 n){if(n&&!au_known(t,n)&&!au_in_log(t,n))au_push('0',t,n,0);}
static void au_seed(void){
 hw_build();const char *h=S->hw;
 static const char labels[][26]={"Procesador ","Grafica ","Red ","Sonido ","Controladora de discos "};
 for(u32 i=0;h[i];){u32 e=i;while(h[e]&&!(h[e]=='.'&&(h[e+1]==' '||!h[e+1])))e++;
  const char *s=h+i;u32 n=e-i,l=0;int take=i==0;
  for(u32 j=0;j<sizeof(labels)/sizeof(labels[0]);j++){u32 m=0;while(labels[j][m]&&m<n&&s[m]==labels[j][m])m++;if(!labels[j][m]){take=1;l=m;break;}}
  if(take){s+=l;n-=l;u32 c=0;while(c<n&&s[c]!=','&&s[c]!='(')c++;au_seed_one(s,c);}
  i=h[e]?e+2:e;}
 static const char base[][44]={"Sistema operativo","N\303\272cleo (inform\303\241tica)","Inteligencia artificial","Modelo extenso de lenguaje","x86-64","Memoria de acceso aleatorio","PCI Express","Universal Serial Bus","Protocolo de control de transmisi\xc3\xb3n","Seguridad de la capa de transporte"};
 for(u32 j=0;j<sizeof(base)/sizeof(base[0]);j++){u32 n=0;while(base[j][n])n++;au_seed_one(base[j],n);}
}
/* ---- Its log ---- */
static void au_log(const char *title,const char *src){
 struct AuState *a=au();
 if(a->loglen+300>AU_LOG_BYTES){u32 cut=a->loglen/2;while(cut<a->loglen&&a->log[cut-1]!='\n')cut++;memmove(a->log,a->log+cut,a->loglen-cut);a->loglen-=cut;}
 char *o=a->log+a->loglen;u32 n=0;
 if(UTC->magic==SYSAI_UTC482_MAGIC&&UTC->state==U482_VALID){n=fmt(o,n,UTC->value.year);o[n++]='-';n=two(o,n,UTC->value.month);o[n++]='-';n=two(o,n,UTC->value.day);o[n++]=' ';n=two(o,n,UTC->value.hour);o[n++]=':';n=two(o,n,UTC->value.minute);n=fmt_s(o,n," UTC");}
 else n=fmt_s(o,n,"sin fecha");
 o[n++]='\t';for(u32 i=0;title[i]&&i<100;i++)o[n++]=title[i];o[n++]='\t';for(u32 i=0;src[i]&&i<100;i++)o[n++]=src[i];o[n++]='\n';
 a->loglen+=n;au_write(AU_LOG,a->log,a->loglen);
}
/* For a question about what it studied: the last topics of its log, as notes with their sources. */
static int au_asked(const char *q){
 static const char words[][12]={"investigad","estudiad","aprendid","has leido","has le\241do","investigas","estudias","aprendes"};
 for(u32 w=0;w<sizeof(words)/sizeof(words[0]);w++)for(u32 i=0;q[i];i++){u32 k=0;while(words[w][k]&&(q[i+k]>='A'&&q[i+k]<='Z'?q[i+k]+32:q[i+k])==words[w][k])k++;if(!words[w][k])return 1;}
 return 0;
}
static u32 au_recent(char *o,u32 cap){
 struct AuState *a=au();if(!a)return 0;a->loglen=au_read(AU_LOG,a->log,AU_LOG_BYTES);if(!a->loglen)return 0;
 u32 from=a->loglen,lines=0;while(from&&lines<13){from--;if(from&&a->log[from-1]=='\n')lines++;}
 u32 k=fmt_s(o,0,"(Lo que has investigado por tu cuenta, lo ultimo al final: fecha, tema y fuente.\n");
 for(u32 i=from;i<a->loglen&&k+4<cap;i++)o[k++]=a->log[i];
 if(k+20<cap)k=fmt_s(o,k,"Fin de la lista.)\n");return k;
}
/* ---- The screen ---- */
/* UTF-8 to the system font (code page 437): Spanish letters kept, other accents dropped. */
static u32 au_437(const char *t,u32 n,char *o,u32 cap){
 static const char from[]="\xe1\xe9\xed\xf3\xfa\xf1\xd1\xfc\xdc\xe7\xc7\xc9\xbf\xa1\xaa\xba\xe0\xe8\xe2\xea\xf4";
 static const char to[]="\xa0\x82\xa1\xa2\xa3\xa4\xa5\x81\x9a\x87\x80\x90\xa8\xad\xa6\xa7\x85\x8a\x83\x88\x93";
 static const char plain[]="AAAAAAACEEEEIIIIDNOOOOOxOUUUUYPsaaaaaaaceeeeiiiidnooooo/ouuuuypy";
 u32 k=0;for(u32 i=0;i<n&&k+1<cap;){u8 c=(u8)t[i];u32 cp=c,len=1;
  if(c>=0xc0&&c<0xe0&&i+1<n){cp=((c&31u)<<6)|((u8)t[i+1]&63u);len=2;}else if(c>=0xe0&&c<0xf0){cp='?';len=3;}else if(c>=0xf0){cp='?';len=4;}
  i+=len;char ch='?';if(cp<0x80)ch=(char)cp;else{for(u32 j=0;from[j];j++)if((u8)from[j]==cp){ch=to[j];break;}if(ch=='?'&&cp>=0xc0&&cp<=0xff)ch=plain[cp-0xc0];}
  o[k++]=ch;}
 o[k]=0;return k;
}
static void au_row(const char *utf,u32 n){
 struct AuState *a=au();if(a->nrows==AU_ROWS){memmove(a->rows[0],a->rows[1],(AU_ROWS-1)*AU_COLS);a->nrows--;}
 au_437(utf,n,a->rows[a->nrows++],AU_COLS);
}
static void au_paint(const char *now){
 struct AuState *a=au();u32 s=W_S,W=V->width,H=V->height,cols=(W-28*s)/(8*s);if(cols>AU_COLS-1)cols=AU_COLS-1;
 w_ptr_hide();
 w_rect(0,0,W,W_TH,W_BAR);w_rect(0,W_TH-s,W,s,W_LINE);w_str(14*s,(W_TH-16*s)/2,a->mine?"IA - Investigaci\xa2n: los temas que t\xa3 propones":"IA - Automatizaci\xa2n: investiga su cola de temas",W_TEXTC,W_BAR,70);
 u32 y=W_TH+10*s;char t[120];u32 k=fmt_s(t,0,"Aprendido en esta sesi\xa2n: ");k=fmt(t,k,a->learned);k=fmt_s(t,k,"   Ya sab\xa1" "a: ");k=fmt(t,k,a->known);k=fmt_s(t,k,"   Temas pendientes: ");
 u32 pend=0;for(u32 i=0;i<a->qlen;i++)if(a->q[i]=='\n')pend++;k=fmt(t,k,pend);t[k]=0;
 w_rect(0,y-4*s,W,22*s,W_BG);w_str(14*s,y,t,W_SOFT,W_BG,cols);y+=24*s;
 w_rect(0,y-4*s,W,22*s,W_BG);if(now)w_str(14*s,y,now,W_LINE,W_BG,cols);y+=28*s;
 u32 bottom=H-W_SH-W_IH-8*s,vis=(bottom>y?bottom-y:0)/W_RH;u32 first=a->nrows>vis?a->nrows-vis:0;
 for(u32 r=0;r<vis;r++){u32 yy=y+r*W_RH;w_rect(0,yy,W,W_RH,W_BG);if(first+r<a->nrows)w_str(14*s,yy+(W_RH-16*s)/2,a->rows[first+r],W_TEXTC,W_BG,cols);}
 u32 iy=H-W_SH-W_IH;w_rect(0,iy,W,W_IH,W_BOX);
 char in[120];k=fmt_s(in,0,"Prop\xa2n un tema y pulsa Intro: ");for(u32 i=0;i<a->tn&&k<110;i++)in[k++]=a->typed[i];in[k++]='_';in[k]=0;
 w_str(14*s,iy+(W_IH-16*s)/2,in,W_TEXTC,W_BOX,cols);
 u32 sy=H-W_SH;w_rect(0,sy,W,W_SH,W_BAR);w_str(14*s,sy+(W_SH-16*s)/2,"Esc: deja lo que est\xa0s haciendo.   Vuelve a abrirla y contin\xa3" "a donde lo dej\xa2.",W_SOFT,W_BAR,cols);
 w_ptr_show();
}
/* Keys: letters make a proposal, Enter puts it in front, Esc or a function key stops.
 * Returns 0 to go on, 1 to stop, or the function key. */
static u32 au_keys(u32 *shift,u32 *dead);
/* While it downloads, the keys are taken as they come (key_pressed, ia.c): the kernel keeps only 64 of them,
 * and a proposal typed during a long download lost its spaces and its Enter (user, 2026-11-12). A key that stops
 * it is kept in stopk for the loop. */
static int au_poll_keys(void){struct AuState *a=S->aut;if(!a)return 0;if(!a->stopk)a->stopk=au_keys(&a->shift,&a->dead);return a->stopk!=0;}
static u32 au_keys(u32 *shift,u32 *dead){
 struct AuState *a=au();volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;
 while(*tail!=*head){
  u8 k=ring[*tail];*tail=(*tail+1)&63;
  if(k==0x2a||k==0x36){*shift=1;continue;}if(k==0xaa||k==0xb6){*shift=0;continue;}if(k>=0x80||k==0xe0)continue;
  if(k==0x01)return 1;
  if((k>=0x3b&&k<=0x44)||k==0x57||k==0x58)return k;
  if(k==0x0e){if(a->tn)a->tn--;au_paint(0);continue;}
  /* The typed text ends here: without it, the end of a longer topic typed before is read too. */
  if(k==0x1c){if(a->tn){a->typed[a->tn]=0;char u[200];u32 n=line_utf8(a->typed,u,sizeof(u));
    if(au_push('P',u,n,1)){au_write(AU_QUEUE,a->q,a->qlen);char r[220];u32 m=fmt_s(r,0,"Propuesto por ti: ");memcpy(r+m,u,n);m+=n;au_row(r,m);}
    a->tn=0;au_paint(0);}continue;}
  if(k==0x28){*dead=1;continue;}
  u8 c=k==0x39?' ':k<0x36?W_KEY[*shift][k]:0;if(!c)continue;if(*dead){c=w_accent(c);*dead=0;}
  if(a->tn<90){a->typed[a->tn++]=(char)c;au_paint(0);}
 }
 return 0;
}
/* Wikipedia's articles linked from this one, that its own text names: those are the closest. */
static void au_links(const char *src,char mark,u32 most,const u8 *text,u32 tn){
 const char *lang=src+8;u32 ll=0;while(lang[ll]&&lang[ll]!='.')ll++;const char *id=src;while(*id&&*id!='=')id++;if(!*id)return;id++;
 char url[220];u32 k=fmt_s(url,0,"https://");for(u32 i=0;i<ll&&i<3;i++)url[k++]=lang[i];
 k=fmt_s(url,k,".wikipedia.org/w/api.php?action=query&format=json&formatversion=2&prop=links&plnamespace=0&pllimit=80&pageids=");for(u32 i=0;id[i]&&k<210;i++)url[k++]=id[i];url[k]=0;
 u32 got;if(web_get_why(url,&got,"busca temas enlazados")<=0)return;
 const u8 *b=S->web;u32 at=js_find(b,got,0,"links"),added=0;u32 look=tn<6000?tn:6000;
 while(added<most){u32 p=js_find(b,got,at,"title");if(p>=got)break;at=p+1;u8 t[100];u32 n=js_string(b,got,p,t,sizeof(t));
  if(n<3||n>60||(t[0]>='0'&&t[0]<='9'))continue;int odd=0;for(u32 i=0;i<n;i++)if(t[i]==':')odd=1;if(odd)continue;
  int named=0;for(u32 i=0;i+n<=look&&!named;i++){u32 j=0;while(j<n){u8 x=text[i+j],y=t[j];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)break;j++;}if(j==n)named=1;}
  if(!named||au_known((const char *)t,n))continue;
  if(au_push(mark,(const char *)t,n,mark=='Q'))added++;}
}
/* The text the library keeps for this source, to choose its links. */
static const u8 *au_text(const char *src,u32 *n){
 u32 sn=0;while(src[sn])sn++;
 for(u32 i=0;i+sn+1<S->sab_len;i++)if(S->sab[i]=='\t'){u32 j=0;while(j<sn&&S->sab[i+1+j]==(u8)src[j])j++;if(j==sn&&S->sab[i+1+sn]=='\n'){u32 a=i+2+sn,e=a;while(e<S->sab_len&&S->sab[e]!=1)e++;*n=e-a;return S->sab+a;}}
 *n=0;return 0;
}
static void au_wait(u32 ticks,u32 *stop,u32 *shift,u32 *dead){u64 end=CLOCK+ticks,seen=0;while(!*stop&&CLOCK<end){u64 now=CLOCK;if(now!=seen){seen=now;LET_IN(((void(*)(u32,u64))FRAME_ENTRY)(13,0));}*stop=au_keys(shift,dead);if(!*stop){LET_IN(__asm__ volatile("hlt"));}}}
/* One request per topic, as Wikipedia asks of programs (HTTP 429, "too many requests", came with three):
 * the search, the article's text and its links together. The kernel's door takes 190 bytes of address,
 * so long topics go the old way, three requests. Returns 1 learned, 2 already known, 0 not found,
 * -1 a key stopped it, -2 the network failed, -3 Wikipedia asked to slow down (429). */
#define AU_LINKS_KEPT 80u
static int au_learn(const char *lang,const char *t,u32 n,char *src,u32 *tl,char (*links)[64],u32 *nl){
 char url[200];u32 k=fmt_s(url,0,"https://");k=fmt_s(url,k,lang);
 k=fmt_s(url,k,".wikipedia.org/w/api.php?action=query&format=json&generator=search&gsrlimit=1&prop=extracts%7Clinks&explaintext&pllimit=80&gsrsearch=");
 u32 base=k;k=url_topic(url,k,(const u8 *)t,n);if(k>189)return -4;(void)base;url[k]=0;
 u32 fails=S->web_fails,got;int ok=web_get_why(url,&got,"investiga por su cuenta");
 if(ok<0)return -1;if(!ok)return S->web_status==429?-3:S->web_fails!=fails?-2:0;
 u8 *b=S->web;u32 p=js_find(b,got,0,"pageid");if(p>=got)return 0;u64 id=js_number(b,got,p);
 u32 a=js_find(b,got,p,"title");if(a>=got||!id)return 0;
 k=fmt_s(src,0,"https://");k=fmt_s(src,k,lang);k=fmt_s(src,k,".wikipedia.org/?curid=");k=fmt(src,k,id);src[k]=0;
 if(sab_has(src))return 2;
 u8 title[100];u32 tn=js_string(b,got,a,title,sizeof(title)-1);*tl=tn;
 /* The links first: decoding the text in place writes over the start of the answer. */
 *nl=0;u32 l=js_find(b,got,0,"links");
 if(l<got){u32 at=l;while(*nl<AU_LINKS_KEPT){u32 q=js_find(b,got,at,"title");if(q>=got)break;u32 m=js_string(b,got,q,(u8 *)links[*nl],63);links[*nl][m]=0;at=q+1;if(m)(*nl)++;}}
 u32 e=js_find(b,got,0,"extract");if(e>=got)return 0;
 u32 tx=js_string(b,got,e,b,got<WEB_ARTICLE_MAX?got:WEB_ARTICLE_MAX);if(tx<60)return 0;
 if(!sab_add(title,tn,src,b,tx))return 0;
 memcpy((char *)t,title,tn<99?tn:99);return 1;
}
/* Of those links, the ones its own text names: the closest topics. */
static void au_pick(char (*links)[64],u32 nl,const char *src,char mark,u32 most){
 u32 tn;const u8 *text=au_text(src,&tn);if(!text)return;u32 look=tn<6000?tn:6000,added=0;
 for(u32 i=0;i<nl&&added<most;i++){const char *t=links[i];u32 n=0;while(t[n])n++;
  if(n<3||n>60||(t[0]>='0'&&t[0]<='9'))continue;int odd=0;for(u32 j=0;j<n;j++)if(t[j]==':')odd=1;if(odd)continue;
  int named=0;for(u32 j=0;j+n<=look&&!named;j++){u32 m=0;while(m<n){u8 x=text[j+m],y=(u8)t[m];if(x>='A'&&x<='Z')x+=32;if(y>='A'&&y<='Z')y+=32;if(x!=y)break;m++;}if(m==n)named=1;}
  if(!named||au_known(t,n)||au_in_log(t,n))continue;if(au_push(mark,t,n,mark=='Q'))added++;}
}
enum {AU_CONSOLE,AU_LAMA,AU_INICIO};
static void cmd_autonomo(u32 from,u32 mine){
 if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC){text("IA: sin pantalla grafica\n");return;}
 if((u64)V->pitch*V->height>BIG_SINK_BYTES-W_BYTES){text("IA: pantalla demasiado grande\n");return;}
 calibrate();struct AuState *a=au();if(!a||!sab_load()||!web_body()){text("IA: no puedo abrir la biblioteca del disco de datos\n");return;}
 a->qlen=au_read(AU_QUEUE,a->q,AU_QUEUE_BYTES);a->loglen=au_read(AU_LOG,a->log,AU_LOG_BYTES);a->nrows=0;a->learned=0;a->known=0;a->tn=0;a->shift=a->dead=a->stopk=0;
 /* The first time it studies by itself, its own PC goes in the queue too, behind the user's topics. */
 a->mine=mine;if(!mine&&(!a->qlen||!a->loglen))au_seed();
 *(volatile u32 *)IA_SILENT_VA=1;S->sink=TO_WINDOW;S->au_on=1;
 struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=V->width/2;p->y=V->height/2;
 volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;*tail=*head;
 w_screen(0);w_rect(0,0,V->width,V->height,W_BG);
 if(mine)au_row("Escribe un tema abajo y pulsa Intro: lo investigo en seguida.",61);
 else au_row("Empiezo a investigar. Primero lo que me hayas propuesto, este ordenador y lo que enlace lo que lea.",101);
 u32 stop=0,backoff=6000;u32 *shift=&a->shift,*dead=&a->dead;
 while(!stop){
  au_paint("Eligiendo tema...");
  char mark='P',t[100];u32 n=au_pop_mine(&mark,t,sizeof(t));
  if(!n&&!mine)n=au_pop(&mark,t,sizeof(t));
  if(!n&&mine){au_paint("Esperando un tema tuyo.");au_wait(50,&stop,shift,dead);continue;}
  if(!n){au_seed();n=au_pop(&mark,t,sizeof(t));if(!n){au_paint("No me queda nada pendiente. Prop\xa2n un tema.");au_wait(AU_PAUSE*10,&stop,shift,dead);continue;}}
  char now[140],t437[100];au_437(t,n,t437,sizeof(t437));u32 k=fmt_s(now,0,mark=='P'?"Estudiando lo que propusiste: ":mark=='Q'?"Estudiando (de lo que propusiste): ":"Estudiando: ");k=fmt_s(now,k,t437);now[k]=0;au_paint(now);
  if(au_known(t,n)){a->known++;char r[140];u32 m=fmt_s(r,0,"Ya lo sab\xc3\xad" "a: ");memcpy(r+m,t,n);m+=n;au_row(r,m);au_write(AU_QUEUE,a->q,a->qlen);continue;}
  char src[96];u32 tl=0,nl=0;char (*links)[64]=a->links;
  char tt[100];memcpy(tt,t,n+1);
  int r=au_learn("es",tt,n,src,&tl,links,&nl);
  if(r==0)r=au_learn("en",tt,n,src,&tl,links,&nl);
  /* Too long for one address: the three-request way. */
  if(r==-4){u32 before=S->sab_len;char sources[WEB_RESULTS][96];int st=0;u32 kept=wiki_learn((const u8 *)t,n,1,sources,&st);
   if(st){stop=a->stopk?a->stopk:au_keys(shift,dead);a->stopk=0;if(!stop)stop=1;break;}
   r=kept&&S->sab_len>before?1:kept?2:0;if(r){u32 j=0;for(;sources[0][j];j++)src[j]=sources[0][j];src[j]=0;}nl=0;}
  if(r==-1){stop=a->stopk?a->stopk:au_keys(shift,dead);a->stopk=0;if(!stop)stop=1;break;}
  if(r==-3){
   /* Wikipedia asked to slow down: the same topic, after a wait that doubles each time, up to 10 minutes. */
   au_push(mark,t,n,1);au_write(AU_QUEUE,a->q,a->qlen);
   char r2[120];u32 m=fmt_s(r2,0,"Wikipedia pide ir m\xc3\xa1s despacio: espero ");m=fmt(r2,m,backoff/100);m=fmt_s(r2,m," s");au_row(r2,m);au_paint(0);
   au_wait(backoff,&stop,shift,dead);if(backoff<60000)backoff*=2;continue;}
  backoff=6000;
  if(r==1){
   a->learned++;au_log(t,src);
   char r2[240];u32 m=fmt_s(r2,0,"Aprendido: ");memcpy(r2+m,t,n);m+=n;m=fmt_s(r2,m,"  -  ");u32 sl=0;while(src[sl])sl++;memcpy(r2+m,src,sl);m+=sl;au_row(r2,m);
   u32 depth=mark=='P'?0:mark=='Q'?1:(u32)(mark-'0');
   if(depth<AU_DEPTH&&nl)au_pick(links,nl,src,mark=='P'?'Q':(char)('0'+depth+1),mark=='P'?AU_LINKS_MINE:AU_LINKS);
  }else if(r==2){a->known++;char r2[140];u32 m=fmt_s(r2,0,"Ya lo sab\xc3\xad" "a: ");memcpy(r2+m,t,n);m+=n;au_row(r2,m);}
  else if(r==-2){au_push(mark,t,n,0);char r2[160];u32 m=fmt_s(r2,0,"Sin conexi\xc3\xb3n ahora; lo intento luego: ");memcpy(r2+m,t,n);m+=n;au_row(r2,m);au_write(AU_QUEUE,a->q,a->qlen);au_paint(0);au_wait(3000,&stop,shift,dead);continue;}
  else{au_log(t,"no encontrado");char r2[140];u32 m=fmt_s(r2,0,"No he encontrado: ");memcpy(r2+m,t,n);m+=n;au_row(r2,m);}
  au_write(AU_QUEUE,a->q,a->qlen);
  /* A pause between articles: Wikipedia is shared by everyone. */
  au_paint(0);au_wait(AU_PAUSE,&stop,shift,dead);
 }
 au_write(AU_QUEUE,a->q,a->qlen);
 w_screen(1);*(volatile u32 *)IA_SILENT_VA=0;S->sink=TO_CONSOLE;S->au_on=0;*tail=*head;
 volatile u8 *r=(void *)0x61100;u32 fkey=stop>1?stop:0;
 if(from==AU_LAMA){volatile struct Ui81 *u=UIP;if(u){volatile u32 *m=(void *)((u64)u+3840);if(m[0]==0x31414d4cu){m[2]=0;m[8]=mine?1:2;r[*head]=0x3e;*head=(*head+1)&63;r[*head]=0xbe;*head=(*head+1)&63;}}}
 if(from==AU_INICIO){volatile struct Ui81 *u=UIP;if(u&&u->magic==UI81_MAGIC){u->response[0]=0;u->pending=0;}r[*head]=0x3b;*head=(*head+1)&63;r[*head]=0xbb;*head=(*head+1)&63;}
 if(fkey&&!(from==AU_INICIO&&fkey==0x3b)){r[*head]=(u8)fkey;*head=(*head+1)&63;r[*head]=(u8)(fkey|0x80);*head=(*head+1)&63;}
 if(from==AU_CONSOLE){text("IA: investigaci\xa2n detenida. Aprendido: ");num(a->learned);text("; pendientes en ");text(AU_QUEUE);put('\n');}
}
/* "ia propon TEMA": in front of the queue, for the next time it studies. */
static void cmd_propon(const char *topic){
 struct AuState *a=au();if(!a){text("IA: sin memoria\n");return;}
 a->qlen=au_read(AU_QUEUE,a->q,AU_QUEUE_BYTES);char u[200];u32 n=line_utf8(topic,u,sizeof(u));
 if(au_push('P',u,n,1)){au_write(AU_QUEUE,a->q,a->qlen);text("IA: lo investigar\xa0 lo primero la pr\xa2xima vez\n");}
 else text("IA: ya estaba en la lista, o no cabe\n");
}
