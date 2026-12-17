# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Tenth set of notes (practicando.txt, 2026-12-12): "Camino con pesos", 4 attempts failed, always
TypeError: cannot read property of undefined. The target node "D" has no entry in the graph object, and the code read
grafo[nodo][vecino] for it. Readable, as apuntes_atascos9. Usage: python apuntes_atascos10.py -> salida/apuntes_atascos10.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
NOTES = [
 ('Camino con pesos',
  'La trampa: un nodo que solo aparece como vecino (como "D") NO tiene entrada en el grafo, asi que grafo["D"] es '
  'undefined y leer grafo["D"][algo] da TypeError. Usa siempre var vecinos = grafo[nodo] || {}; y guarda las distancias '
  'en un objeto aparte (dist[nodo]), sin suponer que existe. Dijkstra simple: dist[desde]=0; repite: coge el nodo sin '
  'visitar con menor dist, marcalo, y mejora la dist de sus vecinos. Si hasta nunca tiene dist, devuelve -1.',
  '''function caminoMinimo(grafo, desde, hasta) {
  var dist = {};
  var visto = {};
  dist[desde] = 0;
  while (true) {
    var nodo = null;
    for (var k in dist) {
      if (!visto[k] && (nodo === null || dist[k] < dist[nodo])) nodo = k;
    }
    if (nodo === null) break;
    if (nodo === hasta) return dist[nodo];
    visto[nodo] = true;
    var vecinos = grafo[nodo] || {};
    for (var v in vecinos) {
      var d = dist[nodo] + vecinos[v];
      if (dist[v] === undefined || d < dist[v]) dist[v] = d;
    }
  }
  return -1;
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
p = S / 'apuntes_atascos10.txt'
p.write_text(out, encoding='utf-8', newline='\n')
print(p.name, len(out))
