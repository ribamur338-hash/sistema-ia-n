# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Phase B to the HP (2026-11-12), against what it has (modulos/instalado.bin = envio2_paquete.bin). Two sends:
  3. DISCO.MOD alone: patches up to 4 MiB (JS.BIN with TLS is 1.5 MiB; the old one took 960 KiB).
  4. NAV.BIN (uses JS.BIN's connections), MONDAT.BIN (keeps WEB.MOD hooked while the browser is open),
     WEB.MOD (new: the browser's own sockets) and JS.BIN whole (HTTP, TLS 1.2/1.3, cookies, long addresses,
     layout fixes).
SALIR.MOD differs too but must not go: it stays as the HP has it.
  parche_faseb.py [--prueba SALIDA_DIR]  (--prueba: a system like the HP's after send 3, with envio 2's JS.BIN)"""
import sys, struct, hashlib
from pathlib import Path
R = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / 'servicio'))
import parche
M = R / 'modulos'
key = (R / 'servicio/clave.bin').read_bytes()
base = (M / 'instalado.bin').read_bytes()
assert base == (M / 'envio2_paquete.bin').read_bytes(), 'instalado.bin no es el del envio 2'
full = dict(parche.parse((M / 'paquete.bin').read_bytes()))
js = (R / 'js/JS.BIN').read_bytes()
pack3 = parche.merge(base, [(b'DISCO.MOD', full[b'DISCO.MOD'])])
p3 = parche.make_patch(base, pack3, key)
pack4 = parche.merge(pack3, [(n, full[n]) for n in (b'NAV.BIN', b'MONDAT.BIN', b'WEB.MOD')])
p4 = parche.make_patch(pack3, pack4, key, extra=[(b'JS.BIN', js)])
assert p3 and p4 and len(p4) <= 0x3F0000 + 32
n3 = [n.decode() for n, _ in parche.diff(base, pack3)]; n4 = [n.decode() for n, _ in parche.diff(pack3, pack4)]
assert n3 == ['DISCO.MOD'] and sorted(n4) == ['MONDAT.BIN', 'NAV.BIN', 'WEB.MOD'], (n3, n4)
(M / 'envio3_disco.espera').write_bytes(p3); (M / 'envio3_paquete.bin').write_bytes(pack3)
(M / 'envio4_faseb.espera').write_bytes(p4); (M / 'envio4_paquete.bin').write_bytes(pack4)
for f in ('envio3_faseb.espera',):
    (M / f).unlink(missing_ok=True)
print('envio 3:', len(p3), 'bytes:', ', '.join(n3))
print('envio 4:', len(p4), 'bytes:', ', '.join(n4), '+ JS.BIN', len(js))
if len(sys.argv) > 2 and sys.argv[1] == '--prueba':
    out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
    e2 = (M / 'envio2_navegador.espera').read_bytes()
    n = struct.unpack_from('<I', e2, 16)[0]; old_js = None
    for i in range(n):
        name, off, ln = e2[64 + 20 * i:64 + 20 * i + 12].rstrip(b'\0'), *struct.unpack_from('<II', e2, 64 + 20 * i + 12)
        if name == b'JS.BIN': old_js = e2[off:off + ln]
    assert old_js
    img = bytearray((R.parents[1] / 'SystemAI_WEB13.img').read_bytes())
    img[0x1200000:0x1200000 + 983040] = pack3.ljust(983040, b'\0')
    img[0x1400000:0x1400000 + len(old_js)] = old_js
    (out / 'paso1.img').write_bytes(img)
    (out / 'envio2.espera').write_bytes(p4)
    print('prueba en', out, hashlib.sha256(img).hexdigest()[:16])
