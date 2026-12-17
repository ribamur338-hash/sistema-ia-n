/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Page filter for the fixed body buffer: keeps visible text, <title>, block tags and
 * <a href>, drops scripts, styles, attributes and everything past the buffer.
 * Text leaves here in the font's code page 437: UTF-8 and HTML entities are converted. */
enum {F_TEXT,F_NAME,F_ATTR,F_SKIP,F_ENT};
static void f_out(u8 ch){volatile struct Http47 *c=http47();if(c->n.body_length<SYSAI_HTTP47_BODY)c->body[c->n.body_length++]=ch;else c->n.flags|=H47_PARTIAL;}
static void f_str(const char *s){while(*s)f_out((u8)*s++);}
static int f_is(const char *s){volatile struct Http47 *c=http47();u32 i=0;while(s[i]){if(i>=c->f_len||c->f_name[i]!=(u8)s[i])return 0;i++;}return i==c->f_len;}
static int f_block(void){const char *k[]={"title","p","br","div","li","ul","ol","h1","h2","h3","h4","h5","h6","tr","td","table","section","article","header","footer","nav","main"};for(u32 i=0;i<sizeof(k)/sizeof(k[0]);i++)if(f_is(k[i]))return 1;return 0;}
static void f_text(u8 ch){
 volatile struct Http47 *c=http47();if(c->f_skip)return;
 if(ch==' '||ch=='\t'||ch=='\r'||ch=='\n'){if(c->f_space)return;c->f_space=1;f_out(' ');return;}
 c->f_space=0;f_out(ch);
}
/* Code point to code page 437; accented capitals the font lacks lose the accent. */
static void f_code(u32 v){
 static const u8 latin[96]={' ',0xAD,0x9B,0x9C,'?',0x9D,'|','?','"','c',0xA6,0xAE,0xAA,'-','r','-',0xF8,0xF1,0xFD,'3','\'',0xE6,'?',0xFA,',','1',0xA7,0xAF,0xAC,0xAB,'?',0xA8,
  'A','A','A','A',0x8E,0x8F,0x92,0x80,'E',0x90,'E','E','I','I','I','I','D',0xA5,'O','O','O','O',0x99,'x','O','U','U','U',0x9A,'Y','?',0xE1,
  0x85,0xA0,0x83,'a',0x84,0x86,0x91,0x87,0x8A,0x82,0x88,0x89,0x8D,0xA1,0x8C,0x8B,'d',0xA4,0x95,0xA2,0x93,'o',0x94,0xF6,'o',0x97,0xA3,0x96,0x81,'y','?',0x98};
 if(v<0x80){f_text((u8)v);return;}if(v>=0xA0&&v<=0xFF){f_text(latin[v-0xA0]);return;}
 f_text(v==0x2013||v==0x2014?'-':v==0x2018||v==0x2019?'\'':v==0x201C||v==0x201D?'"':v==0x2026?'.':v==0x20AC?'E':'?');
}
static void f_entity(void){
 static const struct {char name[7];u8 value;} e[]={{"nbsp",0xA0},{"iexcl",0xA1},{"copy",0xA9},{"ordf",0xAA},{"laquo",0xAB},{"reg",0xAE},{"deg",0xB0},{"middot",0xB7},{"ordm",0xBA},{"raquo",0xBB},{"iquest",0xBF},{"Aacute",0xC1},{"Eacute",0xC9},{"Iacute",0xCD},{"Ntilde",0xD1},{"Oacute",0xD3},{"Uacute",0xDA},{"Uuml",0xDC},{"agrave",0xE0},{"aacute",0xE1},{"ccedil",0xE7},{"egrave",0xE8},{"eacute",0xE9},{"iacute",0xED},{"ntilde",0xF1},{"ograve",0xF2},{"oacute",0xF3},{"uacute",0xFA},{"uuml",0xFC}};
 volatile struct Http47 *c=http47();
 for(u32 i=0;i<sizeof(e)/sizeof(e[0]);i++)if(f_is(e[i].name)){f_code(e[i].value);return;}
 if(f_is("ndash")||f_is("mdash")){f_text('-');return;}if(f_is("hellip")){f_text('.');return;}if(f_is("euro")){f_text('E');return;}
 if(c->f_len>1&&c->f_name[0]=='#'){u32 v=0,k=1,base=10;if(c->f_name[1]=='x'||c->f_name[1]=='X'){k=2;base=16;}if(k<c->f_len){for(;k<c->f_len;k++){u8 x=c->f_name[k];u32 d=x>='0'&&x<='9'?x-'0':(x|32)>='a'&&(x|32)<='f'?(x|32)-'a'+10:99;if(d>=base){v=0;break;}v=v*base+d;}if(v>=32&&v!=127){f_code(v);return;}}}
 f_text('&');for(u32 i=0;i<c->f_len;i++)f_text(c->f_name[i]);f_text(';');
}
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
 if(ch>=0x80){const char *x="0123456789ABCDEF";f_out('%');f_out((u8)x[ch>>4]);f_out((u8)x[ch&15]);return;}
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
 if(c->f_state==F_ENT){
  u8 l=ch|32;
  if(((l>='a'&&l<='z')||(ch>='0'&&ch<='9')||ch=='#')&&c->f_len<8){c->f_name[c->f_len++]=ch;return;}
  c->f_state=F_TEXT;if(ch==';'&&c->f_len){f_entity();return;}
  f_text('&');for(u32 i=0;i<c->f_len;i++)f_text(c->f_name[i]);
 }
 /* UTF-8; a lead byte not followed by continuation bytes is read as Latin-1. */
 if(ch>=0xC0){c->f_lead=ch;c->f_u=ch<0xE0?1:ch<0xF0?2:3;c->f_val=ch&(ch<0xE0?31:ch<0xF0?15:7);return;}
 if(ch>=0x80){if(c->f_u){c->f_val=(c->f_val<<6)|(ch&63);if(!--c->f_u)f_code(c->f_val);}return;}
 if(c->f_u){c->f_u=0;f_code(c->f_lead);}
 if(ch=='<'){c->f_state=F_NAME;c->f_len=0;c->f_close=0;return;}
 if(ch=='&'&&!c->f_skip){c->f_state=F_ENT;c->f_len=0;return;}
 f_text(ch);
}
