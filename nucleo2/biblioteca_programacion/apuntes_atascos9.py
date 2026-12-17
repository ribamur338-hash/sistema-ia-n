# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Ninth set of notes (practicando.txt, 2026-12-11): "A UTF-8", 5 attempts failed, always the same case: an emoji
(two UTF-16 units, a surrogate pair) came out as two 3-byte sequences [237,160,189,237,184,128] instead of one 4-byte
sequence. It walked the text with charCodeAt one unit at a time. "Desde UTF-8" is the other one left in the list (the
reverse: 4 bytes must give back the pair). Readable, as apuntes_atascos6. Usage: python apuntes_atascos9.py
->  salida/apuntes_atascos9.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
NOTES = [
 ('A UTF-8',
  'La trampa: un emoji son DOS unidades en el texto de JavaScript (un par sustituto) y hay que juntarlas en UN codigo antes '
  'de pasarlo a bytes. Recorre el texto con for (var ch of texto) y usa ch.codePointAt(0), que ya da el codigo entero '
  '(128512 para el emoji), no charCodeAt. Luego: menos de 128 un byte; menos de 2048 dos; menos de 65536 tres; si no, cuatro.',
  '''function aUtf8(texto) {
  var bytes = [];
  for (var ch of texto) {
    var c = ch.codePointAt(0);
    if (c < 128) {
      bytes.push(c);
    } else if (c < 2048) {
      bytes.push(192 | (c >> 6), 128 | (c & 63));
    } else if (c < 65536) {
      bytes.push(224 | (c >> 12), 128 | ((c >> 6) & 63), 128 | (c & 63));
    } else {
      bytes.push(240 | (c >> 18), 128 | ((c >> 12) & 63), 128 | ((c >> 6) & 63), 128 | (c & 63));
    }
  }
  return bytes;
}
'''),
 ('Desde UTF-8',
  'Al reves: el primer byte dice cuantos vienen (menos de 128: 1; 192 a 223: 2; 224 a 239: 3; 240 o mas: 4); se juntan los '
  '6 bits de cada byte siguiente. Para un codigo de 65536 o mas usa String.fromCodePoint(c), que crea el par sustituto; '
  'String.fromCharCode(c) lo romperia.',
  '''function deUtf8(bytes) {
  var texto = '';
  var i = 0;
  while (i < bytes.length) {
    var b = bytes[i];
    var c, n;
    if (b < 128) { c = b; n = 0; }
    else if (b < 224) { c = b & 31; n = 1; }
    else if (b < 240) { c = b & 15; n = 2; }
    else { c = b & 7; n = 3; }
    for (var k = 1; k <= n; k++) c = (c << 6) | (bytes[i + k] & 63);
    texto += String.fromCodePoint(c);
    i += n + 1;
  }
  return texto;
}
''')]
lines = (S / 'ejercicios4.txt').read_text(encoding='utf-8').split('\n')
out = ''
for title, why, code in NOTES:
    test = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0]
    o = subprocess.run(['node', '-e', code + '\n;' + test], capture_output=True, text=True)
    print(title, o.stdout.strip(), o.stderr[:300])
    assert o.stdout.split('\n')[0] == 'OK'
    e = f'\x01Apunte: {title} (en JavaScript)\tprofesor\n{why}\n```javascript\n{code}```\n'
    assert len(e.encode()) < 1600, (title, len(e.encode()))   # prog_apunte keeps 1600 bytes
    out += e
p = S / 'apuntes_atascos9.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
