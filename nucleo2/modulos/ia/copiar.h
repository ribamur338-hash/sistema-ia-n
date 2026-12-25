/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* COPIAR (2026-11-13): what the AI says, out of its window.
 * - Text marked with the pointer in the Asistente window or the Inicio bubble (ia/ventana.h) goes to
 *   Portapapeles.txt on the data disk: the editor opens it, and the Lenovo reads it ("lenovo.py leer").
 * - The whole conversation is kept in IA_conversacion.txt after every answer.
 * The window's text is in code page 437; the files are in Latin-1, as the editor's. */
static u8 w_latin1(u8 c){
 static const u8 T[128]={0xC7,0xFC,0xE9,0xE2,0xE4,0xE0,0xE5,0xE7,0xEA,0xEB,0xE8,0xEF,0xEE,0xEC,0xC4,0xC5,0xC9,0xE6,0xC6,0xF4,0xF6,0xF2,0xFB,0xF9,0xFF,0xD6,0xDC,0xA2,0xA3,0xA5,'?','?',
  0xE1,0xED,0xF3,0xFA,0xF1,0xD1,0xAA,0xBA,0xBF,'?',0xAC,0xBD,0xBC,0xA1,0xAB,0xBB};
 if(c<0x80)return c;if(c>=0xB0){if(c==0xE1)return 0xDF;if(c==0xF8)return 0xB0;if(c==0xFA||c==0xF9)return 0xB7;if(c==0xE6)return 0xB5;if(c==0xF1)return 0xB1;if(c==0xFD)return 0xB2;return '?';}
 return T[c-0x80];
}
static int w_file(const char *name,u32 a,u32 b){
 u8 *buf=web_body();if(!buf)return 0;const char *T=W_TEXT;u32 m=0;
 for(u32 i=a;i<b&&m+2<WEB_BODY_BYTES;i++){u8 c=(u8)T[i];if(c=='\n'){buf[m++]='\r';buf[m++]='\n';continue;}buf[m++]=w_latin1(c);}
 struct Disk d;if(!disk_open(&d))return 0;int ok=0;if(super_ok(&d)&&dir_load(&d))ok=file_put(&d,name,buf,m);disk_close(&d);return ok;
}
static void w_copy(u32 a,u32 b){
 if(b>S->wlen)b=S->wlen;if(a>=b)return;
 /* The disk's buffer is the answer's while it goes on: copied when it ends (win_run). */
 if(wq_busy){wq_ca=a;wq_cb=b;w_status("Se copiar\xa0 en cuanto acabe de contestar.");return;}
 char m[96];u32 k;if(w_file("Portapapeles.txt",a,b)){k=fmt_s(m,0,"Copiado a Portapapeles.txt (");k=fmt(m,k,b-a);k=fmt_s(m,k," letras). Esc cierra.");}
 else k=fmt_s(m,0,"No se ha podido copiar: disco de datos sin formato o lleno.");
 m[k]=0;w_status(m);
}
static void w_save_conv(void){if(S->wlen)w_file("IA_conversacion.txt",0,S->wlen);}
