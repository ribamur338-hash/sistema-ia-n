# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Libros de prueba para el lector, en libro/pruebas: un mismo texto en cada formato que se puede fabricar aquí."""
import zipfile, zlib, struct
from pathlib import Path
O = Path(__file__).parent / 'pruebas'; O.mkdir(exist_ok=True)
P1 = 'Primer párrafo del libro, con acentos: canción, pingüino y mañana. ¿Qué tal? ¡Muy bien!'
P2 = 'Segundo párrafo: «comillas» y — rayas — en el texto.'
TXT = P1 + '\n\n' + P2 + '\n'

(O / 'utf8.txt').write_text(TXT, 'utf-8')
(O / 'latin1.txt').write_bytes(TXT.replace('—', '-').encode('cp1252'))
(O / 'utf16.txt').write_bytes(TXT.encode('utf-16'))
(O / 'cortado.txt').write_text('Primer párrafo del libro, con acentos: canción,\npingüino y mañana. ¿Qué tal? ¡Muy bien!\n\n' + P2 + '\n', 'utf-8')
(O / 'lineas.txt').write_text(P1 + '\n' + P2 + '\n', 'utf-8')
(O / 'nota.md').write_text('# Título\n\n' + P1.replace('acentos', '**acentos**') + ' [enlace](http://x.y) ![foto](f.png)\n\n```\ncodigo()\n```\n\n- ' + P2 + '\n', 'utf-8')
H = f'<html><head><title>No</title><style>p{{x:1}}</style></head><body><h1>Título</h1><p>{P1.replace("ñ", "&ntilde;")}</p><script>no()</script><p>{P2}</p></body></html>'
(O / 'pagina.html').write_text(H, 'utf-8')
(O / 'pagina1252.htm').write_bytes(H.replace('—', '-').replace('<head>', '<head><meta charset="windows-1252">').encode('cp1252'))
def rtf_esc(s): return ''.join(c if ord(c) < 128 else (f"\\'{ord(c):02x}" if ord(c) < 256 else f'\\u{ord(c)}?') for c in s)
(O / 'doc.rtf').write_text('{\\rtf1\\ansi\\ansicpg1252{\\fonttbl{\\f0 Arial;}}{\\*\\generator X;}\\f0 ' + rtf_esc(P1) + '\\par ' + rtf_esc(P2) + '\\par}', 'ascii')
def zipw(name, files):
    with zipfile.ZipFile(O / name, 'w', zipfile.ZIP_DEFLATED) as z:
        for n, d in files: z.writestr(n, d, compress_type=zipfile.ZIP_STORED if n == 'mimetype' else zipfile.ZIP_DEFLATED)
X = lambda b: f'<?xml version="1.0" encoding="utf-8"?><html xmlns="http://www.w3.org/1999/xhtml"><head><title>t</title></head><body>{b}</body></html>'
zipw('libro.epub', [('mimetype', 'application/epub+zip'),
    ('META-INF/container.xml', '<?xml version="1.0"?><container><rootfiles><rootfile full-path="OEBPS/content.opf" media-type="application/oebps-package+xml"/></rootfiles></container>'),
    ('OEBPS/content.opf', '<package><manifest><item id="c2" href="text/cap%202.xhtml" media-type="application/xhtml+xml"/><item id="c1" href="text/cap1.xhtml" media-type="application/xhtml+xml"/></manifest><spine><itemref idref="c1"/><itemref idref="c2"/></spine></package>'),
    ('OEBPS/text/cap1.xhtml', X(f'<p>{P1}</p>')), ('OEBPS/text/cap 2.xhtml', X(f'<p>{P2}</p>'))])
W = '<w:p><w:r><w:t xml:space="preserve">{}</w:t></w:r></w:p>'
zipw('documento.docx', [('[Content_Types].xml', '<Types/>'), ('word/document.xml', '<?xml version="1.0" encoding="UTF-8"?><w:document><w:body>' + W.format(P1[:30]).replace('</w:t></w:r></w:p>', '</w:t></w:r><w:r><w:instrText>NO</w:instrText><w:t>' + P1[30:] + '</w:t></w:r></w:p>') + W.format(P2) + '</w:body></w:document>')])
zipw('documento.odt', [('mimetype', 'application/vnd.oasis.opendocument.text'), ('content.xml', f'<?xml version="1.0" encoding="UTF-8"?><office:document-content><office:body><office:text><text:sequence-decls><text:sequence-decl/></text:sequence-decls><text:h>Título</text:h><text:p>{P1.replace(" y ", "<text:s/>y ")}<office:annotation><text:p>NO</text:p></office:annotation></text:p><text:p>{P2}</text:p></office:text></office:body></office:document-content>')])
FB = f'<?xml version="1.0" encoding="{{e}}"?><FictionBook><description><title-info><book-title>NO</book-title></title-info></description><body><title><p>Título</p></title><section><p>{{a}}</p><p>{{b}}</p></section></body><binary id="x">QUJD</binary></FictionBook>'
(O / 'libro.fb2').write_text(FB.format(e='utf-8', a=P1, b=P2), 'utf-8')
(O / 'ruso.fb2').write_bytes(FB.format(e='windows-1251', a='Привет, мир.', b='Это вторая строка.').replace('Título', 'Глава').encode('cp1251'))
zipw('libro.fb2.zip', [('libro.fb2', FB.format(e='utf-8', a=P1, b=P2))])
s = 'SAIDOC1\n'.encode() + struct.pack('<H', 1) + bytes([0, 5]) + b'Arial' + bytes([0, 12]) + struct.pack('<I', 0)
t = (P1 + '\n' + P2).replace('—', '-').encode('latin-1'); s += struct.pack('<I', len(t)) + t + struct.pack('<I', 1) + struct.pack('<I', len(t)) + b'\0'
(O / 'nota.sai').write_bytes(s)

# Kindle (MOBI con PalmDOC): un registro de texto con su byte de cola (extra flags = 1)
def palmdoc(b):
    o = bytearray(); i = 0
    while i < len(b):
        best = (0, 0)
        for dist in range(1, min(i, 2047) + 1):
            l = 0
            while l < 10 and i + l < len(b) and b[i + l - dist] == b[i + l]: l += 1
            if l > best[0]: best = (l, dist)
        if best[0] >= 3: v = 0x8000 | best[1] << 3 | (best[0] - 3); o += struct.pack('>H', v); i += best[0]; continue
        c = b[i]
        if c == 32 and i + 1 < len(b) and 0x40 <= b[i + 1] <= 0x7f: o.append(b[i + 1] ^ 0x80); i += 2; continue
        if c == 0 or 9 <= c <= 0x7f: o.append(c); i += 1; continue
        j = i; run = bytearray()
        while j < len(b) and len(run) < 8 and not (b[j] == 0 or 9 <= b[j] <= 0x7f): run.append(b[j]); j += 1
        o.append(len(run)); o += run; i = j
    return bytes(o)
html = f'<html><body><p>{P1}</p><mbp:pagebreak/><p>{P2} {P2}</p></body></html>'.encode('utf-8')
rec1 = palmdoc(html) + b'\x00'
mobi = bytearray(b'MOBI' + struct.pack('>III', 0xe8, 2, 65001)); mobi += bytes(0xe8 - len(mobi)); struct.pack_into('>H', mobi, 0xe2, 1)
rec0 = struct.pack('>HHIHHHH', 2, 0, len(html), 1, 4096, 0, 0) + bytes(mobi)
hdr = bytearray(b'Libro de prueba'.ljust(32, b'\0') + bytes(28) + b'BOOKMOBI' + bytes(8) + struct.pack('>H', 2))
off = len(hdr) + 16 + 2
hdr += struct.pack('>IxxxxIxxxx', off, off + len(rec0)) + b'\0\0'
# (attr+uid are the x's: 4 bytes each)
(O / 'libro.mobi').write_bytes(bytes(hdr) + rec0 + rec1)

# PDF: dos páginas; la 1 con WinAnsi + Differences (en un /ObjStm) y recursos heredados, la 2 con Type0 + ToUnicode
def flate(b): return zlib.compress(b)
c1 = (b'BT /F1 12 Tf 72 720 Td (Primer p\xe1rrafo del libro, con acentos: canci\xf3n y ma\x01ana.) Tj 0 -14 Td '
      b'(Esta l\xednea sigue el mismo p\xe1rrafo y corta una pala-) Tj 0 -14 Td (bra en dos.) Tj 0 -30 Td '
      b'(Segundo p\xe1rrafo tras un hueco grande.) Tj ET BT /F1 10 Tf 300 40 Td (1) Tj ET')
txt2 = 'Página dos: ¿qué tal?'; cids = {}
for ch in txt2: cids.setdefault(ch, len(cids) + 1)
hexs = ''.join(f'{cids[ch]:04X}' for ch in txt2)
c2 = f'BT /F2 11 Tf 1 0 0 1 72 700 Tm [<{hexs[:20]}> -40 <{hexs[20:]}>] TJ 0 -14 Td <01000101> Tj ET'.encode()
cm = 'begincmap 1 begincodespacerange <0000> <FFFF> endcodespacerange ' + f'{len(cids)} beginbfchar ' + ' '.join(f'<{v:04X}> <{ord(k):04X}>' for k, v in cids.items()) + ' endbfchar 1 beginbfrange <0100> <0103> <0061> endbfrange endcmap'
objs = {}
objs[1] = b'<< /Type /Catalog /Pages 2 0 R >>'
objs[2] = b'<< /Type /Pages /Kids [3 0 R 6 0 R] /Count 2 /Resources << /Font << /F1 5 0 R >> >> >>'
objs[3] = b'<< /Type /Page /Parent 2 0 R /Contents 4 0 R >>'
objs[4] = b'<< /Length %d /Filter /FlateDecode >>\nstream\n' % len(flate(c1)) + flate(c1) + b'\nendstream'
objs[6] = b'<< /Type /Page /Parent 2 0 R /Contents [9 0 R] /Resources << /Font << /F2 7 0 R >> >> >>'
objs[7] = b'<< /Type /Font /Subtype /Type0 /BaseFont /X /Encoding /Identity-H /ToUnicode 8 0 R >>'
objs[8] = b'<< /Length %d /Filter [/FlateDecode] >>\nstream\n' % len(flate(cm.encode())) + flate(cm.encode()) + b'\nendstream'
objs[9] = b'<< /Length %d >>\nstream\n' % len(c2) + c2 + b'\nendstream'
f5 = b'<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica /Encoding << /Type /Encoding /Differences [1 /ntilde] >> >>'
stm = b'5 0 ' + f5
objs[10] = b'<< /Type /ObjStm /N 1 /First 4 /Length %d /Filter /FlateDecode >>\nstream\n' % len(flate(stm)) + flate(stm) + b'\nendstream'
pdf = bytearray(b'%PDF-1.5\n%\xe2\xe3\xcf\xd3\n')
for k in sorted(objs): pdf += b'%d 0 obj\n' % k + objs[k] + b'\nendobj\n'
pdf += b'trailer\n<< /Root 1 0 R >>\n%%EOF\n'
(O / 'libro.pdf').write_bytes(bytes(pdf))
print('hechos', len(list(O.iterdir())))
