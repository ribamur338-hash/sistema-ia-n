"""Monta el paquete para repartir Sistema IA Ñ con la GPL v3 (2026-12-17, usuario: «preparalo para licenciar»).
Copia trabajo_fuentes a ../Sistema_IA_N_<versión> sin la clave de servicio, sin imágenes, binarios, copias ni pruebas,
pone el aviso de autor en los archivos propios (los de terceros quedan como vienen) y añade LICENSE, AUTORES y TERCEROS.
Uso: python hacer_paquete.py [CARPETA]"""
import os, re, shutil, sys, pathlib, collections
L = pathlib.Path(__file__).resolve().parent          # trabajo_fuentes/licencia
SRC = L.parent                                       # trabajo_fuentes
VERSION = (L / 'VERSION').read_text().strip()        # súbela en cada versión que se reparta
DST = pathlib.Path(sys.argv[1]) if len(sys.argv) > 1 else SRC.parent / f'Sistema_IA_N_{VERSION}'
TEXTO = {'.c', '.h', '.S', '.s', '.py', '.sh', '.ps1', '.ld', '.md', '.txt', '.js', '.html', '.css', '.idl', '.cpp',
         '.hpp', '.y', '.l', '.inc', '.bnd', '.mk', '.json', '.cfg', '.lds'}
NOMBRES = {'Makefile', 'LICENSE', 'COPYING', 'README', 'LEEME'}
FUERA_DIR = re.compile(r'(^|/)(python_disco|linux/prueba|out_perfil|vision/(tanda1|tanda1_bajada|tanda2|tanda2_bajada|ref|pruebas)|libro/pruebas|oido/pruebas|salida_frases|programas_libres|biblioteca_programacion/salida|guardado_[^/]*|out|copias|obj|__pycache__|\.git|pruebas_qemu|tmp|registros)(/|$)')
FUERA_ARCH = {'clave.bin', 'clave_portatil.bin', 'clave.txt', 'progreso.txt'}
# Código de otros: se copia tal cual, con su licencia (ver TERCEROS.md)
TERCEROS = ('web5/js/red/', 'web5/js/descargas/', 'linux/libs/', 'linux/ns_gen/', 'linux/ns_host/', 'linux/tcc_disco/')
MARCA = re.compile(rb'SPDX-License|Copyright \([cC]\)|Copyright [0-9]|Permission is hereby granted|GNU (Lesser )?General Public|'
                   rb'Redistribution and use in source')
# Lo que se enlaza dentro de NetSurf (GPL v2 sin «o posterior») va con «GPL v2 o posterior» para poder unirse a él
V2 = ('linux/nsfb_systemai.c',)
AUTOR = 'Copyright (C) 2026 Roberto Ibañez Murillo'
AYUDA = 'Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).'
def aviso(v2):
    lic = ('la Licencia Pública General de GNU, versión 2 o (a tu elección) cualquier versión posterior' if v2 else
           'la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior')
    return [f'Sistema IA Ñ. {AUTOR}.', AYUDA,
            f'Software libre: puedes redistribuirlo y modificarlo bajo {lic}.',
            'Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.']
def con_aviso(rel, data):
    ext = os.path.splitext(rel)[1]
    lines = aviso(rel in V2)
    if ext in ('.c', '.h', '.S', '.cpp', '.hpp', '.ld', '.lds', '.js', '.css', '.idl'):
        head = ('/* ' + '\n * '.join(lines) + ' */\n').encode()
        return head + data
    if ext in ('.py', '.sh', '.ps1'):
        head = ''.join('# ' + x + '\n' for x in lines).encode()
        keep = b''
        while data.startswith(b'#!') or re.match(rb'# ?-\*- coding', data):
            nl = data.find(b'\n') + 1; keep += data[:nl]; data = data[nl:]
        return keep + head + data
    return None
K = SRC / 'web5' / 'servicio' / 'clave.bin'
CLAVE = K.read_bytes() if K.exists() else b''
K2 = K.with_name('clave_portatil.bin'); CLAVE2 = K2.read_bytes() if K2.exists() else b''
if DST.exists():
    sys.exit(f'Ya existe {DST}: bórralo o muévelo antes')
cuenta = collections.Counter(); avisos = terceros = 0; grandes = []
for root, dirs, files in os.walk(SRC):
    rel_root = pathlib.Path(root).relative_to(SRC).as_posix()
    rel_root = '' if rel_root == '.' else rel_root + '/'
    dirs[:] = [d for d in dirs if not FUERA_DIR.search(rel_root + d)]
    if not rel_root:   # restos de los primeros núcleos en la raíz: la compilación actual no los usa (17-dic)
        dirs[:] = [d for d in dirs if d not in ('src', 'web', 'tls', 'es')]
        files = [f for f in files if f not in ('http47.c', 'build_web.ps1')]
    for f in files:
        rel = rel_root + f
        if f in FUERA_ARCH or f.endswith('.espera'): continue
        ext = os.path.splitext(f)[1]
        if ext not in TEXTO and f not in NOMBRES: continue
        data = (SRC / rel).read_bytes()
        if b'\0' in data[:4096]: continue                       # binario con extensión de texto
        if CLAVE2 and (CLAVE2 in data or CLAVE2.hex().encode() in data.lower()): sys.exit('clave del portátil en ' + rel)
        if CLAVE and (CLAVE in data or CLAVE.hex().encode() in data.lower()): sys.exit('clave en ' + rel)
        ajeno = rel.startswith(TERCEROS) or MARCA.search(data[:3000])
        if ajeno: terceros += 1
        elif rel.startswith('licencia/'): pass
        else:
            n = con_aviso(rel, data)
            if n is not None: data = n; avisos += 1
        out = DST / rel; out.parent.mkdir(parents=True, exist_ok=True); out.write_bytes(data)
        cuenta[rel.split('/')[0]] += len(data)
        if len(data) > 1 << 20: grandes.append((len(data), rel))
for f in ('LICENSE', 'AUTORES.md', 'TERCEROS.md', 'README.md', 'README.en.md', 'README.fr.md', 'README.de.md', 'VERSION'):
    shutil.copy(L / f, DST / f)
shutil.copytree(L / 'capturas', DST / 'capturas')
print(f'Archivos con aviso: {avisos}; de terceros sin tocar: {terceros}')
for k, v in cuenta.most_common(): print(f'  {k}: {v >> 10} KiB')
for n, r in sorted(grandes, reverse=True)[:10]: print(f'  grande: {r} {n >> 10} KiB')
