# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Typing Chinese with pinyin (user, 2026-12-09: "cuando yo clico el chino has de crear una funcion que lea mi teclado
como si fuera chino"; "lo veo bastante deficiente" to 1,100 characters, so all of GB2312's 6,763).
Makes, in out/:
  zh.han  "SAIHAN1\\0", count N, pad; N code points (u16, sorted: the index of a character is its place here);
          N letters of 16 rows (u16, pixels from bit 15 rightwards), 16 wide, drawn from Noto Sans SC.
  zh.pin  "SAIPIN1\\0", count S, pad; S syllables {char[8] toneless, ü as v; u32 first; u32 n} sorted; then the
          candidates (u16 indices into zh.han), most used first.
Readings from Unicode's Unihan (unihan/Unihan_Readings.txt, Unicode 18.0, https://www.unicode.org/terms_of_use.html):
kHanyuPinlu (with how often each reading is used), kMandarin and kXHC1983. Read by INTERFAZ.MOD (idioma.c) and used
through include/teclado.h. Sent to the HP as Sistema/Idiomas/zh.han and zh.pin."""
import re, struct, unicodedata, sys
from pathlib import Path
import fuente

R = Path(__file__).resolve().parent
OUT = R / 'out'

# GB2312: level 1 (B0..D7, 3,755 most used) and level 2 (D8..F7, 3,008)
level = {}
for hi in range(0xB0, 0xF8):
    for lo in range(0xA1, 0xFF):
        try: ch = bytes([hi, lo]).decode('gb2312')
        except UnicodeDecodeError: continue
        level[ch] = 1 if hi < 0xD8 else 2
assert len(level) == 6763, len(level)

def plain(p):
    """Toneless pinyin, ü as v."""
    p = unicodedata.normalize('NFD', p.lower())
    p = ''.join(c for c in p if not unicodedata.combining(c) or c == '̈')
    return unicodedata.normalize('NFC', p).replace('ü', 'v').replace('ü', 'v')

score = {}   # (syllable, char) -> weight
def add(s, ch, w):
    if not re.fullmatch(r'[a-z]{1,6}', s): return
    score[(s, ch)] = max(score.get((s, ch), 0), w)
for line in (R / 'unihan' / 'Unihan_Readings.txt').read_text(encoding='utf-8').splitlines():
    if not line.startswith('U+'): continue
    cp, field, val = line.split('\t')
    ch = chr(int(cp[2:], 16))
    if ch not in level: continue
    base = 3 - level[ch]   # level 1: 2, level 2: 1
    if field == 'kHanyuPinlu':
        for m in re.finditer(r'(\S+?)\((\d+)\)', val): add(plain(m.group(1)), ch, 10 + int(m.group(2)))
    elif field == 'kMandarin':
        for i, p in enumerate(val.split()): add(plain(p), ch, base + (0.5 if i == 0 else 0))
    elif field == 'kXHC1983':
        for m in re.finditer(r':(\S+)', val):
            for p in m.group(1).split(','): add(plain(p), ch, base * 0.4)
chars = sorted(level)
index = {ch: i for i, ch in enumerate(chars)}
have = {ch for (_, ch) in score}
print('caracteres', len(chars), 'con lectura', len(have))
syl = {}
for (s, ch), w in score.items(): syl.setdefault(s, []).append((-w, level[ch], ch))
for s in syl: syl[s].sort()

r16 = fuente.raster16(''.join(chars), 'NotoSansSC.ttf', 16, 15, 13, 'normal')
han = b'SAIHAN1\0' + struct.pack('<II', len(chars), 0) + b''.join(struct.pack('<H', ord(c)) for c in chars)
han += b''.join(struct.pack('<16H', *r16[c]) for c in chars)
(OUT / 'zh.han').write_bytes(han)
names = sorted(syl)
recs, cand = b'', b''
first = 0
for s in names:
    lst = [index[ch] for _, _, ch in syl[s]]
    recs += s.encode().ljust(8, b'\0') + struct.pack('<II', first, len(lst))
    cand += struct.pack(f'<{len(lst)}H', *lst); first += len(lst)
(OUT / 'zh.pin').write_bytes(b'SAIPIN1\0' + struct.pack('<II', len(names), 0) + recs + cand)
print('silabas', len(names), 'zh.han', len(han), 'bytes; zh.pin', 16 + len(recs) + len(cand), 'bytes')
for s in ('ni', 'hao', 'wo', 'shi', 'zhong', 'guo', 'le', 'lv', 'xie'):
    print(s, ''.join(ch for _, _, ch in syl.get(s, [])[:9]))
