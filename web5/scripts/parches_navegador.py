# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The two sends of the browser with CSS (2026-11-12), made against what the HP has (modulos/instalado.bin):
  1. DISCO.MOD alone: from then on a patch may carry JS.BIN.
  2. NAV.BIN and JS.BIN (the layout, the pictures and JavaScript live in JS.BIN).
Writes modulos/envio1_disco.espera, modulos/envio2_navegador.espera and the packs each leaves installed.
  parches_navegador.py [--prueba SALIDA_DIR]   (--prueba: also a system image and a data disk for QEMU)"""
import sys, hashlib
from pathlib import Path
R = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(R / 'servicio'))
import parche
M = R / 'modulos'
key = (R / 'servicio/clave.bin').read_bytes()
base = (M / 'instalado.bin').read_bytes()
full = dict(parche.parse((M / 'paquete.bin').read_bytes()))
js = (R / 'js/JS.BIN').read_bytes()
pack1 = parche.merge(base, [(b'DISCO.MOD', full[b'DISCO.MOD'])])
p1 = parche.make_patch(base, pack1, key)
pack2 = parche.merge(pack1, [(b'NAV.BIN', full[b'NAV.BIN'])])
p2 = parche.make_patch(pack1, pack2, key, extra=[(b'JS.BIN', js)])
assert p1 and p2
(M / 'envio1_disco.espera').write_bytes(p1)
(M / 'envio1_paquete.bin').write_bytes(pack1)
(M / 'envio2_navegador.espera').write_bytes(p2)
(M / 'envio2_paquete.bin').write_bytes(pack2)
print('envio 1:', len(p1), 'bytes:', ', '.join(n.decode() for n, _ in parche.diff(base, pack1)))
print('envio 2:', len(p2), 'bytes:', ', '.join(n.decode() for n, _ in parche.diff(pack1, pack2)), '+ JS.BIN', len(js))
if len(sys.argv) > 2 and sys.argv[1] == '--prueba':
    out = Path(sys.argv[2]); out.mkdir(parents=True, exist_ok=True)
    img = bytearray((R.parents[1] / 'SystemAI_WEB13.img').read_bytes())
    img[0x1200000:0x1200000 + 983040] = pack1.ljust(983040, b'\0')
    (out / 'paso1.img').write_bytes(img)
    (out / 'envio2.espera').write_bytes(p2)
    print('prueba en', out, hashlib.sha256(img).hexdigest()[:16])
