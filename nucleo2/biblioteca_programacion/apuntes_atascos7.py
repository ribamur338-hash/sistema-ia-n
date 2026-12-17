# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Seventh set of notes (practicando.txt, 2026-12-05): "Pequeno interprete", 7 attempts failed: returned {} (registers kept
elsewhere), looped forever on "salta", and threw on "suma b 2" (number taken as a register). Readable, as apuntes_atascos6.
Usage: python apuntes_atascos7.py  ->  salida/apuntes_atascos7.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
WHY = ('Los registros van en un objeto r, y ese mismo r es lo que se devuelve. El tercer dato puede ser un numero ("2") o un '
       'registro ("x"): mira si es numero antes de buscarlo. "salta" mueve i sin el i++ y solo si el registro no es 0; '
       'el bucle acaba cuando i se sale de la lista.')
CODE = '''function interpretar(programa) {
  var r = {};
  var i = 0;
  function dato(t) {
    if (/^-?[0-9]+$/.test(t)) return Number(t);
    return r[t] || 0;
  }
  while (i >= 0 && i < programa.length) {
    var partes = programa[i].split(' ');
    var orden = partes[0], x = partes[1], v = partes[2];
    if (!(x in r)) r[x] = 0;
    if (orden === 'pon') r[x] = dato(v);
    else if (orden === 'suma') r[x] = r[x] + dato(v);
    else if (orden === 'resta') r[x] = r[x] - dato(v);
    else if (orden === 'salta' && r[x] !== 0) {
      i = i + dato(v);
      continue;
    }
    i++;
  }
  return r;
}
'''
test = [l.split('\t')[2] for l in (S / 'ejercicios4.txt').read_text(encoding='utf-8').split('\n') if l.startswith('Pequeno interprete\t')][0]
o = subprocess.run(['node', '-e', CODE + '\n;' + test], capture_output=True, text=True)
print(o.stdout, o.stderr[:300])
assert o.stdout.split('\n')[0] == 'OK'
e = f'\x01Apunte: Pequeno interprete (en JavaScript)\tprofesor\n{WHY}\n```javascript\n{CODE}```\n'
assert len(e.encode()) < 1600, len(e.encode())   # prog_apunte keeps 1600 bytes
p = S / 'apuntes_atascos7.txt'
p.write_text(e, encoding='utf-8', newline='\n')
print(p.name, len(e))
