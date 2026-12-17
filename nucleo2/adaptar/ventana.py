# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Adapts the full-screen programs (calculator, draughts, chess) to nucleo2: the same program, with only its
platform lines rewritten for the new system (include/ventana.h): screen, raw keys, mouse, clock, own memory,
work slots, and an entry the lamas call. Usage: python adaptar/ventana.py calc damas ajedrez
Writes modulos/NAME/NAME.c from web5/NAME/NAME.c; run again after changing an old source."""
import re, sys
from pathlib import Path
R0 = Path(__file__).resolve().parent.parent
INFO = {  # console word: (slot, title, help line)
    'calc': ('HUECO_CALC', 'Calculadora', 'Calculadora (lamas: Aplicaciones > Calculadora)'),
    'damas': ('HUECO_DAMAS', 'Damas', 'Damas espa\\244olas contra el ordenador (lamas: Juegos > Damas)'),
    'ajedrez': ('HUECO_AJEDREZ', 'Ajedrez', 'Ajedrez contra el ordenador (lamas: Juegos > Ajedrez)'),
}


def adapt(name):
    slot, title, help_line = INFO[name]
    src = (R0.parent / f'web5/{name}/{name}.c').read_text(encoding='utf-8')

    def sub(pattern, repl, need=True, count=0):
        nonlocal src
        new, n = re.subn(pattern, repl, src, count=count, flags=re.M)
        assert n or not need, f'{name}: no encontrado {pattern[:70]}'
        src = new

    sub(r'#include "\.\./disco/core\.h"\n(#include "\.\./frame/include/frame68\.h"\n)?(#include "\.\./disco/estado\.h"\n)?',
        '#include "../../include/ventana.h"\n__attribute__((used)) const char mod_ayuda[] = "' + help_line + '";\n')
    sub(r'^#define V \(\(volatile struct Frame68Info \*\)SYSAI_FRAME68_ADDRESS\)\n', '')
    sub(r'^__attribute__\(\(used\)\) void \*mem(cpy|set)\(.*\n', '', need=False)   # ventana.h has them
    sub(r'^#define CTX \(\(struct Ctx \*\)\(BIG_KVA\+0xf0000ull\)\)\n',
        '/* nucleo2: its state and its working memory are its own pages (mod_main). */\nstatic struct Ctx *ctx_mem;\nstatic u8 *sink_mem;\n#define CTX ctx_mem\n')
    sub(r'^#define STACK_TOP .*\n_Static_assert\(STACK_TOP==0x60100000ull,"entry stack"\);\n', '')
    sub(r'^#define SINK \(\(u8 \*\)\(BIG_KVA\+BIG_SINK\)\)\n', '#define SINK sink_mem\n#define SINK_BYTES 0x800000u\n')
    sub(r'^#define CLOCK \(\*\(volatile u64 \*\)0x8f020\)\n', '#define CLOCK (reloj_ms()/10)\n')
    sub(r'^#define MOUSE_[XYB] .*\n', '')
    sub(r'^_Static_assert\(sizeof\(struct Ctx\)<0x6000,"context leaves room for the stack"\);\n', '')
    sub(r'SLOT_BYTES-SLOT_HEAD', 'HUECO_BYTES-HUECO_CABEZA')
    # the screen is 32-bit xRGB
    sub(r'^static u32 pack_rgb\(.*$', 'static u32 pack_rgb(u32 c){return c&0xffffff;}')
    sub(r'^static u32 unpack_rgb\(.*$', 'static u32 unpack_rgb(u32 c){return c&0xffffff;}')
    sub(r'^static void spx\(.*$', 'static void spx(u32 x,u32 y,u32 c){px_set(x,y,c);}')
    sub(r'^static u32 gpx\(.*$', 'static u32 gpx(u32 x,u32 y){return px_get(x,y);}')
    sub(r'^static u32 saved_px\(.*$', 'static u32 saved_px(u32 i,u32 j){struct Ctx *x=CTX;return ((const u32 *)x->saved)[(u64)j*x->rw+i]&0xffffff;}')
    sub(r'^ int plain=V->bpp==32.*\n', '')
    sub(r'^  if\(plain\)\{u32 \*d=\(void \*\)\(V->virt.*\n  else for\(u32 i=0;i<w;i\+\+\)spx\(fx\+i,fy,pack_rgb\(q\[i\]\)\);\}',
        '  volatile u32 *d=P.fb+(u64)fy*P.stride+fx;for(u32 i=0;i<w&&fx+i<P.width;i++)d[i]=q[i];}')
    # raw keys from "teclas.scan"
    sub(r'volatile u32 \*head=\(void \*\)0x6101c,\*tail=\(void \*\)0x61020;const volatile u8 \*ring=\(void \*\)0x61100;', 'int r;')
    sub(r'while\(\*tail!=\*head\)\{', 'while((r=tecla_cruda())>=0){')
    sub(r'u8 k=ring\[\*tail\];\*tail=\(\*tail\+1\)&63;', 'u8 k=(u8)r;')
    # the mouse: where "raton" says
    sub(r'u64 mx=MOUSE_X,my=MOUSE_Y;int64_t dx=\(int64_t\)\(mx-x->mx\),dy=\(int64_t\)\(my-x->my\);x->mx=mx;x->my=my;',
        'u32 nx=(u32)raton->x,ny=(u32)raton->y;')
    sub(r'if\(dx\|\|dy\)\{', 'if(nx!=x->px||ny!=x->py){')
    sub(r'^  int64_t nx=\(int64_t\)x->px\+dx,ny=.*\n', '')
    sub(r'x->px=\(u32\)nx;x->py=\(u32\)ny;', 'x->px=nx;x->py=ny;')
    sub(r'x->mx=MOUSE_X;x->my=MOUSE_Y;', '', need=False)
    sub(r'MOUSE_B', 'raton->buttons')
    sub(r'x->px=V->width/2;x->py=V->height/2;', 'x->px=(u32)raton->x;x->py=(u32)raton->y;')
    # the USB keyboard and mouse are serviced by USB.MOD's timer, not by the program
    sub(r'^  if\(now!=serviced\)\{serviced=now;\(\(void\(\*\)\(u32,u64\)\)FRAME_ENTRY\)\(13,0\);\}\n', '  (void)serviced;\n')
    # the screen under the window
    sub(r'^ struct Ctx \*x=CTX;u32 bytes=x->rw\*\(V->bpp/8\);\n for\(u32 j=0;j<x->rh;j\+\+\)\{u8 \*fb=.*\n  if\(restore\).*\n',
        ' struct Ctx *x=CTX;\n for(u32 j=0;j<x->rh;j++){volatile u32 *fb=P.fb+(u64)(x->oy+j)*P.stride+x->ox;u32 *m=(u32 *)x->saved+(u64)j*x->rw;\n'
        '  for(u32 i=0;i<x->rw;i++){if(restore)fb[i]=m[i];else m[i]=fb[i];}}\n')
    # going back is the lamas' job: no old key ring, no old lamas state
    sub(r'^static void key_push\(.*\n', '')
    sub(r'^(/\*[^\n]*\*/\n)?static void back_to_lamas\(void\)\{\n(?:.*\n)*?\}\n', '')
    sub(r'^ if\(\(caller>=0x9c000.*\n', ' (void)caller;\n')
    sub(r'^ if\(!V->ready\|\|V->magic!=SYSAI_FRAME68_MAGIC.*\n', '')
    sub(r'V->width', 'P.width', need=False)
    sub(r'V->height', 'P.height', need=False)
    sub(r'BIG_SINK_BYTES', 'SINK_BYTES')
    sub(r'\*\(volatile u32 \*\)0x61020=\*\(volatile u32 \*\)0x6101c;', 'teclas_vaciar();')
    sub(r'slot_get\(SLOT_[A-Z]+,', f'hueco_leer({slot},')
    sub(r'slot_drop\(SLOT_[A-Z]+\)', f'hueco_quitar({slot})')
    sub(r'slot_put\(SLOT_[A-Z]+,', f'hueco_guardar({slot},')
    sub(r'__asm__ volatile\("sti"\);u32 out=loop\(\);__asm__ volatile\("cli"\);', 'u32 out=loop();')
    sub(r'^ if\(out>1\)\{key_push\(\(u8\)out\);key_push\(\(u8\)\(out\|0x80\)\);\}\n else if\(from_lama\)back_to_lamas\(\);\n',
        ' (void)out;(void)from_lama;\n')
    k = src.index('__attribute__((naked')
    k = src.rindex('\n', 0, k) + 1
    if src[src.rindex('\n', 0, k - 1) + 1:k].lstrip().startswith('/*'):
        k = src.rindex('\n', 0, k - 1) + 1
    src = src[:k] + f'''/* nucleo2: the lamas call it ("{name} lama"); it returns to them when it closes. */
u64 mod_main(const struct Kapi *k,const char *args){{
 if(!ventana_abrir(k))return 1;
 u64 cp=(sizeof(struct Ctx)+4095)/4096,sp=SINK_BYTES/4096;
 ctx_mem=k->alloc(cp);sink_mem=k->alloc(sp);
 if(!ctx_mem||!sink_mem){{text("{title}: sin memoria\\n");if(ctx_mem)k->free(ctx_mem,cp);if(sink_mem)k->free(sink_mem,sp);return 1;}}
 char line[64]="{name} ";u32 n={len(name) + 1};for(u32 i=0;args[i]&&n<63;i++)line[n++]=args[i];line[n]=0;
 {name}_impl(line,0);
 k->free(ctx_mem,cp);k->free(sink_mem,sp);return 0;
}}
'''
    for bad in ('V->', '0x6101c', '0x61020', '0x61100', 'FRAME_ENTRY', 'BIG_', 'MOUSE_', 'slot_', 'SLOT_', '0x95f8', 'naked'):
        assert bad not in src, f'{name}: queda {bad}'
    (R0 / f'modulos/{name}').mkdir(exist_ok=True)
    (R0 / f'modulos/{name}/{name}.c').write_text(src, encoding='utf-8')
    print(f'{name}.c adaptado')


for n in sys.argv[1:] or INFO:
    adapt(n)
