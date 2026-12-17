# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""A QEMU system like the HP's with today's modules: SystemAI_WEB13.img, the pack modulos/paquete.bin and
js/JS.BIN in their places on the disk. Nothing in the project changes.
  imagen_prueba.py SALIDA.img"""
import sys
from pathlib import Path
R = Path(__file__).resolve().parents[1]
img = bytearray((R.parents[1] / 'SystemAI_WEB13.img').read_bytes())
pack = (R / 'modulos/paquete.bin').read_bytes()
js = (R / 'js/JS.BIN').read_bytes()
assert len(pack) <= 983040 and len(js) <= 0x300000
img[0x1200000:0x1200000 + 983040] = pack.ljust(983040, b'\0')
img[0x1400000:0x1400000 + len(js)] = js
Path(sys.argv[1]).write_bytes(img)
print('imagen', sys.argv[1], 'paquete', len(pack), 'JS.BIN', len(js))
