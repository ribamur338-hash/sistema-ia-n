# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Adapts the old browser (web5/nav/apps/browser.c) to nucleo2 as NAV.MOD: the same browser, with its platform
lines replaced by adaptar/nav_plataforma.c (input, waits, heap, drawing its own bars, leaving to the lamas)
and adaptar/nav_entrada.c (region, engine, resume). Its includes point back at web5, so html.h, img.h and
the rest are used as they are. Writes modulos/nav/nav.c and modulos/nav/cflags.txt."""
import re
from pathlib import Path
R0 = Path(__file__).resolve().parent.parent
W = R0.parent / 'web5'
src = (W / 'nav/apps/browser.c').read_text(encoding='utf-8')


def sub(pattern, repl, need=True, count=0):
    global src
    new, n = re.subn(pattern, lambda m: repl, src, count=count, flags=re.M)
    assert n or not need, 'nav: no encontrado ' + pattern[:80]
    src = new


# Includes: back to web5, from modulos/nav.
def inc(m):
    p = m.group(1)
    if p.startswith('../include/'):
        return f'#include "../../../web5/nav/include/{p[11:]}"'
    if p.startswith('../../'):
        return f'#include "../../../web5/{p[6:]}"'
    return f'#include "../../../web5/nav/apps/{p}"'
src = re.sub(r'^#include "([^"]+)"', inc, src, flags=re.M)
sub(r'^#define D \(\(struct BrowserData \*\)0x80020000ull\)$', 'static struct BrowserData *n2_d;   /* nucleo2: its data pages come from alloc (nav_entrada.c) */\n#define D n2_d')
plat = (R0 / 'adaptar/nav_plataforma.c').read_text(encoding='utf-8')
sub(r'^static int64_t ipc\(uint64_t n,uint64_t p,uint64_t size\)\{.*$', plat)
sub(r'__asm__ volatile\("int \$0x80"\);for\(;;\)\{\}', 'n2_leave(0);')
sub(r'^__attribute__\(\(section\("\.text\.entry"\),noreturn\)\) void client75_run\(void\)\{', 'static void n2_run(void){')
# (the heap failure's exit became n2_leave(0) with the line above)
sub(r'^ for\(;;\)\{anim\(\);if\(ipc\(6,', ' n2_loop:\n for(;;){anim();if(ipc(6,', count=1)
sub(r'^ bzero\(D,sizeof\(\*D\)\);D->magic=0x31574542;', ' if(n2_resumed){D->need_draw=1;goto n2_loop;}\n bzero(D,sizeof(*D));D->magic=0x31574542;', count=1)
sub(r'  publish\(D->seq\);ipc\(8,0,0\);\n \}\n\}', '  publish(D->seq);n2_check();ipc(8,0,0);\n }\n}')
# Painting the page marks the screen to be drawn again (nav_plataforma.c, n2_present).
sub(r'^static void draw\(void\)\{', 'static void draw(void){n2_dirty=1;', count=1)
src += '\n' + (R0 / 'adaptar/nav_entrada.c').read_text(encoding='utf-8')
for bad in ('int $0x8', '0x80020000', 'client75_run'):
    assert bad not in src, 'nav: queda ' + bad
out = R0 / 'modulos/nav'
out.mkdir(exist_ok=True)
(out / 'nav.c').write_text(src, encoding='utf-8')
# NAV's own flags: the region at run time (web5/ext/n2base.h); uint64_t as unsigned long long, as the link
# table's u64; the old code's warnings not fatal.
(out / 'cflags.txt').write_text('-DNUCLEO2\n-U__UINT64_TYPE__\n-D__UINT64_TYPE__=long long unsigned int\n-U__INT64_TYPE__\n-D__INT64_TYPE__=long long int\n-w\n', encoding='utf-8')
print('nav.c adaptado')
