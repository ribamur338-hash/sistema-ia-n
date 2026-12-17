# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Eleventh set of notes (IA/Registro/practica.txt, 2026-12-12): the 6 of level 5 coder has not solved.
Evaluar con variables (undefined / out of memory: operators pushed and popped wrongly), Rectangulo en histograma
(no output in 1 s), Ordenar por frecuencia (gave each number once), Potencia de matriz (multiplied wrongly), Cola
de prioridad (order of equal priorities), Sigue el patron (checked only one direction). Each note is tested with
Node against the level 5 test. Usage: python apuntes_atascos11.py -> salida/apuntes_atascos11.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
NOTES = [
 ('Evaluar con variables',
  'No mezcles pilas de operadores: escribe un analizador por niveles. Primero parte el texto en piezas (numeros, '
  'nombres, + - * / ( )). Luego tres funciones: suma() llama a producto() y junta con + y -; producto() llama a '
  'factor() y junta con * y /; factor() lee un numero, una variable (variables[nombre]), un "-" delante (devuelve '
  '-factor()) o "(" suma() ")". Un indice p avanza por las piezas. Asi la prioridad sale sola.',
  '''function evaluar(expresion, variables) {
  var piezas = [], i = 0;
  while (i < expresion.length) {
    var c = expresion[i];
    if (c === " ") { i++; continue; }
    if ("+-*/()".indexOf(c) >= 0) { piezas.push(c); i++; continue; }
    var j = i;
    while (j < expresion.length && " +-*/()".indexOf(expresion[j]) < 0) j++;
    piezas.push(expresion.slice(i, j));
    i = j;
  }
  var p = 0;
  function factor() {
    var x = piezas[p++];
    if (x === "(") { var r = suma(); p++; return r; }
    if (x === "-") return -factor();
    var n = Number(x);
    return isNaN(n) ? variables[x] : n;
  }
  function producto() {
    var r = factor();
    while (piezas[p] === "*" || piezas[p] === "/") {
      var op = piezas[p++], b = factor();
      r = op === "*" ? r * b : r / b;
    }
    return r;
  }
  function suma() {
    var r = producto();
    while (piezas[p] === "+" || piezas[p] === "-") {
      var op = piezas[p++], b = producto();
      r = op === "+" ? r + b : r - b;
    }
    return r;
  }
  return suma();
}
'''),
 ('Rectangulo en histograma',
  'Hay un limite de 1 segundo: nada de bucles que no terminan. Lo seguro y suficiente: para cada barra i, recorre '
  'j desde i hacia la derecha guardando la altura minima vista; el area es minima * (j - i + 1); quedate con la '
  'mayor. Dos bucles for con final claro. Lista vacia: 0.',
  '''function rectanguloMayor(alturas) {
  var mejor = 0;
  for (var i = 0; i < alturas.length; i++) {
    var minima = Infinity;
    for (var j = i; j < alturas.length; j++) {
      if (alturas[j] < minima) minima = alturas[j];
      var area = minima * (j - i + 1);
      if (area > mejor) mejor = area;
    }
  }
  return mejor;
}
'''),
 ('Ordenar por frecuencia',
  'Se devuelven TODOS los numeros, repetidos, no uno de cada: [4,6,2,6,4,4] da [4,4,4,6,6,2]. Cuenta cuantas veces '
  'sale cada uno y ordena una COPIA de la lista entera con: primero el de mas veces; si empatan, el menor.',
  '''function ordenarPorFrecuencia(lista) {
  var veces = {};
  lista.forEach(function (x) { veces[x] = (veces[x] || 0) + 1; });
  return lista.slice().sort(function (a, b) {
    return veces[b] - veces[a] || a - b;
  });
}
'''),
 ('Potencia de matriz',
  'Escribe aparte multiplicar(a, b): c[i][j] = suma de a[i][k] * b[k][j] para todo k (tres bucles). Luego: resultado '
  '= identidad; mientras n > 0: si n es impar, resultado = multiplicar(resultado, base); base = multiplicar(base, '
  'base); n = Math.floor(n / 2). No multipliques la matriz por si misma n veces seguidas.',
  '''function multiplicar(a, b) {
  var n = a.length, c = [];
  for (var i = 0; i < n; i++) {
    c.push([]);
    for (var j = 0; j < n; j++) {
      var s = 0;
      for (var k = 0; k < n; k++) s += a[i][k] * b[k][j];
      c[i].push(s);
    }
  }
  return c;
}
function potenciaMatriz(m, n) {
  var r = m.map(function (fila, i) { return fila.map(function (_, j) { return i === j ? 1 : 0; }); });
  var base = m;
  while (n > 0) {
    if (n % 2 === 1) r = multiplicar(r, base);
    base = multiplicar(base, base);
    n = Math.floor(n / 2);
  }
  return r;
}
'''),
 ('Cola de prioridad',
  'Con prioridades iguales sale el que entro ANTES. Guarda cada elemento con un numero de orden de llegada y, al '
  'sacar, busca el de menor prioridad y, si empatan, el de menor orden. Vacia: sacar() devuelve null.',
  '''class ColaPrioridad {
  constructor() { this.items = []; this.llegada = 0; }
  meter(valor, prioridad) { this.items.push({ valor: valor, prioridad: prioridad, orden: this.llegada++ }); }
  sacar() {
    if (this.items.length === 0) return null;
    var m = 0;
    for (var i = 1; i < this.items.length; i++) {
      var a = this.items[i], b = this.items[m];
      if (a.prioridad < b.prioridad || (a.prioridad === b.prioridad && a.orden < b.orden)) m = i;
    }
    return this.items.splice(m, 1)[0].valor;
  }
  tamano() { return this.items.length; }
}
'''),
 ('Sigue el patron',
  'Hay que comprobar en LOS DOS sentidos: letra -> palabra y palabra -> letra. "abba" con "perro gato gato pez" '
  'falla porque la "a" ya era "perro"; "aaaa" con "perro gato..." falla porque la "a" no puede ser dos palabras. '
  'Usa dos Map. Si el numero de palabras no es el de letras, false.',
  '''function sigueElPatron(patron, texto) {
  var palabras = texto.split(" ");
  if (palabras.length !== patron.length) return false;
  var deLetra = new Map(), dePalabra = new Map();
  for (var i = 0; i < patron.length; i++) {
    var l = patron[i], w = palabras[i];
    if (deLetra.has(l) && deLetra.get(l) !== w) return false;
    if (dePalabra.has(w) && dePalabra.get(w) !== l) return false;
    deLetra.set(l, w);
    dePalabra.set(w, l);
  }
  return true;
}
''')]
lines = (S / 'ejercicios5.txt').read_text(encoding='utf-8').split('\n')
out = ''
for title, why, code in NOTES:
    test = [l.split('\t')[2] for l in lines if l.startswith(title + '\t')][0]
    o = subprocess.run(['node', '-e', code + '\n;' + test], capture_output=True, text=True)
    print(title, o.stdout.strip(), o.stderr[:300])
    assert o.stdout.split('\n')[0] == 'OK'
    e = f'\x01Apunte: {title} (en JavaScript)\tprofesor\n{why}\n```javascript\n{code}```\n'
    assert len(e.encode()) < 1600, (title, len(e.encode()))   # prog_apunte keeps 1600 bytes
    out += e
p = S / 'apuntes_atascos11.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
