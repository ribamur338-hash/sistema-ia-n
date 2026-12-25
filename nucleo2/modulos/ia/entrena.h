/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Training the AI with pictures (2026-12-21, user: "haz una pantalla en ia para que yo entrene la ia con imagenes,
 * incluso tu", in the lama IA). The model's weights do not change: it is taught with corrected examples.
 * Left, the pictures of the data disk (JPEG, PNG, GIF); right, the one chosen, what the AI says of it (F2 Mirar) and
 * the right description, typed by the user (Tab copies the AI's to correct it; F3 Guardar keeps it in
 * IA/Vision/NOMBRE.txt with the picture's print). When the AI looks at a picture, what was taught of the two most like
 * it goes with the question (vista.h). F5 Practicar: it looks again at every taught picture without seeing its own
 * answer, and how much of the right description it said is shown (words in common). */
#define EN_MAX 400u
#define EN_ANS 1700u
#define EN_OK 1200u
static char en_name[EN_MAX][96];static u8 en_has[EN_MAX];static s8 en_mark[EN_MAX];
static u32 en_n,en_sel,en_top,en_okn,en_looked=~0u;static char en_ia[EN_ANS],en_ok[EN_OK];
/* The environment exactly (user, 2026-12-21: coastal is not open sea; rural with woods or with meadows; a village or a
 * big city). */
static const char EN_Q[]="Describe esta imagen con detalle: que hay, colores, distancias aproximadas y el entorno exacto (por ejemplo costero o mar abierto, rural con bosque o con pradera, pueblo pequeno o gran ciudad, fabrica o taller, pequeno comercio o gran supermercado, interior de una casa...).";
static int en_ext(const char *n,u32 L,const char *e){u32 k=m_len(e);if(L<=k)return 0;for(u32 i=0;i<k;i++){char c=n[L-k+i];if(c>='A'&&c<='Z')c+=32;if(c!=e[i])return 0;}return 1;}
/* The pictures on the disk, and which were taught. */
static void en_scan(void){
 en_n=0;struct Disk d;if(!disk_open(&d))return;
 for(u32 i=0;i<DS->total&&en_n<EN_MAX;i++){const struct Entry *e=&DIR[i];if(!e->used||!e->bytes)continue;u32 L=0;while(L<95&&e->name[L])L++;
  if(!(en_ext(e->name,L,".jpg")||en_ext(e->name,L,".jpeg")||en_ext(e->name,L,".png")||en_ext(e->name,L,".gif")))continue;
  memcpy(en_name[en_n],e->name,L);en_name[en_n][L]=0;en_mark[en_n]=-1;en_n++;}
 for(u32 i=0;i<en_n;i++){char f[100];en_has[i]=(u8)v_desc(f,v_base(en_name[i]));}
 disk_close(&d);
}
/* ---- Drawing ---- */
#define EN_LW (36u*8*W_S)
static u32 en_rx(void){return EN_LW+24*W_S;}
static u32 en_rw(void){return V->width-en_rx()-10*W_S;}
static u32 en_cols(void){return en_rw()/(8*W_S);}
static u32 en_rows(void){return (V->height-W_TH-W_SH-16*W_S)/W_RH;}
/* Picture box, answer box, correction box and the button row, top to bottom on the right. */
static u32 en_py(void){return W_TH+8*W_S;}
static u32 en_ph(void){return (V->height-W_TH-W_SH)*2/5;}
static u32 en_ay(void){return en_py()+en_ph()+8*W_S;}
static u32 en_by(void){return en_ay()+W_RH+7*W_RH+8*W_S;}
static u32 en_ky(void){return en_by()+W_RH+7*W_RH+8*W_S;}
static const char *EN_BTN[4]={"F2 Mirar","F3 Guardar","F5 Practicar","Esc Cerrar"};
static void en_title(void){
 u32 s=W_S,W=V->width;char t[140];u32 k=fmt_s(t,0,idioma_tr(K,"Entrenar con im\xa0genes"));if(S->loaded){k=fmt_s(t,k,"  -  ");for(u32 i=0;i<60&&S->name[i];i++)t[k++]=S->name[i];}t[k]=0;
 w_rect(0,0,W,W_TH,W_BAR);w_rect(0,W_TH-s,W,s,W_LINE);w_str(14*s,(W_TH-16*s)/2,t,W_LINE,W_BAR,(W-120*s)/(8*s));
 w_rect(W-44*s,0,44*s,W_TH-s,W_CLOSE);w_cell(W-26*s,(W_TH-16*s)/2,'X',w_pack(0xffffff),w_pack(W_CLOSE));
}
static void en_list(void){
 u32 s=W_S,y0=W_TH+8*s,rows=en_rows();w_rect(0,W_TH,EN_LW+16*s,V->height-W_TH-W_SH,W_BOX);
 if(!en_n){w_str(10*s,y0,idioma_tr(K,"No hay im\xa0genes en el disco"),W_SOFT,W_BOX,34);return;}
 if(en_sel<en_top)en_top=en_sel;if(en_sel>=en_top+rows)en_top=en_sel-rows+1;
 for(u32 r=0;r<rows&&en_top+r<en_n;r++){u32 i=en_top+r,bg=i==en_sel?W_ME_BOX:W_BOX;char t[48];u32 k=0;
  t[k++]=en_has[i]?(char)0xfb:' ';t[k++]=' ';
  if(en_mark[i]>=0){k=fmt(t,k,(u32)en_mark[i]);t[k++]='%';t[k++]=' ';}
  const char *b=v_base(en_name[i]);for(u32 j=0;b[j]&&k<34;j++)t[k++]=b[j];t[k]=0;
  w_rect(6*s,y0+r*W_RH,EN_LW,W_RH,bg);w_str(10*s,y0+r*W_RH+(W_RH-16*s)/2,t,en_has[i]?W_LINE:W_TEXTC,bg,34);}
}
/* The chosen picture, fitted in its box (each point from the nearest of the picture). */
static void en_picture(void){
 u32 x0=en_rx(),y0=en_py(),bw=en_rw(),bh=en_ph();w_rect(x0,y0,bw,bh,0);if(!en_n)return;
 u32 w,h,*px;u8 *f;u64 pages;S->silent=1;if(!vista_cargar(en_name[en_sel],&w,&h,&px,&f,&pages)){w_str(x0+8*W_S,y0+8*W_S,idioma_tr(K,"No se puede abrir"),W_CLOSE,0,30);return;}
 u32 dw=bw,dh=(u32)((u64)h*bw/w);if(dh>bh){dh=bh;dw=(u32)((u64)w*bh/h);}if(!dw)dw=1;if(!dh)dh=1;u32 ox=x0+(bw-dw)/2,oy=y0+(bh-dh)/2;
 for(u32 y=0;y<dh;y++){const u32 *row=px+(u64)((u64)y*h/dh)*w;for(u32 x=0;x<dw;x++)w_px(ox+x,oy+y,w_pack(row[(u64)x*w/dw]&0xffffff));}
 K->free(f,pages);
}
static void en_box(u32 y,const char *label,const char *t,u32 n,int cursor){
 u32 s=W_S,x0=en_rx(),bw=en_rw();w_rect(x0,y,bw,W_RH+7*W_RH,W_BG);w_str(x0,y+(W_RH-16*s)/2,idioma_tr(K,label),W_SOFT,W_BG,en_cols());
 w_rect(x0,y+W_RH,bw,7*W_RH,W_AI_BOX);
 /* Only the last seven rows show when it is longer. */
 u32 cols=en_cols()-2,rows=w_wrap(t,n,cols,0,0,0,0,0,0,0,0);s32 top=(s32)(y+W_RH),yy=top+(s32)(2*s);if(rows>7)yy-=(s32)((rows-7)*W_RH);
 w_wrap(t,n,cols,0,(s32)(x0+8*s),yy,W_TEXTC,W_AI_BOX,top,top+(s32)(7*W_RH),1);
 if(cursor){u32 last=0,c=0;for(u32 i=0;i<n;i++){if(t[i]=='\n'){c=0;continue;}c++;}(void)last;u32 r=rows>7?6:rows-1;u32 cx=x0+8*s+(c%cols)*8*s;w_rect(cx,(u32)top+2*s+r*W_RH+15*s,8*s,2*s,W_LINE);}
}
static void en_buttons(void){
 u32 s=W_S,x=en_rx(),y=en_ky();w_rect(x,y,en_rw(),W_RH+8*s,W_BG);
 for(u32 i=0;i<4;i++){u32 w=(m_len(EN_BTN[i])+4)*8*s;w_rect(x,y,w,W_RH+6*s,W_ME_BOX);w_str(x+16*s,y+3*s+(W_RH-16*s)/2,idioma_tr(K,EN_BTN[i]),0xffffff,W_ME_BOX,30);x+=w+12*s;}
}
static int en_button_at(u32 px,u32 py){
 u32 s=W_S,x=en_rx(),y=en_ky();if(py<y||py>=y+W_RH+6*s)return -1;
 for(u32 i=0;i<4;i++){u32 w=(m_len(EN_BTN[i])+4)*8*s;if(px>=x&&px<x+w)return (int)i;x+=w+12*s;}return -1;
}
static void en_texts(void){en_box(en_ay(),"La IA dice (F2 Mirar):",en_ia,m_len(en_ia),0);en_box(en_by(),"Respuesta correcta (escribe; Tab copia la de la IA; F3 Guardar):",en_ok,en_okn,1);}
static void en_paint(void){w_ptr_hide();w_rect(0,0,V->width,V->height,W_BG);en_title();en_list();en_picture();en_texts();en_buttons();w_ptr_show();}
/* The chosen one: its right description if it was taught. */
static void en_okload(u32 i){
 en_ia[0]=0;en_okn=0;en_ok[0]=0;
 if(en_has[i]){struct Disk d;if(disk_open(&d)){char f[100];v_desc(f,v_base(en_name[i]));char u[EN_OK];u32 n=v_read(&d,f,(u8 *)u,EN_OK-1);u[n]=0;disk_close(&d);en_okn=to437(u,n,en_ok,EN_OK-1);en_ok[en_okn]=0;}}
}
static void en_choose(u32 i){
 if(i>=en_n)return;en_sel=i;en_okload(i);
 w_ptr_hide();en_list();en_picture();en_texts();w_ptr_show();
}
/* The AI looks at picture i, with what was taught of the alike ones but never its own, and answers to en_ia. */
static int en_look(u32 i){
 vista_skip=en_name[i];model_set_pos(&S->m,S->sys_pos);S->prevq[0]=0;int ok=vista_archivo(en_name[i]);vista_skip=0;
 if(!ok){vista_n=0;return 0;}
 ask(EN_Q,TO_CONSOLE);vista_n=0;S->sink=TO_CONSOLE;
 u32 n=S->convb?S->conv_len:0;u32 k=to437((const char *)S->convb+CONV_BYTES,n,en_ia,EN_ANS-1);en_ia[k]=0;en_looked=i;return 1;
}
/* Words of four letters or more, without accents and in small letters. */
static u32 en_words(const char *t,u32 n,u32 *h,u32 most){
 u32 c=0,len=0,x=2166136261u;
 for(u32 i=0;i<=n&&c<most;i++){u8 b=i<n?(u8)t[i]:' ';u8 l=0;
  if(b>='a'&&b<='z')l=b;else if(b>='A'&&b<='Z')l=b+32;else if(b>=0x80){switch(b){case 0xa0:case 0x85:case 0x83:l='a';break;case 0x82:case 0x8a:case 0x90:l='e';break;case 0xa1:case 0x8d:l='i';break;case 0xa2:case 0x95:l='o';break;case 0xa3:case 0x97:case 0x81:l='u';break;case 0xa4:case 0xa5:l='n';break;default:l=0;}}
  if(l){x=(x^l)*16777619u;len++;continue;}
  if(len>=4){u32 j=0;while(j<c&&h[j]!=x)j++;if(j==c)h[c++]=x;}x=2166136261u;len=0;}
 return c;
}
static u32 en_score(void){
 static u32 a[400],b[400];u32 na=en_words(en_ia,m_len(en_ia),a,400),nb=en_words(en_ok,en_okn,b,400);if(!na||!nb)return 0;
 u32 same_w=0;for(u32 i=0;i<na;i++)for(u32 j=0;j<nb;j++)if(a[i]==b[j]){same_w++;break;}
 return 200*same_w/(na+nb);
}
static void en_save(void){
 if(!en_n||!en_okn){w_status("Escribe primero la respuesta correcta.");return;}
 /* The print of this picture: the eye looks again if what it saw last was another one. */
 if(en_looked!=en_sel){w_status("Mirando la imagen para guardar su huella...");if(!vista_archivo(en_name[en_sel])){w_status("No se ha podido mirar la imagen.");return;}vista_n=0;en_looked=en_sel;}
 struct Disk d;if(!disk_open(&d)){w_status("No se encuentra el disco de datos.");return;}
 char f[100],u[EN_OK*3];en_ok[en_okn]=0;u32 n=line_utf8(en_ok,u,sizeof(u));
 /* line_utf8 stops at a line break: the description goes line after line. */
 {u32 k=0;for(u32 i=0;i<en_okn&&k+8<sizeof(u);){u32 j=i;char l[EN_OK];u32 m=0;while(j<en_okn&&en_ok[j]!='\n')l[m++]=en_ok[j++];l[m]=0;k+=line_utf8(l,u+k,sizeof(u)-k);if(j<en_okn){u[k++]='\n';j++;}i=j;}n=k;}
 v_ficha(f,v_base(en_name[en_sel]),".txt");int ok=file_put(&d,f,(const u8 *)u,n);
 v_ficha(f,v_base(en_name[en_sel]),".huella");ok=ok&&file_put(&d,f,(const u8 *)vista_huella,(u64)OJO.proj*4);disk_close(&d);
 if(ok){en_has[en_sel]=1;w_ptr_hide();en_list();w_ptr_show();w_status("Guardado: la IA lo usar\xa0 con las im\xa0genes parecidas.");}else w_status("No se ha podido guardar.");
}
/* The detail of a round (2026-12-22, user: which photos fail most and how long it takes): IA/Vision/practica_detalle.txt,
 * made again each round, the worst first, with the seconds each one took; the round's start and end go on its line in
 * practica.txt too. */
static u16 en_secs[EN_MAX];static char en_t0[24];static u64 en_look_ms;
static void en_round_start(void){u32 n=stamp(en_t0,0);en_t0[n]=0;en_look_ms=0;for(u32 i=0;i<EN_MAX;i++)en_secs[i]=0;}
static u32 en_round_line(char *u,u32 j,u32 avg,u32 done,const char *how){
 j=fmt(u,j,avg);j=fmt_s(u,j," % en ");j=fmt(u,j,done);j=fmt_s(u,j," im\xc3\xa1genes");j=fmt_s(u,j,how);
 j=fmt_s(u,j,", de ");j=fmt_s(u,j,en_t0);j=fmt_s(u,j," a ");j=stamp(u,j);j=fmt_s(u,j," (");j=fmt(u,j,en_look_ms/60000);j=fmt_s(u,j," min mirando)\n");return j;}
static void en_log(const char *name,const char *l,u32 n);
static void en_round_end(u32 avg,u32 done,const char *how){
 {char l[300];u32 n=en_round_line(l,0,avg,done,how);en_log("IA/Vision/practica.txt",l,n);}
 struct Disk d;if(!disk_open(&d))return;
 static char o[EN_MAX*128+256];u32 j=fmt_s(o,0,"Pr\xc3\xa1" "ctica: ");j=en_round_line(o,j,avg,done,how);j=fmt_s(o,j,"De peor a mejor (acierto, segundos, foto):\n");
 static u8 used[EN_MAX];for(u32 i=0;i<en_n;i++)used[i]=0;
 for(;;){u32 b=EN_MAX;for(u32 i=0;i<en_n;i++)if(!used[i]&&en_has[i]&&en_mark[i]>=0&&(b==EN_MAX||en_mark[i]<en_mark[b]))b=i;
  if(b==EN_MAX)break;used[b]=1;j=fmt(o,j,(u32)en_mark[b]);j=fmt_s(o,j," %  ");j=fmt(o,j,en_secs[b]);j=fmt_s(o,j," s  ");
  const char *nm=v_base(en_name[b]);for(u32 k=0;nm[k]&&k<90;k++)o[j++]=nm[k];o[j++]='\n';}
 file_put(&d,"IA/Vision/practica_detalle.txt",(const u8 *)o,j);disk_close(&d);
}
static void en_practice(void){
 u32 done=0,sum=0;char m[120];en_round_start();for(u32 i=0;i<en_n;i++)en_mark[i]=-1;
 for(u32 i=0;i<en_n;i++){if(!en_has[i])continue;
  if(scan_next()==0x01){w_status("Pr\xa0" "ctica detenida.");return;}
  u32 k=fmt_s(m,0,"Practicando ");k=fmt(m,k,done+1);k=fmt_s(m,k,": ");const char *b=v_base(en_name[i]);for(u32 j=0;b[j]&&k<100;j++)m[k++]=b[j];k=fmt_s(m,k," (Esc para)");m[k]=0;w_status(m);
  en_choose(i);u64 t0=CLOCK;if(!en_look(i))continue;
  {u64 ms=(CLOCK-t0)*10;   /* CLOCK counts hundredths */en_look_ms+=ms;en_secs[i]=(u16)(ms/1000>65535?65535:ms/1000);}
  /* What was saved for this picture before practising stays as it was; the print is made again if missing or if it
   * is of another model's eye (another size: the 4B's prints taken to the 9B, 2026-12-22). */
  u32 sc=en_score();en_mark[i]=(s8)(sc>99?99:sc);sum+=sc;done++;
  {struct Disk d;if(disk_open(&d)){char f[100];v_ficha(f,b,".huella");{u32 e=dir_find(f);if(e==DISCO_NADA||DIR[e].bytes!=(u64)OJO.proj*4)file_put(&d,f,(const u8 *)vista_huella,(u64)OJO.proj*4);}disk_close(&d);}}
  w_ptr_hide();en_list();en_texts();w_ptr_show();}
 if(!done){w_status("No hay im\xa0genes entrenadas: elige una, escribe su descripci\xa2n y F3.");return;}
 u32 k=fmt_s(m,0,"Pr\xa0" "ctica: ");k=fmt(m,k,sum/done);k=fmt_s(m,k," % de acierto de media en ");k=fmt(m,k,done);k=fmt_s(m,k," im\xa0genes.");m[k]=0;w_status(m);
 /* The result stays on the disk, a line each time, to see whether it improves. */
 en_round_end(sum/done,done,"");
}
/* Practice by itself (2026-12-22, user: "has de hacer igual que con coder, ni F5 ...: cuando se enciende la IA se pone
 * a practicar"): from the background task (ia.c bg_one), one taught picture each time the AI is free, no screen and no
 * keys. A question stops it at once and the same picture comes again later. Like F5: it makes the missing prints and,
 * with the round done, the mark goes to IA/Vision/practica.txt. Once for each model loaded. 
 * Since 2026-12-24 it does not end: ojo_reglas.h. */
#define EN_F "IA/Vision/"
/* A line at the end of a small log; when it is long its older half goes. */
static void en_log(const char *name,const char *l,u32 n){
 static char u[16384];struct Disk d;if(!disk_open(&d))return;u32 k=v_read(&d,name,(u8 *)u,12000);
 if(k>10000){u32 h=k/2;while(h<k&&u[h]!='\n')h++;h++;u32 j=0;for(;h<k;h++)u[j++]=u[h];k=j;}
 memcpy(u+k,l,n);file_put(&d,name,(const u8 *)u,k+n);disk_close(&d);
}
static u32 eo_hash(u32 h,const char *t){while(*t)h=(h^(u8)*t++)*16777619u;return (h^10)*16777619u;}
/* What the marks depend on: the model, the pictures taught and the rules. */
static u32 eo_clave(void){
 u32 h=eo_hash(2166136261u,S->name);for(u32 i=0;i<en_n;i++)if(en_has[i])h=eo_hash(h,en_name[i]);
 struct Disk d;if(disk_open(&d)){vista_reglas(&d);disk_close(&d);h=eo_hash(h,vista_reg);}return h;}
static int eo_lee(void);static void eo_guarda(void);static int eo_mira(u32 i);static int eo_piensa(u32 i,char *o,u32 cap);static int eo_tengo(const char *c);
static int eo_queda(void);static void eo_vuelta(u32 avg,u32 done);static void eo_apunta(u32 was,u32 is,u32 c,int keep);
#include "ojo_reglas.h"
static int eo_lee(void){struct Disk d;if(!disk_open(&d))return 0;u32 n=v_read(&d,EN_F "practica_estado.bin",(u8 *)&EO,sizeof(EO));disk_close(&d);return n==sizeof(EO);}
static void eo_guarda(void){struct Disk d;if(!disk_open(&d))return;file_put(&d,EN_F "practica_estado.bin",(const u8 *)&EO,sizeof(EO));disk_close(&d);}
static int eo_tengo(const char *c){u32 n=m_len(c);for(u32 i=0;i+n<=vista_regn;i++)if(same_n(vista_reg+i,c,n))return 1;return 0;}
/* Picture i, with the rule on trial if there is one: how much of the right description it said, or -1 if it was stopped. */
static int eo_mira(u32 i){
 en_okload(i);vista_cand=EO.fase==2?EO.cand:0;vista_turno=EO.tries;u64 t0=CLOCK;int ok=en_look(i);vista_cand=0;
 if(bg_stop)return -1;
 {u64 ms=(CLOCK-t0)*10;en_look_ms+=ms;en_secs[i]=(u16)(ms/1000>65535?65535:ms/1000);}
 if(!ok)return 0;
 u32 sc=en_score();en_mark[i]=(s8)(sc>99?99:sc);
 struct Disk d;if(disk_open(&d)){char f[100];v_ficha(f,v_base(en_name[i]),".huella");u32 e=dir_find(f);if(e==DISCO_NADA||DIR[e].bytes!=(u64)OJO.proj*4)file_put(&d,f,(const u8 *)vista_huella,(u64)OJO.proj*4);disk_close(&d);}
 return (int)sc;
}
/* It looks at picture i, reads the right description beside its own and writes a rule: its bytes, or -1 if it was stopped. */
#define EO_INICIO "Al describir cualquier imagen,"   /* begun for it: or it wrote about this picture only */
static int eo_piensa(u32 i,char *o,u32 cap){
 en_okload(i);if(!en_look(i))return bg_stop?-1:0;if(bg_stop)return -1;
 static char p[4200];u32 k=fmt_s(p,0,"<|im_start|>user\nEst\xc3\xa1s aprendiendo a describir im\xc3\xa1genes. De una imagen dijiste:\n");
 u32 n=S->convb?S->conv_len:0;if(n>1700)n=1700;memcpy(p+k,S->convb+CONV_BYTES,n);k+=n;k=fmt_s(p,k,"\n\nLa descripci\xc3\xb3n correcta, de tu entrenador, era:\n");
 {struct Disk d;if(!disk_open(&d))return 0;char f[100];u32 m=v_desc(f,v_base(en_name[i]))?v_read(&d,f,(u8 *)p+k,1200):0;disk_close(&d);if(!m)return 0;k+=m;}
 k=fmt_s(p,k,"\n\nEscribe UNA sola regla general, de una frase corta, que te ayude a describir mejor cualquier otra imagen: qu\xc3\xa9 te falt\xc3\xb3 decir, qu\xc3\xa9 palabra m\xc3\xa1s exacta usar o qu\xc3\xa9 sobr\xc3\xb3. No nombres nada de esta imagen. Contesta solo con la regla.<|im_end|>\n<|im_start|>assistant\n<think>\n\n</think>\n\n" EO_INICIO);p[k]=0;
 use_main();model_set_pos(&S->m,S->sys_pos);if(feed(p)<=0)return bg_stop?-1:0;
 u32 c=fmt_s(o,0,EO_INICIO);for(u32 g=0;g<110;g++){u32 t=pick_greedy(&S->m);if(t==S->m.v.eos)break;char w[256];u32 l=detoken(&S->m.v,t,w,sizeof(w),0);if(c+l>=cap)break;memcpy(o+c,w,l);c+=l;if(!forward(&S->m,t,1))break;if(key_pressed())return -1;}
 return (int)c;
}
static int eo_queda(void){struct Disk d;if(!disk_open(&d))return 0;vista_reglas(&d);vista_regn=eo_mezcla(vista_reg,vista_regn,EO.cand,EO.tries);int ok=file_put(&d,EN_F "reglas.txt",(const u8 *)vista_reg,vista_regn);disk_close(&d);return ok;}
static void eo_vuelta(u32 avg,u32 done){for(u32 i=0;i<en_n;i++)en_mark[i]=en_has[i]?EO.base[i]:-1;en_round_end(avg,done," (sola al encender)");en_round_start();}
static void eo_apunta(u32 was,u32 is,u32 c,int keep){
 char l[EO_LARGO+200];u32 k=stamp(l,0);k=fmt_s(l,k,"  ");k=fmt(l,k,was);k=fmt_s(l,k," % -> ");k=fmt(l,k,is);k=fmt_s(l,k," % en ");k=fmt(l,k,c);
 k=fmt_s(l,k,keep?" im\xc3\xa1genes, ME LA QUEDO: ":" im\xc3\xa1genes, no sirve: ");k=fmt_s(l,k,EO.cand);l[k++]='\n';en_log(EN_F "reglas_probadas.txt",l,k);
}
/* Practice by itself, from the background task (ia.c bg_one): one step each time the AI is free, no screen and no keys. */
static void en_bg_one(void){
 u32 was=S->sink,ws=S->silent;S->silent=1;use_main();
 if(!ojo_ok&&!ojo_load()){en_bg_eye=1;goto out;}
 if(en_bg_state==0){en_scan();u32 c=0;for(u32 i=0;i<en_n;i++)c+=en_has[i];if(!c){en_bg_state=2;goto out;}en_round_start();eo_empieza();en_bg_state=1;}
 if(!eo_paso())en_bg_state=2;
out:
 vista_cand=0;model_set_pos(&S->m,S->sys_pos);S->prevq[0]=0;S->silent=ws;S->sink=was;use_main();
}
static void en_run(void){
 if(!w_memory()){text("IA: sin pantalla grafica o sin memoria\n");return;}
 if(!S->loaded){text("IA: enciende antes la IA\n");return;}
 S->silent=1;struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=MOUSE&&MOUSE->ready?(u32)MOUSE->x:V->width/2;p->y=MOUSE&&MOUSE->ready?(u32)MOUSE->y:V->height/2;p->buttons=MOUSE?MOUSE->buttons:0;
 scan_drop();tecla_nueva();w_screen(0);calibrate();
 en_scan();en_sel=en_sel<en_n?en_sel:0;en_top=0;en_ia[0]=0;en_okn=0;en_looked=~0u;en_paint();if(en_n)en_choose(en_sel);
 if(!ojo_load())w_status("Este modelo no ve im\xa0genes (hace falta Qwen3.5 y su ojo).");
 else w_status("Elige una imagen (flechas o rat\xa2n), F2 para que la mire, escribe la correcta y F3. F5 practica.");
 u32 shift=0,dead=0;
 for(;;){int act=-1;
  if(MOUSE&&MOUSE->ready){s32 nx=MOUSE->x,ny=MOUSE->y;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=(s32)V->width)nx=(s32)V->width-1;if(ny>=(s32)V->height)ny=(s32)V->height-1;
   if((u32)nx!=p->x||(u32)ny!=p->y){w_ptr_hide();p->x=(u32)nx;p->y=(u32)ny;w_ptr_show();}
   u32 b=MOUSE->buttons,down=b&~p->buttons&1;p->buttons=b;
   if(down){if(p->y<W_TH&&p->x>=V->width-44*W_S)act=3;
    else if(p->x<EN_LW+16*W_S&&p->y>=W_TH+8*W_S){u32 r=(p->y-W_TH-8*W_S)/W_RH;if(en_top+r<en_n)en_choose(en_top+r);}
    else act=en_button_at(p->x,p->y);}}
  for(int kk;act<0&&(kk=scan_next())>=0;){u8 k=(u8)kk;
   if(k==0x2a||k==0x36){shift=1;continue;}if(k==0xaa||k==0xb6){shift=0;continue;}if(k>=0x80||k==0xe0)continue;
   if(k==0x01){act=3;break;}if(k==0x3c){act=0;break;}if(k==0x3d){act=1;break;}if(k==0x3f){act=2;break;}
   if(k==0x48){if(en_sel)en_choose(en_sel-1);continue;}if(k==0x50){if(en_sel+1<en_n)en_choose(en_sel+1);continue;}
   if(k==0x49){en_choose(en_sel>10?en_sel-10:0);continue;}if(k==0x51){en_choose(en_sel+10<en_n?en_sel+10:(en_n?en_n-1:0));continue;}
   if(k==0x0f){u32 n=m_len(en_ia);if(n>EN_OK-1)n=EN_OK-1;memcpy(en_ok,en_ia,n);en_okn=n;en_ok[n]=0;w_ptr_hide();en_texts();w_ptr_show();continue;}
   if(k==0x0e){if(en_okn){u32 at=en_okn;tecla_borra(en_ok,&en_okn,&at);en_ok[en_okn]=0;w_ptr_hide();en_texts();w_ptr_show();}continue;}
   if(k==0x28){dead=1;continue;}
   if(k==0x1c){if(en_okn+1<EN_OK){en_ok[en_okn++]='\n';en_ok[en_okn]=0;w_ptr_hide();en_texts();w_ptr_show();}continue;}
   u8 c=k==0x39?' ':k<0x36?W_KEY[shift][k]:0;if(!c)continue;if(dead){c=w_accent(c);dead=0;}
   {u32 at=en_okn;if(tecla_escribe(K,en_ok,&en_okn,&at,EN_OK-1,c)){en_ok[en_okn]=0;w_ptr_hide();en_texts();w_ptr_show();}}}
  if(act==3)break;
  if(act==0&&en_n){if(!ojo_ok&&!ojo_load())continue;w_status("La IA est\xa0 mirando la imagen... (una tecla la detiene)");scan_drop();
   if(en_look(en_sel)){char m[60];u32 k=fmt_s(m,0,"Hecho");if(en_has[en_sel]&&en_okn){k=fmt_s(m,k,": ");k=fmt(m,k,en_score());k=fmt_s(m,k," % como la correcta");}k=fmt_s(m,k,". Tab la copia abajo para corregirla.");m[k]=0;w_status(m);}
   else w_status("No ha podido mirarla.");w_ptr_hide();en_texts();w_ptr_show();scan_drop();}
  if(act==1){if(ojo_ok||ojo_load())en_save();scan_drop();}
  if(act==2){if(ojo_ok||ojo_load())en_practice();scan_drop();}
  LET_IN(__asm__ volatile("hlt"));
 }
 model_set_pos(&S->m,S->sys_pos);w_screen(1);S->silent=0;keys_forget();
}
/* "ia entrenar prueba": the same steps without keys, with the results on the console (tests in QEMU). */
static void en_prueba(void){
 if(!w_memory()||!ojo_load()){text("IA: entrenar prueba: sin pantalla u ojo\n");return;}
 en_scan();char m[40];u32 k=fmt_s(m,0,"IA: entrenar: ");k=fmt(m,k,en_n);k=fmt_s(m,k," imagenes\n");m[k]=0;text(m);if(!en_n)return;
 en_choose(0);S->silent=0;int ok=en_look(0);S->silent=0;text(ok?"IA: mirar bien: ":"IA: mirar FALLO\n");if(ok){text(en_ia);put('\n');}
 memcpy(en_ok,"Prueba: un sol amarillo y un arbol",34);en_okn=34;en_ok[34]=0;en_save();S->silent=0;
 en_scan();text(en_has[0]?"IA: guardar bien\n":"IA: guardar FALLO\n");
 en_practice();S->silent=0;k=fmt_s(m,0,"IA: practicar: ");k=fmt(m,k,en_mark[0]<0?999:(u32)en_mark[0]);k=fmt_s(m,k," %\n");m[k]=0;text(m);
 vista_archivo(en_name[0]);vista_n=0;text(vista_hint[0]?"IA: pista de parecidas bien\n":"IA: pista de parecidas FALLO\n");
 model_set_pos(&S->m,S->sys_pos);
}
