# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""GRABAR.MOD (2026-11-27): the same build over ffmpeg-7.1-grabar (only the MPEG-4 encoder, the MP4 muxer and swscale),
into ffmpeg/out_grabar. Original: builds the FFmpeg 7.1 libraries configured by configure (decoders, demuxers, parsers, swscale, swresample) with the
llvm-mingw clang for musl x86-64, without make: the objects each lib's Makefile names for the CONFIG_ that are yes.
Out: C:\\Users\\User\\herramientas_systemai\\ffmpeg\\out\\lib*.a (for VIDEO.MOD and AUDIO.MOD)."""
import os, re, subprocess, sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot')
F = Path(r'C:\Users\User\herramientas_systemai\ffmpeg\ffmpeg-7.1-grabar')
O = F.parent / 'out_grabar'; O.mkdir(exist_ok=True)
cfg = {}
for line in (F / 'ffbuild/config.mak').read_text().splitlines():
    m = re.match(r'^(!?)([A-Za-z0-9_]+)=(.*)$', line)
    if m: cfg[m.group(2)] = '' if m.group(1) else m.group(3)
if not (F / 'libavutil/ffversion.h').exists():
    (F / 'libavutil/ffversion.h').write_text('#ifndef AVUTIL_FFVERSION_H\n#define AVUTIL_FFVERSION_H\n#define FFMPEG_VERSION "7.1"\n#endif\n', newline='\n')
def expand(s):
    return re.sub(r'\$\(([A-Za-z0-9_]+)\)', lambda m: cfg.get(m.group(1), ''), s)
def objs_of(lib):
    out = []
    def read(mf):
        t = mf.read_text().replace('\\\n', ' ')
        for line in t.splitlines():
            m = re.match(r'^include \$\(SRC_PATH\)/(\S+)', line)
            if m:
                p = F / expand(m.group(1))
                if p.exists() and p.name == 'Makefile' and p.parent.parent.name == lib: read(p)
                continue
            m = re.match(r'^((?:STLIB)?OBJS(?:-\S+)?)\s*\+?=\s*(.*)$', line)
            if not m: continue
            var = expand(m.group(1))
            if var not in ('OBJS', 'OBJS-yes', 'STLIBOBJS', 'STLIBOBJS-yes'): continue
            out.extend(w for w in m.group(2).split() if w.endswith('.o'))
    read(F / lib / 'Makefile')
    seen = set(); return [o for o in out if not (o in seen or seen.add(o))]
CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-fPIE', '-mno-red-zone', '-fno-stack-protector',
      '-O2', '-w', '-std=c17', '-fomit-frame-pointer', '-ffunction-sections', '-fdata-sections', '-DHAVE_AV_CONFIG_H',
      '-D_ISOC11_SOURCE', '-D_FILE_OFFSET_BITS=64', '-D_LARGEFILE_SOURCE', '-D_POSIX_C_SOURCE=200112', '-D_XOPEN_SOURCE=600', '-DPIC',
      f'-I{F}', f'-I{F}/compat/atomics/dummy', f'-I{F}/compat/stdbit']
def cc(job):
    src, obj, name = job
    if obj.exists() and obj.stat().st_mtime > src.stat().st_mtime: return None
    obj.parent.mkdir(parents=True, exist_ok=True)
    r = subprocess.run([str(B / 'clang.exe'), *CF, *([] if name == 'avutil' else [f'-I{F}/lib{name}']), f'-DBUILDING_{name}', '-c', str(src), '-o', str(obj)], capture_output=True, text=True)
    return None if r.returncode == 0 else f'{src}:\n{r.stderr[:1200]}'
for lib in sys.argv[1:] or ['libavutil', 'libswresample', 'libswscale', 'libavcodec', 'libavformat']:
    name = lib[3:]
    objs = objs_of(lib)
    jobs = []
    for o in objs:
        src = F / lib / o.replace('.o', '.c')
        if not src.exists(): continue
        jobs.append((src, O / 'obj' / lib / o, name))
    with ThreadPoolExecutor(os.cpu_count() or 4) as ex: errs = [e for e in ex.map(cc, jobs) if e]
    for e in errs[:4]: print(e)
    if errs: sys.exit(f'{lib}: {len(errs)} errores de {len(jobs)}')
    a = O / f'{lib}.a'
    if a.exists(): a.unlink()
    rsp = O / f'{lib}.rsp'; rsp.write_text('\n'.join('"' + str(j[1]).replace('\\', '/') + '"' for j in jobs))
    subprocess.run([str(B / 'llvm-ar.exe'), 'rcs', str(a), '@' + str(rsp)], check=True)
    print(f'{lib}: {len(jobs)} archivos, {a.stat().st_size} bytes')
