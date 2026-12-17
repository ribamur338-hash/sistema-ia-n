# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Twelfth set of notes (IA/Registro/practica.txt, 2026-12-13): the 3 of level 6 coder has not solved.
Intervalos que se cruzan (merged intervals and counted merges), Ventana minima (compared only the number of different
letters, the loop never ended), Puntuacion de bolos (walked the whole list instead of 10 turns, added the bonus throws
again). Each note is tested with Node against the level 6 test. Usage: python apuntes_atascos12.py
-> salida/apuntes_atascos12.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
NOTES = [
 ('Intervalos que se cruzan',
  'No fusiones intervalos: se pide cuantos QUITAR. Ordena por el FIN (no por el inicio). Recorre guardando el fin '
  'del ultimo que te quedas. Si el siguiente empieza en ese fin o despues, te lo quedas y su fin pasa a ser el '
  'nuevo; si empieza antes, lo quitas y sumas 1. Con [[1,2],[2,3],[3,4],[1,3]] solo se quita [1,3].',
  '''function quitarSolapes(intervalos) {
  var orden = intervalos.slice().sort(function (a, b) { return a[1] - b[1]; });
  var fin = -Infinity, quitados = 0;
  for (var i = 0; i < orden.length; i++) {
    if (orden[i][0] >= fin) {
      fin = orden[i][1];
    } else {
      quitados++;
    }
  }
  return quitados;
}
'''),
 ('Ventana minima',
  'Cuenta las repeticiones: "falta" empieza en letras.length. Al meter por la derecha una letra que aun se necesita '
  '(necesito[l] > 0) resta 1 a falta; siempre resta 1 a necesito[l]. Mientras falta sea 0 la ventana vale: guardala '
  'si es mas corta y saca la letra de la izquierda: suma 1 a necesito y, si pasa a ser mayor que 0, suma 1 a falta. '
  'Asi el bucle de dentro siempre termina.',
  '''function ventanaMinima(texto, letras) {
  if (letras.length === 0) return "";
  var necesito = {};
  for (var k = 0; k < letras.length; k++) {
    necesito[letras[k]] = (necesito[letras[k]] || 0) + 1;
  }
  var falta = letras.length, izq = 0, mejor = "";
  for (var der = 0; der < texto.length; der++) {
    var l = texto[der];
    if (necesito[l] !== undefined) {
      if (necesito[l] > 0) falta--;
      necesito[l]--;
    }
    while (falta === 0) {
      if (mejor === "" || der - izq + 1 < mejor.length) mejor = texto.slice(izq, der + 1);
      var s = texto[izq];
      if (necesito[s] !== undefined) {
        necesito[s]++;
        if (necesito[s] > 0) falta++;
      }
      izq++;
    }
  }
  return mejor;
}
'''),
 ('Puntuacion de bolos',
  'Cuenta EXACTAMENTE 10 turnos (for de 0 a 9), no recorras la lista hasta el final: las tiradas de despues del '
  'turno 10 solo valen como premio. Pleno: 10 + t[i+1] + t[i+2] y avanza 1. Semipleno: 10 + t[i+2] y avanza 2. '
  'Normal: t[i] + t[i+1] y avanza 2.',
  '''function bolos(tiradas) {
  var total = 0, i = 0;
  for (var turno = 0; turno < 10; turno++) {
    if (tiradas[i] === 10) {
      total += 10 + tiradas[i + 1] + tiradas[i + 2];
      i += 1;
    } else if (tiradas[i] + tiradas[i + 1] === 10) {
      total += 10 + tiradas[i + 2];
      i += 2;
    } else {
      total += tiradas[i] + tiradas[i + 1];
      i += 2;
    }
  }
  return total;
}
''')]
lines = (S / 'ejercicios6.txt').read_text(encoding='utf-8').split('\n')
out = ''
for title, why, code in NOTES:
    test = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0]
    o = subprocess.run(['node', '-e', code + '\n;' + test], capture_output=True, text=True)
    print(title, o.stdout.strip(), o.stderr[:300])
    assert o.stdout.split('\n')[0] == 'OK'
    e = f'\x01Apunte: {title} (en JavaScript)\tprofesor\n{why}\n```javascript\n{code}```\n'
    assert len(e.encode()) < 1600, (title, len(e.encode()))   # prog_apunte keeps 1600 bytes
    out += e
p = S / 'apuntes_atascos12.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
