# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Adapts the old file explorer (web5/archivos/archivos.c) to nucleo2: the same explorer, with its platform lines
rewritten for the new system (include/ventana.h, the disk through DISCO.MOD's "disco" service). Copy and delete,
which wrote sectors themselves, now go through DISCO (escribir, borrar); a file opened goes to the editor and the
explorer comes back on the same folder. Writes modulos/archivos/archivos.c."""
import re
from pathlib import Path
R0 = Path(__file__).resolve().parent.parent
src = (R0.parent / 'web5/archivos/archivos.c').read_text(encoding='utf-8')
NL = chr(92) + 'n'


def sub(pattern, repl, need=True, literal=True):
    global src
    new, n = re.subn(pattern, (lambda m: repl) if literal else repl, src, flags=re.M)
    assert n or not need, 'archivos: no encontrado ' + pattern[:80]
    src = new


HEADER = '''#include "../../include/ventana.h"
#include "../../include/disco.h"
__attribute__((used)) const char mod_ayuda[] = "Explorador de archivos (lamas: Archivos > Explorar)";
/* The module pack, as the boot info gives it (the old ext/big.h): 64-byte header, then 20-byte entries. */
struct PackHeader {unsigned long long magic;unsigned bytes,fnv,count,reserved[11];};
struct PackEntry {char name[12];unsigned offset,bytes;};
/* The data disk through DISCO.MOD ("disco"), started here if nobody has yet. */
static struct Disco *disco;
struct Disk {int unused;};
#define DIR (disco->dir)
static int disk_open(struct Disk *d){(void)d;disco=(struct Disco *)K->find("disco");
 if(!disco){K->run("disco","");disco=(struct Disco *)K->find("disco");}
 return disco&&disco->magic==DISCO_MAGIC&&disco->abrir();}
static int super_ok(struct Disk *d){(void)d;return 1;}
static int dir_load(struct Disk *d){(void)d;return 1;}
static void disk_close(struct Disk *d){(void)d;disco->cerrar();}
static u32 dir_find(const char *n){for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used&&same(DIR[i].name,n))return i;return MAX_FILES;}
'''
COPY_DELETE = '''/* nucleo2: copy and delete through DISCO.MOD, which writes the directory last as the old code did. A copy is read
 * whole into memory first (up to 1 GiB) and written under its new name. */
static void copy_file(u32 k,u32 at){
 struct Disk d;if(!disk_open(&d)){say("No se puede abrir el disco");return;}
 const char *fail=0;char name[96];u64 bytes=DIR[k].bytes,sectors=(bytes+511)/512;if(!sectors)sectors=1;
 if(!DIR[k].used)fail="Disco de datos no disponible";
 else if(!copy_name(name,DIR[k].name))fail="El directorio est\\xa0 lleno";
 else if(bytes>(1ull<<30))fail="Demasiado grande para copiarlo (1 GiB como mucho)";
 u64 pages=(sectors*512+4095)/4096;u8 *buf=fail?0:K->alloc(pages);
 if(!fail&&!buf)fail="Sin memoria para la copia";
 const u32 per=2048;
 for(u64 i=0;!fail&&i<sectors;i+=per){
  u32 c=sectors-i>per?per:(u32)(sectors-i);
  if(!disco->leer(DIR[k].lba+i,buf+i*512,c))fail="Error de lectura: no se ha copiado";
  else if(esc_pressed())fail="Copia cancelada";
  else{char m[40];num_str(m,(u32)((i+c)*100/sectors));copy(m+slen(m)," % leido (Esc cancela)",30);say(m);repaint();}
 }
 if(!fail&&!disco->escribir(name,buf,bytes))fail=disco->error[0]?disco->error:"Error de escritura: no se ha copiado";
 if(buf)K->free(buf,pages);
 disk_close(&d);reopen_datos(at);say(fail?fail:"Copia hecha");
}
static void delete_file(u32 k,u32 at){
 struct Disk d;if(!disk_open(&d)){say("No se puede abrir el disco");return;}
 const char *fail="Disco de datos no disponible";
 if(DIR[k].used){char name[96];copy(name,DIR[k].name,96);fail=disco->borrar(name)?0:"Error de escritura: no se ha borrado";}
 disk_close(&d);reopen_datos(at);say(fail?fail:"Archivo borrado");
}
'''
ENTRY = '''/* nucleo2: the lamas call it ("archivos lama"). A file opened goes to the editor ("editor archivos lama NAME");
 * when the editor closes, the explorer comes back on the folder of that file. */
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=((u64)P.stride*4*P.height+4095)/4096;
 ctx_mem=k->alloc(cp);saved_mem=k->alloc(sp);
 if(!ctx_mem||!saved_mem){k->print("Archivos: sin memoria@NL@");if(ctx_mem)k->free(ctx_mem,cp);if(saved_mem)k->free(saved_mem,sp);return 1;}
 char line[200]="archivos ";u32 n=9;for(u32 i=0;args[i]&&n<199;i++)line[n++]=args[i];line[n]=0;
 for(;;){
  archivos_impl(line,0);
  struct Ctx *x=CTX;if(!x->open_name[0])break;
  char ed[200]="archivos lama ";u32 m=14;for(u32 i=0;x->open_name[i]&&m<199;i++)ed[m++]=x->open_name[i];ed[m]=0;
  char folder[100];u32 cut=0;for(u32 i=0;x->open_name[i]&&i<95;i++)if(x->open_name[i]=='/')cut=i+1;
  for(u32 i=0;i<cut;i++)folder[i]=x->open_name[i];folder[cut]=0;
  k->run("editor",ed);
  n=0;const char *p="archivos ";while(*p)line[n++]=*p++;
  if(!cut)line[n++]='.';for(u32 i=0;i<cut&&n<199;i++)line[n++]=folder[i];line[n]=0;
  teclas_vaciar();
 }
 k->free(ctx_mem,cp);k->free(saved_mem,sp);return 0;
}
'''.replace('@NL@', NL)
CTXDEF = ('/* nucleo2: its state and the screen under it are its own pages (mod_main). */\n'
          'static struct Ctx *ctx_mem;\nstatic u8 *saved_mem;\n#define CTX ctx_mem\n')
sub(r'#include "\.\./disco/core\.h"\n#include "\.\./disco/estado\.h"\n#include "\.\./frame/include/frame68\.h"\n#include "\.\./ia/ia\.h"\n', HEADER)
sub(r'^#define V \(\(volatile struct Frame68Info \*\)SYSAI_FRAME68_ADDRESS\)\n', '')
sub(r'^#define CTX \(\(struct Ctx \*\)\(BIG_KVA\+0xf0000ull\)\)\n', CTXDEF)
sub(r'^#define STACK_TOP .*\n', '')
sub(r'^_Static_assert\(STACK_TOP==0x60100000ull,"entry stack"\);\n', '', need=False)
sub(r'^#define SAVED \(\(u8 \*\)\(BIG_KVA\+BIG_SINK\)\)\n', '#define SAVED saved_mem\n')
sub(r'^#define CLOCK \(\*\(volatile u64 \*\)0x8f020\)\n', '#define CLOCK (reloj_ms()/10)\n')
sub(r'^#define MOUSE_[XYB] .*\n', '')
sub(r'^_Static_assert\(sizeof\(struct Ctx\)<0x6000.*\n', '', need=False)
sub(r'SLOT_BYTES-SLOT_HEAD', 'HUECO_BYTES-HUECO_CABEZA', need=False)
sub(r'^static u32 pk\(.*$', 'static u32 pk(u32 c){return c&0xffffff;}')
sub(r'^static void spx\(.*$', 'static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}')
sub(r'^static u32 gpx\(.*$', 'static u32 gpx(u32 x,u32 y){return px_get(x,y);}')
sub(r'V->bpp==32', '1')
sub(r'\(void \*\)\(V->virt\+\(u64\)\(([^)]*)\)\*V->pitch\+\(u64\)([^*]*)\*4\)', r'(void *)(P.fb+(u64)(\1)*P.stride+\2)', literal=False)
sub(r'^static const volatile struct PackHeader \*pack\(void\)\{.*$', 'static const volatile struct PackHeader *pack(void){return (const void *)K->boot_info()->pack;}')
sub(r'^static const volatile struct PackEntry \*entries\(void\)\{.*$', 'static const volatile struct PackEntry *entries(void){return (const void *)(K->boot_info()->pack+64);}')
# raw keys from "teclas.scan"
sub(r'\(\(void\(\*\)\(u32,u64\)\)FRAME_ENTRY\)\(13,0\);volatile u32 \*head=\(void \*\)0x6101c,\*tail=\(void \*\)0x61020;const volatile u8 \*ring=\(void \*\)0x61100;int esc=0;\n while\(\*tail!=\*head\)\{if\(ring\[\*tail\]==0x01\)esc=1;\*tail=\(\*tail\+1\)&63;\}return esc;',
    'int esc=0,r;\n while((r=tecla_cruda())>=0)if(r==0x01)esc=1;return esc;')
sub(r'volatile u32 \*head=\(void \*\)0x6101c,\*tail=\(void \*\)0x61020;const volatile u8 \*ring=\(void \*\)0x61100;', 'int r;')
sub(r'while\(\*tail!=\*head\)\{u8 k=ring\[\*tail\];\*tail=\(\*tail\+1\)&63;', 'while((r=tecla_cruda())>=0){u8 k=(u8)r;')
# copy and delete through DISCO
i = src.index('static void copy_file(u32 k,u32 at){'); j = src.index('static int can_edit(void)')
src = src[:i] + COPY_DELETE + src[j:]
# the mouse: where "raton" says
sub(r'u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=\(int64_t\)\(mx-x->mx\),dy=\(int64_t\)\(my-x->my\);x->mx=mx;x->my=my;', 'u32 nx=(u32)raton->x,ny=(u32)raton->y;')
sub(r'if\(dx\|\|dy\)\{int64_t nx=\(int64_t\)x->px\+dx,ny=\(int64_t\)x->py-dy;if\(nx<0\)nx=0;if\(ny<0\)ny=0;if\(nx>=V->width\)nx=V->width-1;if\(ny>=V->height\)ny=V->height-1;pointer_hide\(\);x->px=\(u32\)nx;x->py=\(u32\)ny;pointer_show\(\);',
    'if(nx!=x->px||ny!=x->py){pointer_hide();x->px=nx;x->py=ny;pointer_show();')
sub(r'MOUSE_B', 'raton->buttons')
sub(r'x->px=V->width/2;x->py=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=MOUSE_B;', 'x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;', need=False)
sub(r'x->px=V->width/2;x->py=V->height/2;x->mx=MOUSE_X;x->my=MOUSE_Y;x->buttons=raton->buttons;', 'x->px=(u32)raton->x;x->py=(u32)raton->y;x->buttons=raton->buttons;', need=False)
sub(r'  if\(now!=serviced\)\{serviced=now;\(\(void\(\*\)\(u32,u64\)\)FRAME_ENTRY\)\(13,0\);\}\n', '  (void)serviced;(void)now;\n')
# the screen under it
sub(r'^static void screen_copy\(int restore\)\{\n(?:.*\n)*?\}\n',
    'static void screen_copy(int restore){\n for(u32 j=0;j<P.height;j++){volatile u32 *fb=P.fb+(u64)j*P.stride;u32 *m=(u32 *)SAVED+(u64)j*P.stride;for(u32 i=0;i<P.stride;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}\n}\n')
sub(r'^(/\*[^\n]*\*/\n)?static void back_to_lamas\(void\)\{\n(?:.*\n)*?\}\n', '')
sub(r'slot_drop\(SLOT_ARCHIVOS\)', 'hueco_quitar(HUECO_ARCHIVOS)')
sub(r'slot_put\(SLOT_ARCHIVOS,', 'hueco_guardar(HUECO_ARCHIVOS,')
sub(r'slot_get\(SLOT_ARCHIVOS,', 'hueco_leer(HUECO_ARCHIVOS,')
sub(r'^ if\(\(caller>=0x9c000.*\n', ' (void)caller;\n')
sub(r'^ if\(!V->ready\|\|V->magic!=SYSAI_FRAME68_MAGIC.*\n', '')
sub(r'^ if\(\(u64\)V->pitch\*V->height>BIG_SINK_BYTES\).*\n', '')
sub(r'V->width', 'P.width')
sub(r'V->height', 'P.height')
sub(r'\*\(volatile u32 \*\)0x61020=\*\(volatile u32 \*\)0x6101c;', 'teclas_vaciar();')
sub(r'__asm__ volatile\("sti"\);loop\(\);__asm__ volatile\("cli"\);', 'loop();')
sub(r'^ /\* A file to open: .*\n if\(x->open_name\[0\]\)\{volatile struct RunLine.*\n  for\(u32 i=0;x->open_name\[i\].*\n else if\(from_lama\)back_to_lamas\(\);\n',
    ' (void)from_lama;   /* nucleo2: a file to open is taken by mod_main to the editor */\n')
k = src.index('/* Own stack, as SERVICIO.MOD')
src = src[:k] + ENTRY
for bad in ('V->', '0x6101c', '0x61020', '0x61100', 'FRAME_ENTRY', 'BIG_', 'MOUSE_', 'slot_', 'SLOT_', '0x95f8', 'naked', 'RUN_LINE', 'blk(&d', 'dir_put', 'alloc(&d'):
    assert bad not in src, 'archivos: queda ' + bad
(R0 / 'modulos/archivos').mkdir(exist_ok=True)
(R0 / 'modulos/archivos/archivos.c').write_text(src, encoding='utf-8')
print('archivos.c adaptado')
