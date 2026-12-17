# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Second set of notes for exercises the HP's coder got stuck on (practica.txt, 2026-11-29), with the trap seen in its
attempts and the reference solution of ejercicios2.py. Written as IA/Programacion/apuntes_atascos2.txt (the service does
not overwrite, so a new name). Usage: python apuntes_atascos2.py  ->  salida/apuntes_atascos2.txt"""
from pathlib import Path
from ejercicios2 import EXERCISES2

WHY = {
    'Resolver sudoku': 'Sudoku por vuelta atras: se pasa el tablero a una lista de 81 numeros; se busca la primera casilla con 0, se prueba '
                       'cada cifra del 1 al 9 que no este ya en su fila, su columna ni su cuadro de 3x3 (cuadro: fila Math.floor(f/3)*3, '
                       'columna Math.floor(c/3)*3), se pone y se llama otra vez; si no sale, se vuelve a poner 0 y se prueba la siguiente. '
                       'Al final se devuelven 9 textos de 9 cifras.',
    'Cache LRU': 'Cache LRU sin clases dentro de clases (en JavaScript no se puede escribir class dentro de otra class): basta un Map, '
                 'que guarda las claves en el orden en que se metieron. leer: si no esta, -1; si esta, se borra y se vuelve a meter '
                 '(asi pasa a ser la mas reciente). poner: si ya estaba se borra; si esta lleno se borra la primera clave '
                 '(map.keys().next().value); y se mete. Los metodos se llaman poner y leer, en espanol.',
    'Conjunto disjunto': 'Los metodos tienen que llamarse exactamente unir, juntos y grupos (no union ni find a secas, o la prueba da '
                         '"not a function"). Cada elemento guarda su padre; raiz(x) sube hasta el que es su propio padre; unir junta las '
                         'dos raices; juntos compara raices; grupos cuenta cuantos elementos son su propia raiz.',
    'Codigo Morse': 'Morse: primero se parte el texto en palabras por los espacios, cada palabra se pasa letra a letra a Morse y las '
                    'letras se unen con un espacio; luego las palabras se unen con " / ". No se quitan los espacios antes de partir '
                    '(si no, se pierde donde acaba cada palabra). Mayusculas y minusculas valen igual: toLowerCase antes.',
}

out = []
for title, task, test, ref in EXERCISES2:
    if title in WHY:
        out.append(f'\x01Apunte: {title} ({task.split(" que ")[0]})\tprofesor\n{WHY[title]}\nEjemplo resuelto: {task}:\n```javascript\n{ref}\n```\n')
assert len(out) == len(WHY), 'falta algun ejercicio'
p = Path(__file__).with_name('salida') / 'apuntes_atascos2.txt'
p.write_text(''.join(out), encoding='utf-8')
print(p, len(out), 'apuntes', p.stat().st_size, 'bytes')
