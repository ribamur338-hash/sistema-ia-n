# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Notes for the exercises the HP's coder got stuck on (practica.txt, 2026-11-28): what the trap is, and the reference
solution of ejercicios2.py (already checked by comprobar.py). Written as IA/Programacion/apuntes_atascos.txt: entries of
byte 1, title, tab, source, newline, text, as the rest of the library; prog_notes finds them by the words of the task.
Usage: python apuntes_atascos.py  ->  salida/apuntes_atascos.txt"""
from pathlib import Path
from ejercicios2 import EXERCISES2

WHY = {
    'Base 64': 'Base64 codifica de 3 en 3 bytes: los 24 bits se parten en 4 grupos de 6 bits, cada uno es un indice en el alfabeto '
               'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/. Si al final quedan 1 o 2 bytes, se completan con ceros '
               'y se ponen = por cada byte que faltaba (Hola -> SG9sYQ==, ab -> YWI=). El texto vacio da texto vacio.',
    'Desde base 64': 'Para decodificar Base64 se quitan los = del final, cada letra se cambia por su indice en el alfabeto (0 a 63) y se '
                     'juntan de 4 en 4: 24 bits que dan 3 bytes; con 2 o 3 letras al final salen 1 o 2 bytes. Cada byte es un caracter con String.fromCharCode.',
    'Numero en palabras': 'Numeros en espanol sin tildes: del 0 al 29 tienen nombre propio (cero, uno... quince, dieciseis, diecisiete, dieciocho, '
                          'diecinueve, veinte, veintiuno, veintidos... veintinueve); desde 30 son decena (treinta, cuarenta, cincuenta, sesenta, '
                          'setenta, ochenta, noventa) y, si la unidad no es cero, " y " y la unidad (35 treinta y cinco, 90 noventa). '
                          'Lo mas seguro es una lista con los 30 primeros y otra con las decenas; no uses variables sin declarar.',
    'Leer URL': 'Partir una URL a mano: protocolo es lo de antes de "://"; despues, el servidor llega hasta la primera "/" o "?" o el final; '
                'la ruta va de esa "/" hasta "?" (si no hay ruta, "/"); los parametros son lo de despues de "?", partido por "&" y cada uno por "=". '
                'parametros es siempre un objeto, vacio si no hay "?".',
    'Justificar texto': 'Partir en lineas: se van poniendo palabras en la linea actual mientras la linea mas un espacio mas la palabra no pase '
                        'del ancho; si pasa, la linea se guarda y la palabra empieza otra. Una palabra mas larga que el ancho va sola en su '
                        'linea, sin partirla (partirLineas("hola",2) da ["hola"]). No se guardan lineas vacias.',
    'Quitar tildes': 'Quitar tildes sin normalize: se cambia cada letra con tilde o dieresis por su vocal, en minuscula y mayuscula: '
                     'áàäâ->a, éèëê->e, íìïî->i, óòöô->o, úùüû->u y lo mismo en mayusculas; '
                     'la ñ y la Ñ se dejan. Una tabla (objeto) de letra a letra y un recorrido del texto bastan.',
    'Juego de la vida': 'Juego de la vida: para cada celda se cuentan sus 8 vecinas vivas (las de fuera del tablero cuentan como muertas). '
                        'Una viva sigue viva con 2 o 3 vecinas; una muerta nace con exactamente 3. Se calcula todo el tablero nuevo a partir '
                        'del viejo, sin cambiar el viejo mientras se cuenta, y se devuelve como lista de textos con # y .',
}

out = []
for title, task, test, ref in EXERCISES2:
    if title in WHY:
        out.append(f'\x01Apunte: {title} ({task.split(" que ")[0]})\tprofesor\n{WHY[title]}\nEjemplo resuelto: {task}:\n```javascript\n{ref}\n```\n')
assert len(out) == len(WHY), 'falta algun ejercicio'
p = Path(__file__).with_name('salida') / 'apuntes_atascos.txt'
p.write_text(''.join(out), encoding='utf-8')
print(p, len(out), 'apuntes', p.stat().st_size, 'bytes')
