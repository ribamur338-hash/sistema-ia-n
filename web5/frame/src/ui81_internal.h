/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Trusted presentation only. AI83 or isolated AI81.BIN propose typed intents.
   Providers exchange bounded data; none can supply executable commands. */
#include "../include/intent81.h"
static u32 ui81_key(u32 key);
static void ui81_draw(void);
static void ui81_submit(u32 source);
static void heuristic83(void);
static void cancel85(void);
static void cancel86(void);
static u32 permission86(u32 tool,const char *arg);
static u32 key86(u32 key);
static u32 mouse86(void);
static void tick86(void);
static void hint86(void);
static void panel86(void);
static u32 legacy86(u32 intent);
static int decimal81(const char **p,u32 *value);
static u32 len81(const char *s,u32 max){u32 n=0;while(n<max&&s[n])n++;return n;}
static void copy81(volatile char *d,const char *s,u32 cap){u32 i=0;while(i+1<cap&&s[i]){d[i]=s[i];i++;}d[i]=0;}
static void tx81(u8 c){volatile struct Ui81 *u=u81();u32 n=(u->tx_head+1)&1023;if(n==u->tx_tail){u->errors++;return;}u->tx[u->tx_head]=c;u->tx_head=n;}
static void dec81(u32 n){if(n>=10)dec81(n/10);tx81((u8)('0'+n%10));}
static void send81(char kind,u32 id,const char *text){tx81(kind);tx81('|');dec81(id);tx81('|');for(u32 i=0;i<256&&text[i];i++)tx81((u8)(text[i]=='\n'||text[i]=='\r'?' ':text[i]));tx81('\n');}
static u32 ticks82(void);
#ifdef SYSAI_INICIO_IA
static void ai_poll82(void);
#endif

static void speak81(const char *s){volatile struct Ui81 *u=u81();if(u->provider&1){u32 id=++u->serial;volatile struct Ui82 *e=u82();e->speech_ids[e->speech_head++&7]=id;send81('T',id,s);u->spoken++;}}
static void answer81(const char *s){volatile struct Ui81 *u=u81();copy81(u->response,s,256);u->response_offset=0;u82()->reply_until=ticks82()+30;speak81(s);if(u->home)ui81_draw();}
static u8 code81(const char **s){
 u32 c=(u8)*(*s)++;if(c>=0xc2&&c<=0xdf&&((u8)**s&0xc0)==0x80)c=((c&31)<<6)|((u8)*(*s)++&63);
 else if(c==0xe2&&(u8)(*s)[0]==0x80&&(u8)(*s)[1]==0x94){*s+=2;return 196;}
 switch(c){case 191:return 168;case 161:return 173;case 233:return 130;case 225:return 160;case 237:return 161;case 243:return 162;case 250:return 163;case 241:return 164;default:return c<128?(u8)c:'?';}
}
#include "ui82_render.h"
#include "lamas_native.h"
static void ui81_draw(void){if(lamas_active())lamas_draw();else draw82();if(u86()->panel)panel86();}
static void input_draw81(void){input_draw82();}
static void lamas_open_console(void){
 LM->visible=0;LM->console=1;u81()->home=0;hide69();
 /* Rebuild the entire desktop instead of exposing the visual-test scene or
    retaining pixels from the home screen. Existing windows remain intact. */
 for(u32 y=0;y<S->height;y++)for(u32 x=0;x<S->width;x++){
  u32 color=pack(y<S->console_y?0x0b1528:0x101820);
  if(W71->active)BACK71[(u64)y*S->width+x]=color;
  store68(x,y,color);
 }
 const char *heading="SYSTEM AI - CONSOLA | F1: Inicio | F4: lamas";
 if(S->console_y>=24)for(u32 i=0;heading[i]&&24+i*8+8<S->width;i++)glyph(24+i*8,8,(u8)heading[i],0xdbe7f3,0x0b1528);
 clear_console();*(volatile u32 *)0x61018=0;*(volatile u8 *)0x61080=0;
 const char *notice="Consola de comandos. La IA se usa en Inicio (F1).\n> ";
 for(u32 i=0;notice[i];i++)putchar68((u8)notice[i]);
 all71();show69();speak81("Escritorio. F1 vuelve a SYSTEM AI.");
}
static void desktop81(u32 show){
 volatile struct Ui81 *u=u81();if(!u)return;hide69();u->home=!show;u82()->initialized=0;W71->focus74=W71->capture74=W71->drag=0;
 if(!show){LM->animating=0;LM->queued=10;LAMA_POLL=0;LM->visible=0;LM->console=0;ui81_draw();speak81("Inicio de SYSTEM AI");return;}
 if(LM->magic!=0x31414d4c){zero((void *)LM,256);LM->magic=0x31414d4c;LM->selected=2;}
 LM->queued=10;LM->defer_action=0;LAMA_POLL=0;LM->visible=1;LM->console=0;LM->phase=12;LM->animating=0;LM->buttons=*(volatile u32 *)0x6141c;lamas_draw();speak81("Escritorio de lamas. Tab y flechas seleccionan. Enter activa. F1 vuelve a Inicio.");
}
static void browser_open(void){
 if(BROW&&BROW->owner){LM->visible=0;u81()->home=0;BROW->dirty=2;browser_damage();return;}
 hide69();if(!prepare71()){show69();return;}LM->visible=0;LM->console=0;u81()->home=0;start76("NAV.BIN",101);show69();
}
static void monitor_open(void){
 if(MON&&MON->owner){LM->visible=0;u81()->home=0;all71();return;}
 hide69();if(!prepare71()){show69();return;}LM->visible=0;LM->console=0;u81()->home=0;start76("MONITOR.BIN",100);show69();
}
static void cancel81(void){
 volatile struct Ui81 *u=u81();cancel86();cancel85();send81('C',u->listening?u->voice_id:++u->serial,"");u->listening=0;u->browsing=0;u->serial++;u82()->mic_ready=0;u82()->audio_active=0;for(u32 i=0;i<8;i++)u82()->speech_ids[i]=0;
#ifdef SYSAI_INICIO_IA
 u->pending=0;u83()->waiting=0;
#else
 if(u->pending){if(!u83()->waiting)((u64(*)(u64))*(volatile u64 *)0xc550)(1);u->pending=0;}u83()->waiting=0;
#endif
}
static void voice81(void){
 volatile struct Ui81 *u=u81();if(!u->home)desktop81(0);
 if(u->listening){cancel81();answer81("Microfono detenido.");return;}
 if(!(u->provider&2)){answer81("Voz no disponible. Usa el teclado; F3 lee si hay voz conectada.");return;}
 if(u->pending||u->browsing){answer81("Hay una solicitud en curso. Esc la cancela.");return;}
 u82()->mic_ready=0;u->listening=1;u->voice_id=++u->serial;send81('L',u->voice_id,"8");ui81_draw();
}
static void action81(u32 action){
 volatile struct Ui81 *u=u81();
 switch(action){
 case I81_DESKTOP:desktop81(1);break;
 case I81_HOME:desktop81(0);break;
 case I81_HELP:answer81("Cuenta tu objetivo. Tab recorre opciones. F2 voz, F3 leer, F4 escritorio, F1 volver. Esc cancela.");break;
 case I81_READ:speak81("SYSTEM AI. Que quieres hacer.");if(u->length)speak81((const char *)u->input);speak81((const char *)u->response);if(!(u->provider&1))answer81("No hay voz conectada. El texto permanece visible y ampliable con F5.");break;
 case I81_VOICE:u->focus=1;answer81("Pulsa F2 o activa el boton Voz para abrir el microfono. Esc lo detiene.");break;
 case I81_WEB:
  if(!(u->provider&4)){answer81("Navegador invisible preparado, sin proveedor conectado. No se ha abierto ninguna pagina.");break;}
  u->browsing=1;u->browser_id=++u->serial;send81('B',u->browser_id,(const char *)u->input);answer81("Consultando la pagina solicitada sin abrir ventanas.");break;
 case I81_IMAGE:answer81("La descripcion de imagenes esta prevista. No hay un modelo visual conectado.");break;
 case I81_TEXT:answer81("Puedo leer la entrada y la respuesta con F3. OCR y descripcion de documentos: proveedor pendiente.");break;
 case I81_STATUS:answer81("Sistema activo. IA local opcional y respaldo aislado; componentes bajo demanda.");break;
 case I81_ACCESS:u->scale=u->scale==2?3:2;answer81("Tamano de texto cambiado. F6 alterna el contraste. F3 lee la pantalla.");break;
 default:answer81("Necesito que aclares el objetivo. No ejecutare comandos escritos aqui. F7 muestra ayuda.");break;
 }
}
static void ui81_submit(u32 source){
 volatile struct Ui81 *u=u81();if(!u->length){answer81("Escribe o di lo que necesitas.");return;}
 if(u->pending||u->listening||u->browsing){answer81("Hay una solicitud en curso. Esc la cancela.");return;}
 if(u->sequence==0xffffffffu){answer81("Limite de solicitudes de esta sesion alcanzado.");return;}
 cancel85();u86()->external_seen=0;u85()->last_call=0;u85()->refused=0;u->sequence++;u->requests++;u->steps=0;u->intent=0;u->confidence=0;u->response_offset=0;
 volatile struct Ui83 *e=u83();e->token++;if(!e->token)e->token++;e->source=source;
 if(e->capable){
  e->waiting=1;e->started=ticks82();e->model_requests++;u->pending=1;
  tx81('P');tx81('|');dec81(u->sequence);tx81('|');dec81(e->token);tx81('|');dec81(source);tx81('|');
  for(u32 i=0;i<u->length;i++)tx81((u8)u->input[i]);tx81('\n');
  copy81(u->response,"Interpretando tu objetivo...",256);ui81_draw();return;
 }
 heuristic83();
}
#ifdef SYSAI_INICIO_IA
/* The local AI answers (IA.MOD through hook op 5); the old rule interpreter AI81.BIN is gone. */
static void heuristic83(void){
 volatile struct Ui81 *u=u81();cancel85();u83()->waiting=0;u->pending=0;
 if(!((u64(*)(u64,u64))EXT_VA)(5,0)){answer81("La IA no esta en el paquete de modulos.");return;}
 u82()->initialized=0;ui81_draw();
}
#else
static void heuristic83(void){
 volatile struct Ui81 *u=u81();cancel85();u83()->waiting=0;u83()->fallbacks++;u->pending=0;u->steps=0;
 u32 error=((u32(*)(u64,const char *))*(volatile u64 *)0x95f0)(1,"AI81.BIN");
 if(error){u->rejected++;answer81("Interprete no disponible. F4 abre el escritorio; F7 ofrece ayuda.");return;}
 volatile u64 *slot=(void *)0xc140;volatile struct IntentRequest81 *r=(void *)(slot[2]+256);
 r->magic=INTENT81_MAGIC;r->sequence=u->sequence;r->source=u83()->source;r->length=u->length;r->reserved=0;
 for(u32 i=0;i<=u->length;i++)r->text[i]=u->input[i];u->generation=(u32)slot[7];u->pending=1;
 copy81(u->response,"Interpretando tu objetivo...",256);ui81_draw();
}
#endif
/* Both engines cross this same security boundary. Proposals cannot grant rights. */
static u32 accept83(u32 sequence,u32 token,u32 intent,u32 confidence,const char *reply,u32 engine){
 volatile struct Ui81 *u=u81();volatile struct Ui83 *e=u83();
 if((engine==2&&u85()->mode&&(intent!=I81_CLARIFY||u85()->pending))||sequence!=u->sequence||token!=e->token||intent>I81_ACCESS||confidence>255){e->rejected++;return 0;}
 u->pending=0;e->waiting=0;u->completed++;e->last_engine=engine;
 if(confidence<160){intent=I81_CLARIFY;u->rejected++;reply=0;}
 u->intent=intent;u->confidence=confidence;
 if(engine==2){e->model_replies++;tx81('D');tx81('|');dec81(sequence);tx81('|');dec81(token);tx81('|');dec81(intent);tx81('\n');}
 if(intent&&!legacy86(intent))return 1;
 if(intent==I81_CLARIFY&&reply&&reply[0])answer81(reply);else action81(intent);
 return 1;
}
#include "tools85_internal.h"
#include "permissions86_internal.h"
static u32 ui81_key(u32 key){
 volatile struct Ui81 *u=u81();if(!u)return 0;u32 old_focus=u->focus;if(key86(key))return 1;if(key85(key))return 1;if(key82(key))return 1;
 if(key>=512&&key<=518){
  u32 k=key-512;if(!k)desktop81(0);else if(k==1)voice81();else if(k==2)action81(I81_READ);else if(k==3)desktop81(lamas_active()?0:1);
  else if(k==4)action81(I81_ACCESS);else if(k==5){u->contrast^=1;ui81_draw();speak81("Contraste cambiado.");}else action81(I81_HELP);return 1;
 }
 if(lamas_key(key))return 1;
 if(!u->home)return 0;
 if(key==9){u->focus=(u->focus+1)%8;ui81_draw();const char *focus[8]={"Entrada de objetivo","Voz","Leer pantalla","Escritorio","Tamano de texto","Contraste","Ayuda","Enviar solicitud"};speak81(focus[u->focus]);return 1;}
#ifdef SYSAI_INICIO_IA
 if(key==27){((volatile struct Ui81Ai *)((u64)u+UI81_AI))->active=0;u82()->initialized=0;}
#endif
 if(key==27){u82()->anchor=0;cancel81();u->focus=0;u->length=u->caret=0;u->input[0]=0;answer81("Entrada limpia. Puedes escribir otro objetivo.");return 1;}
 if(key==13){if(u->focus)ui81_key(512+u->focus);else ui81_submit(1);return 1;}
 if(key==261||key==262){u32 step=(S->width-64)/(8*u->scale),n=len81((const char *)u->response,256);
  if(key==261)u->response_offset=u->response_offset>step?u->response_offset-step:0;
  else if(u->response_offset+step<n)u->response_offset+=step;
  while(u->response_offset<n&&((u8)u->response[u->response_offset]&0xc0)==0x80)u->response_offset++;
  ui81_draw();return 1;}
 if(key==256&&u->caret)u->caret--;else if(key==257&&u->caret<u->length)u->caret++;else if(key==258)u->caret=0;else if(key==259)u->caret=u->length;
 else if(key==8&&u->caret){for(u32 i=u->caret-1;i<u->length;i++)u->input[i]=u->input[i+1];u->caret--;u->length--;}
 else if(key==260&&u->caret<u->length){for(u32 i=u->caret;i<u->length;i++)u->input[i]=u->input[i+1];u->length--;}
 else if((key>=32&&key<=126)||(key>=128&&key<=255)){if(u->length>=127){answer81("La entrada admite 127 caracteres. Acorta el objetivo.");return 1;}for(u32 i=u->length+1;i>u->caret;i--)u->input[i]=u->input[i-1];u->input[u->caret++]=(char)key;u->length++;u->focus=0;}
 if(old_focus!=u->focus)ui81_draw();else input_draw81();return 1;
}
static int decimal81(const char **p,u32 *value){u32 n=0,k=0;while(**p>='0'&&**p<='9'){u32 d=(u32)(*(*p)++-'0');if(n>(0xffffffffu-d)/10||++k>10)return 0;n=n*10+d;}if(!k||*(*p)++!='|')return 0;*value=n;return 1;}
static void receive81(void){
 volatile struct Ui81 *u=u81();const char *p=(const char *)u->rx;char kind=*p++;u32 id;
 if(*p++!='|'||!decimal81(&p,&id)){u->errors++;return;}
 if(kind=='R'&&id==1&&p[0]>='0'&&p[0]<='7'&&!p[1]){u32 first=!u->connected;u->connected=1;u->provider=(u32)(p[0]-'0');if(first)speak81("SYSTEM AI. Que quieres hacer. F2 para hablar; F3 para leer.");return;}
 for(u32 i=0;p[i];i++)if((u8)p[i]<32||(u8)p[i]>126){u->errors++;return;}
 if(kind=='K'&&id==1&&p[0]>='0'&&p[0]<='3'&&!p[1]){u83()->capable=p[0]!='0';u85()->mode=p[0]>='2';cancel85();u100()->required=p[0]=='3';return;}
 if(kind=='G'){bind100(id,p);return;}
 if(kind=='U'){request85(id,p);return;}
 if(kind=='Q'){u32 token;if(u83()->waiting&&u->pending&&id==u->sequence&&decimal81(&p,&token)&&token==u83()->token&&!*p){cancel85();u85()->refused=1;}else u83()->rejected++;return;}
 if(kind=='I'||kind=='F'){
  volatile struct Ui83 *e=u83();u32 token,intent,confidence;
  if(!e->waiting||!u->pending||id!=u->sequence||!decimal81(&p,&token)||token!=e->token){e->rejected++;return;}
  if(kind=='I'&&decimal81(&p,&intent)&&decimal81(&p,&confidence)&&len81(p,161)<=160&&accept83(id,token,intent,confidence,p,2))return;
  e->rejected++;heuristic83();return;
 }
 if(kind=='M'&&u->listening&&id==u->voice_id&&p[0]=='1'&&!p[1]){u82()->mic_ready=1;return;}
 if(kind=='J'&&(p[0]=='0'||p[0]=='1')&&!p[1]){volatile struct Ui82 *e=u82();u32 known=0;for(u32 i=0;i<8;i++)if(e->speech_ids[i]==id&&id)known=1;if(!known){u->errors++;return;}if(p[0]=='1'){e->audio_active=1;e->audio_id=id;}else {if(e->audio_id==id)e->audio_active=0;for(u32 i=0;i<8;i++)if(e->speech_ids[i]==id)e->speech_ids[i]=0;}return;}
 if(kind=='V'&&u->listening&&id==u->voice_id){
  u32 n=len81(p,128);u->listening=0;u82()->mic_ready=0;if(!n||n>=128){answer81("No se recibio una frase valida. Prueba otra vez o usa teclado.");return;}
  copy81(u->input,p,128);u->caret=u->length=n;u82()->anchor=n;u->voice_inputs++;ui81_submit(2);return;
 }
 if(kind=='W'&&u->browsing&&id==u->browser_id){u->browsing=0;web85(0,p);answer81(p);return;}
 if(kind=='E'&&((u->listening&&id==u->voice_id)||(u->browsing&&id==u->browser_id))){u->listening=0;u->browsing=0;u82()->mic_ready=0;web85(4,p);answer81(p);return;}
 if(kind=='A'){u->provider&=~1u;u->errors++;return;}
 u->errors++;
}
static void uart81(void){
 volatile struct Ui81 *u=u81();
 for(u32 i=0;i<64;i++){
  u8 s=in75(0x3fd);if(s==255)break;
  if((s&32)&&u->tx_tail!=u->tx_head){out75(0x3f8,u->tx[u->tx_tail]);u->tx_tail=(u->tx_tail+1)&1023;}
  if(s&1){u8 c=in75(0x3f8);if(c=='\n'){if(!u->rx_drop){u->rx[u->rx_len]=0;receive81();}u->rx_len=u->rx_drop=0;}else if(c!='\r'){if(u->rx_len<255&&!u->rx_drop)u->rx[u->rx_len++]=(char)c;else {u->rx_drop=1;u->errors++;}}}
  else if(u->tx_tail==u->tx_head)break;
 }
}
static void ui81_service(void){
 volatile struct Ui81 *u=u81();if(!u)return;uart81();
 if(!u->connected&&(u32)*(volatile u64 *)0xc500-u->hello_tick>=200){u->hello_tick=(u32)*(volatile u64 *)0xc500;send81('H',1,"0");}
 if(!mouse86()&&!u86()->panel){if(lamas_active())lamas_tick();else tick82();}tick85();tick86();
 if(!u->pending)return;
 if(u86()->legacy_intent)return;
 if(u83()->waiting){if(ticks82()-u83()->started>=(u85()->mode?66000u:10000u)){tx81('X');tx81('|');dec81(u->sequence);tx81('|');dec81(u83()->token);tx81('\n');if(u85()->mode&&u85()->last_call){cancel85();u85()->refused=1;u83()->waiting=0;u->pending=0;u->completed++;answer81("Tarea detenida por plazo. Puede haber efectos previos; no se repitio.");}else heuristic83();}return;}
#ifdef SYSAI_INICIO_IA
 u->pending=0;
#else
 run75();volatile u64 *slot=(void *)0xc140;
 if(!slot[2]){
  u64 result=slot[6];u32 id=(u32)result&65535,confidence=(u32)(result>>16)&65535;
  if((u32)(result>>32)!=u->sequence||(u32)slot[7]!=u->generation){u->pending=0;u->completed++;u->rejected++;answer81("El interprete fallo de forma aislada. Puedes volver a intentarlo.");return;}
  if(!accept83((u32)(result>>32),u83()->token,id,confidence,0,1)){u->pending=0;u->completed++;u->rejected++;u->intent=0;action81(I81_CLARIFY);}
  return;
 }
 if(++u->steps>=16){cancel81();u->rejected++;answer81("El interprete no respondio a tiempo. Puedes intentarlo otra vez.");}
#endif
}
static void ui81_init(void){
 if(!S->ready||u81())return;u64 p=allocate();if(!p)return;zero((void *)p,4096);pin71(p);*(volatile u64 *)UI81_POINTER=p;
 volatile struct Ui81 *u=u81();u->magic=UI81_MAGIC;u->home=1;u->scale=2;
#ifdef SYSAI_INICIO_IA
 volatile struct Ui81Ai *a=(void *)(p+UI81_AI);a->draw=(u64)ai_draw82;a->poll=(u64)ai_poll82;a->glyph=(u64)glyph82;a->restore=(u64)restore82;a->alpha=(u64)alpha82;a->fonts=(u64)font82_glyph;a->sizes=(u64)font82_sizes;a->width=S->width;a->height=S->height;a->magic=UI81_AI_MAGIC;
#endif
 copy81(u->response,"Cuéntame tu objetivo. Teclado o voz con F2. El escritorio está en F4.",256);
 if(in75(0x3fd)!=255){out75(0x3f9,0);out75(0x3fb,128);out75(0x3f8,1);out75(0x3f9,0);out75(0x3fb,3);out75(0x3fa,199);out75(0x3fc,11);send81('H',1,"0");}
 ui81_draw();
}

