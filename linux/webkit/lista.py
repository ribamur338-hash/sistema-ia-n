# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Files of WPE WebKit for the data disk: wk, musl, every library the programs need (DT_NEEDED closure), Mesa's
driver, TLS for gio, fonts and fontconfig, certificates. Writes lista.txt: LOCAL=NAME per line."""
import subprocess, sys
from pathlib import Path
H = Path(__file__).parent
R = Path(r'C:\Users\User\herramientas_systemai\webkit\raiz')
LC = r'C:\Users\User\herramientas_systemai\musl\sysroot\lib\libc.so'
roots = ['usr/lib/libWPEWebKit-2.0.so.1', 'usr/libexec/wpe-webkit-2.0/WPEWebProcess', 'usr/libexec/wpe-webkit-2.0/WPENetworkProcess',
         'usr/lib/libWPEBackend-fdo-1.0.so.1', 'usr/lib/libEGL.so.1', 'usr/lib/libgallium-24.2.8.so', 'usr/lib/libgbm.so.1',
         'usr/lib/xorg/modules/dri/swrast_dri.so', 'usr/lib/gio/modules/libgiognutls.so', 'usr/lib/libGLESv2.so.2', 'usr/lib/wpe-webkit-2.0/injected-bundle/libWPEInjectedBundle.so']
# GStreamer's elements (2026-12-23, YouTube): files in and out, MP4, WebM, OGG, MP3; AAC, Opus, Vorbis, H.264, VP8 and VP9; the sound by /dev/dsp (osssink).
# Without aom: AV1 by software is too slow, and the page then offers VP9 or H.264.
GST = 'coreelements app playback typefindfunctions audioconvert audioresample audiorate volume opus opusparse vorbis ogg videoconvertscale videoparsersbad openh264 fdkaac autodetect ossaudio audioparsers isomp4 matroska vpx mpg123 wavparse audiofx interleave id3demux level deinterlace videofilter'.split()
roots += [f'usr/lib/gstreamer-1.0/libgst{p}.so' for p in GST]
subprocess.run([sys.executable, '-I', str(H / 'needed.py'), str(R), *roots], check=True)
names = [l.strip() for l in (H / 'needed.txt').read_text(encoding='utf-8').splitlines() if l.strip()]
names = [n for n in names if not n.startswith('lib/ld-musl') and not n.startswith('lib/libc.musl')]
extra = []
for d in ['etc/fonts', 'usr/share/fonts/liberation', 'usr/share/fontconfig/conf.avail']:
    extra += [str(p.relative_to(R)).replace('\\', '/') for p in (R / d).rglob('*') if p.is_file()]
extra += [f'usr/share/fonts/dejavu/DejaVu{s}.ttf' for s in ['Sans', 'Sans-Bold', 'Sans-Oblique', 'Sans-BoldOblique', 'Serif', 'Serif-Bold', 'Serif-Italic', 'SansMono', 'SansMono-Bold']]
extra += ['etc/ssl/certs/ca-certificates.crt', 'usr/share/glib-2.0/schemas/gschemas.compiled', 'usr/share/icu/74.2/icudt74l.dat']
out = [f'{H / "wk"}=wk5', f'{LC}=lib/ld-musl-x86_64.so.1', f'{LC}=lib/libc.musl-x86_64.so.1']
for n in dict.fromkeys(names + extra):
    if (R / n).is_file(): out.append(f'{R / n}={n}')
    else: print('no existe', n)
(H / 'lista.txt').write_text('\n'.join(out) + '\n', encoding='utf-8')
print(len(out), 'archivos', sum((R / o.split('=')[1]).stat().st_size for o in out[3:]) // 1048576, 'MiB')
