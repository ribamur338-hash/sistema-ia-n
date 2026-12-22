# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Imagen de pruebas (solo QEMU) con perfil: el reloj del núcleo manda cada 4 ms el RIP interrumpido al puerto 0xEA y
LINUX.MOD dice dónde queda cada biblioteca.   perfil.py SALIDA.img [linux.c]      No toca la imagen buena."""
import sys, re, struct
from pathlib import Path
N = Path(__file__).resolve().parents[2] / 'nucleo2'; sal = Path(sys.argv[1]); lc = Path(sys.argv[2]) if len(sys.argv) > 2 else N / 'modulos/linux/linux.c'
src = (N / 'build.py').read_text(encoding='utf-8'); src = src[:src.index('\nmods = []\n')].replace("OUT = R / 'out'", "OUT = R / 'out_perfil'")
W = N / 'out_perfil'; T = W / 'modulos/linux'; (W / 'fuente').mkdir(parents=True, exist_ok=True); import shutil; shutil.copytree(N / 'include', W / 'include', dirs_exist_ok=True); T.mkdir(parents=True, exist_ok=True)
k = (N / 'kernel/kernel.S').read_text(encoding='utf-8'); a = '\tpushq %rdi\n\tcall account_tick '
assert k.count(a) == 1
k = k.replace(a, '''\ttestb $3, ticks(%rip)
\tjnz 77f
\tmovq 136(%rdi), %rax
\tmovw $0xEA, %dx
\tmovl $8, %ecx
76:\toutb %al, %dx
\tshrq $8, %rax
\tdecl %ecx
\tjnz 76b
77:
''' + a)
(W / 'fuente/kernel.S').write_text(k, encoding='utf-8')
src = src.replace("R / 'kernel/kernel.S'", "OUT / 'fuente/kernel.S'")
c = lc.read_bytes().decode('latin-1')
a = '\tif (prot_mode(prot) != 2) prot_set(p, pages, prot_mode(prot));   /* 2026-12-12'; assert c.count(a) == 1
c = c.replace(a, '\tif (!(flags & 0x20)) { e9("[mapa "); e9n(p); e9(" "); e9n(n); e9(" "); e9n(off); e9(" "); e9n(pr[cp].pid); e9(" "); e9(FD(f).name); e9("]\\n"); }\n' + a)
a = '\te9("[linux: teclado ")'
if a not in c: m = re.search(r'\n(\t+)(?=[^\n]*\[linux: teclado)', c); i = m.end(); c = c[:i] + 'e9("[base "); e9n((u64)(void *)sys_mmap); e9("]\\n"); ' + c[i:]
else: c = c.replace(a, '\te9("[base "); e9n((u64)(void *)sys_mmap); e9("]\\n");' + a, 1)
b = "\t\tif (!vm_lend(p, (u64)FD(f).data + off, k, prot_mode(prot))) {"; M = '{ e9("[mapa "); e9n(p); e9(" "); e9n(n); e9(" "); e9n(off); e9(" "); e9n(pr[cp].pid); e9(" "); e9(FD(f).name); e9("]\\n"); }\n'
if b in c: c = c.replace(b, '\t\t' + M + b)
b = 'err = elf_load(ie, &ibase, &ip, &ientry, &in, none);'; assert c.count(b) == 1
c = c.replace(b, b + ' e9("[mapa "); e9n(ibase); e9(" 700000 0 "); e9n(pr[cp].pid); e9(" "); e9(interp); e9("]\\n");')
a = '\tlx_callvec(c->vec); idle_run = 0;\n'; assert c.count(a) == 1
c = c.replace(a, '\tif (c->vec == 32 && !(K->ticks() & 3)) { u64 v = c->rip | 1ull << 63 | (u64)cp << 56 | (u64)(u8)cur << 48; for (int k = 0; k < 8; k++) __asm__ volatile("outb %%al,%%dx" :: "a"((u8)(v >> k * 8)), "d"(0xEA)); }\n' + a)
[shutil.copy(h, T / h.name) for h in (N / 'modulos/linux').glob('*.h')]; (T / 'linux.c').write_bytes(c.encode('latin-1'))
for f in (N / 'modulos/linux').glob('*.txt'): (T / f.name).write_bytes(f.read_bytes())
g = {'__file__': str(N / 'build.py'), '__name__': 'perfil'}; sys.argv = ['x']; exec(compile(src, 'build', 'exec'), g)
mod = g['module'](T); P = N.parent.parent
img = bytearray((P / 'SystemAI_NUCLEO2.img').read_bytes()); K = g['KERNEL_LBA'] * 512; PK = g['PACK_LBA'] * 512
img[K:K + len(g['kernel'])] = g['kernel']
n = struct.unpack_from('<I', img, PK + 8)[0]; pk = g['parche'].build([(x, mod if x == b'LINUX.MOD' else d) for x, d in g['parche'].parse(bytes(img[PK:PK + n]))])
img[PK:PK + len(pk)] = pk; sal.write_bytes(img); print('perfil', len(mod), len(g['kernel']))
