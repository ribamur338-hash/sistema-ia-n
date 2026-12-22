# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""compat/valores.h: the numbers of the 802.11 standard, nl80211 and PCI that rtw89 uses, read from the reference headers of
the same Linux version (herramientas_systemai/wifi_interno/ref); only names and values, for those compat/ does not have."""
import re, sys
from pathlib import Path
H = Path(__file__).parent; R = Path(r'C:\Users\User\herramientas_systemai\wifi_interno\ref')
strip = lambda t: re.sub(r'//[^\n]*', '', re.sub(r'/\*.*?\*/', ' ', t, flags=re.S)).replace('\\\n', ' ')
ref = {}; enums = {}
for f in sorted(R.glob('*.h')):
    t = strip(f.read_text('utf-8', 'replace'))
    for m in re.finditer(r'^#[ \t]*define[ \t]+(\w+)[ \t]+(\S[^\n]*)$', t, re.M): ref.setdefault(m[1], m[2].strip())
    for m in re.finditer(r'\benum\s+(\w+)?\s*\{([^{}]*)\}', t):
        items = []; prev = None; body = re.sub(r'^\s*#[^\n]*$', '', m[2], flags=re.M)
        for it in body.split(','):
            it = it.strip()
            if not it: continue
            n, _, v = it.partition('='); n = n.strip(); v = v.strip()
            if not re.fullmatch(r'\w+', n): continue
            v = v or (f'({prev} + 1)' if prev else '0'); items.append((n, v)); prev = n; ref.setdefault(n, v)
        if m[1]: enums.setdefault(m[1], items)
mine = '\n'.join(strip(p.read_text('utf-8')) for p in (H / 'compat').glob('*.h') if p.name != 'valores.h')
have = set(re.findall(r'#\s*define\s+(\w+)', mine)); have_enum = set(re.findall(r'\benum\s+(\w+)\s*\{', mine))
for m in re.finditer(r'\benum\s+\w*\s*\{([^{}]*)\}', mine): have |= {x.split('=')[0].strip() for x in m[1].split(',')}
src = '\n'.join(strip(p.read_text('utf-8')) for p in (H / 'rtw89').glob('*.[ch]')); own = set(re.findall(r'#\s*define\s+(\w+)', src))
for m in re.finditer(r'\benum\s+\w*\s*\{([^{}]*)\}', src): own |= {x.split('=')[0].strip() for x in m[1].split(',')}
words = set(re.findall(r'\b[A-Z][A-Z0-9_a-z]{3,}\b', src + mine)) - own - have
out = []; done = set(have) | own; in_enum = set()
use_enum = [e for e in enums if e not in have_enum and re.search(r'\benum\s+' + e + r'\b', src + mine)]
for e in use_enum: in_enum |= {n for n, _ in enums[e]}
def need(n):
    if n in done or n not in ref or n in in_enum: return
    done.add(n); v = ref[n]
    for w in re.findall(r'\b[A-Za-z_]\w+\b', v): need(w)
    out.append(f'#define {n} {v}')
for n in sorted(words): need(n)
els = []
for e in use_enum:
    its = [(n, v) for n, v in enums[e] if n not in have]
    for n, v in its:
        for w in re.findall(r'\b[A-Za-z_]\w+\b', v): need(w)
    els.append(f'enum {e} {{ ' + ', '.join(f'{n} = {v}' for n, v in its) + ' };')
(H / 'compat/valores.h').write_text('/* Made by valores.py: names and values only. */\n#ifndef WIFI2_VALORES_H\n#define WIFI2_VALORES_H\n' + '\n'.join(out + els) + '\n#endif\n', 'utf-8', newline='\n')
print(len(out), 'constantes,', len(els), 'enumeraciones')
