# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Fuentes libres de Google Fonts (licencias OFL/Apache) para el editor de SYSTEM AI (autorizado por el usuario
# el 27-nov). Cada variante se pide recortada a Latin-1 (el texto del editor) con el parámetro text=, lo que
# deja archivos de 20-60 KB. Salida: descargas/google/<Familia>-<Estilo>.ttf (espacios -> _).
import re, sys, time, urllib.parse, urllib.request
from pathlib import Path

OUT = Path(__file__).parent / 'descargas' / 'google'
OUT.mkdir(parents=True, exist_ok=True)
UA = {'User-Agent': 'Mozilla/4.0'}
TEXT = ''.join(chr(c) for c in list(range(0x20, 0x7f)) + list(range(0xa0, 0x100)))
FAMILIES = [
    'Roboto', 'Open Sans', 'Lato', 'Montserrat', 'Merriweather', 'Playfair Display', 'Lora', 'PT Serif', 'PT Sans',
    'Noto Sans', 'Noto Serif', 'Source Sans 3', 'Raleway', 'Ubuntu', 'Oswald', 'Nunito', 'Poppins',
    'Libre Baskerville', 'Crimson Text', 'EB Garamond', 'Courier Prime', 'Inconsolata', 'Fira Mono', 'Comic Neue',
    'Lobster', 'Pacifico', 'Dancing Script', 'Caveat', 'Indie Flower', 'Special Elite', 'Bebas Neue', 'Cinzel',
    'Arimo', 'Tinos', 'Cousine', 'Carlito', 'Caladea', 'Quicksand', 'Josefin Sans', 'Abril Fatface',
]
STYLES = [('Regular', '400'), ('Bold', '700'), ('Italic', '400italic'), ('BoldItalic', '700italic')]


def get(url):
    for t in range(3):
        try:
            return urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=30).read()
        except urllib.error.HTTPError as e:
            if e.code == 400:
                return None
            time.sleep(1)
        except Exception:
            time.sleep(1)
    return None


total = 0
for fam in FAMILIES:
    got = []
    for name, w in STYLES:
        dst = OUT / f"{fam.replace(' ', '_')}-{name}.ttf"
        if dst.exists():
            got.append(name); total += dst.stat().st_size; continue
        css = get('https://fonts.googleapis.com/css?family=' + urllib.parse.quote(fam) + ':' + w + '&text=' + urllib.parse.quote(TEXT))
        if not css:
            continue
        css = css.decode()
        # A missing weight comes back as the nearest one: only the exact weight and style are kept.
        if f'font-weight: {w[:3]}' not in css or (('italic' in w) != ('font-style: italic' in css)):
            continue
        m = re.search(r'url\((https://[^)]+)\)', css)
        data = get(m.group(1)) if m else None
        if not data or data[:4] not in (b'\0\1\0\0', b'true', b'OTTO'):
            continue
        dst.write_bytes(data); got.append(name); total += len(data)
    print(fam, got, flush=True)
print('total', total)
