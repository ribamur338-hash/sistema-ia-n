# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Builds NetSurf 3.11's framebuffer browser for LINUX.MOD (musl, static-pie), with the libraries of hacer_libs.py.
Without make: the sources its Makefiles name, the generated files (images, font, Messages) by hand.
Out: trabajo_fuentes/linux/netsurf (the program) and trabajo_fuentes/linux/netsurf_res (its files for the data disk)."""
import os, re, shutil, subprocess, sys
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
H = Path(__file__).resolve().parent
B = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin')
SR = Path(r'C:\Users\User\herramientas_systemai\musl\sysroot')
NN = Path(r'C:\Users\User\herramientas_systemai\netsurf')
NS = NN / 'netsurf-all-3.11/netsurf'
L = H / 'libs'
G = H / 'ns_gen'; OBJ = H / 'ns_obj'; RES = H / 'netsurf_res'
for d in (G, OBJ, RES): d.mkdir(exist_ok=True)
FB = NS / 'frontends/framebuffer'

def run(*a, **k):
    r = subprocess.run([str(x) for x in a], capture_output=True, text=True, **k)
    if r.returncode: sys.exit(f'FALLO {a[0]}\n{r.stdout[-2000:]}{r.stderr[-3000:]}')
    return r.stdout

# ---- Host tools (Windows): convert_image with a host libpng, convert_font ----
HT = H / 'ns_host'; HT.mkdir(exist_ok=True)
if not (HT / 'convert_image.exe').exists():
    z = NN / 'zlib-1.3.1'; p = NN / 'libpng-1.6.44'
    zs = [z / f for f in ('adler32.c', 'crc32.c', 'inffast.c', 'inflate.c', 'inftrees.c', 'zutil.c', 'deflate.c', 'trees.c')]
    ps = [p / f for f in ('png.c', 'pngerror.c', 'pngget.c', 'pngmem.c', 'pngread.c', 'pngrio.c', 'pngrtran.c', 'pngrutil.c', 'pngset.c', 'pngtrans.c', 'pngpread.c', 'pngwrite.c', 'pngwio.c', 'pngwtran.c', 'pngwutil.c')]
    run(B / 'clang.exe', '-O1', '-w', f'-I{z}', f'-I{p}', '-DPNG_INTEL_SSE_OPT=0', f'-I{NS}', f'-I{FB}', '-o', HT / 'convert_image.exe', NS / 'tools/convert_image.c', *zs, *ps)
if not (HT / 'convert_font.exe').exists():
    run(B / 'clang.exe', '-O1', '-w', '-o', HT / 'convert_font.exe', NS / 'tools/convert_font.c')

# ---- Generated sources ----
gen = []
mk = (FB / 'Makefile').read_text()
for name, png in re.findall(r'^FB_IMAGE_(\w+) := (\S+)', mk, re.M):
    out = G / f'image-{name}.c'
    if not out.exists(): run(HT / 'convert_image.exe', FB / 'res' / png, out, name)
    gen.append(out)
font_c, font_h = G / 'font-ns-sans.c', G / 'font-ns-sans.h'
if not font_c.exists(): run(HT / 'convert_font.exe', '-H', font_h, FB / 'res/fonts/glyph_data', font_c)
gen.append(font_c)
(G / 'testament.h').write_text('\n'.join([
    '#define USERNAME "systemai"', '#define GECOS "SYSTEM AI"', '#define WT_ROOT "/"', '#define WT_HOSTNAME "lenovo"',
    '#define WT_COMPILEDATE "21-11-2026"', '#define WT_BRANCHPATH "3.11"', '#define WT_BRANCHISTAG 1', '#define WT_TAGIS "3.11"',
    '#define WT_REVID "3.11"', '#define WT_MODIFIED 0', '#define WT_MODIFICATIONS {{ "", "" }}', '']), newline='\n')

# ---- Sources: content, desktop, utils (what the Makefiles list, minus the features left out), the frontend ----
def mfiles(mf, var):
    """The words of VAR := ... in a Makefile, with its continuation lines (enough for NetSurf's)."""
    t = mf.read_text().replace('\\\n', ' ')
    out = []
    for m in re.finditer(rf'^{var}\s*[:+]?=(.*)$', t, re.M): out += [w for w in m.group(1).split() if w.endswith('.c')]
    return out
src = []
def add(folder, var):
    src.extend(NS / folder / f for f in mfiles(NS / folder / 'Makefile', var))
add('content', 'S_CONTENT'); add('content/fetchers', 'S_FETCHERS_YES'); src.append(NS / 'content/fetchers/curl.c')
src += [NS / 'content/fetchers/about' / f for f in mfiles(NS / 'content/fetchers/about/Makefile', 'S_FETCHER_ABOUT')]
src += [NS / 'content/fetchers/file' / f for f in mfiles(NS / 'content/fetchers/file/Makefile', 'S_FETCHER_FILE')]
src += [NS / 'content/handlers/css' / f for f in mfiles(NS / 'content/handlers/css/Makefile', 'S_CSS')]
src += [NS / 'content/handlers/html' / f for f in mfiles(NS / 'content/handlers/html/Makefile', 'S_HTML')]
src += [NS / 'content/handlers/text/textplain.c', NS / 'content/handlers/javascript/fetcher.c']
src += sorted((NS / 'content/handlers/javascript/none').glob('*.c'))
src += [NS / 'content/handlers/image' / f for f in ('image.c', 'image_cache.c', 'bmp.c', 'ico.c', 'gif.c', 'png.c', 'jpeg.c')]
add('utils', 'S_UTILS'); add('utils/http', 'S_HTTP'); add('utils/nsurl', 'S_NSURL')
add('desktop', 'S_DESKTOP'); add('desktop', 'S_BROWSER')
src = [s for s in src if s.name not in ('font_haru.c',)]
fe = 'gui.c framebuffer.c schedule.c bitmap.c fetch.c findfile.c corewindow.c local_history.c clipboard.c font_internal.c'.split()
src += [FB / f for f in fe] + [FB / 'fbtk' / f for f in 'fbtk.c event.c fill.c bitmap.c user.c window.c text.c scroll.c osk.c'.split()]
src += gen
seen = set(); src = [s for s in src if not (s in seen or seen.add(s))]
missing = [s for s in src if not s.exists()]
if missing: sys.exit(f'faltan: {missing[:5]}')

CF = ['--target=x86_64-linux-musl', '-nostdinc', '-isystem', str(SR / 'include'), '-fPIE', '-mno-red-zone', '-O2', '-w', '-std=gnu99',
      '-fno-stack-protector', '-ffunction-sections', '-fdata-sections', '-D_ALIGNED=__attribute__((aligned))', '-DSTMTEXPR=1', '-DNDEBUG',
      '-D_POSIX_C_SOURCE=200809L', '-D_XOPEN_SOURCE=700', '-D_BSD_SOURCE', '-D_DEFAULT_SOURCE', '-D_NETBSD_SOURCE',
      '-Dnsframebuffer', '-Dsmall', '-DSTMTEXPR=1', '-DNETSURF_LOG_LEVEL=WARNING',
      '-DWITH_CURL', '-DWITH_BMP', '-DWITH_GIF', '-DWITH_PNG', '-DWITH_JPEG', '-DWITH_UTF8PROC',
      '-DNETSURF_UA_FORMAT_STRING="Mozilla/5.0 (X11; Linux x86_64) NetSurf/%d.%d SYSTEM-AI"',
      '-DNETSURF_HOMEPAGE="about:welcome"', '-DNETSURF_BUILTIN_LOG_FILTER="level:WARNING"', '-DNETSURF_BUILTIN_VERBOSE_FILTER="level:WARNING"',
      '-DNETSURF_FB_RESPATH="/Navegador3/"', '-DNETSURF_FB_FONTPATH=""',
      *[f'-D{x}=""' for x in ('NETSURF_FB_FONT_SANS_SERIF', 'NETSURF_FB_FONT_SANS_SERIF_BOLD', 'NETSURF_FB_FONT_SANS_SERIF_ITALIC',
                              'NETSURF_FB_FONT_SANS_SERIF_ITALIC_BOLD', 'NETSURF_FB_FONT_SERIF', 'NETSURF_FB_FONT_SERIF_BOLD',
                              'NETSURF_FB_FONT_MONOSPACE', 'NETSURF_FB_FONT_MONOSPACE_BOLD', 'NETSURF_FB_FONT_CURSIVE', 'NETSURF_FB_FONT_FANTASY')],
      f'-I{G}', f'-I{NS}', f'-I{NS}/include', f'-I{NS}/frontends', f'-I{NS}/content/handlers', f'-I{L}/include']
def cc(s):
    o = OBJ / (str(s.relative_to(NS)) if s.is_relative_to(NS) else s.name).replace(os.sep, '_').replace('/', '_')
    o = o.with_suffix('.o')
    if o.exists() and o.stat().st_mtime > s.stat().st_mtime: return o, None
    r = subprocess.run([str(B / 'clang.exe'), *CF, '-c', str(s), '-o', str(o)], capture_output=True, text=True)
    return o, (None if r.returncode == 0 else f'{s}:\n{r.stderr[:1200]}')
with ThreadPoolExecutor(os.cpu_count() or 4) as ex: res = list(ex.map(cc, src))
errs = [e for _, e in res if e]
for e in errs[:5]: print(e)
if errs: sys.exit(f'{len(errs)} errores de {len(src)}')
objs = [o for o, _ in res]
libs = ['nsfb', 'css', 'dom', 'hubbub', 'parserutils', 'wapcaplet', 'nsgif', 'nsbmp', 'nsutils', 'utf8proc', 'curl', 'mbedtls', 'png', 'jpeg', 'z', 'rt']
rsp = OBJ / 'link.rsp'; rsp.write_text('\n'.join('"' + str(o).replace('\\', '/') + '"' for o in objs))
out = H / 'netsurf'
run(B / 'ld.lld.exe', '-m', 'elf_x86_64', '-static', '-pie', '--no-dynamic-linker', '-z', 'text', '--gc-sections', '-o', out,
    SR / 'lib/rcrt1.o', SR / 'lib/crti.o', '@' + str(rsp), '--whole-archive', L / 'lib/libnsfb.a', '--no-whole-archive',
    '--start-group', *[L / f'lib/lib{x}.a' for x in libs[1:]], SR / 'lib/libc.a', '--end-group', SR / 'lib/crtn.o')
print('netsurf', out.stat().st_size, 'bytes,', len(objs), 'archivos')

# ---- Its files: Messages (English, framebuffer), the style sheets, the pages ----
msgs = []
for line in (NS / 'resources/FatMessages').read_text(encoding='utf-8').splitlines():
    m = re.match(r'^en\.(all|fb)\.([^:]+):(.*)$', line)
    if m: msgs.append(f'{m.group(2)}:{m.group(3)}')
(RES / 'Messages').write_text('\n'.join(msgs) + '\n', encoding='utf-8', newline='\n')
for f in ('default.css', 'internal.css', 'quirks.css', 'adblock.css', 'netsurf.png', 'ca-bundle'):
    s = NS / 'resources' / f
    if s.exists(): shutil.copy(s, RES / (f if f != 'ca-bundle' else 'ca-bundle.crt'))
shutil.copy(H / 'inicio.html', RES / 'welcome.html')
for f in ('credits.html', 'licence.html'):
    s = NS / 'resources/en' / f
    if s.exists(): shutil.copy(s, RES / f)
# Choices: RED.MOD has 4 connections; the certificates; the start page.
(RES / 'Choices').write_text('max_fetchers:8\nmax_fetchers_per_host:4\nmax_cached_fetch_handles:4\nca_bundle:/Navegador3/ca-bundle.crt\nhomepage_url:file:///Navegador3/welcome.html\n', newline='\n')
print('recursos en', RES)
