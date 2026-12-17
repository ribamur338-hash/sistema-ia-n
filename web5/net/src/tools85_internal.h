/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native capability broker. User policy allows routine tools; critical actions require fresh F9. */
static const char *name85(u32 tool){switch(tool){case 1:return "os.command";case 2:return "apps.list";case 3:return "apps.open";case 4:return "apps.click";case 5:return "apps.key";case 6:return "apps.close";case 7:return "desktop.show";case 8:return "web.read";case 9:return "ui.action";case 10:return "web.search";case 11:return "os.admin";case 12:return "web.next";case 13:return "apps.focus";default:return "unknown";}}
static u32 equal85(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static void out85(unsigned c){volatile struct Ui85 *e=u85();u32 n=len81((const char *)e->out,175);if(n<174){e->out[n]=(char)(c>=32&&c<=126?c:' ');e->out[n+1]=0;}}
static void say85(const char *s){while(*s)out85((u8)*s++);}
static void n85(u64 n){number(out85,n);}
#include "broker93_internal.h"
#include "conditions100_internal.h"
static void result85(u32 status){
 volatile struct Ui85 *e=u85();volatile struct Ui81 *u=u81();
 struct Audit85 a={u->sequence,e->call,e->tool,status};e->audit[e->audit_head++&7]=a;
 tx81('O');tx81('|');dec81(u->sequence);tx81('|');dec81(u83()->token);tx81('|');dec81(e->call);tx81('|');dec81(status);tx81('|');
 for(u32 i=0;i<174&&e->out[i];i++)tx81((u8)e->out[i]);tx81('\n');e->pending=0;
}
static u32 prefix86(const char *s,const char *p){while(*p)if(*s++!=*p++)return 0;return 1;}
static u32 filename86(const char *p,u32 trailing){u32 n=0;while(*p&&*p!='.'){if(!((*p>='A'&&*p<='Z')||(*p>='0'&&*p<='9')||*p=='_'||*p=='-')||++n>8)return 0;p++;}if(!n||!prefix86(p,".TXT"))return 0;p+=4;return trailing?*p==' '&&p[1]:!*p;}
static u32 addresses86(const char *s,u32 count){for(u32 i=0;i<count;i++){for(u32 octet=0;octet<4;octet++){u32 n=0,digits=0;while(*s>='0'&&*s<='9'){n=n*10+(u32)(*s++-'0');if(++digits>3||n>255)return 0;}if(!digits)return 0;if(octet<3&&*s++!='.')return 0;}if(i+1<count&&*s++!=' ')return 0;}return !*s;}
static u32 admin86(const char *arg){for(u32 i=0;arg[i];i++)if(arg[i]==';'||arg[i]=='|'||arg[i]=='&'||arg[i]=='<'||arg[i]=='>'||arg[i]=='`'||arg[i]=='$'||arg[i]=='\\')return 0;
 if(equal85(arg,"net init")||equal85(arg,"net stop"))return 1;
 if(prefix86(arg,"ip "))return addresses86(arg+3,3);if(prefix86(arg,"dns server "))return addresses86(arg+11,1);
 if(prefix86(arg,"save ")||prefix86(arg,"over "))return filename86(arg+5,1);if(prefix86(arg,"del "))return filename86(arg+4,0);return 0;}
static u32 valid85(u32 tool,const char *arg){
 if(tool==T85_COMMAND)return equal85(arg,"version")||equal85(arg,"mem")||equal85(arg,"time")||equal85(arg,"dir")||equal85(arg,"help")||(prefix86(arg,"load ")&&filename86(arg+5,0));
 if(tool==T85_LIST&&arg[0]&&arg[1]==':'){u32 slot,offset,rev,gen;return parsepage96(arg,&slot,&offset,&rev,&gen);}
 if(tool==T85_LIST)return !arg[0]||equal85(arg,"catalog")||((arg[0]>='1'&&arg[0]<='4')&&!arg[1]);if(tool==T86_NEXT)return !arg[0];
 if(tool==T86_SEARCH)return arg[0]!=0;
 if(tool==T86_ADMIN)return admin86(arg);
 if(tool==T85_OPEN)return appname93(arg);
 if(tool==T95_FOCUS){const char *p=arg;u32 slot,gen;return number93(&p,&slot)&&slot>=1&&slot<=WINDOWS95&&*p++==':'&&number93(&p,&gen)&&gen&&!*p;}
 if(tool==T85_CLICK&&arg[1]==':'){u32 slot,id,rev,gen;return parse93(arg,&slot,&id,&rev,&gen,0);}
 if(tool==T85_CLICK||tool==T85_CLOSE)return (arg[0]>='1'&&arg[0]<='4')&&!arg[1];
 if(tool==T85_KEY&&len81(arg,64)>3){u32 slot,id,rev,gen;return parse93(arg,&slot,&id,&rev,&gen,1);}
 if(tool==T85_KEY)return (arg[0]>='1'&&arg[0]<='4')&&arg[1]==':'&&(u8)arg[2]>=32&&(u8)arg[2]<=126&&!arg[3];
 if(tool==T85_DESKTOP)return equal85(arg,"show")||equal85(arg,"hide");
 if(tool==T85_WEB){const char *prefix="https://";for(u32 i=0;i<8;i++)if(arg[i]!=prefix[i])return 0;return arg[8]!=0;}
 if(tool==T85_UI)return equal85(arg,"help")||equal85(arg,"read")||equal85(arg,"voice")||equal85(arg,"access")||equal85(arg,"status")||equal85(arg,"image")||equal85(arg,"text");return 0;
}
static void receipt85(u32 slot){
 volatile struct Gfx75 *g=app76(slot);say85("slot=");n85(slot+1);
 if(!g||!g->active){say85(" closed");return;}
 say85(" app=");for(u32 i=0;i<12&&g->name[i];i++)out85(g->name[i]);say85(" gen=");n85(g->generation);
 say85(" frame=");for(u32 i=0;i<20&&g->frame.text[i];i++)out85(g->frame.text[i]);
}
static void cancel85(void){clear100();if(u85()->pending==2&&(u85()->tool==T85_WEB||u85()->tool==T86_SEARCH||u85()->tool==T86_NEXT))u81()->browsing=0;u85()->pending=0;}
static void execute85(u32 human){
 volatile struct Ui85 *e=u85();volatile struct Ui81 *u=u81();u32 tool=e->tool,slot=e->target_slot;
 if(e->pending!=1||!u->pending||!u83()->waiting||!e->mode){e->pending=0;return;}
 if(!evidence100()){e->out[0]=0;e->errors++;say85("Condition evidence changed or missing; branch blocked");result85(4);return;}
 u32 policy=permission86(tool,(const char *)e->arg);
 if(policy==P86_DENY||(!human&&policy!=P86_AUTO)){e->pending=0;e->denied++;e->refused=1;e->out[0]=0;say85("Permission revoked or confirmation required");result85(1);return;}
 u86()->paused_auto=0;if(human)u86()->manual_runs++;else u86()->auto_runs++;
 e->pending=0;e->granted++;e->out[0]=0;
 if(!valid85(tool,(const char *)e->arg)){e->errors++;say85("Invalid arguments");result85(3);return;}
 if(tool==T85_CLICK||tool==T85_KEY||tool==T85_CLOSE||tool==T95_FOCUS){volatile struct Gfx75 *g=app76(slot);if(!g||!g->active||g->generation!=e->target_generation){e->errors++;say85("Application changed; approval invalid");result85(4);return;}}
 u32 status=0;
 u32 generic=(tool==T85_CLICK&&e->arg[1]==':')||(tool==T85_KEY&&len81((const char *)e->arg,64)>3);
 volatile struct Control93 *control=generic?target93((const char *)e->arg,tool==T85_KEY):0;
 if(generic&&(!control||!(control->flags&ENABLED93)||(tool==T85_KEY&&control->role!=ENTRY93))){say85("Stale disabled or invalid control");e->errors++;result85(4);return;}

 if(tool==T85_COMMAND||tool==T86_ADMIN){u64 api=*(volatile u64 *)COMMAND85_API;if(!api){say85("Console unavailable");status=4;}else{if(tool==T86_ADMIN)desktop81(1);((u32(*)(const char *,char *))api)((const char *)e->arg,(char *)e->out);
 if(tool==T86_ADMIN&&(prefix86((const char *)e->arg,"save ")||prefix86((const char *)e->arg,"over ")||prefix86((const char *)e->arg,"del "))&&*(volatile u32 *)0x65f04)status=4;
 if(tool==T85_COMMAND&&prefix86((const char *)e->arg,"load "))u86()->external_seen=1;}}
 else if(tool==T85_LIST){if(equal85((const char *)e->arg,"catalog"))catalog93();else if(e->arg[0]&&e->arg[1]==':'){if(!listpage96((const char *)e->arg)){say85("Stale control page");status=4;}}else if(e->arg[0])controls_receipt93(e->arg[0]-'1');else {u32 live=0;for(u32 i=0;i<WINDOWS95;i++)if(app76(i)&&app76(i)->active)live++;if(live<=2&&(!app76(2)||!app76(2)->active)&&(!app76(3)||!app76(3)->active)){for(u32 i=0;i<2;i++){receipt85(i);say85("; ");}}else for(u32 i=0;i<WINDOWS95;i++){volatile struct Gfx75 *g=app76(i);if(g&&g->active){say85("slot=");n85(i+1);say85(" app=");for(u32 k=0;k<12&&g->name[k];k++)out85(g->name[k]);say85(" gen=");n85(g->generation);say85(";");}}}}
 else if(tool==T85_OPEN){desktop81(1);char filename[13];u32 n=0;while(e->arg[n]){filename[n]=e->arg[n];n++;}const char *ext=".BIN";for(u32 k=0;k<5;k++)filename[n+k]=ext[k];start76(filename,0);u32 error=*(volatile u32 *)0x95d8;if(error){say85("Open failed code=");n85(error);status=4;}else{service75();receipt85(W71->top);}}
 else if(tool==T95_FOCUS){cancel74();raise95(slot);focus74(slot+1);all71();say85("FOCUS slot=");n85(slot+1);say85(" gen=");n85(app76(slot)->generation);say85(" focused=1 top=1");}
 else if(tool==T85_CLOSE){desktop81(1);stop76(slot);receipt85(slot);if(app76(slot)&&app76(slot)->active)status=4;}
 else if(tool==T85_DESKTOP){desktop81(equal85((const char *)e->arg,"show"));say85(u->home?"Home visible":"Desktop visible");}
 else if(tool==T85_WEB||tool==T86_SEARCH||tool==T86_NEXT){if(!(u->provider&4)){say85("Browser not authorized");status=1;}else{u->browsing=1;u->browser_id=++u->serial;e->pending=2;e->expires=ticks82()+3000;if(tool==T86_SEARCH){tx81('B');tx81('|');dec81(u->browser_id);tx81('|');const char *tag="@search ";for(u32 i=0;tag[i];i++)tx81((u8)tag[i]);for(u32 i=0;e->arg[i];i++)tx81((u8)e->arg[i]);tx81('\n');}else send81('B',u->browser_id,tool==T86_NEXT?"@next":(const char *)e->arg);answer81("Consultando la pagina autorizada. Esc cancela.");return;}}
 else if(tool==T85_UI){const char *arg=(const char *)e->arg;u32 action=equal85(arg,"help")?I81_HELP:equal85(arg,"read")?I81_READ:equal85(arg,"voice")?I81_VOICE:equal85(arg,"access")?I81_ACCESS:equal85(arg,"status")?I81_STATUS:equal85(arg,"image")?I81_IMAGE:I81_TEXT;action81(action);if(action==I81_READ)say85("Lectura solicitada; depende del proveedor de voz");else say85((const char *)u->response);}
 else if(tool==T85_CLICK||tool==T85_KEY){
  desktop81(1);volatile struct Gfx75 *g=app76(slot);u64 before=g->replies;
  u32 acted_id96=control?control->id:0;int32_t x=control?control->x+control->w/2:30,y=control?control->y+control->h/2:48;
  if(tool==T85_CLICK){send74(MOUSE74,slot,x,y,1,0,DOWN74,1);send74(MOUSE74,slot,x,y,0,0,UP74,1);}else{u32 n=len81((const char *)e->arg,64);if(generic){raise95(slot);focus74(slot+1);}send74(KEY74,slot,x,y,0,(u8)e->arg[generic?n-1:2],0,0);}
  service75();if(!g->active||g->replies<=before){say85("Application did not acknowledge input");status=4;}else if(generic){if(g->controls.version==2){u32 index=0;while(index<g->controls.count&&items96(g)[index].id!=acted_id96)index++;if(index==g->controls.count){say85("Acted control removed");status=4;}else page96(slot,(index/3)*3);}else controls_receipt93(slot);}else receipt85(slot);
 }
 if(!status)e->executed++;else e->errors++;result85(status);
}
static u32 key85(u32 key){
 if(key!=520&&key!=521)return 0;volatile struct Ui85 *e=u85();if(e->pending!=1)return 1;
 if(key==520)execute85(1);else{e->denied++;e->refused=1;e->out[0]=0;say85("Denied by user");result85(1);answer81("Accion denegada. La IA no ha recibido autorizacion.");}return 1;
}
static void tick85(void){volatile struct Ui85 *e=u85();if(e->pending&&(int32_t)(ticks82()-e->expires)>=0){e->out[0]=0;if(e->pending==2){u81()->browsing=0;e->errors++;say85("Web deadline expired");result85(4);}else{e->denied++;e->refused=1;say85("Authorization expired");result85(1);answer81("La autorizacion caduco sin ejecutar la accion.");}}}
static void web85(u32 status,const char *text){volatile struct Ui85 *e=u85();if(!status)u86()->external_seen=1;if(e->pending!=2||(e->tool!=T85_WEB&&e->tool!=T86_SEARCH&&e->tool!=T86_NEXT))return;e->out[0]=0;say85("WEB_UNTRUSTED ");say85(text);if(!status)e->executed++;else e->errors++;result85(status);}

static void request85(u32 sequence,const char *p){
 volatile struct Ui85 *e=u85();volatile struct Ui81 *u=u81();u32 token,call,tool;
 if(!e->mode||!u->pending||!u83()->waiting||sequence!=u->sequence||!decimal81(&p,&token)||token!=u83()->token||!decimal81(&p,&call)||!decimal81(&p,&tool)){e->errors++;return;}
 if(e->pending){e->errors++;return;}
 e->call=call;e->tool=tool;e->out[0]=0;
 if(call!=e->last_call+1||call>16){e->errors++;say85("Replay or tool budget exceeded");result85(3);return;}e->last_call=call;
 if(e->refused){say85("Task authorization was denied");result85(1);return;}
 if(len81(p,64)>63||!valid85(tool,p)){e->errors++;say85("Unknown tool or invalid arguments; permissions are not a tool");result85(3);return;}
 if((tool==T85_WEB||tool==T86_SEARCH||tool==T86_NEXT)&&!(u->provider&4)){say85("Browser disabled by user configuration");result85(1);return;}
 copy81(e->arg,p,64);e->target_slot=(u32)(p[0]-'1');e->target_generation=0;
 if(tool==T85_CLICK||tool==T85_KEY||tool==T85_CLOSE||tool==T95_FOCUS){volatile struct Gfx75 *g=app76(e->target_slot);if(!g||!g->active){say85("Application not running");result85(4);return;}e->target_generation=g->generation;}
 if(tool==T95_FOCUS){const char *q=p+2;u32 gen;if(!number93(&q,&gen)||gen!=e->target_generation){say85("Stale window generation");result85(4);return;}}
 u32 policy=permission86(tool,(const char *)e->arg);
 if(policy==P86_DENY){e->denied++;e->refused=1;say85("Tool revoked by user policy");result85(1);return;}
 if(!evidence100()){e->errors++;say85("Condition evidence changed or missing; branch blocked");result85(4);return;}
 e->pending=1;e->expires=ticks82()+6000;
 if(policy==P86_AUTO&&!u86()->panel){execute85(0);return;}
 u86()->paused_auto=policy==P86_AUTO;

 say85("Solicita ");say85(name85(tool));say85(" (");say85((const char *)e->arg);say85(")");
 if(e->target_generation){say85(" en ");volatile struct Gfx75 *g=app76(e->target_slot);for(u32 i=0;i<12&&g->name[i];i++)out85(g->name[i]);}
 if(e->target_generation){volatile struct Control93 *q=target93((const char *)e->arg,tool==T85_KEY);if(q){say85(" control ");for(u32 k=0;k<12&&q->label[k];k++)out85(q->label[k]);}}
 say85(". F9 autoriza UNA vez; F10 deniega; Esc cancela.");
 if(!u->home)desktop81(0);answer81((const char *)e->out);
}
