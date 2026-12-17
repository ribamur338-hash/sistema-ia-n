/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/browser.h"
#include "../include/ipc75.h"
#include "browser_core.h"
struct Tab {char url[192],title[24],body[2048],history[4][192];uint32_t length,count,position,scroll,loading,home,token;};
struct Cookie {char origin[128],path[96],pair[96];uint64_t expires;uint32_t secure;};
struct BrowserArena {struct BrowserDocument doc;struct BrowserView view;struct BrowserResponse response;struct BrowserRequest request;struct Event75 event;};
struct BrowserData {uint32_t magic,cpl,active,tabs,bar,editing,selected,mode,target,serial,favorite_count,blocked,width,height,updates;uint64_t arena;char input[192],status[128],favorite[8][192],shortcut[5][192];struct Tab tab[4];struct Cookie cookie[6];int64_t checks[4];uint32_t redirects,dead;};
_Static_assert(sizeof(struct BrowserData)<=32768,"eight private data pages");
_Static_assert(sizeof(struct BrowserArena)<=32768,"eight private heap pages");
#define D ((struct BrowserData *)0x80020000ull)
#define A ((struct BrowserArena *)D->arena)
static int64_t ipc(uint64_t n,uint64_t p,uint64_t size){int64_t r;register uint64_t flags __asm__("r8")=0;__asm__ volatile("int $0x81":"=a"(r):"a"(n),"D"(p),"S"(size),"r"(flags):"memory","cc");return r;}
static void status(const char *s){bstr(D->status,s,128);}
static void origin(const char *url,char *out,char *path){uint32_t i=bprefix(url,"https://")?8:7,k=0;while(url[i]&&url[i]!='/'&&url[i]!='?'&&url[i]!='#'&&k<127)out[k++]=(char)blower((uint8_t)url[i++]);out[k]=0;bstr(path,url[i]=='/'?url+i:"/",96);}
static void cookies_send(const char *url,char *out){char host[128],path[96];origin(url,host,path);out[0]=0;for(uint32_t i=0;i<6;i++){struct Cookie *c=&D->cookie[i];if(!c->pair[0]||!beq(c->origin,host)||(c->secure&&!bprefix(url,"https://"))||(c->expires&&A->response.time_ms>=c->expires))continue;uint32_t n=blen(c->path,96);uint32_t matching=1;for(uint32_t k=0;k<n;k++)if(path[k]!=c->path[k]){matching=0;break;}if(!matching||(n&&c->path[n-1]!='/'&&path[n]&&path[n]!='/'))continue;uint32_t len=blen(out,128),add=blen(c->pair,96);if(len+add+(len?2:0)>=128)continue;if(len)bappend(out,"; ",128);bappend(out,c->pair,128);}}
static void cookies_receive(const char *url){
 char host[128],default_path[96];origin(url,host,default_path);uint32_t cut=blen(default_path,96);while(cut>1&&default_path[cut-1]!='/')cut--;default_path[cut]=0;
 for(uint32_t pos=0;pos<A->response.header_bytes;){char line[256];uint32_t n=0;while(pos<A->response.header_bytes&&A->response.headers[pos]!='\n'){char c=A->response.headers[pos++];if(c!='\r'&&n<255)line[n++]=c;}if(pos<A->response.header_bytes)pos++;line[n]=0;if(!bprefix(line,"Set-Cookie:"))continue;
  uint32_t i=11;while(line[i]==' ')i++;char pair[96],path[96];n=0;uint32_t equal=0,valid=1;while(line[i]&&line[i]!=';'){uint8_t c=(uint8_t)line[i++];if(c=='=')equal=1;if(c<=32||c>=127||c==','||c=='"'||c=='\\'||n>=95){valid=0;continue;}pair[n++]=(char)c;}pair[n]=0;if(!valid||!equal||pair[0]=='=')continue;bstr(path,default_path,96);uint32_t secure=0,remove=0;uint64_t expires=0;
  while(line[i]){if(line[i]==';')i++;while(line[i]==' ')i++;char attr[128];n=0;while(line[i]&&line[i]!=';'){if(n<127)attr[n++]=line[i];i++;}attr[n]=0;
   if(bprefix(attr,"Domain=")||bprefix(attr,"Expires=")){valid=0;break;}
   if(bprefix(attr,"Path=")){if(attr[5]!='/'){valid=0;break;}bstr(path,attr+5,96);}
   if(beq(attr,"Secure"))secure=1;
   if(bprefix(attr,"Max-Age=")){uint32_t k=8,value=0;if(attr[k]=='-'){remove=1;continue;}if(!attr[k]){valid=0;break;}for(;attr[k];k++){if(attr[k]<'0'||attr[k]>'9'||value>86400){valid=0;break;}value=value*10+attr[k]-'0';}if(!value)remove=1;else expires=A->response.time_ms+(uint64_t)value*1000;}
  }
  if(!valid||(secure&&!bprefix(url,"https://")))continue;uint32_t chosen=6;for(uint32_t j=0;j<6;j++){struct Cookie *c=&D->cookie[j];uint32_t k=0;while(pair[k]&&pair[k]!='='&&c->pair[k]==pair[k])k++;if(beq(c->origin,host)&&beq(c->path,path)&&pair[k]=='='&&c->pair[k]=='='){chosen=j;break;}if(chosen==6&&!c->pair[0])chosen=j;}if(chosen==6)chosen=0;struct Cookie *c=&D->cookie[chosen];bzero(c,sizeof(*c));if(remove)continue;bstr(c->origin,host,128);bstr(c->path,path,96);bstr(c->pair,pair,96);c->secure=secure;c->expires=expires;
 }
}
static void parse_active(void){struct Tab *t=&D->tab[D->active];bparse(&A->doc,t->body,t->length,t->url);if(A->doc.title[0])bstr(t->title,A->doc.title,24);D->selected=0;D->mode=0;}
static int request(const char *url,uint32_t operation){bzero(&A->request,sizeof(A->request));A->request.version=1;A->request.operation=operation;A->request.token=++D->serial;if(url)bstr(A->request.url,url,192);if(!operation)cookies_send(url,A->request.cookie);int64_t r=ipc(22,(uint64_t)&A->request,sizeof(A->request));if(r<0){if(r==-13){D->blocked++;status("URL bloqueada.");}else status("Transporte ocupado.");return 0;}return 1;}
static void navigate(const char *url,uint32_t history){char copy[192];bstr(copy,url,192);if(!request(copy,0))return;struct Tab *t=&D->tab[D->active];t->token=D->serial;t->loading=1;t->home=0;t->scroll=0;t->length=0;bzero(&A->doc,sizeof(A->doc));bstr(t->url,copy,192);bstr(t->title,"Cargando...",24);bstr(D->input,copy,192);D->editing=0;D->mode=0;D->bar=1;D->selected=0;status("Cargando...");
 if(history){D->redirects=0;if(t->count&&t->position+1<t->count)t->count=t->position+1;if(t->count==4){for(uint32_t i=0;i<3;i++)bcopy(t->history[i],t->history[i+1],192);t->count=3;}bstr(t->history[t->count++],copy,192);t->position=t->count-1;}}
static void stop(void){if(request(0,1)){D->tab[D->active].loading=0;status("Solicitud detenida.");}}
static void home(void){stop();D->tab[D->active].home=1;D->editing=0;D->mode=0;D->input[0]=0;status("Inicio");}
static void tab_new(void){if(D->tabs==4){status("Limite inicial: cuatro pestanas.");return;}stop();D->active=D->tabs++;struct Tab *t=&D->tab[D->active];bzero(t,sizeof(*t));t->home=1;bstr(t->title,"Nueva pestana",24);D->input[0]=0;D->editing=0;D->mode=0;status("Nueva pestana; favoritos y accesos duran esta sesion.");}
static void tab_switch(uint32_t index){if(index>=D->tabs)return;stop();D->active=index;D->editing=0;bstr(D->input,D->tab[index].url,192);parse_active();status("Pestana seleccionada. Recargar vuelve a consultar la red.");}
static void tab_close(void){if(D->tabs==1){home();return;}stop();for(uint32_t i=D->active;i+1<D->tabs;i++)bcopy(&D->tab[i],&D->tab[i+1],sizeof(struct Tab));D->tabs--;if(D->active>=D->tabs)D->active=D->tabs-1;bstr(D->input,D->tab[D->active].url,192);parse_active();}
static void history(int forward){struct Tab *t=&D->tab[D->active];if(!t->count||(forward?t->position+1>=t->count:t->position==0))return;t->position=forward?t->position+1:t->position-1;navigate(t->history[t->position],0);}
static void favorites(void){bzero(&A->doc,sizeof(A->doc));for(uint32_t i=0;i<D->favorite_count;i++){bstr(A->doc.line[i],D->favorite[i],96);bstr(A->doc.href[i],D->favorite[i],192);A->doc.row_link[i]=i+1;A->doc.style[i]=1;}A->doc.links=D->favorite_count;A->doc.row=D->favorite_count?D->favorite_count-1:0;D->mode=1;D->selected=0;D->tab[D->active].scroll=0;status("Favoritos de la sesion.");}
static void favorite_add(void){struct Tab *t=&D->tab[D->active];if(t->home||!t->url[0])return;for(uint32_t i=0;i<D->favorite_count;i++)if(beq(t->url,D->favorite[i])){status("Este favorito ya existe.");return;}if(D->favorite_count==8){status("Limite inicial: ocho favoritos de sesion.");return;}bstr(D->favorite[D->favorite_count++],t->url,192);status("Favorito guardado en RAM para esta sesion.");}
static int response_header(const char *name,char *out){
 uint32_t need=blen(name,64);for(uint32_t i=0;i<A->response.header_bytes;){uint32_t start=i;while(i<A->response.header_bytes&&A->response.headers[i]!='\n')i++;uint32_t end=i;if(i<A->response.header_bytes)i++;if(end-start<=need||A->response.headers[start+need]!=':')continue;uint32_t k=0;while(k<need&&blower((uint8_t)A->response.headers[start+k])==blower((uint8_t)name[k]))k++;if(k!=need)continue;start+=need+1;while(start<end&&A->response.headers[start]==' ')start++;while(end>start&&(A->response.headers[end-1]=='\r'||A->response.headers[end-1]==' '))end--;if(end-start>=192)return 0;bcopy(out,A->response.headers+start,end-start);out[end-start]=0;return 1;}return 0;
}
static void poll(void){if(ipc(23,(uint64_t)&A->response,sizeof(A->response))!=sizeof(A->response))return;D->width=A->response.width;D->height=A->response.height;struct Tab *t=&D->tab[D->active];if(!t->loading||A->response.token!=t->token)return;
 if(A->response.state==7){if(A->response.status==301||A->response.status==302||A->response.status==303||A->response.status==307||A->response.status==308){char location[192],resolved[192];if(++D->redirects>4||!response_header("Location",location)||!burl(t->url,location,resolved)||(bprefix(t->url,"https://")&&!bprefix(resolved,"https://"))){t->loading=0;status("Redireccion rechazada: bucle, URL invalida o rebaja de HTTPS a HTTP.");return;}uint32_t old=t->token;navigate(resolved,0);if(old==t->token)t->loading=0;else if(t->count)bstr(t->history[t->position],resolved,192);return;}D->redirects=0;t->loading=0;t->length=A->response.body_bytes;if(t->length>2048)t->length=0;bcopy(t->body,A->response.body,t->length);cookies_receive(t->url);parse_active();status(A->response.flags&256?"HTTPS verificado | HTML de texto; scripts, imagenes y rastreadores no se descargan.":"HTTP sin cifrar | HTML de texto; scripts, imagenes y rastreadores no se descargan.");if(!A->doc.title[0])bstr(t->title,"Documento",24);}
 else if(A->response.state>=8){t->loading=0;bstr(t->title,"Error de red",24);const char *s=A->response.error==3?"Red sin configurar o sin controlador compatible. No se ha cargado la pagina.":A->response.error==11?"Pagina rechazada: limite actual de 2 KiB de contenido sin comprimir.":A->response.error==17?"HTTPS rechazado: conexion, certificado, fecha o entropia no validos.":A->response.error==15?"Solicitud detenida.":"Error HTTP/HTTPS.";status(s);}
}
static void edit(uint32_t shortcut){D->bar=1;D->editing=1;D->input[0]=0;D->mode=shortcut?2:0;D->target=shortcut?shortcut-1:0;status(shortcut?"Escribe una URL y pulsa Enter para guardar este acceso de sesion.":"Escribe una direccion o busqueda y pulsa Enter.");}
/* Spanish dead keys: acute (0xEF) and diaeresis (0xF9) combine with the next letter. */
static uint32_t baccent(uint32_t k,uint32_t dead){if(dead==0xF9)return k=='u'?0x81:k=='U'?0x9A:k;return k=='a'?0xA0:k=='e'?0x82:k=='i'?0xA1:k=='o'?0xA2:k=='u'?0xA3:k=='E'?0x90:k;}
static void key(uint32_t k){struct Tab *t=&D->tab[D->active];if(k==0)return;if(D->mode==3&&k>='1'&&k<='5'){edit(k-'0');return;}if(k==518||k==516){if(t->url[0])navigate(t->url,0);return;}if(k==517){edit(0);return;}if(k==27){D->editing=0;D->bar=0;D->mode=0;parse_active();return;}
 if(D->editing){uint32_t n=blen(D->input,192);if(k==8){if(n)D->input[n-1]=0;}else if(k==13){char u[192];if(baddress(D->input,u)){if(D->mode==2){bstr(D->shortcut[D->target],u,192);D->editing=0;D->mode=0;status("Acceso guardado en RAM para esta sesion.");}else navigate(u,1);}else status("Direccion no valida o demasiado larga (maximo 191 bytes).");}else if(k>=32&&k<256&&n<191){if(k==0xEF||k==0xF9){D->dead=k;return;}if(D->dead){k=baccent(k,D->dead);D->dead=0;}D->input[n]=(char)k;D->input[n+1]=0;}return;}
 if(k==9){D->selected=A->doc.links?(D->selected%A->doc.links)+1:0;return;}if(k==13&&D->selected&&D->selected<=A->doc.links){navigate(A->doc.href[D->selected-1],1);return;}
 if(k==256){history(0);return;}if(k==257){history(1);return;}if(k==261){if(t->scroll)t->scroll--;return;}if(k==262){if(t->scroll<A->doc.row)t->scroll++;return;}if(k==258){t->scroll=0;return;}if(k==259){t->scroll=A->doc.row;return;}if(k>=32&&k<256){edit(0);key(k);}
}
static void mouse(const struct Message74 *m){uint32_t x=(uint32_t)m->x,y=(uint32_t)m->y;if(y<14)D->bar=1;else if(y>150&&!D->editing)D->bar=0;if(m->phase!=DOWN74)return;
 if(D->bar&&y<36){if(x>D->width-100){if(x>D->width-48)tab_close();else tab_new();return;}uint32_t width=(D->width-200)/4;if(x>=20)tab_switch((x-20)/width);return;}
 if(D->bar&&y>=44&&y<86){if(x<224){if(x<56)history(0);else if(x<112)history(1);else if(x<168){if(D->tab[D->active].url[0])navigate(D->tab[D->active].url,0);}else stop();}else if(x<D->width-240)edit(0);else if(x<D->width-100)favorites();else status("Voz: aun no conectada.");return;}
 if(D->bar&&y>=96&&y<130){if(x<90)home();else if(x<250)favorite_add();else if(x<400){D->mode=3;status("Editar acceso: pulsa 1, 2, 3, 4 o 5 y escribe la nueva direccion.");}else status("Cookies solo en RAM.");return;}
 struct Tab *t=&D->tab[D->active];if(t->home&&D->mode!=1){uint32_t left=D->width*344/1000,top=D->height*310/1000;
 if(x>=left&&x<left+D->width*442/1000&&y>=top&&y<top+D->height*80/1000){if(x>=left+D->width*400/1000)status("Voz: aun no conectada.");else edit(0);return;}
 left=D->width*447/1000;top=D->height*433/1000;if(x>=left&&y>=top&&y<top+D->height*118/1000){uint32_t step=D->width*73/1000,i=(x-left)/step;if(i<5&&(x-left)%step<D->width*59/1000){if(!i&&!D->shortcut[0][0])favorites();else if(D->shortcut[i][0])navigate(D->shortcut[i],1);else edit(i+1);}}return;}

 uint32_t top=D->bar?150:42;if(y>=top){uint32_t row=(y-top)/27+t->scroll;if(row<DOC_ROWS&&A->doc.row_link[row])navigate(A->doc.href[A->doc.row_link[row]-1],1);}
}
static void publish(uint32_t sequence){struct BrowserView *v=&A->view;bzero(v,sizeof(*v));struct Tab *t=&D->tab[D->active];v->version=1;v->sequence=sequence;v->flags=((t->home&&D->mode!=1)?B_HOME:0)|(D->bar?B_BAR:0)|(D->editing?B_EDIT:0)|(t->loading?B_BUSY:0);v->active=D->active;v->tabs=D->tabs;v->links=A->doc.links;v->selected=D->selected;v->blocked=D->blocked+A->doc.blocked;bstr(v->url,D->editing?D->input:t->url,192);bstr(v->status,D->status,128);for(uint32_t i=0;i<4;i++)bstr(v->title[i],D->tab[i].title,24);
 for(uint32_t i=0;i<28;i++){uint32_t row=i+t->scroll;if(row<DOC_ROWS){bstr(v->line[i],A->doc.line[row],96);v->row_link[i]=A->doc.row_link[row];v->style[i]=A->doc.row_link[row]&&A->doc.row_link[row]==D->selected?2:A->doc.style[row];}}
 ipc(24,(uint64_t)v,sizeof(*v));D->updates++;
}
__attribute__((section(".text.entry"),noreturn)) void client75_run(void){
 bzero(D,sizeof(*D));D->magic=0x31574542;uint16_t cs;__asm__ volatile("mov %%cs,%0":"=r"(cs));D->cpl=cs&3;int64_t heap=ipc(9,8,0);if(heap<0){__asm__ volatile("int $0x80");for(;;){};}D->arena=(uint64_t)heap;bzero(A,sizeof(*A));D->tabs=1;D->tab[0].home=1;bstr(D->tab[0].title,"Nueva pestana",24);bstr(D->shortcut[1],"https://www.youtube.com/",192);bstr(D->shortcut[3],"https://administracion.gob.es/",192);status("Inicio | Motor propio de HTML de texto | Acerca el puntero arriba para mostrar controles.");
 for(;;){if(ipc(6,(uint64_t)&A->event,40)!=40){ipc(8,0,0);continue;}struct Message74 *m=&A->event.message;if(m->type==CLOSE74){request(0,1);uint64_t arena=D->arena;bzero((void *)arena,32768);bzero(D,sizeof(*D));__asm__ volatile("int $0x80");for(;;){};}
  if(m->type==CREATE74){D->checks[0]=ipc(22,0x9e00,sizeof(struct BrowserRequest));D->checks[1]=ipc(23,0x50000000,sizeof(struct BrowserResponse));D->checks[2]=ipc(24,0x80000000,sizeof(struct BrowserView));}
  poll();if(m->type==KEY74)key(m->key);if(m->type==MOUSE74)mouse(m);publish(A->event.sequence);ipc(8,0,0);
 }
}

