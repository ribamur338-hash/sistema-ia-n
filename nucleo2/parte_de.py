# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""parte_de.py hp|portatil IMAGEN.img [anotar]: the part from what that PC has to IMAGEN (hp_montar.py's or the like), or, once it answers
"instalado y verificado", the note of it (with a copy of both in out/copias). parte.py does the work (2026-12-23)."""
import sys, shutil
from pathlib import Path
R = Path(__file__).resolve().parent; pc, img = sys.argv[1], Path(sys.argv[2]).resolve(); note = 'anotar' in sys.argv
sys.argv = ['parte.py'] + (['portatil'] if pc == 'portatil' else [])
src = (R / 'parte.py').read_text(encoding='utf-8'); i = src.index("if __name__ == '__main__':")
ns = {'__file__': str(R / 'parte.py'), '__name__': 'parte'}; exec(compile(src[:i], 'parte.py', 'exec'), ns); ns['NEW'] = img
if note: ns['keep'](ns['BASE']); print('copia', ns['keep']().name); shutil.copyfile(img, ns['BASE']); print('anotado', pc)
else: ns['build']()
