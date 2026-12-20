# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# order: what is new for the HP (the web browser's libraries are already in usr/lib)
from pathlib import Path
H=Path(r'C:/Users/User/Desktop/imagen systemai/trabajo_fuentes/linux'); O=H/'python_disco'
for p in sorted(O.rglob('*')):
    if not p.is_file(): continue
    r=p.relative_to(O).as_posix()
    if r=='bin/python3': d='python/py'
    elif r.startswith('lib/lib'):
        if not r.startswith(('lib/libpython','lib/libmpdec','lib/libcrypto','lib/libssl')): continue
        d='usr/'+r
    else: d='python/'+r
    print(f'{p.as_posix()}={d}')
print(f'{(H/"pruebas/prueba.py").as_posix()}=python/prueba.py')
