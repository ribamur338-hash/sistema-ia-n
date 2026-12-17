# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Applies the Spanish keyboard, code page 437 text and the rebuilt browser to an image."""
import struct, subprocess, sys
from pathlib import Path

img_path = Path(sys.argv[1])
here = Path(__file__).resolve().parent
nav_raw = (here.parent / 'nav' / 'NAV.raw').read_bytes()
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
d = bytearray(img_path.read_bytes())
KDISK, KVA = 0x103200, 0x200000
va = lambda disk: KVA + disk - KDISK


def fnv(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h


def only(pattern):
    i = d.find(pattern)
    if i < 0 or d.find(pattern, i + 1) >= 0:
        raise SystemExit(f'patron no unico: {pattern.hex()}')
    return i


# Browser package: same size as the original, padded, with its own checksum.
NAV, NAV_SIZE = 0x1FA6B7, 13537
if d[NAV:NAV + 8] != b'SYSAIAPP' or struct.unpack_from('<I', d, NAV + 8 + 4)[0] != NAV_SIZE:
    raise SystemExit('cabecera NAV inesperada')
if len(nav_raw) > NAV_SIZE:
    raise SystemExit(f'NAV NO CABE: {len(nav_raw)} > {NAV_SIZE}')
body = nav_raw + b'\xcc' * (NAV_SIZE - len(nav_raw))
d[NAV + 48:NAV + 48 + NAV_SIZE] = body
struct.pack_into('<I', d, NAV + 20, fnv(body))
print(f'NAV {len(nav_raw)} de {NAV_SIZE} bytes')

# Kernel text validator: accept 32..255 so the font's accented glyphs reach the screen.
FRAME = 0x1613A0
for at in (0x112d8, 0x112e8):
    if d[FRAME + at - 3:FRAME + at + 1] != bytes.fromhex('4180fa5f'):
        raise SystemExit('validador inesperado')
    d[FRAME + at] = 0xE0

# Key tables.
KEYMAP, SHIFTMAP = 0x10FA2E, 0x10FA86
if d[KEYMAP + 2:KEYMAP + 12] != b'1234567890':
    raise SystemExit('tabla de teclas inesperada')
base = {12: ord("'"), 13: 0xA8, 26: ord('`'), 27: ord('+'), 39: 0xA4, 40: 0xEF, 41: 0xA7, 43: 0x87, 51: ord(','), 52: ord('.'), 53: ord('-'), 86: ord('<')}
shift = {2: ord('!'), 3: ord('"'), 4: 0xFA, 5: ord('$'), 6: ord('%'), 7: ord('&'), 8: ord('/'), 9: ord('('), 10: ord(')'), 11: ord('='), 12: ord('?'), 13: 0xAD, 26: ord('^'), 27: ord('*'), 39: 0xA5, 40: 0xF9, 41: 0xA6, 43: 0x80, 51: ord(';'), 52: ord(':'), 53: ord('_'), 86: ord('>')}
for scan, ch in base.items():
    d[KEYMAP + scan] = ch
for scan, ch in shift.items():
    d[SHIFTMAP + scan] = ch

# AltGr: modifier byte address comes from the Shift handler itself.
at = only(bytes.fromhex('3c2a0f85'))
if d[at + 8:at + 11] != bytes.fromhex('800c25'):
    raise SystemExit('manejador de Shift inesperado')
mods = struct.unpack_from('<I', d, at + 11)[0]
hole = 0x12A030 + 360
for i in range(hole, 0x12A030 + 512):
    if d[i] != 0x90:
        raise SystemExit('hueco AltGr ocupado')
(here / 'altgr.ld').write_text(f'MODS = {mods:#x};\nKEYMAP = {va(KEYMAP):#x};\nSECTIONS {{ . = {va(hole):#x}; .text : {{ *(.text) }} }}\n')
subprocess.run([str(B / 'clang.exe'), '--target=x86_64-none-elf', '-c', str(here / 'altgr.S'), '-o', str(here / 'altgr.o')], check=True)
subprocess.run([str(B / 'ld.lld.exe'), '-T', str(here / 'altgr.ld'), str(here / 'altgr.o'), '-o', str(here / 'altgr.elf')], check=True)
subprocess.run([str(B / 'llvm-objcopy.exe'), '-O', 'binary', '--only-section=.text', str(here / 'altgr.elf'), str(here / 'altgr.bin')], check=True)
code = (here / 'altgr.bin').read_bytes()
if len(code) > 152:
    raise SystemExit(f'AltGr grande: {len(code)}')
d[hole:hole + len(code)] = code
syms = subprocess.check_output([str(B / 'llvm-nm.exe'), str(here / 'altgr.elf')], text=True)
sym = {p[2]: int(p[0], 16) for p in (l.split() for l in syms.splitlines()) if len(p) == 3}
print(f'AltGr {len(code)} bytes en VA {va(hole):#x}, modificadores {mods:#x}')

# Extended scancodes: the last navigation test (Down, key 262) now falls through to AltGr.
at = only(bytes.fromhex('3c500f85'))
rel_at = at + 4
if d[at + 8:at + 13] != bytes.fromhex('b806010000'):
    raise SystemExit('tabla extendida inesperada')
struct.pack_into('<i', d, rel_at, sym['altgr_extended'] - (va(rel_at) + 4))

# Table lookup: "lea rsi,[rip+keymap]" becomes a call plus padding.
at = d.find(bytes.fromhex('89c1488d35'))
while at >= 0 and va(at + 9) + struct.unpack_from('<i', d, at + 5)[0] != va(KEYMAP):
    at = d.find(bytes.fromhex('89c1488d35'), at + 1)
if at < 0 or d[at + 9:at + 15] != bytes.fromhex('0fb6040684c0'):
    raise SystemExit('busqueda de tecla inesperada')
lea = at + 2
d[lea:lea + 7] = b'\xe8' + struct.pack('<i', sym['altgr_lookup'] - (va(lea) + 5)) + b'\x90\x90'

# Boot: the "ESPACIO" checkpoints all wait in one real-mode routine; it now returns at once.
WAIT = 0x102B2A
if d[WAIT:WAIT + 6] != bytes.fromhex('9c6660fb31c0'):
    raise SystemExit('rutina de espera inesperada')
d[WAIT] = 0xC3
struct.pack_into('<I', d, 0x10038C, fnv(d[0x101200:0x101200 + 8192]))

klen = struct.unpack_from('<I', d, 0x101110)[0]
struct.pack_into('<I', d, 0x101114, fnv(d[KDISK:KDISK + klen]))
img_path.write_bytes(d)
