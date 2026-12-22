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
c = c.replace(a, '\tif (c->vec == 32 && !(K->ticks() & 3)) { u64 v = c->rip | 1ull << 63 | (u64)cp << 56; for (int k = 0; k < 8; k++) __asm__ volatile("outb %%al,%%dx" :: "a"((u8)(v >> k * 8)), "d"(0xEA)); }\n' + a)
b = 'static i64 lx_sys2(i64 nr, i64 a1, i64 a2, i64 a3, i64 a4, i64 a5, i64 a6) {\n\tescape_check(); st_calls++; idle_run = 0;\n'; assert c.count(b) == 1
c = c.replace(b, r"""static u64 hx_t;
static void hx_fd(int i) { struct F *f = &FD(i); e9(" f"); e9n((u64)i); e9(":k"); e9n(f->kind); if (f->kind == F_EVENT) { e9("z"); e9n(f->size); } if (f->kind == F_PIPE) { e9("r"); e9n(f->rp ? pp[f->rp-1].n : 0); e9("/w"); e9n(f->wp ? pp[f->wp-1].n : 0); } if (f->kind == F_TCP) { e9("s"); e9n((u64)(f->sock + 1)); e9("b"); e9n(f->busy); e9("e"); e9n(f->cerr); e9("c"); e9n(f->closed); e9("p"); e9n(f->port); e9("ip"); e9n(f->ip); } }
static void hx_dump(void) {
	if (lx_ticks() - hx_t < 10000) return; hx_t = lx_ticks(); e9("[hilos\n");
	u32 c0 = cur, p0 = cp, pid0 = cur_pid;
	for (u32 i = 0; i < MAX_TH; i++) { struct T *t = &th[i]; if (t->state == T_FREE || t->state == T_DEAD) continue; set_proc(t->p);
		e9(" h"); e9n(t->tid); e9(" p"); e9n(t->p); e9(" est"); e9n(t->state); e9(" nr"); e9n((u64)hx[i].nr); e9(" a "); e9n((u64)hx[i].a[0]); e9(" "); e9n((u64)hx[i].a[1]); e9(" "); e9n((u64)hx[i].a[2]); e9(" hace "); e9n(lx_ticks() - hx[i].t); e9(" n "); e9n(hx[i].n);
		if ((hx[i].nr == 7 || hx[i].nr == 271) && t->state == T_READY) { u8 *q = (u8 *)hx[i].a[0]; for (i64 k = 0; k < hx[i].a[1] && k < 40; k++) { hx_fd(*(int *)(q + k * 8)); e9("ev"); e9n(*(u16 *)(q + k * 8 + 4)); e9("rev"); e9n(*(u16 *)(q + k * 8 + 6)); } }
		if (t->state == T_WAIT) { e9(" FUT"); e9n((u64)t->fut); e9("="); e9n(t->fut ? *t->fut : 0); e9(" until "); e9n(t->until); e9(" pend "); e9n(t->pend); e9(" mask "); e9n(t->mask); e9(" pila"); u64 *q = (u64 *)((u64 *)t->ktop)[-1]; for (u32 k = 0, j = 0; k < 600 && j < 40; k++) { u64 z = q[k]; int vi = vm_is(z) ? vm_find(z) : -1; if (vi >= 0 && vr[vi].mode == 1 && z > vr[vi].at + 4096) { e9(" "); e9n(z); j++; } } } if (i < 64 && (t->p == 1 || t->p == 2)) { e9(" ult"); for (u32 z = 1; z <= 24; z++) { struct HR *h = &hh[i][(hx[i].n + z) % 24]; if (h->nr == 228 || h->nr == 24) continue; e9(" "); e9n(h->nr); e9("("); if (h->a < 1000) e9n((u64)h->a); else e9("*"); e9(")="); if (h->r < 0) { e9("-"); e9n((u64)-h->r); } else e9n((u64)h->r); e9("@"); e9n(h->t); } } e9("\n"); }
	set_proc(p0); (void)c0; (void)pid0; e9("]\n");
}
""" + b + '\thx[cur].nr = nr; hx[cur].a[0] = a1; hx[cur].a[1] = a2; hx[cur].a[2] = a3; hx[cur].t = lx_ticks(); hx[cur].n++; if (cur < 64) { struct HR *h = &hh[cur][hx[cur].n % 24]; h->nr = (u32)nr; h->a = a1; h->b = a2; h->r = -999; h->t = lx_ticks(); } hx_dump();\n')
b = 'static void th_block(void) {\n\tfor (;;) {\n'; assert c.count(b) == 1
c = c.replace(b, 'static struct { i64 nr, a[3]; u64 t, n; } hx[MAX_TH]; static struct HR { u64 t; i64 r, a, b; u32 nr; } hh[64][24]; static void hx_dump(void);\n' + b + '\t\thx_dump();\n')
b = 'static void wait_a_bit(void) {\n'; assert c.count(b) == 1
c = c.replace(b, b + ' hx_dump();')
b = '\tif (th[cur].pend) sig_async(r);\n'; assert c.count(b) == 1
c = c.replace(b, '\tif (cur < 64) hh[cur][hx[cur].n % 24].r = r;\n\tif (pr[cp].pid == 5 && nr != 228 && nr != 9 && nr != 11 && nr != 10 && nr != 28 && nr != 13 && nr != 14 && !(nr == 271 && r == 0)) { e9("[P "); e9n(lx_ticks()); e9(" h"); e9n(th[cur].tid); e9(" "); e9n((u64)nr); e9(" "); e9n((u64)a1); e9(" "); e9n((u64)a2); e9(" "); e9n((u64)a3); e9(" = "); if (r < 0) { e9("-"); e9n((u64)-r); } else e9n((u64)r); if (nr == 2 || nr == 4 || nr == 6 || nr == 87 || nr == 86) { e9(" "); e9((const char *)a1); } e9("]\\n"); }\n\tif ((nr == 46 || nr == 47) && (pr[cp].pid == 5 || pr[cp].pid == 7) && r > 0) { const u64 *mh = (const u64 *)a2; const u64 *io = (const u64 *)mh[2]; e9(nr == 46 ? "[M> " : "[M< "); e9n(lx_ticks()); e9(" h"); e9n(th[cur].tid); e9(" fd"); e9n((u64)a1); e9(" "); e9n((u64)r); i64 q = r; for (u64 v = 0; v < mh[3] && q > 0; v++) { const u8 *b = (const u8 *)io[v * 2]; e9(" |"); for (u64 k = 0; k < io[v * 2 + 1] && k < 40 && q > 0; k++, q--) { e9(" "); e9n(b[k]); } } e9("]\\n"); }\n' + b)
[shutil.copy(h, T / h.name) for h in (N / 'modulos/linux').glob('*.h')]; (T / 'linux.c').write_bytes(c.encode('latin-1'))
for f in (N / 'modulos/linux').glob('*.txt'): (T / f.name).write_bytes(f.read_bytes())
g = {'__file__': str(N / 'build.py'), '__name__': 'perfil'}; sys.argv = ['x']; exec(compile(src, 'build', 'exec'), g)
mod = g['module'](T); P = N.parent.parent
img = bytearray((P / 'SystemAI_NUCLEO2.img').read_bytes()); K = g['KERNEL_LBA'] * 512; PK = g['PACK_LBA'] * 512
img[K:K + len(g['kernel'])] = g['kernel']
n = struct.unpack_from('<I', img, PK + 8)[0]; pk = g['parche'].build([(x, mod if x == b'LINUX.MOD' else d) for x, d in g['parche'].parse(bytes(img[PK:PK + n]))])
img[PK:PK + len(pk)] = pk; sal.write_bytes(img); print('perfil', len(mod), len(g['kernel']))
