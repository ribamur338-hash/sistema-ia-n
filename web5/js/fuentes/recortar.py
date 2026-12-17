# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Cuts the DejaVu fonts (editor/descargas/dejavu, free licence) down to the characters of Windows-1252 plus Cyrillic and Greek,
without hinting, for the browser (js/fuente.c). Writes js/fuentes/F0.ttf .. F6.ttf and fuentes.S.
Needs fontTools (a scratch venv on the Lenovo)."""
from pathlib import Path
from fontTools import subset
from fontTools.ttLib import TTFont
R = Path(__file__).resolve().parent
SRC = R.parents[1] / 'editor/descargas/dejavu'
NAMES = ['DejaVuSans.ttf', 'DejaVuSans-Bold.ttf', 'DejaVuSerif.ttf', 'DejaVuSerif-Bold.ttf', 'DejaVuSansMono.ttf', 'DejaVuSans-Oblique.ttf', 'DejaVuSerif-Italic.ttf']
cps = set(range(0x20, 0x7F)) | set(range(0xA0, 0x100))
for b in range(0x80, 0xA0):
    try: cps.add(ord(bytes([b]).decode('cp1252')))
    except UnicodeDecodeError: pass
cps.add(0xFFFD)
# Cyrillic and Greek (2026-11-13): written as two bytes, prefix + letter (js/fuente.h FU_PRE_*).
cps |= set(range(0x0400, 0x04C0)) | set(range(0x0370, 0x0400))
o = subset.Options(); o.hinting = False; o.layout_features = []; o.name_IDs = []; o.notdef_outline = True; o.glyph_names = False
o.drop_tables += ['GPOS', 'GSUB', 'GDEF', 'kern', 'FFTM', 'DSIG', 'gasp', 'prep', 'fpgm', 'cvt ']
asm = ['.section .rodata', '.p2align 4']
for i, n in enumerate(NAMES):
    f = TTFont(SRC / n); s = subset.Subsetter(o); s.populate(unicodes=cps); s.subset(f)
    out = R / f'F{i}.ttf'; f.save(out); print(n, '->', out.name, out.stat().st_size, 'bytes')
    asm += [f'.globl fu_font{i}', f'fu_font{i}:', f'.incbin "fuentes/F{i}.ttf"', '.p2align 4']
asm += ['.globl fu_font_end', 'fu_font_end:']
(R / 'fuentes.S').write_text('\n'.join(asm) + '\n')
