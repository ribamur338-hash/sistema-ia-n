# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import sys, re, struct, bisect, collections, subprocess
t = open(sys.argv[1], encoding='utf-8', errors='replace').read(); d = open('prueba/perfil.bin', 'rb').read(); n = len(d) // 8
v = struct.unpack(f'<{n}Q', d[:n * 8]); a, b = (float(x) for x in (sys.argv[2].split('-') if len(sys.argv) > 2 else (0, 1))); v = v[int(n * a):int(n * b)]
nm = r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin\llvm-nm.exe'
def syms(f, *o): return sorted((int(l.split()[0], 16), l.split()[2]) for l in subprocess.run([nm, *o, f], capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3 and l.split()[1].lower() in 'tw')
ls = syms('../nucleo2/out_perfil/linux.elf'); kS = syms('../nucleo2/out_perfil/kernel.elf')
base = int(re.search(r'\[base (\d+)\]', t)[1]) - dict((y, x) for x, y in ls)['sys_mmap']
fin = base + int(subprocess.run([nm, '../nucleo2/out_perfil/linux.elf'], capture_output=True, text=True).stdout.split(' NO ')[0].split()[-1], 16) if ' NO ' in subprocess.run([nm, '../nucleo2/out_perfil/linux.elf'], capture_output=True, text=True).stdout else base + max(x for x, y in ls) + 0x1000
m = sorted((int(x[0]), int(x[1]), int(x[2]), x[3], x[4].split('/')[-1]) for x in re.findall(r'\[mapa (\d+) (\d+) (\d+) (\d+) ([^\]]+)\]', t)); ini = [x[0] for x in m]
q = lambda s, r: s[max(0, bisect.bisect(s, (r, '~')) - 1)][1]
c, g, f = collections.Counter(), collections.Counter(), collections.Counter()
pr = collections.Counter(); H = collections.Counter(); U = collections.Counter()
for r in v:
    if r >> 63:
        p = r >> 56 & 127; h = r >> 48 & 255; H[(p, h)] += 1; r &= (1 << 48) - 1; i = bisect.bisect(ini, r) - 1; z = 'generado/otro'
        if i >= 0 and r < m[i][0] + m[i][1]: z = m[i][4]; U[(z, r - m[i][0] + m[i][2])] += 1
        else: U[(z, r)] += 1
        c[f'PROGRAMA p{p} {z}'] += 1; continue
    if base <= r < fin and q(ls, r - base) == 'lx_callvec': continue
    if 0x100000 <= r < 0x110000: z = 'nucleo'; f['nucleo ' + q(kS, r)] += 1
    elif base <= r < fin: z = 'LINUX.MOD'; f['LINUX.MOD ' + q(ls, r - base)] += 1
    else:
        i = bisect.bisect(ini, r) - 1
        if i >= 0 and r < m[i][0] + m[i][1]: z = f'p{m[i][3]} {m[i][4]}'
        elif r >= 1 << 39: z = 'codigo generado'
        else: z = f'otro {r >> 20:x}MB'
    c[z] += 1
N = sum(c.values()); print(N, 'muestras')
for k, x in c.most_common(24): print(f'{100 * x / N:5.1f}% {k}')
print()
for k, x in f.most_common(28): print(f'{100 * x / N:5.1f}% {k}')

print()
for (z, a), x in U.most_common(25): print(f'{100 * x / N:5.1f}% {z} {a:#x}')
R = r'C:\Users\User\herramientas_systemai\webkit\raiz'
import os
rut = {x[4].split('/')[-1]: x[4] for x in re.findall(r'\[mapa (\d+) (\d+) (\d+) (\d+) ([^\]]+)\]', t)}; G = collections.Counter(); sy = {}
for (z, a), x in U.items():
    if z not in rut: G[(z, '?')] += x; continue
    if z not in sy:
        f = os.path.join(R, rut[z].lstrip('/')); sy[z] = [l for l in syms(f, '-D')] if os.path.exists(f) else []
    G[(z, q(sy[z], a) if sy[z] else '-')] += x
print()
for (z, n), x in G.most_common(45): print(f'{100 * x / N:5.1f}% {z} {n[:110]}')
print('hilos', [(f'p{a} h{b}', f'{100 * x / N:.1f}%') for (a, b), x in H.most_common(12)])
print('marcas', len(v))
