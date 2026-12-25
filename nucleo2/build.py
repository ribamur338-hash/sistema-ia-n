# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds nucleo2: boot sector, second stage, kernel (all assembly) and the modules of modulos/*/ (C),
then the disk image SystemAI_NUCLEO2.img in the project folder. Usage: python build.py
Layout (sectors of 512): 0 MBR, 1.. stage2, 2048.. kernel, 0x9000.. module pack (same place as the old
system), the rest empty. Nothing of the old system is read or changed."""
import hashlib, re, struct, subprocess, sys
from pathlib import Path

R = Path(__file__).resolve().parent
P = R.parent.parent
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
OUT = R / 'out'
OUT.mkdir(exist_ok=True)
sys.path.insert(0, str(R.parent / 'web5' / 'servicio'))
import parche  # pack format SYSAIPK1 (build/parse), shared with the old system

STAGE2_SECTORS = 16
KERNEL_LBA, PACK_LBA, IMAGE_BYTES = 2048, 0x9000, 32 * 1024 * 1024


def run(*a):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True)
    if r.returncode:
        sys.exit(f'FALLO: {" ".join(map(str, a))}\n{r.stdout}{r.stderr}')
    return r.stdout


def flat(src, org, extra=()):
    obj, elf, bin_ = OUT / (src.stem + '.o'), OUT / (src.stem + '.elf'), OUT / (src.stem + '.bin')
    run(B / 'clang.exe', '--target=x86_64-none-elf', *extra, '-c', src, '-o', obj)
    run(B / 'ld.lld.exe', '-m', 'elf_x86_64', '--image-base=0', '-e', '_start', f'-Ttext={org:#x}', '-o', elf, obj)
    run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', elf, bin_)
    return bin_.read_bytes()


mbr = flat(R / 'boot/mbr.S', 0x7C00, [f'-Wa,--defsym,STAGE2_SECTORS={STAGE2_SECTORS}'])
assert len(mbr) == 512 and mbr[510:] == b'\x55\xaa', len(mbr)
stage2 = flat(R / 'boot/stage2.S', 0x8000)
assert len(stage2) <= STAGE2_SECTORS * 512, f'stage2 {len(stage2)} bytes'
assert 0x8000 + len(stage2) <= 0xB000, 'stage2 pisaria la fuente en 0xB000'

kobj, kelf, kbin = OUT / 'kernel.o', OUT / 'kernel.elf', OUT / 'kernel.bin'
run(B / 'clang.exe', '--target=x86_64-none-elf', '-c', R / 'kernel/kernel.S', '-o', kobj)
run(B / 'ld.lld.exe', '-m', 'elf_x86_64', '--image-base=0', '-T', R / 'kernel/kernel.ld', '-o', kelf, kobj)
run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', kelf, kbin)
kernel = kbin.read_bytes()
assert kernel[:8] == b'SAIKRN2\0' and struct.unpack_from('<I', kernel, 8)[0] == len(kernel), 'cabecera del nucleo'
syms = {m[2]: int(m[0], 16) for m in (l.split() for l in run(B / 'llvm-nm.exe', kelf).splitlines()) if len(m) == 3}
assert syms['_bss_end'] < 0x2000000, 'el nucleo y sus datos han de caber en 32 MiB'
assert syms['_bss_end'] - 0x100000 < 0xF00000, 'el nucleo pisaria el paquete en 16 MiB'


def module(folder):
    """C sources of one folder -> module bytes with the SAIMOD2 header and its relocations."""
    objs = []
    # A module's own extra flags, one per line (modulos/nav/cflags.txt).
    extra = [l.strip() for l in (folder / 'cflags.txt').read_text(encoding='utf-8').splitlines() if l.strip()] if (folder / 'cflags.txt').exists() else []
    for c in sorted(folder.glob('*.c')):
        o = OUT / f'{folder.name}_{c.stem}.o'
        run(B / 'clang.exe', '--target=x86_64-none-elf', '-ffreestanding', '-fno-builtin', '-nostdlib', '-fpie',
            '-fvisibility=hidden', '-mno-red-zone', '-fno-stack-protector', '-fno-asynchronous-unwind-tables',
            # -mstackrealign (2026-11-20): every function that needs an aligned stack aligns it itself; the HP gave
            # exception 13 (error 0, aligned SSE store to a misaligned stack) in IA.MOD with "ia practica".
            '-Os' if folder.name in ('claude', 'codex') else '-O2', '-mstackrealign', '-Wall', '-Werror', *extra, '-c', c, '-o', o)
        objs.append(o)
    elf = OUT / f'{folder.name}.elf'
    # A module's own libraries, one archive per line (modulos/video/libs.txt, 2026-11-21: FFmpeg and musl's C).
    libs = [l.strip() for l in (folder / 'libs.txt').read_text(encoding='utf-8').splitlines() if l.strip() and not l.startswith('#')] if (folder / 'libs.txt').exists() else []
    lib_args = ['--gc-sections', '-u', 'mod_ayuda', '--start-group', *libs, '--end-group'] if libs else []
    run(B / 'ld.lld.exe', '-m', 'elf_x86_64', '-pie', '--no-dynamic-linker', '--apply-dynamic-relocs',
        '-z', 'norelro', '--hash-style=sysv', '-e', 'mod_main', '-T', R / 'modulos/mod.ld', '-o', elf, *objs, *lib_args)
    s = {m[2]: int(m[0], 16) for m in (l.split() for l in run(B / 'llvm-nm.exe', elf).splitlines()) if len(m) == 3}
    raw = OUT / f'{folder.name}.raw'
    run(B / 'llvm-objcopy.exe', '-O', 'binary', '--only-section=.text', '--only-section=.rodata',
        '--only-section=.data.rel.ro', '--only-section=.data', elf, raw)
    image = raw.read_bytes()
    relocs = []
    for line in run(B / 'llvm-readelf.exe', '-r', '--wide', elf).splitlines():
        f = line.split()
        if len(f) >= 3 and re.fullmatch(r'[0-9a-f]{16}', f[0]):
            if f[2] != 'R_X86_64_RELATIVE':
                sys.exit(f'{folder.name}: reubicacion no admitida {f[2]}')
            relocs.append(int(f[0], 16))
    body = bytes(0x40) + image                      # the header's place, then the image linked at 0x40
    assert len(body) == s['_image_end'] or len(body) <= s['_image_end'], (len(body), s['_image_end'])
    body = body.ljust(s['_image_end'], b'\0')
    for r in relocs:
        assert 0x40 <= r and r + 8 <= len(body), f'reubicacion fuera de la imagen {r:#x}'
    table = b''.join(struct.pack('<I', r) for r in relocs)
    # Its line for "help": the string mod_ayuda, if the module has one (offset in the image, 0 = none).
    help_at = s.get('mod_ayuda', 0)
    assert help_at == 0 or 0x40 <= help_at < len(body), f'{folder.name}: mod_ayuda fuera de la imagen'
    head = b'SAIMOD2\0' + struct.pack('<6I', s['mod_main'], len(body), max(s['_end'], len(body)), len(body),
                                      len(relocs), help_at)
    data = head + body[0x40:].rjust(len(body) - 0x40, b'\0')
    data = head.ljust(0x40, b'\0') + body[0x40:] + table
    return data


mods = []
# New modules go after the others (2026-11-21): in alphabetical order one would move every slot after it, and the
# update by parts would carry all those modules again.
NUEVOS = ['linux', 'audio', 'video', 'voz', 'wifi', 'grabar', 'util', 'cuatro', 'traza', 'puertos', 'procesos', 'remoto', 'bloques', 'cartas', 'herram', 'hoja', 'qbasic', 'agenda', 'claude', 'codex', 'acceso', 'libro', 'pantalla', 'volumen', 'termico']
for folder in sorted((R / 'modulos').iterdir(), key=lambda f: (NUEVOS.index(f.name) + 1 if f.name in NUEVOS else 0, f.name)):
    if folder.is_dir() and any(folder.glob('*.c')):
        name = (folder.name.upper() + '.MOD').encode()
        assert len(name) <= 12, name
        mods.append((name, module(folder)))
        for dat in sorted(folder.glob('*.dat')):   # a module's data, as its own pack entry (LAMAS: the lamas artwork)
            mods.append((dat.stem.upper().encode(), dat.read_bytes()))
# 2026-12-18: what only the image for other PCs carries (installer, other network cards): compiled aside, never in
# the HP's pack. uefi/hacer_uefi.py puts them in SystemAI_UEFI.img.
(OUT / 'otros').mkdir(exist_ok=True)
for folder in [*(R / 'otros_pc').glob('*'), *map(Path, sys.argv[1:])]:
    if any(folder.glob('*.c')): (OUT / 'otros' / (folder.name.upper() + '.MOD')).write_bytes(module(folder))
# The boot list: only the AI and the interface start by themselves (user, 2026-11-14); they call the rest.
boot = (R / 'arranque.txt').read_text(encoding='ascii')
runs = [l.split()[0] for l in boot.splitlines() if l.strip() and not l.lstrip().startswith('#')]
assert set(runs) <= {'ia', 'interfaz'}, f'la lista de arranque solo admite ia e interfaz: {runs}'
assert all((r.upper() + '.MOD').encode() in dict(mods) for r in runs), f'falta un modulo de la lista: {runs}'
mods.append((b'ARRANQUE', boot.encode('ascii')))
# Each entry in its own 64 KiB slot, with room to grow (2026-11-19): a changed module then changes only its own
# blocks of the system area, and the update by parts (parte.py) carries just those. Same SYSAIPK1 format.
def installed_slots(slot=65536):
    """How many slots each entry has in the image the HP has (out/instalado.img, parte.py), {} without it."""
    p = R / 'out' / 'instalado.img'
    if not p.exists(): return {}
    with p.open('rb') as f:
        f.seek(PACK_LBA * 512); head = f.read(64)
        magic, total, _, count = struct.unpack('<QIII', head[:20])
        if magic != parche.PACK_MAGIC: return {}
        table = f.read(20 * count)
    rows = [(table[i * 20:i * 20 + 12].rstrip(b'\0'), *struct.unpack('<II', table[i * 20 + 12:i * 20 + 20])) for i in range(count)]
    return {n: (rows[i + 1][1] - off) // slot for i, (n, off, _) in enumerate(rows[:-1])}
INSTALLED = installed_slots()
def slotted(entries, slot=65536, room=65536):
    at = (64 + 20 * len(entries) + slot - 1) // slot * slot
    table, blob = b'', b''
    for idx, (name, data) in enumerate(entries):
        table += name.ljust(12, b'\0') + struct.pack('<II', at + len(blob), len(data))
        # Room to grow: a quarter of the module, at least 64 KiB (2026-11-19: IA.MOD outgrew 16 KiB at once),
        # at most 512 KiB (2026-11-23: VIDEO.MOD kept 1.4 MiB and WIFI.MOD did not fit).
        # 2026-11-27: at most 256 KiB (UTIL.MOD did not fit with 512 KiB for VIDEO and the MOTOR).
        # 2026-11-28: data that never grows (the lamas artwork, the Wi-Fi firmware, the boot list) gets no room: the
        # pack had reached the key's sector with PUERTOS and PROCESOS.
        grow = max(room, min(len(data) // 4, 0x40000)) if name.endswith(b'.MOD') else 0
        # 2026-11-29: the pack had 64 KiB left; the last games only grow into what is left of their own slot.
        # 2026-12-05: TRAZA.MOD too (the translation took it from 64 to 66 KiB; 62 KiB left in its two slots).
        if name in (b'BLOQUES.MOD', b'CARTAS.MOD', b'TRAZA.MOD', b'HERRAM.MOD', b'HOJA.MOD'):
            grow = 0
        slots = (len(data) + grow + slot - 1) // slot
        # 2026-12-09 (Chinese typing): IA.MOD grew past its quarter of room and took one slot more, which moved every
        # module after it and left the pack 741 bytes over. A module that still fits in the slots it has on the HP
        # keeps them, so nothing moves and the update by parts carries only what changed.
        have = INSTALLED.get(name)
        if have and len(data) <= have * slot: slots = have
        # 2026-12-12 (Java: socketpair, epoll...): LINUX.MOD outgrew its 2 slots and the pack had 16 KiB left; it
        # takes one more and VIDEO.MOD, which had 4 slots of room, gives one back.
        if name == b'LINUX.MOD' and len(data) <= 3 * slot: slots = 3
        # 2026-12-21 (Qwen3.5 and its eye): IA.MOD outgrew its 6 slots (348 -> 412 KB); it takes a 7th and CODEX.MOD, which
        # fits in one, gives back its second (it keeps 4 KiB to grow, as CLAUDE.MOD).
        if name == b'IA.MOD' and have == 6 and len(data) <= 7 * slot: slots = 7
        if name == b'VIDEO.MOD' and have == 90 and len(data) <= 89 * slot: slots = 89
        # 2026-12-14 (CLAUDE.MOD, the pack 100 KB over): VIDEO.MOD gives two more of its slots (it keeps 96 KiB to grow);
        # only the modules after it move (2.3 MB in the update by parts).
        if name == b'VIDEO.MOD' and have == 89 and len(data) + 0x18000 <= 87 * slot: slots = 87
        # 2026-12-21 (ACCESO.MOD, the voice mode, 20 KB over): VIDEO.MOD gives one more slot (it keeps 31 KB to grow).
        if name == b'VIDEO.MOD' and have in (87, 89) and len(data) + 0x6000 <= 86 * slot: slots = 86
        # 2026-12-13 (QBASIC.MOD, 290 KB, "espacio hay de sobras"): the last small modules give back the room they had to
        # grow (they keep 8 KiB at least); only they move, not VIDEO or VOZ, so the update by parts stays small.
        # 2026-12-13 (AGENDA.MOD after QBASIC): VOZ and WIFI give one slot each, QBASIC keeps 5 (37 KiB to grow).
        SHRINK = {b'GRABAR.MOD': 1, b'UTIL.MOD': 2, b'CUATRO.MOD': 1, b'PUERTOS.MOD': 1, b'PROCESOS.MOD': 1, b'REMOTO.MOD': 1,
                  b'VOZ.MOD': 8, b'WIFI.MOD': 4, b'QBASIC.MOD': 5,
                  # 2026-12-18 (the windows of Claude and Codex): AGENDA gives one slot (45 KiB to grow); only they move.
                  b'AGENDA.MOD': 2, b'CLAUDE.MOD': 1,
                  # 2026-12-21 (ACCESO.MOD, the voice mode, after it): CODEX keeps one slot (8 KiB to grow).
                  b'CODEX.MOD': 1,
                  # 2026-12-22 (LIBRO.MOD, the book reader, 162 KB over): ACCESO keeps one slot, USB and AUDIO give one
                  # each (29 and 23 KB left to grow); the modules from LINUX on move.
                  b'ACCESO.MOD': 1, b'USB.MOD': 1, b'AUDIO.MOD': 1}
        if name in SHRINK and len(data) + (4096 if name in (b'CLAUDE.MOD', b'GRABAR.MOD', b'CODEX.MOD') else 8192) <= SHRINK[name] * slot: slots = SHRINK[name]
        # 2026-12-11 (HOJA.MOD): the last module before the boot list is padded only to its sector, not to its slot
        # (the pack was 741 bytes over); when it grows only the boot list after it moves.
        if idx == len(entries) - 2 and entries[-1][0] == b'ARRANQUE':
            blob += data + bytes(-len(data) % 512); continue
        if __import__("os").environ.get("HUECOS"): print("HUECO", name.decode(), len(data), slots, slots * slot - len(data), have)
        blob += data + bytes(slots * slot - len(data))
    # 2026-12-08 (HERRAM.MOD): the last entry, the boot list, is not padded to its slot; the pack was 512 bytes over.
    # stage2 reads just the sectors the header gives, so nothing else moves.
    if entries[-1][0] == b'ARRANQUE':
        blob = blob[:len(blob) - (-len(entries[-1][1]) % slot)]
    body = table + bytes(at - 64 - len(table)) + blob
    return struct.pack('<QIII', parche.PACK_MAGIC, 64 + len(body), parche.fnv(body), len(entries)).ljust(64, b'\0') + body
pack = slotted(mods)
# 2026-12-23: with ACCESO, AUDIO and IA grown, the slots no longer fit. Then the modules go one after another (4 KiB apart); a PC
# that is already installed is updated in place with hp_montar.py + parte_de.py, which move only what changed.
if len(pack) > 28640 * 512:
    INSTALLED = {}
    def juntos(entries, step=4096):
        at = (64 + 20 * len(entries) + step - 1) // step * step; table, blob = b'', b''
        for name, data in entries:
            table += name.ljust(12, b'\0') + struct.pack('<II', at + len(blob), len(data)); blob += data + bytes(-len(data) % step)
        body = table + bytes(at - 64 - len(table)) + blob
        return struct.pack('<QIII', parche.PACK_MAGIC, 64 + len(body), parche.fnv(body), len(entries)).ljust(64, b'\0') + body
    pack = juntos(mods); print('paquete sin huecos:', len(pack), 'de', 28640 * 512)
assert parche.parse(pack) == [(n, d) for n, d in mods]
if len(pack) > 28640 * 512:
    for n, d in mods: print(f'  {n.decode()}: {len(d)} bytes')
# 2026-12-18: the update by parts goes in 16 KiB blocks and the key's block never travels: the pack ends before it.
assert len(pack) <= 28640 * 512, f'el paquete entra en el bloque de la clave: {len(pack) - 28640 * 512} bytes de más'
assert len(pack) <= 28671 * 512, f'paquete demasiado grande (hasta el sector de la clave, 65535): {len(pack) - 28671 * 512} bytes de más'

img = bytearray(IMAGE_BYTES)
img[0:512] = mbr
# The HP's BIOS only runs a USB boot sector with an active partition (2026-11-14: without one it stopped at
# "Attempting boot from USB device" with the cursor blinking; QEMU does not mind). Same entry and disk
# signature place as the images that boot there: active, type 0xDA, LBA 2048 to the end of the system area.
assert not any(img[0x1B8:0x1FE]), 'la tabla de particiones ha de estar libre en el sector 0'
img[0x1B8:0x1BC] = b'SAN2'
img[0x1BE:0x1CE] = bytes([0x80, 0x20, 0x21, 0x00, 0xDA, 0x14, 0x10, 0x04]) + struct.pack('<II', 2048, 65536 - 2048)
img[512:512 + len(stage2)] = stage2
img[KERNEL_LBA * 512:KERNEL_LBA * 512 + len(kernel)] = kernel
img[PACK_LBA * 512:PACK_LBA * 512 + len(pack)] = pack
# The maintenance key, as WEB13's images had it (web5/build_web5.py): the last sector of the system area, read by
# SERVICIO.MOD. Created once on this machine and never sent over the network; images with it are not shared.
KEY = R.parent / 'web5' / 'servicio' / 'clave.bin'
if not KEY.exists():   # a copy from the public package: this machine's own key, made once at random
    import os
    KEY.write_bytes(os.urandom(32))
key = KEY.read_bytes()
assert len(key) == 32, 'clave de servicio'
assert not any(img[65535 * 512:65536 * 512]), 'el sector de la clave ha de estar libre'
img[65535 * 512:65535 * 512 + 40] = b'SYSAIKEY' + key
out = P / 'SystemAI_NUCLEO2.img'
out.write_bytes(img)
print(f'MBR 512, stage2 {len(stage2)}, nucleo {len(kernel)} bytes (+{syms["_bss_end"] - syms["_bss_start"]} de datos)')
for n, d in mods:
    print(f'  {n.decode()}: {len(d)} bytes')
print(f'{out.name} SHA-256 {hashlib.sha256(img).hexdigest()}')
