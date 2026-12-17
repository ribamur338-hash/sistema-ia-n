# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""web5/ia/{web,autonomo,herramientas,hardware,copiar}.h -> modulos/ia/: the AI's study, library, tools and
hardware note on nucleo2. The logic stays; only what reached the old kernel changes:
 - downloads: the browser's engine (MOTOR) instead of the kernel's HTTPS (web_get_once, ia.c web_engine);
 - the date: the PC's clock (stamp, ia.c) instead of the kernel's UTC;
 - keys: the raw bytes of "teclas.scan" (scan_next); no keys pushed back into the system: the caller acts;
 - files: DISCO.MOD (plat.h file_put); the network card and addresses: "tarjeta" and "red";
 - memory windows of the old kernel: nucleo2 maps everything below 4 GiB one to one."""
import re
from pathlib import Path
R = Path(__file__).resolve().parent.parent
W = R.parent / 'web5/ia'
O = R / 'modulos/ia'
BS = chr(92)
NL = BS + 'n'


class F:
    def __init__(self, name):
        self.name = name
        self.s = (W / name).read_text(encoding='latin-1')

    def sub(self, a, b, n=1):
        c = self.s.count(a)
        assert c == n, (self.name, a[:100], c)
        self.s = self.s.replace(a, b)

    def cut(self, start, end, b):
        """Replace from the line starting with start up to and including the line starting with end."""
        a = self.s.index(start)
        e = self.s.index(end, a)
        e = self.s.index('\n', e) + 1
        self.s = self.s[:a] + b + self.s[e:]

    def utc(self):
        """The kernel's UTC date blocks become the PC's clock (ia.c stamp)."""
        pat = re.compile(r'if\(UTC->magic==SYSAI_UTC482_MAGIC&&UTC->state==U482_VALID\)\{n=fmt\(o,n,UTC->value\.year\);.*?n=fmt_s\(o,n," UTC"\);\}\n\s*else n=fmt_s\(o,n,"sin fecha"\);')
        self.s, k = pat.subn('n=stamp(o,n);', self.s)
        return k

    def save(self, bad=('0x61', 'FRAME_ENTRY', 'UIP', 'IA_SILENT', 'BIG_', 'UTC->', 'NICI->', 'NETC->', 'HTTP->')):
        lines = [l for l in self.s.splitlines() if any(b in l for b in bad) and not l.lstrip().startswith(('/*', '*'))]
        assert not lines, (self.name, lines[:5])
        (O / self.name).write_text(self.s, encoding='latin-1')
        print(self.name, 'ok')


# ---------------- web.h ----------------
f = F('web.h')
# The log names the model that answered: the programming one too (2026-11-19, it always said the main one).
f.sub('for(u32 i=0;i<40&&S->name[i];i++)o[n++]=S->name[i];',
      '{const char *mn=S->cur==&S->mc?S->code_name:S->name;for(u32 i=0;i<40&&mn[i];i++)o[n++]=mn[i];}')
f.cut('#define HTTP ((volatile struct Http47Info', '#define NICI ((volatile struct Info', '')
f.cut('static void web_mute(unsigned c)', 'static void web_sink(u64 at,u32 bytes)', '')
f.sub('static u8 *web_body(void){if(!S->web)S->web=raw_alloc(WEB_BODY_BYTES);return S->web;}',
      'static u8 *web_body(void){if(!S->web)S->web=raw_alloc(WEB_BODY_BYTES);return S->web;}\n'
      'static int web_engine(void);\nstatic int web_fetch(const char *url,u32 *got,u32 *status,u32 *error,int *stopped);')
f.cut('/* The kernel\'s TCP keeps each connection', ' }\n}\n/* Why the last download failed', '')
f.sub('}\n/* Why the last download failed: web_st 0', '/* Why the last download failed: web_st 0')
f.sub(' u32 e=S->web_err;if(S->web_st==~0u||(e!=H47_TLS_ERROR&&e!=H47_TCP_ERROR&&e!=H47_TIMEOUT&&S->web_st!=0)){web_report();S->web_fails++;return 0;}',
      ' /* An answer from the server (404, 429...) is not tried again; a failed connection is. */\n if(S->web_st==~0u||S->web_status){web_report();S->web_fails++;return 0;}')
f.cut('static int web_get_once(const char *url,u32 *got,int quiet){', ' if(!quiet)web_report();return 0;\n}',
      '''/* One download through the browser's engine (ia.c web_fetch), into S->web. */
static int web_get_once(const char *url,u32 *got,int quiet){
 *got=0;S->web_st=~0u;S->web_err=0;S->web_status=0;u8 *body=web_body();if(!body){text("IA: no queda memoria para descargar''' + NL + '''");return 0;}
 u32 n=0;while(url[n])n++;if(n>190){text("IA: direccion demasiado larga''' + NL + '''");return 0;}
 if(!web_engine()){text("IA: no hay red (falta el motor o el servicio de red)''' + NL + '''");return 0;}
 u32 status=0,error=0;int stopped=0;int r=web_fetch(url,got,&status,&error,&stopped);
 if(stopped)return -1;
 if(r)return 1;
 S->web_st=r==0&&error==7?0:8;S->web_err=error;S->web_status=status;
 if(!quiet)web_report();return 0;
''')
f.cut('/* A whole file from memory, through BUF. A new copy first;', ' struct Entry *e=&DIR[slot];zero(e,sizeof(*e));', '/* file_put: plat.h (DISCO.MOD). */\n')
f.sub('/* file_put: plat.h (DISCO.MOD). */\n}\n', '/* file_put: plat.h (DISCO.MOD). */\n')
f.sub('#define UTC ((const volatile struct Utc482Info *)SYSAI_UTC482_ADDRESS)\n', '')
assert f.utc() == 2
f.sub(' if(QUIET||S->sink==TO_PANEL||S->no_net)return (int)sab_notes(q,o,cap);', ' if(S->sink==TO_PANEL||S->no_net)return (int)sab_notes(q,o,cap);')
f.save()

# ---------------- autonomo.h ----------------
f = F('autonomo.h')
f.sub(' struct AuState *a=au();volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;const volatile u8 *ring=(void *)0x61100;\n while(*tail!=*head){\n  u8 k=ring[*tail];*tail=(*tail+1)&63;',
      ' struct AuState *a=au();au_mouse();\n for(int kk;(kk=scan_next())>=0;){\n  u8 k=(u8)kk;')
# The pointer follows the mouse on this screen too (user, 2026-11-14: "el puntero queda bloqueado"); keys are read
# often (au_keys: on every wait and every download step), so the pointer is moved there.
f.sub('static u32 au_keys(u32 *shift,u32 *dead);\n',
      'static u32 au_keys(u32 *shift,u32 *dead);\nstatic void au_mouse(void){struct WinPtr *p=WP;if(!MOUSE||!MOUSE->ready)return;s32 x=MOUSE->x,y=MOUSE->y;if(x<0)x=0;if(y<0)y=0;if(x>=(s32)V->width)x=(s32)V->width-1;if(y>=(s32)V->height)y=(s32)V->height-1;if((u32)x==p->x&&(u32)y==p->y&&p->on)return;w_ptr_hide();p->x=(u32)x;p->y=(u32)y;w_ptr_show();}\n')
f.sub('static void au_wait(u32 ticks,u32 *stop,u32 *shift,u32 *dead){u64 end=CLOCK+ticks,seen=0;while(!*stop&&CLOCK<end){u64 now=CLOCK;if(now!=seen){seen=now;LET_IN(((void(*)(u32,u64))FRAME_ENTRY)(13,0));}*stop=au_keys(shift,dead);',
      'static void au_wait(u32 ticks,u32 *stop,u32 *shift,u32 *dead){u64 end=CLOCK+ticks;while(!*stop&&CLOCK<end){*stop=au_keys(shift,dead);')
f.sub(' if(!V->ready||V->magic!=SYSAI_FRAME68_MAGIC){text("IA: sin pantalla grafica' + NL + '");return;}\n if((u64)V->pitch*V->height>BIG_SINK_BYTES-W_BYTES){text("IA: pantalla demasiado grande' + NL + '");return;}\n',
      ' if(!w_memory()){text("IA: sin pantalla grafica o sin memoria' + NL + '");return;}\n')
f.sub(' *(volatile u32 *)IA_SILENT_VA=1;S->sink=TO_WINDOW;S->au_on=1;\n struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=V->width/2;p->y=V->height/2;\n volatile u32 *head=(void *)0x6101c,*tail=(void *)0x61020;*tail=*head;',
      ' S->silent=1;S->sink=TO_WINDOW;S->au_on=1;\n struct WinPtr *p=WP;memset(p,0,sizeof(*p));p->x=MOUSE&&MOUSE->ready?(u32)MOUSE->x:V->width/2;p->y=MOUSE&&MOUSE->ready?(u32)MOUSE->y:V->height/2;\n scan_drop();')
f.cut(' w_screen(1);*(volatile u32 *)IA_SILENT_VA=0;S->sink=TO_CONSOLE;S->au_on=0;*tail=*head;', ' if(fkey&&!(from==AU_INICIO&&fkey==0x3b))',
      ' w_screen(1);S->silent=0;S->sink=TO_CONSOLE;S->au_on=0;keys_forget();\n /* The function key that stopped it, for the caller (F4: the lamas). */\n S->wtecla=stop>1?stop:0;\n')
assert f.utc() == 1
f.save()

# ---------------- herramientas.h ----------------
f = F('herramientas.h')
f.sub(' if(UTC->magic!=SYSAI_UTC482_MAGIC||UTC->state!=U482_VALID)return fmt_s(o,0,"Error: el reloj no esta sincronizado");\n u32 k=fmt(o,0,UTC->value.year);o[k++]=\'-\';k=two(o,k,UTC->value.month);o[k++]=\'-\';k=two(o,k,UTC->value.day);o[k++]=\' \';k=two(o,k,UTC->value.hour);o[k++]=\':\';k=two(o,k,UTC->value.minute);return fmt_s(o,k," UTC (en Espana, una hora mas en invierno y dos en verano)");',
      ' u32 k=stamp(o,0);return fmt_s(o,k," (hora del reloj de este ordenador)");')
f.sub('Fecha y hora actuales (UTC)', 'Fecha y hora actuales')
f.sub('{"explorador web","navegador"},{"explorador de internet","navegador"},{"navegador","navegador"},{"internet","navegador"},{"web","navegador"},{"pagina","navegador"},{"explorador","archivos"},',
      '{"explorador web","nav"},{"explorador de internet","nav"},{"navegador","nav"},{"internet","nav"},{"web","nav"},{"pagina","nav"},{"explorador","archivos"},')
f.sub('{"archivos","archivos"},{"ficheros","archivos"},{"ayuda","ayuda"},{"investigacion","ia investigacion"},{"automatizacion","ia autonomo"}};',
      '{"archivos","archivos"},{"ficheros","archivos"},{"investigacion","ia investigacion"},{"automatizacion","ia autonomo"}};')
f.sub('"Error: no conozco ese programa. Hay: navegador, explorador, calculadora, editor, damas, ajedrez, ayuda, investigacion, automatizacion"',
      '"Error: no conozco ese programa. Hay: navegador, explorador, calculadora, editor, damas, ajedrez, investigacion, automatizacion"')
f.sub('Abre un programa del sistema cuando termines de contestar: navegador (Internet, paginas web), explorador (archivos del disco), calculadora, editor, damas, ajedrez, ayuda, investigacion, automatizacion',
      'Abre un programa del sistema cuando termines de contestar: navegador (Internet, paginas web), explorador (archivos del disco), calculadora, editor, damas, ajedrez, investigacion, automatizacion')
f.cut('/* Left in MONDAT.BIN\'s mailbox', ' for(;S->after[n]&&n<RUN_LINE_BYTES-1;n++)',
      '''/* nucleo2: the program opens as soon as the answer (and its window) is over, as the lamas open it: the AI
 * runs it and the screen comes back to whoever called the AI. Interrupts on: the program needs the clock. */
static void after_launch(void){
 if(!S->after[0])return;char line[32];u32 n=0;for(;S->after[n]&&n<31;n++)line[n]=S->after[n];line[n]=0;S->after[0]=0;
 const char *a=line;if(word(&a,"ia")){if(word(&a,"investigacion"))cmd_autonomo(AU_LAMA,1);else if(word(&a,"autonomo"))cmd_autonomo(AU_LAMA,0);return;}
 u64 f;__asm__ volatile("pushfq\\npopq %0":"=r"(f));S->silent=1;LET_IN(K->run(line,"lama"));S->silent=0;if(!(f&0x200))__asm__ volatile("cli");keys_forget();
}
''')
f.sub('keys_forget();\n}\n}\n', 'keys_forget();\n}\n')
f.sub(' static const char nic[5][20]={"inactiva","no disponible","activa","detenida","en error"};\n k=fmt_s(o,k,"Tarjeta de red ");if(NICI->magic!=SYSAI_E1000_MAGIC)k=fmt_s(o,k,"sin controlador");else{k=fmt_s(o,k,NICI->state<5?nic[NICI->state]:"desconocida");k=fmt_s(o,k,NICI->link?", con cable conectado":", sin enlace (cable)");if(NICI->error){k=fmt_s(o,k,", error ");k=fmt(o,k,NICI->error);}}\n k=fmt_s(o,k,". ");if(NETC->n.configured){k=fmt_s(o,k,"IP ");k=ip_put(o,k,NETC->n.ip);k=fmt_s(o,k,", puerta de enlace ");k=ip_put(o,k,NETC->n.gateway);k=fmt_s(o,k,". ");}else k=fmt_s(o,k,"Sin direccion IP configurada. ");',
      ' static const char nic[5][20]={"inactiva","no disponible","activa","detenida","en error"};const struct Tarjeta *tj=(const struct Tarjeta *)K->find("tarjeta");const struct Red *rd=(const struct Red *)K->find("red");\n k=fmt_s(o,k,"Tarjeta de red ");if(!tj||tj->magic!=TARJETA_MAGIC)k=fmt_s(o,k,"sin controlador");else{k=fmt_s(o,k,tj->state<5?nic[tj->state]:"desconocida");k=fmt_s(o,k,tj->link?", con cable conectado":", sin enlace (cable)");if(tj->error){k=fmt_s(o,k,", error ");k=fmt(o,k,tj->error);}}\n k=fmt_s(o,k,". ");if(rd&&rd->magic==RED_MAGIC){k=fmt_s(o,k,"IP ");k=ip_put(o,k,rd->ip);k=fmt_s(o,k,", puerta de enlace ");k=ip_put(o,k,rd->gateway);k=fmt_s(o,k,". ");}else k=fmt_s(o,k,"Sin direccion IP configurada. ");')
f.sub(' const volatile struct PackHeader *h=(const void *)(BIG_KVA+BIG_PACK);\n if(h->magic==BIG_MAGIC&&h->count<=32){k=fmt_s(o,k,"Modulos: ");const volatile struct PackEntry *e=(const void *)(BIG_KVA+BIG_PACK+64);for(u32 i=0;i<h->count&&k+20<cap;i++){for(u32 j=0;j<12&&e[i].name[j];j++)o[k++]=e[i].name[j];o[k++]=i+1<h->count?\',\':\'.\';o[k++]=\' \';}}',
      ' const struct BootInfo *bi=K->boot_info();\n if(bi->pack){const u8 *p=(const u8 *)bi->pack;u32 count=*(const u32 *)(p+16);if(count<=64){k=fmt_s(o,k,"Modulos: ");for(u32 i=0;i<count&&k+20<cap;i++){const char *nm=(const char *)(p+64+i*20);for(u32 j=0;j<12&&nm[j];j++)o[k++]=nm[j];o[k++]=i+1<count?\',\':\'.\';o[k++]=\' \';}}}')
f.cut(' if(!V->ready||!V->shadow)return fmt_s(o,0,"Error: la consola no esta disponible");', ' return line_utf8(t,o,cap);',
      ' (void)cap;return fmt_s(o,0,"Error: en este sistema la IA no puede leer la consola");\n')
# The AI runs its own code (user, 2026-11-19: "dejamos libre a la IA para ejecutar lo que necesite"): JavaScript in the
# browser's engine, with a time limit (ia.c tool_js).
f.sub(' k=fmt_s(o,k,"</tools>' + NL,
      ' k=fmt_s(o,k,"{' + BS + '"type' + BS + '":' + BS + '"function' + BS + '",' + BS + '"function' + BS + '":{' + BS + '"name' + BS + '":' + BS + '"ejecutar_javascript' + BS + '",' + BS + '"description' + BS + '":' + BS + '"Ejecuta codigo JavaScript en este ordenador y devuelve lo que escribe con console.log y los errores. Hasta 1 segundo por ejecucion.' + BS + '",' + BS + '"parameters' + BS + '":{' + BS + '"type' + BS + '":' + BS + '"object' + BS + '",' + BS + '"properties' + BS + '":{' + BS + '"codigo' + BS + '":{' + BS + '"type' + BS + '":' + BS + '"string' + BS + '"}},' + BS + '"required' + BS + '":[' + BS + '"codigo' + BS + '"]}}}' + NL + '");\n k=fmt_s(o,k,"</tools>' + NL)
f.sub(' if(same(nm,"leer_consola"))return tool_consola(o,cap);',
      ' if(same(nm,"leer_consola"))return tool_consola(o,cap);\n if(same(nm,"ejecutar_javascript"))return tool_js(b,n,o,cap);')
f.save()

# ---------------- hardware.h ----------------
f = F('hardware.h')
f.sub('static void hw_set(struct HwWin *w,u64 page){w->page=page;w->pt[HW_SLOT]=page==HW_NONE?0:page|HW_FLAGS;__asm__ volatile("invlpg (%0)"::"r"(HW_VA):"memory");}\nstatic u8 hw_u8(struct HwWin *w,u64 pa){u64 page=pa&~4095ull;if(page!=w->page)hw_set(w,page);return *(volatile u8 *)(HW_VA+(pa&4095));}',
      '/* nucleo2 maps everything below 4 GiB one to one: the firmware\'s tables are read where they are. */\nstatic void hw_set(struct HwWin *w,u64 page){w->page=page;}\nstatic u8 hw_u8(struct HwWin *w,u64 pa){(void)w;return *(volatile u8 *)pa;}')
f.cut(' if(io(d.port,BUF,0xec,0,0,512,0)){', ' disk_close(&d);return k;',
      ' k=hw_put(o,k,"Disco de ");k=hw_num(o,k,d.sectors*512/1000000000ull);k=hw_put(o,k," GB. ");\n disk_close(&d);return k;\n')
f.cut('#define UH_INFO (*(volatile u64 *)0x95d8)', ' return k;\n}\nstatic u32 hw_pci',
      'static u32 hw_usb(char *o,u32 k){\n if(MOUSE&&MOUSE->ready)return hw_put(o,k,"Por USB: teclado y raton. ");\n return hw_put(o,k,"Por USB: teclado. ");\n')
f.sub(' volatile u64 *pt=(void *)LOW_PT;\n if((u64)pt>=0x1000&&(u64)pt<0x200000&&!pt[HW_SLOT]){struct HwWin w={pt,HW_NONE};k=hw_smbios(&w,o,k,&mods,&speed,&ddr);hw_set(&w,HW_NONE);}',
      ' {struct HwWin w={0,HW_NONE};k=hw_smbios(&w,o,k,&mods,&speed,&ddr);}')
f.sub(' if(V->ready){k=hw_put(o,k,"Pantalla ");', ' if(V->width){k=hw_put(o,k,"Pantalla ");')
f.save()

# ---------------- copiar.h ----------------
f = F('copiar.h')
f.save()
