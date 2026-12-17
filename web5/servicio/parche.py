# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Module pack and patch formats, shared by build_web5.py and the tests.
A patch carries only the modules that changed against one exact installed pack; DISCO.MOD
(disco/parche.h) merges it and must arrive at the same bytes as merge() here."""
import hashlib, hmac, struct

PACK_MAGIC = 0x314b504941535953  # "SYSAIPK1"
PATCH_MAGIC = int.from_bytes(b'SYSAIPT1', 'little')


def fnv(data):
    h = 2166136261
    for b in data:
        h = ((h ^ b) * 16777619) & 0xffffffff
    return h


def parse(pack):
    """Entries of a pack, in order, as (name, data)."""
    count = struct.unpack_from('<I', pack, 16)[0]
    out = []
    for i in range(count):
        name, off, size = struct.unpack_from('<12sII', pack, 64 + 20 * i)
        out.append((name.rstrip(b'\0'), pack[off:off + size]))
    return out


def build(entries):
    """Same layout build_web5.py has always written: entries 64-byte aligned."""
    at = (64 + 20 * len(entries) + 63) & ~63
    table, blob = b'', b''
    for name, data in entries:
        table += name.ljust(12, b'\0') + struct.pack('<II', at + len(blob), len(data))
        blob += data + bytes(-len(data) % 64)
    body = table + bytes(at - 64 - len(table)) + blob
    return struct.pack('<QIII', PACK_MAGIC, 64 + len(body), fnv(body), len(entries)).ljust(64, b'\0') + body


def merge(base, changes):
    """Replaces entries in place and appends new ones, as DISCO.MOD does."""
    entries, new = [], dict(changes)
    for name, data in parse(base):
        entries.append((name, new.pop(name, data)))
    return build(entries + [(n, d) for n, d in changes if n in new])


def diff(base, pack):
    old = dict(parse(base))
    return [(n, d) for n, d in parse(pack) if old.get(n) != d]


# A changed module can travel as its differences with the installed one (user, 2026-11-12: "solo la
# modificacion"): "C" copies a piece of the old module, "A" adds new bytes. DISCO.MOD (disco/parche.h)
# rebuilds the module before the pack; only an installed DISCO.MOD that knows the format gets them.
DELTA_MAGIC = b'SYSAIDL1'
DELTA_MIN = 16


def delta(old, new):
    index = {}
    for i in range(len(old) - DELTA_MIN + 1):
        index.setdefault(old[i:i + DELTA_MIN], []).append(i)
    ops, add, i = [], bytearray(), 0
    while i < len(new):
        best, at = 0, 0
        for o in index.get(new[i:i + DELTA_MIN], [])[:32]:
            n = DELTA_MIN
            while i + n < len(new) and o + n < len(old) and new[i + n] == old[o + n]:
                n += 1
            if n > best:
                best, at = n, o
        if best >= DELTA_MIN:
            if add:
                ops.append(b'A' + struct.pack('<I', len(add)) + bytes(add))
                add = bytearray()
            ops.append(b'C' + struct.pack('<II', at, best))
            i += best
        else:
            add.append(new[i])
            i += 1
    if add:
        ops.append(b'A' + struct.pack('<I', len(add)) + bytes(add))
    return DELTA_MAGIC + struct.pack('<I', len(new)) + b''.join(ops)


def undelta(old, d):
    if d[:8] != DELTA_MAGIC:
        return d
    size, p, out = struct.unpack_from('<I', d, 8)[0], 12, bytearray()
    while p < len(d):
        if d[p:p + 1] == b'C':
            o, n = struct.unpack_from('<II', d, p + 1)
            out += old[o:o + n]
            p += 9
        else:
            n = struct.unpack_from('<I', d, p + 1)[0]
            out += d[p + 5:p + 5 + n]
            p += 5 + n
    assert len(out) == size
    return bytes(out)


def knows_delta(base):
    return DELTA_MAGIC in dict(parse(base)).get(b'DISCO.MOD', b'')


def make_patch(base, pack, key, extra=()):
    """Signed patch taking base to pack, or None when a module was removed or the order differs:
    those need a whole pack."""
    changes = diff(base, pack)
    if merge(base, changes) != pack:
        return None
    if knows_delta(base):
        old = dict(parse(base))
        sent = []
        for name, data in changes:
            d = delta(old[name], data) if name in old else data
            sent.append((name, d if len(d) < len(data) else data))
        assert merge(base, [(n, undelta(old.get(n, b''), d)) for n, d in sent]) == pack
        changes = sent
    # JS.BIN (the browser's engine) travels whole and goes to its own place on the disk (disco/parche.h).
    changes = list(changes) + list(extra)
    at = 64 + 20 * len(changes)
    table, blob = b'', b''
    # Every piece starts on 16 bytes: the HP's AHCI wants an even buffer address (2026-11-13: JS.BIN at an odd
    # offset failed to write on the HP in envios 11 and 13, and wrote fine at 0x54 in envio 12; QEMU does not mind).
    pad = (-at) % 16
    for name, data in changes:
        blob += b'\0' * ((-(at + pad + len(blob))) % 16)
        table += name.ljust(12, b'\0') + struct.pack('<II', at + pad + len(blob), len(data))
        blob += data
    blob = b'\0' * pad + blob
    body = table + blob
    head = struct.pack('<QIII', PATCH_MAGIC, 64 + len(body), struct.unpack_from('<I', base, 12)[0], len(changes)).ljust(64, b'\0')
    patch = head + body
    return patch + hmac.new(key, b'PTC' + patch, hashlib.sha256).digest()
