/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AYUDA.MOD: the help window. Console word "ayuda"; F7 on Inicio reaches it through
 * monitor/lama_link.h, which types "ayuda inicio". It takes the screen and gives it back as it was.
 * It shows text and nothing else. The kernel list below is its own "help" output; when a command
 * is added to a module, add it here too. */
#pragma clang diagnostic ignored "-Wunused-function"
#include "../disco/core.h"
#include "../frame/include/frame68.h"
#define V ((volatile struct Frame68Info *)SYSAI_FRAME68_ADDRESS)
#define CTX ((struct Ctx *)(BIG_KVA+0xf0000ull))
#define SAVED ((u8 *)(BIG_KVA+BIG_SINK))
#define CLOCK (*(volatile u64 *)0x8f020)
#define FONT ((const volatile u8 *)0xb000)
#define MOUSE_X (*(volatile u64 *)0x61448)
#define MOUSE_Y (*(volatile u64 *)0x61450)
#define MOUSE_B (*(volatile u32 *)0x6141c)
#define PW 12u
#define PH 18u
struct Ctx {u32 s,top,px,py,under_on,dirty,buttons;u64 mx,my;u32 under[PW*PH];};
_Static_assert(sizeof(struct Ctx)<0x2000,"context leaves room for the stack");
/* cmd empty: a heading. Text in the screen font: 0xa0 a, 0x82 e, 0xa1 i, 0xa2 o, 0xa3 u, 0xa4 n~. */
struct Line {char cmd[28],what[72];};
static const struct Line HELP[]={
 {"","Inicio"},
 {"Escribir y Enter","Le cuentas tu objetivo al asistente de Inicio"},
 {"Tab","Recorre las opciones de la pantalla"},
 {"F1 / F4","Vuelve a Inicio / abre el escritorio de lamas"},
 {"F2 / F3","Voz / leer la pantalla"},
 {"F7","Abre esta ayuda"},
 {"Esc","Cancela"},
 {"",""},
 {"","Comandos consola"},
 {"","Ayuda y sistema"},
 {"help","Lista de todos los comandos en la consola"},
 {"ayuda","Abre esta ventana"},
 {"version","Versi\xa2n del sistema"},
 {"clear","Limpia la pantalla"},
 {"time","Fecha y hora UTC del reloj del equipo"},
 {"hw","CPU, RAM f\xa1" "sica y porcentajes"},
 {"mem","Memoria f\xa1" "sica libre y reservada"},
 {"pci","Dispositivos PCI detectados"},
 {"usb","Controladores USB y sus recursos"},
 {"dma","Asignador de memoria f\xa1" "sica para DMA (solo software)"},
 {"dcbaa","Crea, consulta o libera la tabla DCBAA de USB"},
 {"rng init | get N | stop","Generador de aleatorios; rng solo muestra su estado"},
 {"salir reiniciar","Reinicia el equipo"},
 {"salir apagar","Apaga el equipo"},
 {"","Inteligencia artificial"},
 {"ia","Muestra el modelo cargado, la memoria y los n\xa3" "cleos"},
 {"ia cargar NOMBRE","Carga un modelo .gguf del disco de datos"},
 {"ia TEXTO","Le hace una pregunta a la IA; una tecla la detiene"},
 {"ia nuevo","Empieza una conversaci\xa2n nueva"},
 {"ia ventana","Abre la ventana del Asistente, como IA > Asistente"},
 {"ia investigacion","Investiga los temas que t\xa3 le propones (IA > Investigaci\xa2n)"},
 {"ia autonomo","Investiga su cola de temas hasta que pulses Esc (IA > Automatizaci\xa2n)"},
 {"ia propon TEMA","Pone un tema el primero de su cola"},
 {"ia hardware","Muestra el hardware que la IA ha detectado en este equipo"},
 {"ia investiga TEMA","Busca un tema en Internet y lo guarda en IA/Investigado"},
 {"ia saber","Lista lo que ha aprendido (carpeta IA/Investigado)"},
 {"ia notas PREGUNTA","Muestra las notas que leer\xa1" "a para esa pregunta"},
 {"ia web URL","Descarga una direcci\xa2n y muestra lo que contesta"},
 {"ia reposo","Por qu\x82 no ha investigado sola (10 min sin uso)"},
 {"","La IA en Inicio y en su ventana"},
 {"abre el navegador","Se lo pides a la IA y lo abre al momento"},
 {"abre el explorador","Abre Archivos; igual calculadora, editor, damas..."},
 {"Marcar con el puntero","Pulsa, arrastra y suelta: se copia a Portapapeles.txt"},
 {"Portapapeles.txt","Lo copiado; se abre con el editor o con Archivos"},
 {"IA_conversacion.txt","La conversaci\xa2n de la ventana, tras cada respuesta"},
 {"IA/Registro","Preguntas con sus tiempos y p\xa0ginas que ha consultado"},
 {"","Utilidades"},
 {"calc","Abre la calculadora; Esc la cierra"},
 {"editor [NOMBRE]","Editor de texto; Ctrl+S guarda, Ctrl+O abre, Esc sale"},
 {"damas","Juego de damas contra el ordenador; Esc lo cierra"},
 {"ajedrez","Ajedrez contra el ordenador; Esc lo cierra"},
 {"","Archivos del disco de datos"},
 {"archivos","Abre el explorador de archivos"},
 {"disco","Tama\xa4o del disco, archivos y espacio libre"},
 {"disco ls","Lista los archivos con su tama\xa4o"},
 {"disco leer N","Muestra hasta 4 KB de un archivo"},
 {"disco escribir N TEXTO","Guarda un texto en el archivo N"},
 {"disco borrar N","Borra el archivo N"},
 {"disco prueba","Comprueba la escritura y la protecci\xa2n del sistema"},
 {"disco aplicar","Comprueba los m\xa2" "dulos en espera y su firma"},
 {"disco aplicar SI","Instala los m\xa2" "dulos en espera"},
 {"disco restaurar","Muestra la copia de los m\xa2" "dulos de antes"},
 {"disco restaurar SI","Vuelve a los m\xa2" "dulos de antes del \xa3" "ltimo cambio"},
 {"disco formatear SI","BORRA todos los archivos del disco de datos"},
 {"","Disco y archivos de pruebas (FAT16)"},
 {"disk","Unidad ATA primaria y su capacidad"},
 {"disk list","Inventario de discos, solo lectura"},
 {"dir","Archivos de la ra\xa1" "z"},
 {"type N","Muestra un archivo 8.3"},
 {"save N T","Crea un archivo de pruebas con el texto T"},
 {"over N T","Sobrescribe un archivo de pruebas"},
 {"load N","Lee un archivo de pruebas"},
 {"del N","Borra un archivo de pruebas"},
 {"","Red e Internet"},
 {"net init | poll | tx | stop","Tarjeta de red: PCI y controlador e1000"},
 {"ip IP MASCARA GATEWAY","Configura la direcci\xa2n de red; ip off la quita"},
 {"ping IP","Env\xa1" "a un ping; ping solo consulta el resultado"},
 {"dns DOMINIO","Resuelve un nombre; dns server IP cambia el servidor"},
 {"tcp connect IP PUERTO","Abre una conexi\xa2n TCP"},
 {"tcp send T | recv | close","Env\xa1" "a, recibe o cierra esa conexi\xa2n"},
 {"tls IP PUERTO NOMBRE","Abre una conexi\xa2n TLS autenticada"},
 {"http URL","Pide una p\xa0gina; http solo muestra la respuesta"},
 {"http save N.BIN URL","Descarga por bloques desde https"},
 {"http file","Archivo publicado del volumen de descargas"},
 {"http module | unload","Carga o descarga el m\xa2" "dulo HTTPS"},
 {"red bajar URL NOMBRE [SHA]","Descarga r\xa0pida al disco de datos, solo http"},
 {"red medir URL","Mide la velocidad de descarga sin guardar"},
 {"red estado","Estado interno de HTTPS, TLS y memoria"},
 {"servicio [IP [PUERTO]]","Modo mantenimiento: llama al Lenovo; una tecla lo apaga"},
 {"tarjeta | tarjeta reiniciar","Estado de la tarjeta de red / la reinicia"},
 {"web | web prueba SITIO","Conexiones propias del navegador / prueba un sitio"},
 {"roots load | add N | del N","Certificados ra\xa1" "z; capacity N fija el m\xa0ximo"},
 {"roots inspect | authorize","Revisa y autoriza un paquete de certificados"},
 {"roots import | cancel","Importa ese paquete o cancela la operaci\xa2n"},
 {"","Pantalla, rat\xa2n y programas"},
 {"video","Estado de la pantalla; video test dibuja rect\xa0ngulos"},
 {"cursor on | off","Enciende o apaga el puntero; cursor solo da su estado"},
 {"mouse","Estado del rat\xa2n PS/2; consume eventos pendientes"},
 {"window open | close","Abre hasta 2 ventanas de prueba o cierra la elegida"},
 {"client start | stop","Cliente de prueba en modo usuario"},
 {"run N.BIN","Ejecuta un programa de usuario"},
 {"app FILE.BIN","Abre una aplicaci\xa2n aislada del disco"},
 {"app | app stop 1/2","Lista las aplicaciones o detiene la 1 o la 2"},
};
#define LINES (sizeof(HELP)/sizeof(HELP[0]))
#define C_WIN 0xffffffu
#define C_BAR 0xe6e6e6u
#define C_LINE 0xd0d0d0u
#define C_TEXT 0x1a1a1au
#define C_SOFT 0x5f5f5fu
#define C_HEAD 0x0b5a8fu
#define C_CLOSE 0xc42b1cu
static u32 pk(u32 c){return (((c>>16)&255)*((1u<<V->rs)-1)/255)<<V->rp|(((c>>8)&255)*((1u<<V->gs)-1)/255)<<V->gp|((c&255)*((1u<<V->bs)-1)/255)<<V->bp;}
static void spx(u32 x,u32 y,u32 c){if(x>=V->width||y>=V->height)return;volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));for(u32 i=0;i<V->bpp/8;i++)p[i]=(u8)(c>>(i*8));}
static u32 gpx(u32 x,u32 y){if(x>=V->width||y>=V->height)return 0;const volatile u8 *p=(void *)(V->virt+(u64)y*V->pitch+(u64)x*(V->bpp/8));u32 c=0;for(u32 i=0;i<V->bpp/8;i++)c|=(u32)p[i]<<(i*8);return c;}
static void rect(u32 x,u32 y,u32 w,u32 h,u32 rgb){
 if(x>=V->width||y>=V->height)return;if(w>V->width-x)w=V->width-x;if(h>V->height-y)h=V->height-y;u32 c=pk(rgb);
 for(u32 j=0;j<h;j++){if(V->bpp==32){u32 *d=(void *)(V->virt+(u64)(y+j)*V->pitch+(u64)x*4);u64 n=w;__asm__ volatile("rep stosl":"+D"(d),"+c"(n):"a"(c):"memory");}else for(u32 i=0;i<w;i++)spx(x+i,y+j,c);}
}
static void glyph8(u32 x,u32 y,u8 ch,u32 c){u32 s=CTX->s;for(u32 r=0;r<16;r++){u8 bits=FONT[(u32)ch*16+r];for(u32 k=0;k<8;k++)if(bits&(128>>k))for(u32 a=0;a<s;a++)for(u32 b=0;b<s;b++)spx(x+k*s+b,y+r*s+a,c);}}
static u32 slen(const char *t){u32 n=0;while(t[n])n++;return n;}
static void str(u32 x,u32 y,const char *t,u32 rgb,u32 max){u32 c=pk(rgb),n=slen(t),s=CTX->s;for(u32 i=0;i<n&&i<max;i++){u8 ch=(u8)t[i];if(n>max&&i+2>=max)ch='.';glyph8(x+i*8*s,y,ch,c);}}
static u32 shape(u32 x,u32 y){if(y<12)return x>y?0:(x==0||x==y||y==11)?1:2;if(y<PH&&x>=3&&x<=6)return (x==3||x==6||y==PH-1)?1:2;return 0;}
static void pointer_hide(void){struct Ctx *x=CTX;if(!x->under_on)return;for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++)if(shape(i,j))spx(x->px+i,x->py+j,x->under[j*PW+i]);x->under_on=0;}
static void pointer_show(void){struct Ctx *x=CTX;if(x->under_on)return;u32 black=pk(0),white=pk(0xffffff);for(u32 j=0;j<PH;j++)for(u32 i=0;i<PW;i++){u32 k=shape(i,j);if(k){x->under[j*PW+i]=gpx(x->px+i,x->py+j);spx(x->px+i,x->py+j,k==1?black:white);}}x->under_on=1;}
#define S_ (CTX->s)
#define TH (30*S_)
#define RH (20*S_)
#define SH (24*S_)
#define BAR_W (12*S_)
static u32 visible(void){return (V->height-TH-SH-8*S_)/RH;}
static u32 last_top(void){u32 v=visible();return LINES>v?(u32)LINES-v:0;}
static void paint(void){
 struct Ctx *x=CTX;u32 s=S_,W=V->width,H=V->height,vis=visible(),bar=LINES>vis?BAR_W:0;
 rect(0,0,W,TH,C_BAR);str(14*s,(TH-16*s)/2,"Ayuda de SYSTEM AI",C_TEXT,40);rect(W-44*s,0,44*s,TH,C_CLOSE);glyph8(W-26*s,(TH-16*s)/2,'X',pk(0xffffff));
 rect(0,TH,W,H-TH-SH,C_WIN);
 u32 cols=(W-bar-28*s)/(8*s),left=cols>=56?30:cols/2,lx=14*s,rx=lx+left*8*s,rmax=cols>left?cols-left:1;
 for(u32 r=0;r<vis&&x->top+r<LINES;r++){
  const struct Line *l=&HELP[x->top+r];u32 y=TH+4*s+r*RH,ty=y+(RH-16*s)/2;
  if(!l->cmd[0]){if(l->what[0]){rect(lx-4*s,y+RH-2*s,W-bar-20*s,s,C_LINE);str(lx,ty,l->what,C_HEAD,cols);}continue;}
  str(lx,ty,l->cmd,C_TEXT,left-1);str(rx,ty,l->what,C_SOFT,rmax);
 }
 if(bar){u32 h=H-TH-SH,thumb=h*vis/(u32)LINES,y=TH+(u32)((u64)h*x->top/LINES);rect(W-bar,TH,bar,h,C_BAR);rect(W-bar+2*s,y,bar-4*s,thumb,C_LINE);}
 u32 sy=H-SH;rect(0,sy,W,SH,C_BAR);str(14*s,sy+(SH-16*s)/2,"Flechas o clic en la barra para moverte. Esc o X cierra.",C_SOFT,(W-28*s)/(8*s));
}
static void repaint(void){struct Ctx *x=CTX;if(!x->dirty)return;pointer_hide();paint();pointer_show();__asm__ volatile("sfence":::"memory");x->dirty=0;}
static void scroll_to(u32 t){struct Ctx *x=CTX;u32 m=last_top();if(t>m)t=m;if(t!=x->top){x->top=t;x->dirty=1;}}
static int keys(void){
 struct Ctx *x=CTX;volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;
 while(*tail!=*head){u8 k=ring[*tail];*tail=(*tail+1)&63;u32 v=visible();
  switch(k){case 0x01:return 1;case 0x48:if(x->top)scroll_to(x->top-1);break;case 0x50:scroll_to(x->top+1);break;
   case 0x49:scroll_to(x->top>v?x->top-v:0);break;case 0x51:scroll_to(x->top+v);break;case 0x47:scroll_to(0);break;case 0x4f:scroll_to(last_top());break;default:break;}
 }
 return 0;
}
static int mouse(void){
 struct Ctx *x=CTX;u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=(int64_t)(mx-x->mx),dy=(int64_t)(my-x->my);x->mx=mx;x->my=my;
 if(dx||dy){int64_t nx=(int64_t)x->px+dx,ny=(int64_t)x->py-dy;if(nx<0)nx=0;if(ny<0)ny=0;if(nx>=V->width)nx=V->width-1;if(ny>=V->height)ny=V->height-1;pointer_hide();x->px=(u32)nx;x->py=(u32)ny;pointer_show();}
 u32 b=MOUSE_B,pressed=b&~x->buttons&1;x->buttons=b;if(!pressed)return 0;
 u32 s=S_,W=V->width,H=V->height,v=visible();
 if(x->py<TH)return x->px>=W-44*s;
 if(x->px>=W-BAR_W&&x->py<H-SH){u32 h=H-TH-SH,thumb=TH+(u32)((u64)h*x->top/LINES);scroll_to(x->py<thumb?(x->top>v?x->top-v:0):x->top+v);}
 return 0;
}
static void loop(void){
 u64 serviced=0;
 for(;;){
  u64 now=CLOCK;if(now!=serviced){serviced=now;((void(*)(u32,u64))FRAME_ENTRY)(13,0);}
  if(keys()||mouse())return;
  repaint();__asm__ volatile("hlt");
 }
}
static void screen_copy(int restore){
 u32 pitch=V->pitch,h=V->height;
 for(u32 j=0;j<h;j++){u8 *fb=(void *)(V->virt+(u64)j*pitch),*m=SAVED+(u64)j*pitch;u64 n=pitch;if(restore){__asm__ volatile("rep movsb":"+D"(fb),"+S"(m),"+c"(n)::"memory");}else{__asm__ volatile("rep movsb":"+D"(m),"+S"(fb),"+c"(n)::"memory");}}
}
__attribute__((used,noinline)) static u64 ayuda_impl(const char *line,u64 caller){
 const char *arg=line;word(&arg,"ayuda");int from_home=word(&arg,"inicio");
 if((caller>=0x9c000&&caller<0x9d000)||(caller>=0x1f0000&&caller<0x200000)){text("Ayuda: no disponible desde aqui\n");return 1;}
 if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC){text("Ayuda: sin pantalla grafica\n");return 1;}
 if((u64)V->pitch*V->height>BIG_SINK_BYTES){text("Ayuda: pantalla demasiado grande\n");return 1;}
 struct Ctx *x=CTX;zero(x,sizeof(*x));x->s=V->width>=1600?2:1;x->dirty=1;
 x->px=V->width/2;x->py=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=MOUSE_B;
 *(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 screen_copy(0);__asm__ volatile("sti");loop();__asm__ volatile("cli");screen_copy(1);
 *(volatile u32 *)0x61020=*(volatile u32 *)0x6101c;
 /* Opened from Inicio: F1 goes back there, as a person would press it. */
 if(from_home){volatile u32 *head=(void *)0x6101c;volatile u8 *ring=(void *)0x61100;ring[*head]=0x3b;*head=(*head+1)&63;ring[*head]=0xbb;*head=(*head+1)&63;}
 return 1;
}
/* Own stack, as SERVICIO.MOD: the frame service called from the loop uses the protocol stack. */
__attribute__((naked,section(".text.entry"))) u64 ayuda_entry(const char *line __attribute__((unused))){__asm__("pushfq\ncli\npushq %rbx\npushq %rbp\nmovq %rsp,%rbx\nmovq %rsp,%rsi\nmovabsq $0x60100000,%rsp\ncld\ncall ayuda_impl\nmovq %rbx,%rsp\npopq %rbp\npopq %rbx\npopfq\nret\n");}
