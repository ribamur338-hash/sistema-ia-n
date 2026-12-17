# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Adapts the old text editor (web5/editor/editor.c) to nucleo2: the same editor, with only its platform lines
rewritten for the new system (include/ventana.h, and the disk through DISCO.MOD's "disco" service).
Writes modulos/editor/editor.c; run again after changing the old source."""
import re
from pathlib import Path
R0 = Path(__file__).resolve().parent.parent
src = (R0.parent / 'web5/editor/editor.c').read_text(encoding='utf-8')
BS = chr(92)  # a backslash, for the C text written below
NL = BS + 'n'


def sub(pattern, repl, need=True, literal=False):
    global src
    new, n = re.subn(pattern, (lambda m: repl) if literal else repl, src, flags=re.M)
    assert n or not need, 'editor: no encontrado ' + pattern[:80]
    src = new


HEADER = '''#define VENTANA_TEXT
#include "../../include/ventana.h"
#include "../../include/disco.h"
__attribute__((used)) const char mod_ayuda[] = "Editor de texto (lamas: Aplicaciones > Editor de texto)";
/* Messages (the disk's too) go to the status bar, never over the page. */
static void text(const char *s){while(*s)edit_capture((u8)*s++);}
/* The data disk through DISCO.MOD ("disco"), started here if nobody has yet. */
static struct Disco *disco;
struct Disk {int unused;};
#define DIR (disco->dir)
static int disk_open(struct Disk *d){(void)d;disco=(struct Disco *)K->find("disco");
 if(!disco){K->run("disco","");disco=(struct Disco *)K->find("disco");}
 if(!disco||disco->magic!=DISCO_MAGIC){text("Disco no disponible@NL@");return 0;}
 if(!disco->abrir()){text(disco->error);text("@NL@");return 0;}return 1;}
static int super_ok(struct Disk *d){(void)d;return 1;}
static int dir_load(struct Disk *d){(void)d;return 1;}
static void disk_close(struct Disk *d){(void)d;disco->cerrar();}
static u32 dir_find(const char *n){for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used&&same(DIR[i].name,n))return i;return MAX_FILES;}
static int blk(struct Disk *d,void *data,u64 lba,u32 count,u32 write){(void)d;if(write)return 0;return disco->leer(lba,data,count);}
static int fs_write(struct Disk *d,const char *name,const u8 *data,u64 bytes){(void)d;int ok=disco->escribir(name,data,bytes);if(!ok){text(disco->error);text("@NL@");}return ok;}
'''.replace('@NL@', NL)
ENTRY = '''/* nucleo2: the lamas call it ("editor lama"); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=((u64)P.stride*4*P.height+4095)/4096;
 eb_mem=(u64)k->find("editor.memoria");
 if(!eb_mem){eb_mem=(u64)k->alloc(EB_BYTES/4096);if(eb_mem)k->publish("editor.memoria",eb_mem);}
 ctx_mem=k->alloc(cp);saved_mem=k->alloc(sp);
 if(!ctx_mem||!saved_mem||!eb_mem){k->print("Editor: sin memoria@NL@");if(ctx_mem)k->free(ctx_mem,cp);if(saved_mem)k->free(saved_mem,sp);return 1;}
 char line[160]="editor ";u32 n=7;for(u32 i=0;args[i]&&n<159;i++)line[n++]=args[i];line[n]=0;
 editor_impl(line,0);
 k->free(ctx_mem,cp);k->free(saved_mem,sp);return 0;
}
'''.replace('@NL@', NL)
CTXDEF = ('/* nucleo2: its state and the screen under it are its own pages; the document lives in a block it keeps\n'
          ' * between runs ("editor.memoria"), so it comes back as it was. */\n'
          'static struct Ctx *ctx_mem;\nstatic u8 *saved_mem;\nstatic u64 eb_mem;\n#define CTX ctx_mem\n')

sub(r'^#define PUT_HOOK\(c\) edit_capture\(c\)\n(/\*.*\n \*.*\n)?#define PUT_ALLOWED .*\n', '')
sub(r'#include "\.\./disco/core\.h"\n#include "\.\./disco/estado\.h"\n#include "\.\./frame/include/frame68\.h"\n#include "\.\./ia/ia\.h"\n', HEADER, literal=True)
sub(r'^#define V \(\(volatile struct Frame68Info \*\)SYSAI_FRAME68_ADDRESS\)\n', '')
sub(r'^#define CTX \(\(struct Ctx \*\)\(BIG_KVA\+0xf0000ull\)\)\n', CTXDEF, literal=True)
sub(r'^#define STACK_TOP .*\n(_Static_assert\(STACK_TOP==0x60100000ull,"entry stack"\);\n)?', '')
sub(r'^#define SAVED \(\(u8 \*\)\(BIG_KVA\+BIG_SINK\)\)\n', '#define SAVED saved_mem\n', literal=True)
sub(r'^#define CLOCK \(\*\(volatile u64 \*\)0x8f020\)\n', '#define CLOCK (reloj_ms()/10)\n', literal=True)
sub(r'^#define MOUSE_[XYB] .*\n', '')
sub(r'^#define EB \(BIG_KVA\+0x4000000ull\)\n', '#define EB eb_mem\n#define EB_BYTES 0x850000ull\n', literal=True)
sub(r'^_Static_assert\(sizeof\(struct Ctx\)<0x6000.*\n', '', need=False)
sub(r'SLOT_BYTES-SLOT_HEAD', 'HUECO_BYTES-HUECO_CABEZA', need=False, literal=True)
sub(r'^static int plain\(void\)\{.*$', 'static int plain(void){return 1;}', literal=True)
sub(r'^static u32 pack_rgb\(.*$', 'static u32 pack_rgb(u32 c){return c&0xffffff;}', literal=True)
sub(r'^static u32 unpack_rgb\(.*$', 'static u32 unpack_rgb(u32 c){return c&0xffffff;}', need=False, literal=True)
sub(r'^static void spx\(.*$', 'static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}', literal=True)
sub(r'^static u32 gpx\(.*$', 'static u32 gpx(u32 x,u32 y){return px_get(x,y);}', literal=True)
sub(r'\(void \*\)\(V->virt\+\(u64\)\(([^)]*)\)\*V->pitch\+\(u64\)([^*]*)\*4\)', r'(void *)(P.fb+(u64)(\1)*P.stride+\2)')
sub(r'u64 n=\(u64\)V->pitch\*V->height;u8 \*fb=\(u8 \*\)V->virt,\*m=SAVED;', 'u64 n=(u64)P.stride*4*P.height;u8 *fb=(u8 *)P.fb,*m=SAVED;', literal=True)
sub(r'volatile u32 \*head=\(void \*\)0x6101c,\*tail=\(void \*\)0x61020;const volatile u8 \*ring=\(void \*\)0x61100;', 'int r;', literal=True)
sub(r'while\(\*tail!=\*head\)\{', 'while((r=tecla_cruda())>=0){', literal=True)
sub(r'u8 k=ring\[\*tail\];\*tail=\(\*tail\+1\)&63;', 'u8 k=(u8)r;', literal=True)
sub(r'u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=\(int64_t\)\(mx-x->mx\),dy=\(int64_t\)\(my-x->my\);x->mx=mx;x->my=my;', 'u32 nx=(u32)raton->x,ny=(u32)raton->y;', literal=True)
sub(r'if\(dx\|\|dy\)\{', 'if(nx!=x->ppx||ny!=x->ppy){', literal=True)
sub(r'^  int64_t nx=\(int64_t\)x->ppx\+dx,ny=.*\n', '')
sub(r'x->ppx=\(u32\)nx;x->ppy=\(u32\)ny;', 'x->ppx=nx;x->ppy=ny;', literal=True)
sub(r'x->mx=MOUSE_X;x->my=MOUSE_Y;', '', need=False)
sub(r'MOUSE_B', 'raton->buttons', literal=True)
sub(r'x->ppx=V->width/2;x->ppy=V->height/2;', 'x->ppx=(u32)raton->x;x->ppy=(u32)raton->y;', literal=True)
sub(r'if\(now!=serviced\)\{serviced=now;\(\(void\(\*\)\(u32,u64\)\)FRAME_ENTRY\)\(13,0\);\}', '(void)serviced;(void)now;', literal=True)
sub(r'^static void key_push\(.*\n', '')
sub(r'^(/\*[^\n]*\*/\n)?static void back_to_lamas\(void\)\{\n(?:.*\n)*?\}\n', '')
sub(r'^ if\(out>1\)\{key_push.*\n else if\(from_lama\)back_to_lamas\(\);\n(?:.*\n)*? return 1;\n\}\n',
    ' (void)out;(void)from_lama;(void)files_lama;\n return 1;\n}\n', literal=True)
sub(r'^ if\(\(caller>=0x9c000.*\n', ' (void)caller;\n', literal=True)
sub(r'^ if\(!V->ready\|\|V->magic!=SYSAI_FRAME68_MAGIC.*\n', '')
sub(r'^ if\(\(u64\)V->pitch\*V->height>BIG_SINK_BYTES-SINK_KEEP\).*\n', '')
sub(r'V->width', 'P.width', literal=True)
sub(r'V->height', 'P.height', literal=True)
sub(r'\*\(volatile u32 \*\)0x61020=\*\(volatile u32 \*\)0x6101c;', 'teclas_vaciar();', literal=True)
sub(r'slot_sum\(', 'hueco_suma(', literal=True)
sub(r'slot_get\(SLOT_EDITOR,', 'hueco_leer(HUECO_EDITOR,', literal=True)
sub(r'slot_drop\(SLOT_EDITOR\)', 'hueco_quitar(HUECO_EDITOR)', literal=True)
sub(r'slot_put\(SLOT_EDITOR,', 'hueco_guardar(HUECO_EDITOR,', literal=True)
sub(r'__asm__ volatile\("sti"\);u32 out=loop\(\);__asm__ volatile\("cli"\);', 'u32 out=loop();', literal=True)
k = src.index('/* Own stack, as SERVICIO.MOD')
src = src[:k] + ENTRY
for bad in ('V->', '0x6101c', '0x61020', '0x61100', 'FRAME_ENTRY', 'BIG_', 'MOUSE_', 'slot_', 'SLOT_', '0x95f8', 'naked', 'RUN_LINE', '0x600f0000'):
    assert bad not in src, 'editor: queda ' + bad
(R0 / 'modulos/editor').mkdir(exist_ok=True)
(R0 / 'modulos/editor/editor.c').write_text(src, encoding='utf-8')
print('editor.c adaptado')
