# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Sixth set of notes (practicando.txt, 2026-12-02): "Leer JSON sencillo" again, readable. The one of apuntes_atascos5 was the
reference in one line, and the model copied pieces of it with other names ("'s' is not defined"). prog_apunte takes the last
note of a title. Usage: python apuntes_atascos6.py  ->  salida/apuntes_atascos6.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
WHY = ('Una sola posicion i para todo el texto. Cada funcion lee lo suyo y deja i justo detras. No partas el texto por comas: '
       'dentro de una lista puede haber otra.')
CODE = '''function leerJSON(texto) {
  var i = 0;
  function espacios() { while (texto[i] === ' ' || texto[i] === '\\n') i++; }
  function cadena() {
    var fin = texto.indexOf('"', i + 1);
    var t = texto.slice(i + 1, fin);
    i = fin + 1;
    return t;
  }
  function lista() {
    var r = [];
    i++; espacios();
    while (texto[i] !== ']') {
      r.push(valor()); espacios();
      if (texto[i] === ',') i++;
      espacios();
    }
    i++;
    return r;
  }
  function objeto() {
    var r = {};
    i++; espacios();
    while (texto[i] !== '}') {
      var clave = cadena(); espacios();
      i++;
      r[clave] = valor(); espacios();
      if (texto[i] === ',') i++;
      espacios();
    }
    i++;
    return r;
  }
  function valor() {
    espacios();
    if (texto[i] === '{') return objeto();
    if (texto[i] === '[') return lista();
    if (texto[i] === '"') return cadena();
    var ini = i;
    while (i < texto.length && ',]} \\n'.indexOf(texto[i]) < 0) i++;
    var p = texto.slice(ini, i);
    if (p === 'true') return true;
    if (p === 'false') return false;
    if (p === 'null') return null;
    return Number(p);
  }
  return valor();
}
'''
test = [l.split('\t')[2] for l in (S / 'ejercicios2.txt').read_text(encoding='utf-8').split('\n') if l.startswith('Leer JSON sencillo\t')][0]
extra = ';console.log(JSON.stringify(leerJSON(\' [1 , {"a":[ ]} , "x, y" , -2.5 ] \')))'
o = subprocess.run(['node', '-e', CODE + '\n;' + test + extra], capture_output=True, text=True)
print(o.stdout, o.stderr[:300])
assert o.stdout.split('\n')[:2] == ['OK', '[1,{"a":[]},"x, y",-2.5]']
e = f'\x01Apunte: Leer JSON sencillo (en JavaScript)\tprofesor\n{WHY}\n```javascript\n{CODE}```\n'
assert len(e.encode()) < 1600, len(e.encode())   # prog_apunte keeps 1600 bytes
p = S / 'apuntes_atascos6.txt'
p.write_text(e, encoding='utf-8', newline='\n')
print(p.name, len(e))
