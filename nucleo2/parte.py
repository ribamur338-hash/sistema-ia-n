# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Update by parts (user, 2026-11-19: "haz el instalador por partes, para que se use cada vez que se haga una
modificacion"). The HP gets only the 16 KiB blocks of the system area that changed since what it has installed.

  parte.py              builds SystemAI_PARTES.img from SystemAI_NUCLEO2.img against out/instalado.img
  parte.py instalado    the user installed it: SystemAI_NUCLEO2.img becomes the new out/instalado.img
  parte.py volver HASH  back to a version that was installed: its image (out/copias/HASH.zip) is SystemAI_NUCLEO2.img
                        again and the part to it is built; its sources are in the same zip, under fuentes/
  parte.py base FILE    sets out/instalado.img from a system image the HP is known to have
  parte.py datos LISTA  the same part, and the files of LISTA (lines ORIGIN=NAME) added to the data disk (2026-12-15)

  parte.py portatil [instalado | datos LISTA]   the same for the laptop (2026-12-22): SystemAI_UEFI.img against
                        out/instalado_portatil.img -> SystemAI_PARTES_PORTATIL.img; lenovo.py partes --portatil sends it

The installer (web5/inst/inst.S, -DPARTS) first checks every block on the HP is the old one (or already the new
one); if the HP is on another version it writes nothing."""
import hashlib, shutil, struct, subprocess, sys, zipfile
from pathlib import Path

R = Path(__file__).resolve().parent
P = R.parents[1]                      # imagen systemai
NEW = P / 'SystemAI_NUCLEO2.img'
BASE = R / 'out' / 'instalado.img'
OUT = P / 'SystemAI_PARTES.img'
INST = R.parent / 'web5' / 'inst'
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
if sys.argv[1:2] == ['portatil']:
    del sys.argv[1]
    NEW, BASE, OUT = P / 'SystemAI_UEFI.img', R / 'out' / 'instalado_portatil.img', P / 'SystemAI_PARTES_PORTATIL.img'
CHUNK = 32 * 512
SYSTEM = 65536 * 512


def with_data_entry(img):
    """As web5/inst/build.ps1: the second partition entry, the data partition, type 0xDB."""
    img = bytearray(img)
    assert len(img) == SYSTEM, 'tamano del sistema'
    e = bytes([0x00, 0xFE, 0xFF, 0xFF, 0xDB, 0xFE, 0xFF, 0xFF]) + struct.pack('<II', 65536, 488397168 - 65536)
    assert not any(img[0x1CE:0x1DE]), 'entrada 2 ocupada'
    img[0x1CE:0x1DE] = e
    return bytes(img)


def csum(block):
    h = 0
    for (v,) in struct.iter_unpack('<I', block):
        h = (((h << 5) | (h >> 27)) & 0xffffffff)
        h = (h + v) & 0xffffffff
    return h


def installer(datos=False):
    o = INST / 'inst_partes.o'
    b = INST / 'inst_partes.bin'
    subprocess.run([B / 'clang.exe', '--target=i386-none-elf', '-Wa,--defsym,UPDATE=1', '-Wa,--defsym,PARTS=1', *(['-Wa,--defsym,DATOS=1'] if datos else []),
                    '-c', INST / 'inst.S', '-o', o], check=True)
    subprocess.run([B / 'ld.lld.exe', '-m', 'elf_i386', '--image-base=0', '-Ttext=0x7c00', '-e', '_start',
                    '--oformat=binary', o, '-o', b], check=True)
    code = b.read_bytes()
    assert len(code) <= 17 * 512, f'instalador demasiado grande: {len(code)}'
    return code


DATOS_USB = 0x20000


def data_files(lista):
    """Header, entries and data for -DDATOS (web5/inst/inst.S): names new to the disk; the installer leaves alone
    any name the HP already has."""
    files = []
    for line in Path(lista).read_text(encoding='utf-8').splitlines():
        if not line.strip():
            continue
        src, _, name = line.rpartition('=')
        assert 0 < len(name.encode()) <= 95, name
        files.append((Path(src), name))
    assert 0 < len(files) <= 256 and len({n for _, n in files}) == len(files)
    entries, blob = b'', bytearray()
    for src, name in files:
        d = src.read_bytes()
        entries += name.encode().ljust(96, b'\0') + struct.pack('<QQI', len(blob) // 512, len(d), 1).ljust(32, b'\0')
        blob += d + bytes(-len(d) % 512)
    blob += bytes(-len(blob) % (32 * 512))
    head = (b'SAIDATOS' + struct.pack('<II', len(files), len(blob) // 512)).ljust(512, b'\0')
    print(f'Datos: {len(files)} archivos, {len(blob) >> 20} MiB')
    return head + entries.ljust(64 * 512, b'\0') + bytes(blob)


def build(lista=None):
    if not BASE.exists():
        sys.exit('Falta out/instalado.img: lo que tiene el HP (parte.py base ARCHIVO)')
    old, new = with_data_entry(BASE.read_bytes()), with_data_entry(NEW.read_bytes())
    blocks = [i for i in range(SYSTEM // CHUNK) if old[i * CHUNK:(i + 1) * CHUNK] != new[i * CHUNK:(i + 1) * CHUNK]]
    if not blocks:
        sys.exit('No hay cambios: el HP ya tiene esta version')
    blocks = [i for i in blocks if i] + [i for i in blocks if not i]   # the boot sector last
    assert len(blocks) <= 2048
    assert all((i + 1) * CHUNK <= 65535 * 512 for i in blocks), 'el bloque de la clave no viaja'
    head = (b'SAIPARTE' + struct.pack('<I', len(blocks))).ljust(512, b'\0')
    table = b''.join(struct.pack('<III', i, csum(old[i * CHUNK:(i + 1) * CHUNK]), csum(new[i * CHUNK:(i + 1) * CHUNK])) for i in blocks)
    table = table.ljust(63 * 512, b'\0')
    data = b''.join(new[i * CHUNK:(i + 1) * CHUNK] for i in blocks)
    code = installer(bool(lista))
    img = code.ljust(2048 * 512, b'\0') + head + table + data
    if lista:
        img = img.ljust(DATOS_USB * 512, b'\0') + data_files(lista)
    OUT.write_bytes(img)
    names = changed_modules(old, new)
    print(f'{len(blocks)} bloques de 16 KiB ({len(blocks) * 16} KiB) de {SYSTEM // CHUNK}')
    if names:
        print('Cambia: ' + ', '.join(names))
    print(f'{OUT.name}: {len(img)} bytes, SHA-256 {hashlib.sha256(img).hexdigest().upper()}')


def changed_modules(old, new):
    sys.path.insert(0, str(R.parent / 'web5' / 'servicio'))
    import parche
    at = 0x9000 * 512
    out = []
    try:
        a, b = dict(parche.parse(old[at:])), parche.parse(new[at:])
        out = [n.decode() for n, d in b if a.get(n) != d]
    except Exception:
        pass
    if old[2048 * 512:0x9000 * 512] != new[2048 * 512:0x9000 * 512]:
        out.insert(0, 'nucleo')
    return out


def keep(img=None):
    """Every version the HP gets is kept, image and sources (user, 2026-12-02: "lo tendrias que tener en copia").
    The zips hold the service key: they never leave this PC."""
    data = Path(img or NEW).read_bytes()
    z = R / 'out' / 'copias' / (hashlib.sha256(data).hexdigest()[:8] + '.zip')
    z.parent.mkdir(parents=True, exist_ok=True)
    if z.exists():
        return z
    tmp = z.with_suffix('.tmp')
    with zipfile.ZipFile(tmp, 'w', zipfile.ZIP_DEFLATED) as f:
        f.writestr('sistema.img', data)
        if not img:
            for top in ('kernel', 'modulos', 'include'):
                for s in sorted((R / top).rglob('*')):
                    if s.is_file():
                        f.write(s, 'fuentes/' + s.relative_to(R).as_posix())
            f.write(R / 'build.py', 'fuentes/build.py')
    tmp.replace(z)
    return z


if __name__ == '__main__':
    if len(sys.argv) > 1 and sys.argv[1] == 'instalado':
        BASE.parent.mkdir(exist_ok=True)
        if BASE.exists():
            keep(BASE)
        print('Copia:', keep())
        shutil.copyfile(NEW, BASE)
        print('El HP queda anotado con', NEW.name, hashlib.sha256(NEW.read_bytes()).hexdigest()[:16])
    elif len(sys.argv) > 2 and sys.argv[1] == 'volver':
        with zipfile.ZipFile(R / 'out' / 'copias' / (sys.argv[2][:8] + '.zip')) as f:
            NEW.write_bytes(f.read('sistema.img'))
        build()
    elif len(sys.argv) > 2 and sys.argv[1] == 'datos':
        build(sys.argv[2])
    elif len(sys.argv) > 2 and sys.argv[1] == 'base':
        BASE.parent.mkdir(exist_ok=True)
        shutil.copyfile(sys.argv[2], BASE)
        print('Base:', sys.argv[2])
    else:
        build()
