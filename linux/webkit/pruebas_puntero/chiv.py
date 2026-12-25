# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
p=Path('nucleo2/modulos/linux/linux.c'); t=p.read_bytes().decode('utf-8')
def r(a,b):
    global t
    assert t.count(a)==1,(t.count(a),a); t=t.replace(a,b)
r('	cur = i; set_proc(n->p);','	ngo++; cur = i; set_proc(n->p);')
r('static u32 hur, hur_tid,','static u64 ngo; static u32 hur, hur_tid,')
r('	i64 r = lx_sys2(nr, a1, a2, a3, a4, a5, a6);\n	if (traza_todo','	u64 g0 = ngo, l0 = lx_ticks(); i64 r = lx_sys2(nr, a1, a2, a3, a4, a5, a6); { u64 l1 = lx_ticks() - l0; if (g0 == ngo && l1 > 40) { e9("[LARGA "); e9n((u64)nr); e9(" ms "); e9n(l1); e9(" a "); e9n((u64)a1); e9(" "); e9n((u64)a2); e9(" "); e9n((u64)a3); e9(" r "); e9n((u64)r); e9("]\\n"); } }\n	if (traza_todo')
p.write_bytes(t.encode('utf-8'))
