# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Eighth set of notes (practicando.txt, 2026-12-06): "Diferencias entre textos", 8 attempts failed: the edit table was
walked backwards with unshift and, on a tie, chose the deletion first, so "+ x" came out before "- b". Readable, as
apuntes_atascos6. Usage: python apuntes_atascos8.py  ->  salida/apuntes_atascos8.txt"""
import subprocess
from pathlib import Path
S = Path(__file__).with_name('salida')
WHY = ('Tabla de la subsecuencia comun mas larga desde el final (L[i][j] = lineas comunes de a desde i y b desde j) y '
       'luego recorrerla HACIA DELANTE con push: si las lineas son iguales, "  "; si no, si borrar no pierde lineas comunes '
       '(L[i+1][j] >= L[i][j+1]) va "- " primero; si no, "+ ". Asi, en empate, el borrado sale antes que la nueva.')
CODE = '''function diferencias(a, b) {
  var n = a.length, m = b.length;
  var L = [];
  for (var i = 0; i <= n; i++) {
    L.push([]);
    for (var j = 0; j <= m; j++) L[i].push(0);
  }
  for (var i = n - 1; i >= 0; i--) {
    for (var j = m - 1; j >= 0; j--) {
      if (a[i] === b[j]) L[i][j] = L[i + 1][j + 1] + 1;
      else L[i][j] = Math.max(L[i + 1][j], L[i][j + 1]);
    }
  }
  var res = [];
  var i = 0, j = 0;
  while (i < n || j < m) {
    if (i < n && j < m && a[i] === b[j]) {
      res.push('  ' + a[i]); i++; j++;
    } else if (i < n && (j >= m || L[i + 1][j] >= L[i][j + 1])) {
      res.push('- ' + a[i]); i++;
    } else {
      res.push('+ ' + b[j]); j++;
    }
  }
  return res;
}
'''
test = [l.split('\t')[2] for l in (S / 'ejercicios4.txt').read_text(encoding='utf-8').split('\n') if l.startswith('Diferencias entre textos\t')][0]
o = subprocess.run(['node', '-e', CODE + '\n;' + test], capture_output=True, text=True)
print(o.stdout, o.stderr[:300])
assert o.stdout.split('\n')[0] == 'OK'
e = f'\x01Apunte: Diferencias entre textos (en JavaScript)\tprofesor\n{WHY}\n```javascript\n{CODE}```\n'
assert len(e.encode()) < 1600, len(e.encode())   # prog_apunte keeps 1600 bytes
p = S / 'apuntes_atascos8.txt'
p.write_text(e, encoding='utf-8', newline='\n')
print(p.name, len(e))
