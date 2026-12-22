# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""SystemAI_PORTATIL.img: SystemAI_UEFI.img with the laptop's own service key in sector 65535 (2026-12-22). The key is made
once here, is not the HP's, and never goes over the network: it reaches the laptop on the USB stick, and INSTALAR.MOD
puts it on its disk. This image is NOT shared (SystemAI_UEFI.img, without a key, is the public one).
Usage: python portatil.py, after hacer_uefi.py"""
import os
from pathlib import Path
H = Path(__file__).resolve().parent; P = H.parents[2]; S = H.parents[1] / 'web5' / 'servicio'
k = S / 'clave_portatil.bin'
if not k.exists(): k.write_bytes(os.urandom(32))
key = k.read_bytes(); assert len(key) == 32 and key != (S / 'clave.bin').read_bytes()
img = bytearray((P / 'SystemAI_UEFI.img').read_bytes()); at = 65535 * 512
assert len(img) == at + 512 and not any(img[at:]) and key not in img
img[at:at + 40] = b'SYSAIKEY' + key
(P / 'SystemAI_PORTATIL.img').write_bytes(img); print('SystemAI_PORTATIL.img lista (con la clave del portatil: no se comparte)')
