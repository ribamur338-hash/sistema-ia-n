# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""perfil.py + registro de las llamadas de mas de MS ms por hilo.   lentas.py SALIDA.img"""
import sys; from pathlib import Path
p=Path(__file__).with_name('perfil.py'); s=p.read_text(encoding='utf-8'); a="[shutil.copy(h"
s=s.replace(a,r'''b = '\ti64 r = lx_sys2(nr, a1, a2, a3, a4, a5, a6);\n'; assert c.count(b) == 1
c = c.replace(b, '\tu64 hT = lx_ticks();\n' + b + '\tif (lx_ticks() - hT > 200 && nr != 35) { e9("[L "); e9n(hT); e9(" +"); e9n(lx_ticks() - hT); e9(" p"); e9n(cp); e9(" h"); e9n(cur); e9(" nr"); e9n((u64)nr); e9(" a "); e9n((u64)a1); e9(" "); e9n((u64)a2); if (nr == 271) for (i64 k = 0; k < a2; k++) if (*(u16 *)(a1 + k * 8 + 6)) { e9(" f"); e9n(*(u32 *)(a1 + k * 8)); e9("k"); e9n(FD(*(int *)(a1 + k * 8)).kind); } e9(" = "); e9n((u64)r); e9("]\\n"); }\n')
'''+a,1)
exec(compile(s,str(p),'exec'),{'__file__':str(p),'__name__':'x'})
