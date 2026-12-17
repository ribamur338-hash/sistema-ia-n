# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The screen font of Inicio and the lamas (web5/frame/src/ui82_assets.h, 5 sizes, code page 437) only has the Spanish
letters é á í ó ú ñ ¿ ¡. For the languages of the flags (user, 2026-12-05) the missing accented letters are made from
the font's own pieces, so they keep its look: the acute of é/á (mirrored for the grave), the dot of i (two for the
diaeresis), the comma (cedilla), the tilde of ñ. Writes modulos/interfaz/fuente82.h (font82_sizes, font82_glyph,
font82_alpha); interfaz.c uses it instead of the asset's own. Usage: python fuente.py"""
import re
from pathlib import Path
N2 = Path(__file__).resolve().parent.parent
SRC = N2.parent / 'web5/frame/src/ui82_assets.h'
OUT = N2 / 'modulos/interfaz/fuente82.h'
s = SRC.read_text(encoding='latin-1')

def array(name):
    i = s.index(name); i = s.index('{', i) + 1; j = s.index('};', i)
    return list(map(int, re.findall(r'-?\d+', s[i:j])))

sizes = array('font82_sizes[]')
gl = array('font82_glyph[5][256]')
alpha = array('font82_alpha[]')
G = [[gl[(f * 256 + c) * 6:(f * 256 + c) * 6 + 6] for c in range(256)] for f in range(5)]   # offset, w, h, advance, dx, dy

def bitmap(f, c):
    """{(x, y): a} in font units: x from the pen, y from the glyph's top reference (dy grows down)."""
    off, w, h, adv, dx, dy = G[f][c]
    px = {}
    for j in range(h):
        for i in range(w):
            n = j * w + i; a = alpha[off + n // 2]; a = (a & 15) if n & 1 else a >> 4
            if a: px[(dx + i, dy + j)] = a
    return px

def top(px): return min(y for x, y in px)
def bottom(px): return max(y for x, y in px)
def cx(px): return (min(x for x, y in px) + max(x for x, y in px)) / 2

def extra(f, with_mark, base):
    """The pixels of with_mark that are not in base (the mark), above (or below) it."""
    a, b = bitmap(f, with_mark), bitmap(f, base)
    t = top(b)
    return {p: v for p, v in a.items() if p[1] < t - 0}

def shift(px, dx, dy): return {(x + dx, y + dy): v for (x, y), v in px.items()}
def mirror(px):
    c = cx(px); return {(round(2 * c - x), y): v for (x, y), v in px.items()}
def union(*ps):
    r = {}
    for p in ps:
        for k, v in p.items(): r[k] = max(r.get(k, 0), v)
    return r

CP = lambda ch: ch.encode('cp437')[0]

def make(f):
    new = {}
    acute = extra(f, CP('é'), CP('e'))
    tilde = extra(f, CP('ñ'), CP('n'))
    grave = mirror(acute)
    # the dot of i: the part of i above the x-height
    xtop = top(bitmap(f, CP('x')))
    dot = {p: v for p, v in bitmap(f, CP('i')).items() if p[1] < xtop - 1}
    dw = max(x for x, y in dot) - min(x for x, y in dot) + 1
    # circumflex: an acute and a grave meeting at the top
    aw = max(x for x, y in acute) - min(x for x, y in acute) + 1
    circ = union(shift(grave, -aw // 2, 0), shift(acute, aw // 2, 0))
    circ = {p: v for p, v in circ.items()}
    # the cedilla: the comma, under the letter
    comma = bitmap(f, CP(','))
    def on(base_ch, mark, raise_to_cap=False, below=False):
        b = bitmap(f, CP(base_ch))
        m = mark
        mx = cx(b) - cx(m)
        if below:
            my = bottom(b) + 1 - top(m) - 1
        else:
            gap = top(b) - (bottom(m) + 1) if not raise_to_cap else None
            if raise_to_cap:   # above a capital: the mark keeps its gap to a lowercase letter, measured from the capital's top
                lower_gap = xtop - (bottom(m) + 1)
                my = top(b) - lower_gap - (bottom(m) + 1)
            else:
                my = 0 if gap >= 1 else gap - 1
        return union(b, shift(m, round(mx), my))
    diaer = union(shift(dot, -dw, 0), shift(dot, dw, 0))
    # the marks were cut above e/n/i (x-height letters): placed as they are over x-height letters
    for ch, base, mark in [('à', 'a', grave), ('è', 'e', grave), ('ì', 'ı' if False else 'i', None), ('ò', 'o', grave), ('ù', 'u', grave),
                           ('â', 'a', circ), ('ê', 'e', circ), ('ô', 'o', circ), ('û', 'u', circ),
                           ('ä', 'a', diaer), ('ë', 'e', diaer), ('ö', 'o', diaer), ('ü', 'u', diaer)]:
        if mark is None: continue
        new[CP(ch)] = on(base, mark)
    # i with marks: the dotless stem of i under the mark
    stem = {p: v for p, v in bitmap(f, CP('i')).items() if p[1] >= xtop - 1}
    sc = cx(stem)
    for ch, mark in [('ì', grave), ('î', circ), ('ï', diaer)]:
        new[CP(ch)] = union(stem, shift(mark, round(sc - cx(mark)), 0))
    new[CP('ç')] = union(bitmap(f, CP('c')), shift(comma, round(cx(bitmap(f, CP('c'))) - cx(comma)), bottom(bitmap(f, CP('c'))) + 1 - top(comma) - 1))
    new[CP('Ç')] = union(bitmap(f, CP('C')), shift(comma, round(cx(bitmap(f, CP('C'))) - cx(comma)), bottom(bitmap(f, CP('C'))) + 1 - top(comma) - 1))
    for ch, base, mark in [('É', 'E', acute), ('Ä', 'A', diaer), ('Ö', 'O', diaer), ('Ü', 'U', diaer), ('Ñ', 'N', tilde)]:
        new[CP(ch)] = on(base, mark, raise_to_cap=True)
    return new


import unicodedata
MARKS = {'̀': 'grave', '́': 'acute', '̂': 'circ', '̃': 'tilde', '̈': 'diaer', '̧': 'cedilla'}
_pieces = {}
def pieces(f):
    """The marks of size f, cut from the font's own letters."""
    if f not in _pieces:
        acute = extra(f, CP('é'), CP('e')); grave = mirror(acute); tilde = extra(f, CP('ñ'), CP('n'))
        xtop = top(bitmap(f, CP('x')))
        dot = {p: v for p, v in bitmap(f, CP('i')).items() if p[1] < xtop - 1}
        dw = max(x for x, y in dot) - min(x for x, y in dot) + 1
        aw = max(x for x, y in acute) - min(x for x, y in acute) + 1
        _pieces[f] = dict(acute=acute, grave=grave, tilde=tilde, circ=union(shift(grave, -aw // 2, 0), shift(acute, aw // 2, 0)),
                          diaer=union(shift(dot, -dw, 0), shift(dot, dw, 0)), cedilla=bitmap(f, CP(',')), xtop=xtop,
                          stem={p: v for p, v in bitmap(f, CP('i')).items() if p[1] >= xtop - 1})
    return _pieces[f]
def compose(f, ch):
    """A Latin letter with a mark, made from the font's pieces: (pixels, advance), or None."""
    d = unicodedata.normalize('NFD', ch)
    if len(d) != 2 or d[1] not in MARKS: return None
    base, mark = d[0], MARKS[d[1]]
    try: bc = CP(base)
    except UnicodeEncodeError: return None
    if G[f][bc][3] == 0: return None
    P = pieces(f); m = P[mark]
    b = P['stem'] if base == 'i' and mark != 'cedilla' else bitmap(f, bc)
    mx = round(cx(b) - cx(m))
    if mark == 'cedilla': my = bottom(b) + 1 - top(m) - 1
    elif base.isupper(): my = top(b) - (P['xtop'] - (bottom(m) + 1)) - (bottom(m) + 1)
    else:
        gap = top(b) - (bottom(m) + 1); my = 0 if gap >= 1 else gap - 1
    return union(b, shift(m, mx, my)), G[f][bc][3]
def glyph_record(px, adv, alpha_out):
    """Packs pixels into 4-bit alpha appended to alpha_out; the Glyph82 fields."""
    x0 = min(x for x, y in px); x1 = max(x for x, y in px); y0 = min(y for x, y in px); y1 = max(y for x, y in px)
    w, h = x1 - x0 + 1, y1 - y0 + 1
    nib = [px.get((x0 + i, y0 + j), 0) for j in range(h) for i in range(w)]
    if len(nib) & 1: nib.append(0)
    off = len(alpha_out)
    alpha_out += [(nib[k] << 4) | nib[k + 1] for k in range(0, len(nib), 2)]
    return [off, w, h, adv, x0, y0]
def has(ch):
    """The base font (fuente82.h, with the letters made here) has this letter."""
    try: c = CP(ch)
    except UnicodeEncodeError: return False
    return G[0][c][3] > 0 or c in made_codes
made_codes = set(make(0).keys())   # the letters fuente82.h adds to the asset's

# ---- Letters of other scripts (Russian, Chinese): drawn from the Noto fonts (idiomas/noto, OFL) by Chrome ----
import json, subprocess, tempfile
CHROME = r'C:\Program Files\Google\Chrome\Application\chrome.exe'
NOTO = Path(__file__).resolve().parent / 'noto'
_raster = {}
def metrics(f):
    """Of the base font, size f: the baseline (bottom of x, in glyph y units) and the height of H."""
    x, h = bitmap(f, CP('x')), bitmap(f, CP('H'))
    return bottom(x) + 1, bottom(h) - top(h) + 1
def raster(chars, ttf):
    """{f: {ch: (pixels, advance)}} for chars, in the font ttf, scaled so H is as tall as the base font's."""
    chars = ''.join(sorted(set(chars)))
    cache = Path(__file__).resolve().parent / 'out' / f'raster_{Path(ttf).stem}.json'
    have = json.loads(cache.read_text(encoding='utf-8')) if cache.exists() else {}
    need = [c for c in chars if c not in have.get('0', {})]
    if need:
        sizes = [metrics(f) for f in range(5)]
        page = '''<!DOCTYPE html><meta charset="utf-8"><body><pre id="o"></pre><script>
const font = new FontFace('noto', 'url(%s)');
font.load().then(f => { document.fonts.add(f);
  const sizes = %s, chars = %s, out = {};
  const cv = document.createElement('canvas'); cv.width = 160; cv.height = 160; const g = cv.getContext('2d', {willReadFrequently: true});
  sizes.forEach(([base, capH], fi) => {
    g.font = '100px noto'; const h100 = g.measureText('H').actualBoundingBoxAscent; const px = 100 * capH / h100;
    g.font = px + 'px noto'; out[fi] = {};
    for (const ch of chars) {
      g.clearRect(0, 0, 160, 160); g.fillStyle = '#000'; g.fillText(ch, 40, 110);
      const d = g.getImageData(0, 0, 160, 160).data, pts = [];
      for (let y = 0; y < 160; y++) for (let x = 0; x < 160; x++) { const a = Math.round(d[(y * 160 + x) * 4 + 3] / 17); if (a) pts.push([x - 40, y - 110 + base, a]); }
      out[fi][ch] = [Math.round(g.measureText(ch).width), pts];
    }
  });
  document.getElementById('o').textContent = JSON.stringify(out);
});
</script>''' % ((NOTO / ttf).as_uri(), json.dumps(sizes), json.dumps(need, ensure_ascii=False))
        with tempfile.TemporaryDirectory() as td:
            hp = Path(td) / 'r.html'; hp.write_text(page, encoding='utf-8')
            r = subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--allow-file-access-from-files', '--virtual-time-budget=60000',
                                f'--user-data-dir={td}\\perfil', '--dump-dom', hp.as_uri()], capture_output=True, timeout=600)
        dom = r.stdout.decode('utf-8')
        i = dom.index('<pre id="o">') + len('<pre id="o">'); j = dom.index('</pre>', i)
        import html
        got = json.loads(html.unescape(dom[i:j]))
        for k, v in got.items(): have.setdefault(k, {}).update(v)
        cache.write_text(json.dumps(have, ensure_ascii=False), encoding='utf-8')
    res = {}
    for f in range(5):
        res[f] = {}
        for c in chars:
            adv, pts = have[str(f)][c]
            res[f][c] = ({(x, y): a for x, y, a in pts} or {(0, 0): 0}, adv)
    return res

def main():
    out_glyph = [row[:] for row in [g for fg in G for g in fg]]
    out_alpha = alpha[:]
    made = []
    for f in range(5):
        for c, px in make(f).items():
            assert G[f][c][3] == 0, (f, hex(c))
            base_adv = None
            x0 = min(x for x, y in px); x1 = max(x for x, y in px); y0 = min(y for x, y in px); y1 = max(y for x, y in px)
            w, h = x1 - x0 + 1, y1 - y0 + 1
            nib = [px.get((x0 + i, y0 + j), 0) for j in range(h) for i in range(w)]
            if len(nib) & 1: nib.append(0)
            off = len(out_alpha)
            out_alpha += [(nib[k] << 4) | nib[k + 1] for k in range(0, len(nib), 2)]
            # advance: the base letter's
            ch = bytes([c]).decode('cp437')
            base = {'à': 'a', 'â': 'a', 'ä': 'a', 'è': 'e', 'ê': 'e', 'ë': 'e', 'ì': 'i', 'î': 'i', 'ï': 'i', 'ò': 'o', 'ô': 'o', 'ö': 'o',
                    'ù': 'u', 'û': 'u', 'ü': 'u', 'ç': 'c', 'Ç': 'C', 'É': 'E', 'Ä': 'A', 'Ö': 'O', 'Ü': 'U', 'Ñ': 'N'}[ch]
            adv = G[f][CP(base)][3]
            out_glyph[f * 256 + c] = [off, w, h, adv, x0, y0]
            if f == 0: made.append(ch)
    assert len(out_alpha) < 1 << 32
    def rows(vals, per=24): return ',\n'.join(','.join(map(str, vals[i:i + per])) for i in range(0, len(vals), per))
    text = ['/* Made by nucleo2/idiomas/fuente.py from web5/frame/src/ui82_assets.h: the same font with the accented letters',
            ' * of English, French and German added from its own pieces. */',
            'static const u16 font82_sizes[]={' + ','.join(map(str, sizes)) + '};',
            'static const struct Glyph82 font82_glyph[5][256]={',
            ',\n'.join('{' + ',\n'.join('{' + ','.join(map(str, g)) + '}' for g in out_glyph[f * 256:(f + 1) * 256]) + '}' for f in range(5)) + '};',
            'static const u8 font82_alpha[]={', rows(out_alpha) + '};', '']
    OUT.write_text('\n'.join(text), encoding='ascii')
    print(OUT.name, 'letras nuevas:', ''.join(made), len(out_alpha) - len(alpha), 'bytes mas')


if __name__ == "__main__":
    main()

# ---- The windows' 8x16 font (the BIOS one): letters it lacks, one bit per pixel ----
def raster16(chars, ttf, cell, size, baseline, weight='bold'):
    """{ch: [16 rows, pixels from bit 15 rightwards]} drawn from the font ttf in a cell 8 or 16 wide."""
    chars = ''.join(sorted(set(chars)))
    cache = Path(__file__).resolve().parent / 'out' / f'r16_{Path(ttf).stem}_{cell}_{size}_{baseline}_{weight}_fit2.json'
    have = json.loads(cache.read_text(encoding='utf-8')) if cache.exists() else {}
    need = [c for c in chars if c not in have]
    if need:
        page = '''<!DOCTYPE html><meta charset="utf-8"><body><pre id="o"></pre><script>
const font = new FontFace('noto', 'url(%s)');
font.load().then(f => { document.fonts.add(f);
  const chars = %s, out = {}, cell = %d;
  const cv = document.createElement('canvas'); cv.width = 64; cv.height = 32; const g = cv.getContext('2d', {willReadFrequently: true});
  g.font = '%s %dpx noto'; g.fillStyle = '#000';
  for (const ch of chars) {
    g.clearRect(0, 0, 64, 32);
    g.fillText(ch, 8, %d);   /* the ink's width, measured on the pixels */
    let d0 = g.getImageData(0, 0, 64, 32).data, x0 = 64, x1 = -1;
    for (let y = 0; y < 32; y++) for (let x = 0; x < 64; x++) if (d0[(y * 64 + x) * 4 + 3] >= 110) { if (x < x0) x0 = x; if (x > x1) x1 = x; }
    g.clearRect(0, 0, 64, 32);
    const m = {actualBoundingBoxLeft: 8 - x0}, w = x1 >= x0 ? x1 - x0 + 1 : 1;
    const sc = Math.min(1, (cell - (cell == 8 ? 1 : 0)) / w);   /* a letter wider than the cell is narrowed to fit */
    g.setTransform(sc, 0, 0, 1, 0, 0);
    g.fillText(ch, ((cell - w * sc) / 2) / sc + m.actualBoundingBoxLeft, %d);
    g.setTransform(1, 0, 0, 1, 0, 0);
    const d = g.getImageData(0, 0, 64, 32).data, rows = [];
    for (let y = 0; y < 16; y++) { let r = 0; for (let x = 0; x < cell; x++) if (d[(y * 64 + x) * 4 + 3] >= 110) r |= 0x8000 >> x; rows.push(r); }
    out[ch] = rows;
  }
  document.getElementById('o').textContent = JSON.stringify(out);
});
</script>''' % ((NOTO / ttf).as_uri(), json.dumps(need, ensure_ascii=False), cell, weight, size, baseline, baseline)
        with tempfile.TemporaryDirectory() as td:
            hp = Path(td) / 'r.html'; hp.write_text(page, encoding='utf-8')
            r = subprocess.run([CHROME, '--headless=new', '--disable-gpu', '--allow-file-access-from-files', '--virtual-time-budget=60000',
                                f'--user-data-dir={td}/perfil', '--dump-dom', hp.as_uri()], capture_output=True, timeout=600)
        dom = r.stdout.decode('utf-8')
        i = dom.index('<pre id="o">') + len('<pre id="o">'); j = dom.index('</pre>', i)
        import html
        have.update(json.loads(html.unescape(dom[i:j])))
        cache.write_text(json.dumps(have, ensure_ascii=False), encoding='utf-8')
    return {c: have[c] for c in chars}

def show16(rows, cell):
    return '\n'.join(''.join('#' if r & (0x8000 >> x) else '.' for x in range(cell)) for r in rows)
