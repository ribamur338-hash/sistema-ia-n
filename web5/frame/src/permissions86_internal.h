/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native permission policy. Only key86/mouse86 (user input) can change modes. */
static u32 critical86(u32 tool){return tool==T85_CLOSE||tool==T86_ADMIN;}
static void init86(void){volatile struct Ui86 *p=u86();if(p->magic==0x86304d50u)return;for(u32 i=1;i<=13;i++)p->mode[i]=(u8)(critical86(i)?P86_ASK:P86_AUTO);p->selected=1;p->magic=0x86304d50u;}
static u32 permission86(u32 tool,const char *arg){
 init86();if(tool<1||tool>13)return P86_DENY;u32 mode=u86()->mode[tool];if(mode>2)return P86_DENY;
 if(critical86(tool)&&mode==P86_AUTO)mode=P86_ASK;
 if(tool==T86_SEARCH||tool==T86_NEXT){if(u86()->mode[T85_WEB]==P86_DENY)return P86_DENY;if(u86()->mode[T85_WEB]==P86_ASK&&mode==P86_AUTO)mode=P86_ASK;}
 if(mode==P86_AUTO&&u86()->external_seen&&(tool==T85_OPEN||tool==T85_CLICK||tool==T85_KEY||tool==T85_DESKTOP||tool==T85_UI||tool==T95_FOCUS||(tool==T85_COMMAND&&prefix86(arg,"load "))))mode=P86_ASK;
 if((tool==T85_CLICK||tool==T85_KEY)&&mode==P86_AUTO){u32 slot=(u32)(arg[0]-'1');volatile struct Gfx75 *g=app76(slot);if(!g||!g->active||(!equal85((const char *)g->name,"COUNTER.BIN")&&!equal85((const char *)g->name,"PALETTE.BIN")))mode=P86_ASK;}
 if((tool==T85_CLICK||tool==T85_KEY)&&mode==P86_AUTO){volatile struct Control93 *q=target93(arg,tool==T85_KEY);if(q&&(q->flags&CONFIRM93))mode=P86_ASK;}
 return mode;
}
static const char *title86(u32 tool){switch(tool){case 1:return "Consultar sistema";case 2:return "Ver aplicaciones";case 3:return "Abrir aplicaciones";case 4:return "Pulsar en aplicaciones";case 5:return "Escribir en aplicaciones";case 6:return "Cerrar aplicaciones";case 7:return "Mostrar escritorio";case 8:return "Leer web HTTPS";case 10:return "Buscar en web";case 11:return "Administrar sistema";case 13:return "Seleccionar y enfocar";case 12:return "Seguir leyendo web";default:return "Funciones accesibles";}}
static const char *label86(u32 mode){return mode==P86_AUTO?"AUTO":mode==P86_ASK?"CONFIRMAR":"BLOQUEADA";}
static void hint86(void){
 init86();u32 enabled=0;for(u32 i=1;i<=13;i++)if(u86()->mode[i])enabled++;
 text82(S->width>=1000?330:S->width-365,S->height-37,S->width<1000?"F11 permisos":enabled?"Permisos IA F11 | F12 revocar":"IA bloqueada | Permisos F11",0,enabled?0x7ce5fa:0xffc070);
}
static u32 px86(void){return 32;}
static u32 py86(void){return (S->height-478)/2;}
static void panel86(void){
 if(!u86()->panel)return;hide69();u32 x=px86(),y=py86(),w=S->width-64;
 for(u32 j=0;j<478;j++)for(u32 i=0;i<w;i++)put82((int32_t)(x+i),(int32_t)(y+j),0x071a30);
 text82(x+18,y+12,"Permisos de la IA (sesion)",1,0xffffff);text82(x+w-30,y+12,"X",1,0x7ce5fa);
 text82(x+18,y+44,"El usuario decide. La IA no puede cambiar esta politica.",0,0xc8dfef);
 for(u32 tool=1;tool<=13;tool++){
  u32 row=y+76+(tool-1)*22;
  if(u86()->selected==tool)for(u32 j=0;j<21;j++)for(u32 i=12;i<w-12;i++)put82((int32_t)(x+i),(int32_t)(row+j),0x194365);
  text82(x+20,row+2,title86(tool),0,0xffffff);if(critical86(tool))text82(x+205,row+2,"[critica]",0,0xffc070);
  u32 mode=u86()->mode[tool];if(critical86(tool)&&mode==P86_AUTO)mode=P86_ASK;
  if(tool==T86_SEARCH||tool==T86_NEXT){if(u86()->mode[T85_WEB]==P86_DENY)mode=P86_DENY;else if(u86()->mode[T85_WEB]==P86_ASK&&mode==P86_AUTO)mode=P86_ASK;}
  if(u86()->external_seen&&mode==P86_AUTO&&(tool==T85_OPEN||tool==T85_CLICK||tool==T85_KEY||tool==T85_DESKTOP||tool==T85_UI||tool==T95_FOCUS))mode=P86_ASK;text82(x+w-145,row+2,label86(mode),0,mode==P86_DENY?0xffa190:mode==P86_AUTO?0x71e6c0:0xffd589);
 }
 text82(x+18,y+367,"Enter/clic cambia | Supr bloquea | F12 revoca todo",0,0xd3e4f7);
 text82(x+18,y+389,"Criticas: confirmar o bloquear. F11/Esc cierra.",0,0xffd589);
 text82(x+18,y+411,"Tras datos externos, cambios de estado confirman.",0,0xc8dfef);
 text82(x+18,y+433,"Revocar web bloquea busqueda y mas lectura.",0,0xc8dfef);
 text82(x+18,y+455,"Al reiniciar vuelven los valores por defecto.",0,0xc8dfef);show69();
}
static u32 tool_intent86(u32 intent){return intent==I81_DESKTOP||intent==I81_HOME?T85_DESKTOP:intent==I81_WEB?T85_WEB:T85_UI;}
static const char *arg_intent86(u32 intent){switch(intent){case I81_DESKTOP:return "show";case I81_HOME:return "hide";case I81_HELP:return "help";case I81_READ:return "read";case I81_VOICE:return "voice";case I81_ACCESS:return "access";case I81_IMAGE:return "image";case I81_TEXT:return "text";default:return "status";}}
static void cancel86(void){u86()->legacy_intent=0;u86()->paused_auto=0;}
static void change86(u32 mode){
 volatile struct Ui86 *p=u86();u32 tool=p->selected;if(tool<1||tool>13)return;if(critical86(tool)&&mode==P86_AUTO)mode=P86_ASK;
 if(p->mode[tool]==mode)return;p->mode[tool]=(u8)mode;p->revision++;if(mode==P86_DENY)p->revocations++;
 if(mode==P86_DENY&&(tool==T85_WEB||tool==T86_SEARCH||tool==T86_NEXT))u81()->browsing=0;
 if(mode==P86_DENY&&u85()->pending&&(u85()->tool==tool||(tool==T85_WEB&&(u85()->tool==T86_SEARCH||u85()->tool==T86_NEXT)))){if(u85()->pending==2)u81()->browsing=0;u85()->out[0]=0;u85()->denied++;u85()->refused=1;p->paused_auto=0;say85("Permission revoked by user");result85(1);}
 if(mode==P86_DENY&&p->legacy_intent&&tool_intent86(p->legacy_intent)==tool){cancel86();u81()->pending=0;answer81("Accion del interprete bloqueada por la politica del usuario.");}
}
static void cycle86(void){u32 tool=u86()->selected,mode=u86()->mode[tool];change86(critical86(tool)?(mode==P86_DENY?P86_ASK:P86_DENY):(mode+1)%3);}
static void revoke86(void){
 init86();for(u32 i=1;i<=13;i++)u86()->mode[i]=P86_DENY;u86()->revision++;u86()->revocations++;
 if(u81()->pending||u81()->listening||u81()->browsing)cancel81();else cancel86();
 answer81("Todas las herramientas IA revocadas. F11 permite configurarlas de nuevo.");
}
static void close86(void){u86()->panel=0;*(volatile u32 *)0x95cc=0;u82()->initialized=0;ui81_draw();
 if(u86()->paused_auto){u86()->paused_auto=0;if(u85()->pending==1&&permission86(u85()->tool,(const char *)u85()->arg)==P86_AUTO)execute85(0);}
}
static void open86(void){init86();u86()->panel=1;*(volatile u32 *)0x95cc=1;if(!home81())desktop81(0);else panel86();}
static u32 key86(u32 key){
 init86();if(key==523){revoke86();if(u86()->panel)panel86();return 1;}if(key==522){if(u86()->panel)close86();else open86();return 1;}
 if(u86()->panel){
  if(key==27){close86();return 1;}
  if(key==261||key==256)u86()->selected=u86()->selected==1?13:u86()->selected-1;
  else if(key==262||key==257||key==9)u86()->selected=u86()->selected==13?1:u86()->selected+1;
  else if(key==13||key==32)cycle86();else if(key==260)change86(P86_DENY);
  else if(key==514){speak81(title86(u86()->selected));speak81(label86(u86()->mode[u86()->selected]));}
  panel86();return 1;
 }
 if(u86()->legacy_intent){
  if(key==520||key==521){volatile struct Ui86 *p=u86();u32 intent=p->legacy_intent;u32 valid=p->legacy_sequence==u81()->sequence&&p->legacy_token==u83()->token&&(int32_t)(p->legacy_deadline-ticks82())>0&&permission86(tool_intent86(intent),arg_intent86(intent))!=P86_DENY;
   p->legacy_intent=0;u81()->pending=0;
   if(key==520&&valid){p->manual_runs++;if(intent==I81_WEB){copy81(u81()->input,(const char *)p->legacy_input,128);u81()->length=u81()->caret=len81((const char *)u81()->input,128);u82()->anchor=u81()->caret;}action81(intent);}else answer81("Accion del interprete no autorizada.");return 1;
  }
  if(key==27)return 0;return 1;
 }
 return 0;
}
static u32 mouse86(void){
 init86();u32 buttons=*(volatile u32 *)0x6141c,down=(buttons&1)&&!(u86()->buttons&1),x=C69->x,y=C69->y;u86()->buttons=buttons;
 if(u86()->panel){u81()->mouse_buttons=buttons;if(down){u32 px=px86(),py=py86();if(x>px+S->width-110&&y>=py&&y<py+42){close86();return 1;}if(x>=px+12&&x<S->width-44&&y>=py+76&&y<py+76+13*22){u86()->selected=(y-py-76)/22+1;cycle86();panel86();}}return 1;}
 if(home81()&&down&&x>=(S->width>=1000?330u:S->width-365)&&x<S->width-280&&y>S->height-48){u81()->mouse_buttons=buttons;open86();return 1;}return 0;
}
static void tick86(void){if(u86()->legacy_intent&&(int32_t)(ticks82()-u86()->legacy_deadline)>=0){cancel86();u81()->pending=0;answer81("Confirmacion caducada. No se ejecuto la accion.");}}
static u32 legacy86(u32 intent){
 if(!intent)return 1;u32 tool=tool_intent86(intent);const char *arg=arg_intent86(intent);u32 mode=permission86(tool,arg);
 if(mode==P86_AUTO){u86()->auto_runs++;return 1;}
 if(mode==P86_DENY){answer81("Accion del interprete revocada por el usuario. F11 muestra permisos.");return 0;}
 if(intent==I81_WEB&&!(u81()->provider&4)){answer81("Navegador sin proveedor autorizado. Requiere --browser.");return 0;}
 u86()->legacy_intent=intent;u86()->legacy_sequence=u81()->sequence;u86()->legacy_token=u83()->token;u86()->legacy_deadline=ticks82()+6000;copy81(u86()->legacy_input,(const char *)u81()->input,128);u81()->pending=1;
 u85()->out[0]=0;say85("Confirmar ");say85(name85(tool));say85(" (");say85(intent==I81_WEB?(const char *)u86()->legacy_input:arg);say85("). F9 autoriza; F10 deniega; Esc cancela.");if(!home81())desktop81(0);answer81((const char *)u85()->out);return 0;
}
