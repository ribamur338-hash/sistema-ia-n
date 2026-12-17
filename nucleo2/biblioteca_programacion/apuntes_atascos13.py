# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Thirteenth set of notes (IA/Registro/practica.txt, 2026-12-14): the 6 of level 7 coder has not solved.
Rectangulo de unos (heights wrong), Base menos dos (loop never ended), Lista montana (took equal neighbours as going
up), Texto repetido (missed the 3-times case), Asteroides que chocan (gave the list back untouched), Letras sin repetir
en orden (sorted the letters instead of using a stack). Each note is tested with Node against the level 7 test.
Usage: python apuntes_atascos13.py -> salida/apuntes_atascos13.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
NOTES = [
 ('Rectangulo de unos',
  'Lleva un arreglo "alto" con una casilla por columna. En cada fila: si la letra es "1" suma 1 a alto[j]; si es '
  '"0" ponlo a 0. Con esas alturas calcula el mayor rectangulo del histograma con una pila de posiciones de alturas '
  'crecientes (anade un 0 al final para vaciarla). El area es altura * ancho, y el ancho es i - (cima nueva) - 1, o i '
  'si la pila queda vacia. La respuesta es el mayor de todas las filas.',
  '''function rectanguloDeUnos(m) {
  if (m.length === 0) return 0;
  var ancho = m[0].length, alto = [], mejor = 0;
  for (var j = 0; j < ancho; j++) alto.push(0);
  for (var f = 0; f < m.length; f++) {
    for (var j = 0; j < ancho; j++) alto[j] = m[f][j] === "1" ? alto[j] + 1 : 0;
    var pila = [];
    for (var i = 0; i <= ancho; i++) {
      var h = i < ancho ? alto[i] : 0;
      while (pila.length > 0 && alto[pila[pila.length - 1]] >= h) {
        var a = alto[pila.pop()];
        var w = pila.length === 0 ? i : i - pila[pila.length - 1] - 1;
        if (a * w > mejor) mejor = a * w;
      }
      pila.push(i);
    }
  }
  return mejor;
}
'''),
 ('Base menos dos',
  'Divide entre -2 mientras n no sea 0. El resto r = n % 2 puede salir -1 en JavaScript: usa r = Math.abs(n % 2) '
  '(0 o 1), escribe esa cifra delante y haz n = (n - r) / -2, que siempre es exacto. Si n empieza en 0 devuelve "0". '
  'Con Math.floor o con n / -2 sin restar r el bucle no termina.',
  '''function baseMenosDos(n) {
  if (n === 0) return "0";
  var s = "";
  while (n !== 0) {
    var r = Math.abs(n % 2);
    s = r + s;
    n = (n - r) / -2;
  }
  return s;
}
'''),
 ('Lista montana',
  'Estrictamente quiere decir que dos vecinos iguales lo estropean. Sube con i mientras lista[i] < lista[i+1]. Si i '
  'es 0 (no subio) o es el ultimo (no baja), false. Luego baja mientras lista[i] > lista[i+1]. Solo es montana si '
  'llegas al final. Con [3,5,5]: sube a 5, pero 5 > 5 es falso y no llega al final.',
  '''function esMontana(lista) {
  var n = lista.length, i = 0;
  if (n < 3) return false;
  while (i + 1 < n && lista[i] < lista[i + 1]) i++;
  if (i === 0 || i === n - 1) return false;
  while (i + 1 < n && lista[i] > lista[i + 1]) i++;
  return i === n - 1;
}
'''),
 ('Texto repetido',
  'Prueba cada largo L desde 1 hasta la mitad del texto que divida exactamente su longitud. Si el trozo de 0 a L '
  'repetido longitud / L veces es igual al texto, true. Si ningun L vale, false. No mires solo la mitad: '
  '"abcabcabc" se forma con "abc" repetido 3 veces.',
  '''function esRepeticion(texto) {
  var n = texto.length;
  for (var L = 1; L <= n / 2; L++) {
    if (n % L !== 0) continue;
    var trozo = texto.slice(0, L), hecho = "";
    for (var k = 0; k < n / L; k++) hecho += trozo;
    if (hecho === texto) return true;
  }
  return false;
}
'''),
 ('Asteroides que chocan',
  'Usa una pila con los que quedan. Un positivo siempre entra. Un negativo choca con la cima mientras esta sea '
  'positiva: si la cima es menor que su tamano, saca la cima y sigue; si es igual, saca la cima y el negativo '
  'desaparece; si es mayor, el negativo desaparece. Si no ha desaparecido al acabar, entra en la pila.',
  '''function chocarAsteroides(lista) {
  var pila = [];
  for (var i = 0; i < lista.length; i++) {
    var a = lista[i], vivo = true;
    while (vivo && a < 0 && pila.length > 0 && pila[pila.length - 1] > 0) {
      var cima = pila[pila.length - 1];
      if (cima < -a) {
        pila.pop();
      } else {
        if (cima === -a) pila.pop();
        vivo = false;
      }
    }
    if (vivo) pila.push(a);
  }
  return pila;
}
'''),
 ('Letras sin repetir en orden',
  'No ordenes: el resultado conserva el orden del texto. Cuenta cuantas veces queda cada letra. Recorre el texto con '
  'una pila: resta 1 a la cuenta de la letra; si ya esta en la pila, sigue. Si no, mientras la cima sea mayor que la '
  'letra y la cima aun vuelva a salir (cuenta > 0), sacala. Luego mete la letra. "cbacdcbc" da "acdb".',
  '''function letrasMenores(texto) {
  var queda = {}, dentro = {}, pila = [];
  for (var i = 0; i < texto.length; i++) queda[texto[i]] = (queda[texto[i]] || 0) + 1;
  for (var i = 0; i < texto.length; i++) {
    var l = texto[i];
    queda[l]--;
    if (dentro[l]) continue;
    while (pila.length > 0 && pila[pila.length - 1] > l && queda[pila[pila.length - 1]] > 0) {
      dentro[pila.pop()] = false;
    }
    pila.push(l);
    dentro[l] = true;
  }
  return pila.join("");
}
''')]
lines = (S / 'ejercicios7.txt').read_text(encoding='utf-8').split('\n')
out = ''
for title, why, code in NOTES:
    test = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0]
    o = subprocess.run(['node', '-e', code + '\n;' + test], capture_output=True, text=True)
    print(title, o.stdout.strip(), o.stderr[:300])
    assert o.stdout.split('\n')[0] == 'OK'
    e = f'\x01Apunte: {title} (en JavaScript)\tprofesor\n{why}\n```javascript\n{code}```\n'
    assert len(e.encode()) < 1600, (title, len(e.encode()))   # prog_apunte keeps 1600 bytes
    out += e
p = S / 'apuntes_atascos13.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
