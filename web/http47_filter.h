/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Page filter for the fixed body buffer: keeps visible text, <title>, block tags and
 * <a href>, drops scripts, styles, attributes and everything past the buffer. */
enum {F_TEXT,F_NAME,F_ATTR,F_SKIP};
static void f_out(u8 ch){volatile struct Http47 *c=http47();if(c->n.body_length<SYSAI_HTTP47_BODY)c->body[c->n.body_length++]=ch;else c->n.flags|=H47_PARTIAL;}
static void f_str(const char *s){while(*s)f_out((u8)*s++);}
static int f_is(const char *s){volatile struct Http47 *c=http47();u32 i=0;while(s[i]){if(i>=c->f_len||c->f_name[i]!=(u8)s[i])return 0;i++;}return i==c->f_len;}
static int f_block(void){const char *k[]={"title","p","br","div","li","ul","ol","h1","h2","h3","h4","h5","h6","tr","td","table","section","article","header","footer","nav","main"};for(u32 i=0;i<sizeof(k)/sizeof(k[0]);i++)if(f_is(k[i]))return 1;return 0;}
static void f_name_done(void){
 volatile struct Http47 *c=http47();
 if(c->f_skip){c->f_keep=0;if(c->f_close&&((c->f_skip==1&&f_is("script"))||(c->f_skip==2&&f_is("style"))||(c->f_skip==3&&f_is("svg"))))c->f_skip=0;return;}
 if(!c->f_close&&f_is("script"))c->f_skip=1;else if(!c->f_close&&f_is("style"))c->f_skip=2;else if(!c->f_close&&f_is("svg"))c->f_skip=3;
 c->f_keep=0;c->f_match=0;if(c->f_skip)return;
 if(f_is("a")){c->f_keep=c->f_close?0:1;f_str(c->f_close?"</a>":"<a");return;}
 if(f_block()){f_out('<');if(c->f_close)f_out('/');for(u32 i=0;i<c->f_len;i++)f_out(c->f_name[i]);f_out('>');}
}
/* Copies only href="..." from an <a> tag; f_match: 0-5 matching, 6 quote or value, 7 quoted, 8 bare, 9 done. */
static void f_attr(u8 ch){
 volatile struct Http47 *c=http47();const char *h="href=";
 if(ch=='>'){if(c->f_keep){if(c->f_match==7||c->f_match==8)f_out('"');f_out('>');}c->f_state=F_TEXT;return;}
 if(!c->f_keep||c->f_match==9)return;
 if(c->f_match<5){u8 l=ch>='A'&&ch<='Z'?ch+32:ch;c->f_match=l==(u8)h[c->f_match]?c->f_match+1:(l=='h'?1:0);if(c->f_match==5){f_str(" href=\"");c->f_match=6;}return;}
 if(c->f_match==6){c->f_quote=ch;if(ch=='"'||ch=='\''){c->f_match=7;return;}c->f_match=8;}
 if((c->f_match==7&&ch==c->f_quote)||(c->f_match==8&&(ch==' '||ch=='\t'||ch=='\r'||ch=='\n'))){f_out('"');c->f_match=9;return;}
 if(ch!='"')f_out(ch);
}
static void f_byte(u8 ch){
 volatile struct Http47 *c=http47();
 if(c->f_state==F_NAME){
  if(!c->f_len&&!c->f_close&&ch=='/'){c->f_close=1;return;}
  u8 l=ch>='A'&&ch<='Z'?ch+32:ch;
  if((l>='a'&&l<='z')||(l>='0'&&l<='9')){if(c->f_len<8)c->f_name[c->f_len++]=l;else c->f_len=9;return;}
  if(c->f_len>8)c->f_len=8;f_name_done();c->f_state=F_ATTR;f_attr(ch);return;
 }
 if(c->f_state==F_ATTR){f_attr(ch);return;}
 if(ch=='<'){c->f_state=F_NAME;c->f_len=0;c->f_close=0;return;}
 if(c->f_skip)return;
 if(ch==' '||ch=='\t'||ch=='\r'||ch=='\n'){if(c->f_space)return;c->f_space=1;f_out(' ');return;}
 c->f_space=0;f_out(ch);
}
