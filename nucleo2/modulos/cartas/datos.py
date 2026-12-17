# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Genera datos.h (las 108 cartas del juego de las tribus) desde C:\\Users\\User\\Desktop\\fichas:
valores.txt (valor y nombre) y los scripts de dibujo (colores). Uso: python datos.py"""
import sys
from pathlib import Path

FICHAS = Path(r'C:\Users\User\Desktop\fichas')
sys.path.insert(0, str(FICHAS))
import dibujar_cartas as dc          # noqa: E402
import dibujar_animales as da        # noqa: E402

AQUI = Path(__file__).resolve().parent
CP437 = {'á': 0xA0, 'é': 0x82, 'í': 0xA1, 'ó': 0xA2, 'ú': 0xA3, 'ñ': 0xA4, 'Á': 0x41, 'É': 0x90, 'Í': 0x49, 'Ó': 0x4F, 'Ú': 0x55, 'Ñ': 0xA5}
ICONOS = ['GUERRERO', 'GUERRERA', 'DRUIDA', 'ESPADA', 'PUNAL', 'HACHA', 'LANZA', 'ARCO', 'HONDA', 'MAZA', 'ESCUDO', 'FUEGO', 'SOL',
          'LUNA', 'LUNA_LLENA', 'BOSQUE', 'PRADERA', 'AGUA', 'LLUVIA', 'NIEVE', 'TORMENTA', 'NIEBLA', 'VIENTO', 'FLOR', 'HOJA', 'BOTA',
          'PERRO', 'CABALLO', 'SALUD', 'ENFERMEDAD']


def c_texto(s):
    out = ''
    for ch in s:
        if ch in CP437:
            out += '\\%03o' % CP437[ch]
        elif ch in '"\\':
            out += '\\' + ch
        else:
            out += ch
    return '"' + out + '"'


def hexa(c):
    return '0x' + c.lstrip('#').lower()


def mitad(clave):
    """30-nov, usuario: «todos a la mitad» (300 -> 150), como fichas\\juego_windows\\hacer.py copias(): donde no da
    exacto, los impares llevan una más."""
    import re
    impar = clave.split('_')[1].isdigit() and int(clave.split('_')[1]) % 2 == 1
    if re.match(r'^\d\d_', clave) or clave.startswith('arma_'):
        return 1
    if clave == 'entorno_19_salud':
        return 15
    if clave == 'entorno_20_enfermedad':
        return 10
    if clave.startswith('entorno_'):
        return 1
    if clave.startswith('calzado_'):
        return 3 if impar else 2
    if clave.startswith('perro_') or clave.startswith('caballo_'):
        return 2 if impar else 1
    raise SystemExit(f'carta sin grupo: {clave}')


def main():
    guerreros = {p['archivo']: p for p in dc.PERSONAJES}
    perros = {f'perro_{i:02d}_{k}': d for i, (k, _, _, d) in enumerate(da.PERROS, 1)}
    caballos = {f'caballo_{i:02d}_{k}': d for i, (k, _, _, d) in enumerate(da.CABALLOS, 1)}
    filas = []
    for linea in (FICHAS / 'valores.txt').read_text(encoding='utf-8').splitlines():
        if linea.lstrip().startswith('#') or '#' not in linea:
            continue
        datos, nombre = linea.split('#', 1)
        datos = datos.split()
        if len(datos) < 2:
            continue
        clave, valor, nombre = datos[0], int(datos[1]), nombre.strip()
        c1, c2 = '#000000', '#000000'
        if clave in guerreros:
            p = guerreros[clave]
            grupo, copias, etiqueta, banda = 'GUERRERO', 2, 'GUERRERO', '#6e2618'
            icono = 'DRUIDA' if clave.endswith(('druida', 'chaman')) else 'GUERRERA' if p.get('mujer') else 'GUERRERO'
            c1, c2 = p['tunica'], p['pelo']
        elif clave.startswith('arma_'):
            grupo, copias, banda = 'ARMA', 2, '#3a3f48'
            k = clave.split('_', 2)[2]
            icono = {'falcata': 'ESPADA', 'antenas': 'ESPADA', 'larga_celta': 'ESPADA', 'vikinga': 'ESPADA', 'sica': 'ESPADA', 'falx': 'ESPADA',
                     'seax': 'PUNAL', 'biglobular': 'PUNAL', 'danesa': 'HACHA', 'doble': 'HACHA', 'francisca': 'HACHA',
                     'lanza': 'LANZA', 'soliferrum': 'LANZA', 'jabalina': 'LANZA', 'arco_largo': 'ARCO', 'arco_escita': 'ARCO',
                     'honda': 'HONDA', 'maza': 'MAZA'}.get(k, 'ESCUDO')
            etiqueta = 'ESCUDO' if icono == 'ESCUDO' else 'ARMA'
            c1, c2 = {'caetra': ('#6e4524', '#c9a14e'), 'redondo': ('#a8332a', '#eadbb8'), 'ovalado': ('#24477a', '#d9ab4e'),
                      'pelta': ('#7a4a22', '#d9b446')}.get(k, ('#a3a9b1', '#7a5230'))
        elif clave.startswith('entorno_'):
            k = clave.split('_', 2)[2]
            icono = {'fuego': 'FUEGO', 'dia': 'SOL', 'noche': 'LUNA', 'luna_llena': 'LUNA_LLENA', 'bosque': 'BOSQUE', 'pradera': 'PRADERA',
                     'lago': 'AGUA', 'mar': 'AGUA', 'rio': 'AGUA', 'lluvia': 'LLUVIA', 'nieve': 'NIEVE', 'invierno': 'NIEVE',
                     'tormenta': 'TORMENTA', 'niebla': 'NIEBLA', 'viento': 'VIENTO', 'primavera': 'FLOR', 'verano': 'SOL',
                     'otono': 'HOJA', 'salud': 'SALUD', 'enfermedad': 'ENFERMEDAD'}[k]
            if k == 'salud':
                grupo, copias, etiqueta, banda = 'SALUD', 30, 'SALUD', '#8e1e2a'
            elif k == 'enfermedad':
                grupo, copias, etiqueta, banda = 'ENFERMEDAD', 21, 'ENFERMEDAD', '#3a4a1e'
            else:
                grupo, copias = 'ENTORNO', 2
                etiqueta = {'fuego': 'ELEMENTO', 'dia': 'CIELO', 'noche': 'CIELO', 'luna_llena': 'CIELO', 'invierno': 'ESTACION',
                            'primavera': 'ESTACION', 'verano': 'ESTACION', 'otono': 'ESTACION', 'bosque': 'LUGAR', 'pradera': 'LUGAR',
                            'lago': 'LUGAR', 'mar': 'LUGAR', 'rio': 'LUGAR'}.get(k, 'CLIMA')
                banda = {'ELEMENTO': '#8a3a12', 'CIELO': '#22305a', 'LUGAR': '#2e5a2e', 'CLIMA': '#3a4a5e', 'ESTACION': '#6a4a1a'}[etiqueta]
        elif clave.startswith('calzado_'):
            grupo, copias, etiqueta, banda, icono = 'CALZADO', 5, 'CALZADO', '#5a3a22', 'BOTA'
            c1 = {'calzado_06_botas_fieltro': '#5a4a3e', 'calzado_07_botas_montar': '#4a2e1a', 'calzado_05_botas_piel': '#6e4e32'}.get(clave, '#8a5a32')
        elif clave in perros:
            grupo, copias, etiqueta, banda, icono = 'PERRO', 3, 'PERRO', '#5a4a2e', 'PERRO'
            c1, c2 = perros[clave]['color'], perros[clave].get('oscuro', '#2a1e16')
        elif clave in caballos:
            grupo, copias, etiqueta, banda, icono = 'CABALLO', 3, 'CABALLO', '#5a2e1e', 'CABALLO'
            c1, c2 = caballos[clave]['color'], caballos[clave].get('crin', '#1e1410')
        else:
            raise SystemExit(f'carta sin tipo: {clave}')
        copias = mitad(clave)
        filas.append((nombre, etiqueta, grupo, valor, copias, icono, c1, c2, banda))
    total = sum(f[4] for f in filas)
    assert total == 150, total
    h = ['/* Generado por datos.py desde Desktop\\fichas\\valores.txt: no editar a mano. */',
         f'#define NCARTAS {len(filas)}', f'#define MAZO {total}',
         'enum {' + ', '.join(f'I_{i}' for i in ICONOS) + '};',
         'struct Carta { const char *nombre, *tipo; short valor; unsigned char copias, icono; unsigned c1, c2, banda; };',
         'static const struct Carta CARTA[NCARTAS] = {']
    for nombre, etiqueta, grupo, valor, copias, icono, c1, c2, banda in filas:
        h.append(f' {{{c_texto(nombre)}, {c_texto(etiqueta)}, {valor}, {copias}, I_{icono}, {hexa(c1)}, {hexa(c2)}, {hexa(banda)}}},')
    h.append('};')
    (AQUI / 'datos.h').write_text('\n'.join(h) + '\n', encoding='ascii')
    print(f'{len(filas)} cartas distintas, mazo de {total}')


main()
