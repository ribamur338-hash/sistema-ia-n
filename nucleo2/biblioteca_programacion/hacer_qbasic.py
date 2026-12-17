# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Hace las dos guías de QBASIC en salida/: qbasic_guia.txt (para el usuario; la Ayuda de QBASIC la muestra) y
qbasic_avanzada.txt (para coder: la base y la referencia de todas las palabras, sacada de qb_ayuda.h)."""
import re, pathlib
aqui = pathlib.Path(__file__).resolve().parent
sal = aqui / 'salida'; sal.mkdir(exist_ok=True)
(sal / 'qbasic_guia.txt').write_bytes((aqui / 'qbasic_guia.txt').read_text(encoding='utf-8').replace('\n', '\r\n').encode('utf-8'))
src = (aqui.parent / 'modulos/qbasic/qb_ayuda.h').read_text(encoding='latin-1')
def cstr(s):      # C string with \xNN (CP437), \n, \", \\ to text
    out, i = [], 0
    while i < len(s):
        c = s[i]
        if c == '\\':
            n = s[i + 1]
            if n == 'x': out.append(bytes([int(s[i + 2:i + 4], 16)]).decode('cp437')); i += 4; continue
            out.append({'n': '\n', '"': '"', '\\': '\\', 't': '\t'}.get(n, n)); i += 2; continue
        out.append(c); i += 1
    return ''.join(out)
ent = re.findall(r'^\{"((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)"\},', src, re.M)
ref = ''.join(f'\n--- {cstr(k)}\n{cstr(v)}\n' for k, v in ent)
txt = (aqui / 'qbasic_avanzada_base.txt').read_text(encoding='utf-8') + ref
(sal / 'qbasic_avanzada.txt').write_bytes(txt.replace('\r\n', '\n').replace('\n', '\r\n').encode('utf-8'))
print(len(ent), 'palabras;', len(txt), 'caracteres en la avanzada')
