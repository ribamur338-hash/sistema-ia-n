# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds a raw test disk: a SYSTEM AI image, its data partition, and files already on it.
  disco_datos.py SISTEMA.img SALIDA.raw GiB [ARCHIVO[=NOMBRE] ...]
Same layout as DISCO.MOD: superblock at LBA 65536, directory at +8, files from +2048."""
import struct, sys
from pathlib import Path
DATA = 65536
if sys.argv[-1][:1] == '@': sys.argv[-1:] = [x for x in open(sys.argv[-1][1:]).read().split('\n') if x.strip()]   # lista en un archivo
system, out, gib = Path(sys.argv[1]), Path(sys.argv[2]), int(sys.argv[3])
sectors = gib * (1 << 30) // 512
img = bytearray(system.read_bytes())
img[0x1CE:0x1DE] = bytes([0, 0xFE, 0xFF, 0xFF, 0xDB, 0xFE, 0xFF, 0xFF]) + struct.pack('<II', DATA, sectors - DATA)
with out.open('wb') as f:
    f.write(img)
    f.truncate(sectors * 512)
    f.seek(DATA * 512)
    f.write(struct.pack('<QQQ', 0x31304446494153, sectors, 1).ljust(512, b'\0'))
    lba, entries = DATA + 2048, b''
    for arg in sys.argv[4:]:
        src, _, name = arg.partition('=')
        src = Path(src)
        name = name or src.name
        size = src.stat().st_size
        f.seek(lba * 512)
        with src.open('rb') as s:
            while chunk := s.read(64 << 20):
                f.write(chunk)
        entries += name.encode().ljust(96, b'\0') + struct.pack('<QQI', lba, size, 1).ljust(32, b'\0')
        print(name, size, 'bytes en LBA', lba)
        lba += (size + 511) // 512
    f.seek((DATA + 8) * 512)
    f.write(entries)
print('Disco', out, gib, 'GiB')
