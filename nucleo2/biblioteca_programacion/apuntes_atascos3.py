# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Third set of notes for exercises the HP's coder got stuck on (practica.txt, 2026-12-01), with the trap seen in its
attempts and the reference solution of ejercicios2.py. Quitar tildes and Justificar texto were in the first set and it
still fails them: said again, shorter and with the exact mistake it makes. Written as IA/Programacion/apuntes_atascos3.txt
(the service does not overwrite, so a new name). Usage: python apuntes_atascos3.py  ->  salida/apuntes_atascos3.txt"""
from pathlib import Path
from ejercicios2 import EXERCISES2

WHY = {
    'Suma de comprobacion': 'CRC-32: tu bucle esta bien, pero falta el ultimo paso: al final hay que invertir todos los bits, '
                            'return (crc ^ 0xFFFFFFFF) >>> 0; (sin ese XOR final crc32("") da 4294967295 en vez de 0).',
    'Particiones': 'Particiones: sin importar el orden, 1+2 y 2+1 son la misma. Tu doble bucle (para cada i, todas las j) cuenta '
                   'las dos y da 2 elevado a n-1. El bucle de fuera tiene que ser la parte k (de 1 a n) y el de dentro la suma i '
                   '(de k a n): p[i] += p[i-k]. Asi cada parte se anade en orden y no se repiten mezclas.',
    'Quitar tildes': 'Quitar tildes: la dieresis tambien cuenta (u con dieresis, \\u00fc y \\u00dc, pasa a u y U: pinguino). '
                     'La enye NO se cambia: no la pongas en la tabla (nino tiene que seguir con enye). Usa los codigos \\u00e1 '
                     'en vez de las letras escritas.',
    'Justificar texto': 'Justificar texto: la primera palabra no se compara con nada (si no, sale una linea vacia al principio). '
                        'Solo se cierra la linea si ya tiene algo: if (actual && (actual + " " + palabra).length > ancho). '
                        'Una palabra mas larga que el ancho va sola en su linea, sin partirla.',
}

out = []
for title, task, test, ref in EXERCISES2:
    if title in WHY:
        out.append(f'\x01Apunte: {title} ({task.split(" que ")[0]})\tprofesor\n{WHY[title]}\nEjemplo resuelto: {task}:\n```javascript\n{ref}\n```\n')
assert len(out) == len(WHY), 'falta algun ejercicio'
p = Path(__file__).with_name('salida') / 'apuntes_atascos3.txt'
p.write_text(''.join(out), encoding='utf-8')
print(p, len(out), 'apuntes', p.stat().st_size, 'bytes')
