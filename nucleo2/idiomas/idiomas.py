# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The translations of Sistema IA Ñ's screens (user, 2026-12-05: flags on Inicio, every text in the chosen language).
Each entry: the Spanish text exactly as the module writes it (numbers as '#'), then English, French, German.
Writes out/<code>.txt in the screen font's code page (437), for the data disk as Sistema/Idiomas/<code>.txt
(include/idioma.h). Usage: python idiomas.py  [checks every text fits code page 437 and keeps its '#' count]"""
from pathlib import Path

T = [
    # ---- Inicio (INTERFAZ.MOD) ----
    ('Tu sistema, tu asistente', 'Your system, your assistant', 'Votre système, votre assistant', 'Dein System, dein Assistent'),
    ('¿Qué quieres hacer?', 'What do you want to do?', 'Que voulez-vous faire ?', 'Was möchtest du tun?'),
    ('Escribe tu petición...', 'Type your request...', 'Écrivez votre demande...', 'Schreib deine Anfrage...'),
    ('Accesibilidad', 'Accessibility', 'Accessibilité', 'Barrierefreiheit'),
    ('Voz activada', 'Voice on', 'Voix activée', 'Sprache an'),
    ('Escritorio F4', 'Desktop F4', 'Bureau F4', 'Desktop F4'),
    ('Consola  Esc', 'Console  Esc', 'Console  Esc', 'Konsole  Esc'),
    ('IA apagada', 'AI off', 'IA éteinte', 'KI aus'),
    ('IA: cargando...', 'AI: loading...', 'IA : chargement...', 'KI: wird geladen...'),
    ('IA encendida', 'AI on', 'IA allumée', 'KI an'),
    ('IA: apagando...', 'AI: switching off...', 'IA : arrêt...', 'KI: wird beendet...'),
    ('Coder apagada', 'Coder off', 'Coder éteinte', 'Coder aus'),
    ('Coder: cargando...', 'Coder: loading...', 'Coder : chargement...', 'Coder: wird geladen...'),
    ('Coder encendida', 'Coder on', 'Coder allumée', 'Coder an'),
    ('Coder: apagando...', 'Coder: switching off...', 'Coder : arrêt...', 'Coder: wird beendet...'),
    ('Listo para ayudarte', 'Ready to help you', 'Prêt à vous aider', 'Bereit, dir zu helfen'),
    ('La IA no está en el sistema', 'The AI is not in the system', "L'IA n'est pas dans le système", 'Die KI ist nicht im System'),
    ('Las IAs están apagadas', 'The AIs are off', 'Les IA sont éteintes', 'Die KIs sind aus'),
    ('Las IAs están apagadas: enciende una con su botón', 'The AIs are off: switch one on with its button',
     'Les IA sont éteintes : allumez-en une avec son bouton', 'Die KIs sind aus: schalte eine mit ihrer Taste ein'),
    ('No encuentro ese idioma en el disco (Sistema/Idiomas)', 'That language is not on the disk (Sistema/Idiomas)',
     "Cette langue n'est pas sur le disque (Sistema/Idiomas)", 'Diese Sprache ist nicht auf dem Datenträger (Sistema/Idiomas)'),
    # ---- Las lamas (LAMAS.MOD): names ----
    ('IA', 'AI', 'IA', 'KI'),
    ('Archivos', 'Files', 'Fichiers', 'Dateien'),
    ('Internet', 'Internet', 'Internet', 'Internet'),
    ('Aplicaciones', 'Applications', 'Applications', 'Anwendungen'),
    ('Herramientas', 'Tools', 'Outils', 'Werkzeuge'),
    # 2026-12-11: the windows that group the loose options of the lamas (HERRAM.MOD)
    ('Voz', 'Voice', 'Voix', 'Stimme'),
    ('Estado de la IA', 'AI status', "État de l'IA", 'KI-Status'),
    ('Almacenamiento', 'Storage', 'Stockage', 'Speicher'),
    ('Sonido', 'Sound', 'Son', 'Ton'),
    ('Tarjeta y estado', 'Card and status', 'Carte et état', 'Karte und Status'),
    ('Controles', 'Controls', 'Commandes', 'Steuerung'),
    ('Pulsa una tecla o haz clic para volver.', 'Press a key or click to go back.', 'Appuyez sur une touche ou cliquez pour revenir.', 'Taste drücken oder klicken, um zurückzukehren.'),
    # 2026-12-11: HOJA.MOD (the spreadsheet)
    ('Hoja de cálculo', 'Spreadsheet', 'Tableur', 'Tabellenkalkulation'),
    ('sin nombre', 'untitled', 'sans nom', 'unbenannt'),
    ('Guardar como (Intro guarda, Esc cancela):', 'Save as (Enter saves, Esc cancels):', 'Enregistrer sous (Entrée enregistre, Échap annule) :', 'Speichern unter (Eingabe speichert, Esc bricht ab):'),
    ('Abrir la hoja (Intro abre, Esc cancela):', 'Open sheet (Enter opens, Esc cancels):', 'Ouvrir la feuille (Entrée ouvre, Échap annule) :', 'Tabelle öffnen (Eingabe öffnet, Esc bricht ab):'),
    ('Intro escribe | F2 edita | Supr borra | Ctrl+G guarda | Ctrl+A abre | Ctrl+N nueva | Esc sale | =SUMA(A1:A5;B2)', 'Enter types | F2 edits | Del clears | Ctrl+G saves | Ctrl+A opens | Ctrl+N new | Esc quits | =SUMA(A1:A5;B2)', 'Entrée écrit | F2 modifie | Suppr efface | Ctrl+G enregistre | Ctrl+A ouvre | Ctrl+N nouvelle | Échap quitte | =SUMA(A1:A5;B2)', 'Eingabe schreibt | F2 bearbeitet | Entf löscht | Strg+G speichert | Strg+A öffnet | Strg+N neu | Esc beendet | =SUMA(A1:A5;B2)'),
    ('Guardada en Documentos/', 'Saved in Documentos/', 'Enregistrée dans Documentos/', 'Gespeichert in Documentos/'),
    ('No existe ', 'Not found: ', 'Introuvable : ', 'Nicht gefunden: '),
    ('Abierta ', 'Opened ', 'Ouverte ', 'Geöffnet '),
    ('Copiado', 'Copied', 'Copié', 'Kopiert'),
    ('Hoja nueva', 'New sheet', 'Nouvelle feuille', 'Neue Tabelle'),
    ('La hoja no está guardada: pulsa Ctrl+N otra vez para empezar una nueva', 'The sheet is not saved: press Ctrl+N again to start a new one', "La feuille n'est pas enregistrée : appuyez encore sur Ctrl+N pour en commencer une nouvelle", 'Die Tabelle ist nicht gespeichert: erneut Strg+N drücken für eine neue'),
    ('Nombre no valido: solo letras inglesas, cifras, _ y -', 'Invalid name: only English letters, digits, _ and -', 'Nom non valide : seulement lettres anglaises, chiffres, _ et -', 'Ungültiger Name: nur englische Buchstaben, Ziffern, _ und -'),
    ('Disco no disponible', 'Disk not available', 'Disque non disponible', 'Datenträger nicht verfügbar'),
    ('Sin memoria para guardar', 'Not enough memory to save', 'Mémoire insuffisante pour enregistrer', 'Zu wenig Speicher zum Speichern'),
    ('Sin memoria para abrir', 'Not enough memory to open', 'Mémoire insuffisante pour ouvrir', 'Zu wenig Speicher zum Öffnen'),
    ('Error de lectura', 'Read error', 'Erreur de lecture', 'Lesefehler'),
    ('Archivo demasiado grande', 'File too large', 'Fichier trop volumineux', 'Datei zu groß'),
    ('Configuración', 'Settings', 'Configuration', 'Einstellungen'),
    ('Red', 'Network', 'Réseau', 'Netzwerk'),
    ('Multimedia', 'Multimedia', 'Multimédia', 'Multimedia'),
    ('Juegos', 'Games', 'Jeux', 'Spiele'),
    ('Salir', 'Exit', 'Quitter', 'Beenden'),
    # options
    ('Asistente', 'Assistant', 'Assistant', 'Assistent'),
    ('Investigación', 'Research', 'Recherche', 'Recherche'),
    ('Automatización', 'Automation', 'Automatisation', 'Automatisierung'),
    ('Voz de hombre', "Man's voice", "Voix d'homme", 'Männerstimme'),
    ('Voz de mujer', "Woman's voice", 'Voix de femme', 'Frauenstimme'),
    ('Probar la voz', 'Test the voice', 'Tester la voix', 'Stimme testen'),
    ('Callar la voz', 'Silence the voice', 'Faire taire la voix', 'Stimme stumm'),
    ('Lo que sabe la IA', 'What the AI knows', "Ce que sait l'IA", 'Was die KI weiss'),
    ('Hardware para la IA', 'Hardware for the AI', "Matériel pour l'IA", 'Hardware für die KI'),
    ('Explorar', 'Explore', 'Explorer', 'Durchsuchen'),
    ('Organizar', 'Organize', 'Organiser', 'Ordnen'),
    ('Buscar', 'Search', 'Rechercher', 'Suchen'),
    ('Memoria USB', 'USB stick', 'Clé USB', 'USB-Stick'),
    ('Disco de datos', 'Data disk', 'Disque de données', 'Datenträger'),
    ('Copias de seguridad', 'Backups', 'Sauvegardes', 'Sicherungen'),
    ('Navegar', 'Browse', 'Naviguer', 'Surfen'),
    ('Navegador alternativo', 'Alternative browser', 'Navigateur alternatif', 'Anderer Browser'),
    ('Marcadores', 'Bookmarks', 'Favoris', 'Lesezeichen'),
    ('Historial', 'History', 'Historique', 'Verlauf'),
    ('Descargas', 'Downloads', 'Téléchargements', 'Downloads'),
    ('Correo web', 'Webmail', 'Messagerie web', 'Webmail'),
    ('Vídeos', 'Videos', 'Vidéos', 'Videos'),
    ('Compras', 'Shopping', 'Achats', 'Einkaufen'),
    ('Mapas', 'Maps', 'Cartes', 'Karten'),
    ('Servicios online', 'Online services', 'Services en ligne', 'Online-Dienste'),
    ('Programas', 'Programs', 'Programmes', 'Programme'),
    ('Calculadora', 'Calculator', 'Calculatrice', 'Rechner'),
    ('Editor de texto', 'Text editor', 'Éditeur de texte', 'Texteditor'),
    ('Consola', 'Console', 'Console', 'Konsole'),
    ('Monitor CPU/RAM', 'Monitor CPU/RAM', 'Moniteur CPU', 'Monitor CPU/RAM'),
    ('Diagnóstico', 'Diagnostics', 'Diagnostic', 'Diagnose'),
    ('Grabar pantalla', 'Record screen', "Enregistrer l'écran", 'Bildschirm aufnehmen'),
    ('Servicio (Lenovo)', 'Service (Lenovo)', 'Service (Lenovo)', 'Wartung (Lenovo)'),
    ('Captura de pantalla', 'Screenshot', "Capture d'écran", 'Bildschirmfoto'),
    ('Registros', 'Logs', 'Journaux', 'Protokolle'),
    ('Tareas en marcha', 'Running tasks', 'Tâches en cours', 'Laufende Aufgaben'),
    ('Disco', 'Disk', 'Disque', 'Datenträger'),
    ('Prueba de red', 'Network test', 'Test du réseau', 'Netzwerktest'),
    ('Procesos (CPU y RAM)', 'Processes (CPU and RAM)', 'Processus (CPU et RAM)', 'Prozesse (CPU und RAM)'),
    ('Sistema', 'System', 'Système', 'System'),
    ('Dispositivos', 'Devices', 'Périphériques', 'Geräte'),
    ('Personalización', 'Personalization', 'Apparence', 'Anpassen'),
    ('Volumen alto', 'Volume high', 'Volume fort', 'Lautstärke hoch'),
    ('Volumen medio', 'Volume medium', 'Volume moyen', 'Lautstärke mittel'),
    ('Volumen bajo', 'Volume low', 'Volume faible', 'Lautstärke niedrig'),
    ('Silencio', 'Mute', 'Muet', 'Stumm'),
    ('Pantalla remota', 'Remote screen', 'Écran à distance', 'Fernbildschirm'),
    ('Conexiones', 'Connections', 'Connexions', 'Verbindungen'),
    ('Seguridad', 'Security', 'Sécurité', 'Sicherheit'),
    ('Wi-Fi', 'Wi-Fi', 'Wi-Fi', 'WLAN'),
    ('Redes Wi-Fi', 'Wi-Fi networks', 'Réseaux Wi-Fi', 'WLAN-Netze'),
    ('Registro Wi-Fi', 'Wi-Fi log', 'Journal Wi-Fi', 'WLAN-Protokoll'),
    ('Reiniciar tarjeta', 'Restart card', 'Redémarrer la carte', 'Karte neu starten'),
    ('Prueba de la tarjeta', 'Card test', 'Test de la carte', 'Kartentest'),
    ('Estado de la red', 'Network status', 'État du réseau', 'Netzwerkstatus'),
    ('Olvidar la red Wi-Fi', 'Forget the Wi-Fi network', 'Oublier le réseau Wi-Fi', 'WLAN-Netz vergessen'),
    ('Traza de red (mapa)', 'Network trace (map)', 'Traceroute (carte)', 'Netzwerkpfad (Karte)'),
    ('Puertos (quién entra)', 'Ports (who comes in)', 'Ports (qui entre)', 'Ports (wer hereinkommt)'),
    ('Imágenes', 'Pictures', 'Images', 'Bilder'),
    ('Vídeo', 'Video', 'Vidéo', 'Video'),
    ('Audio', 'Audio', 'Audio', 'Audio'),
    ('Prueba de sonido', 'Sound test', 'Test du son', 'Tontest'),
    ('Parar el sonido', 'Stop the sound', 'Arrêter le son', 'Ton stoppen'),
    ('Parar el vídeo', 'Stop the video', 'Arrêter la vidéo', 'Video stoppen'),
    ('Parar la grabación', 'Stop recording', "Arrêter l'enregistrement", 'Aufnahme stoppen'),
    ('Damas', 'Draughts', 'Dames', 'Dame'),
    ('Ajedrez', 'Chess', 'Échecs', 'Schach'),
    ('Cuatro en raya', 'Four in a row', 'Puissance 4', 'Vier gewinnt'),
    ('Bloques', 'Blocks', 'Blocs', 'Blöcke'),
    ('Tribus (cartas)', 'Tribes (cards)', 'Tribus (cartes)', 'Stämme (Karten)'),
    ('Volver a Inicio', 'Back to Home', "Retour à l'accueil", 'Zurück zum Start'),
    ('Reiniciar', 'Restart', 'Redémarrer', 'Neu starten'),
    ('Apagar', 'Shut down', 'Éteindre', 'Ausschalten'),
    # messages of the lamas
    ('F1 Inicio | Esc consola', 'F1 Home | Esc console', 'F1 Accueil | Esc console', 'F1 Start | Esc Konsole'),
    ('Módulo pendiente: aún no está adaptado al núcleo nuevo. F1 vuelve a Inicio.',
     'Module pending: not yet adapted to the new kernel. F1 goes back to Home.',
     "Module en attente : pas encore adapté au nouveau noyau. F1 revient à l'accueil.",
     'Modul ausstehend: noch nicht an den neuen Kern angepasst. F1 führt zum Start zurück.'),
    ('Hecho.', 'Done.', 'Terminé.', 'Fertig.'),
    ('Pulsa una tecla o haz clic para volver a las lamas.', 'Press a key or click to go back to the lamas.',
     'Appuyez sur une touche ou cliquez pour revenir aux lames.', 'Drück eine Taste oder klicke, um zu den Lamellen zurückzukehren.'),
    ('Red: no se ha encontrado la tarjeta de red.', 'Network: no network card found.', 'Réseau : aucune carte réseau trouvée.', 'Netzwerk: keine Netzwerkkarte gefunden.'),
]
import it_pt as IP
import ru_zh as RZ
import fuente
# Italian and Portuguese after English, French and German (it_pt.py)
T = [t + IP.IT_PT[t[0]] + RZ.RU_ZH[t[0]] for t in T]
# The network state line of the lamas (lamas.c net_state): its pieces, put together as the module does.
NET_HEAD = [('Red conectada', 'Network connected', 'Réseau connecté', 'Netzwerk verbunden'),
            ('Red sin cable (sin enlace)', 'Network without cable (no link)', 'Réseau sans câble (pas de lien)', 'Netzwerk ohne Kabel (keine Verbindung)'),
            ('Red parada', 'Network stopped', 'Réseau arrêté', 'Netzwerk gestoppt')]
NET_STATE = (': estado # error #', ': state # error #', ' : état # erreur #', ': Status # Fehler #')
NET_IP = ('   IP #.#.#.#   puerta #.#.#.#   DNS #.#.#.#', '   IP #.#.#.#   gateway #.#.#.#   DNS #.#.#.#',
          '   IP #.#.#.#   passerelle #.#.#.#   DNS #.#.#.#', '   IP #.#.#.#   Gateway #.#.#.#   DNS #.#.#.#')
NET_TX = ('   enviadas # recibidas #', '   sent # received #', '   envoyés # reçus #', '   gesendet # empfangen #')
for i, head in enumerate(NET_HEAD):
    for ip in (False, True):
        parts = [head] + ([NET_STATE] if i == 2 else []) + ([NET_IP] if ip else []) + [NET_TX]
        row = [''.join(p[k] for p in parts) for k in range(4)]
        iparts = [IP.NET_HEAD[i]] + ([IP.NET_STATE] if i == 2 else []) + ([IP.NET_IP] if ip else []) + [IP.NET_TX]
        row += [''.join(q[k] for q in iparts) for k in range(2)]
        rparts = [RZ.NET_HEAD[i]] + ([RZ.NET_STATE] if i == 2 else []) + ([RZ.NET_IP] if ip else []) + [RZ.NET_TX]
        row += [''.join(q[k] for q in rparts) for k in range(2)]
        T.append(tuple(row))
# The windows' texts (user, 2026-12-05: "continúa con el texto de cada ventana"): idiomas/ventanas/<module>.py, each
# V = {spanish: (en, fr, de, it, pt, ru, zh)}, the Spanish exactly as the module draws it (numbers as '#').
import importlib.util
_have = {t[0]: t for t in T}
for _f in sorted(Path(__file__).resolve().parent.joinpath('ventanas').glob('*.py')):
    _sp = importlib.util.spec_from_file_location('v_' + _f.stem, _f); _m = importlib.util.module_from_spec(_sp); _sp.loader.exec_module(_m)
    for _es, _rest in _m.V.items():
        assert len(_rest) == 7, (_f.stem, _es)
        _row = (_es,) + tuple(_rest)
        if _es in _have:
            if _have[_es] != _row: print(f'aviso: {_f.stem} traduce distinto {_es!r} (se queda el primero)')
            continue
        _have[_es] = _row; T.append(_row)

CODES = ['en', 'fr', 'de', 'it', 'pt', 'ru', 'zh']

# ---- Do the lamas' translations fit their column? (widths from modulos/interfaz/fuente82.h, as lamas.c draws) ----
import re
N2 = Path(__file__).resolve().parent.parent
def c_strings(block):
    return [bytes(re.sub(r'\\([0-7]{1,3})', lambda m: chr(int(m.group(1), 8)), x), 'latin-1').decode('cp437') for x in re.findall(r'"((?:[^"\\]|\\.)*)"', block)]
lam = (N2 / 'modulos/lamas/lamas.c').read_text(encoding='latin-1')
names = c_strings(lam[lam.index('lama_names[10][22]'):lam.index(';', lam.index('lama_names[10][22]'))])
opt_block = lam[lam.index('lama_options[10][12][26]'):lam.index('};', lam.index('lama_options[10][12][26]'))]
options = [c_strings(b) for b in re.findall(r'\{([^{}]*)\}', opt_block)]
edges = [0, 34, 69, 111, 145, 175, 206, 236, 267, 298, 336]
fh = (N2 / 'modulos/interfaz/fuente82.h').read_text(encoding='ascii')
gl = list(map(int, re.findall(r'-?\d+', fh[fh.index('font82_glyph[5][256]={') + 22:fh.index('};', fh.index('font82_glyph'))])))
adv = lambda f, c: gl[(f * 256 + c) * 6 + 3]
# Letters neither in the font nor made from its pieces: drawn from Noto (Cyrillic and the rest from Noto Sans, Chinese
# and its punctuation from Noto Sans SC), all at once.
_need = {'NotoSans.ttf': set(), 'NotoSansSC.ttf': set()}
for _row in T:
    for _t in _row[1:]:
        for _ch in _t:
            if not fuente.has(_ch) and not fuente.compose(0, _ch) and _ch != '§':
                _need['NotoSansSC.ttf' if ord(_ch) >= 0x2E80 else 'NotoSans.ttf'].add(_ch)
# The whole Cyrillic alphabet goes first in ru's extra letters, in a fixed order (А..я, Ё, ё = 0..65), so that what the
# keyboard writes in Russian (include/teclado.h, user 2026-12-09) and what the AI answers can be drawn and read back.
CIRILICO = [chr(c) for c in range(0x410, 0x450)] + ['Ё', 'ё']
for _ch in CIRILICO:
    if not fuente.has(_ch) and not fuente.compose(0, _ch): _need['NotoSans.ttf'].add(_ch)
RAST = {}
for _ttf, _cs in _need.items():
    if _cs:
        _r = fuente.raster(''.join(_cs), _ttf)
        for _ch in _cs: RAST[_ch] = [_r[f][_ch] for f in range(5)]
def drawn(f, ch):
    """(pixels, advance) of a letter the base font lacks."""
    return fuente.compose(f, ch) or RAST[ch][f]
EXT = {'ru': {ch: i for i, ch in enumerate(CIRILICO)}}   # code -> {letter: index} of the letters the base font lacks (Sistema/Idiomas/<code>.fnt)
def enc(t, code):
    """The text in the screen font's bytes; a letter the font lacks becomes two bytes (include/fuentes.h)."""
    out = bytearray(); ext = EXT.setdefault(code, {})
    for ch in t:
        if ch == '§': out.append(0x15); continue          # a piece of any text (idioma.c wild)
        if fuente.has(ch): out.append(ch.encode('cp437')[0]); continue
        assert fuente.compose(0, ch) or ch in RAST, f'no se puede dibujar {ch!r} ({code}): {t!r}'
        i = ext.setdefault(ch, len(ext))
        out += bytes([1 + i // 224, 32 + i % 224])
    return bytes(out)
def width(t, f):
    w = 0
    for ch in t:
        w += adv(f, ch.encode('cp437')[0]) if fuente.has(ch) else drawn(f, ch)[1]
    return w
# The windows' 8x16 font: a letter it lacks is made from its own pieces (a mark over a letter, as in á), taken as the
# Latin letter it looks like (Cyrillic А, Е, О...), or drawn from Noto (8 wide, Chinese 16 wide).
import unicodedata, struct
MARK = {'\u0301': (0xA0, 0x61), '\u0300': (0x85, 0x61), '\u0302': (0x83, 0x61), '\u0308': (0x84, 0x61),
        '\u0303': (0xA4, 0x6E), '\u0327': (0x87, 0x63), '\u030a': (0x86, 0x61)}
LOOK = dict(zip('АВЕКМНОРСТХаеорсхуЅІЈѕіј', 'ABEKMHOPCTXaeopcxySIJsij'))
LOOK.update({'“': '"', '”': '"', '‘': "'", '’': "'", '—': '-', '–': '-'})
import cirilico16
def wide(ch): return ord(ch) >= 0x2E80
def _in437(c):
    try: c.encode('cp437'); return True
    except UnicodeEncodeError: return False
def _plan16(ch):
    if _in437(ch): b = ch.encode('cp437')[0]; return (b, b, b)
    if ch in LOOK: b = ord(LOOK[ch]); return (b, b, b)
    d = unicodedata.normalize('NFD', ch)
    b0 = LOOK.get(d[0], d[0])
    if len(d) == 2 and d[1] in MARK and _in437(b0): return (b0.encode('cp437')[0],) + MARK[d[1]]
    return None
_r16 = {}
_need16 = sorted({c for _r in T for _t in _r[1:] for c in _t if not _in437(c) and not _plan16(c) and c != '§' and c not in cirilico16.G})
if [c for c in _need16 if not wide(c)]: _r16.update(fuente.raster16(''.join(c for c in _need16 if not wide(c)), 'NotoSans.ttf', 8, 13, 12))
if [c for c in _need16 if wide(c)]: _r16.update(fuente.raster16(''.join(c for c in _need16 if wide(c)), 'NotoSansSC.ttf', 16, 15, 13, 'normal'))
def letra16(ch):
    pl = _plan16(ch)
    if pl: return struct.pack('<BBBBB3x16H', 1, 8, *pl, *([0] * 16))
    if ch in cirilico16.G: return struct.pack('<BBBBB3x16H', 0, 8, 0, 0, 0, *cirilico16.rows(ch))
    return struct.pack('<BBBBB3x16H', 0, 16 if wide(ch) else 8, 0, 0, 0, *_r16[ch])
tr = {es: rest for es, *rest in T}
bad = 0
for W, f in ((1280, 0), (1600, 1), (2560, 2)):
    for i in range(10):
        room = (edges[i + 1] * W // 336 - 4) - (edges[i] * W // 336 + 4)
        for es in [names[i]] + options[i][:3]:
            assert es in tr, f'falta traducir la lama: {es}'
            for code, t in zip(CODES, tr[es]):
                if width(t, f) > room and width(t, f) > width(es, f):
                    print(f'NO CABE ({W} px, {code}): {t!r} {width(t, f)} > {room}'); bad += 1
for i in range(10):
    for es in options[i]:
        assert es in tr, f'falta traducir la opcion: {es}'
out = Path(__file__).with_name('out')
out.mkdir(exist_ok=True)
seen = set()
for es, *rest in T:
    assert es not in seen, f'repetido: {es}'
    seen.add(es)
    assert len(rest) == len(CODES), es
    for t in rest:
        assert t.count('#') == es.count('#'), (es, t)
        assert t.count('§') == es.count('§'), (es, t)
        assert [c for c in t if c in '#§'] == [c for c in es if c in '#§'], ('orden de # y §', es, t)
for k, code in enumerate(CODES):
    lines = [f'; Sistema IA Ñ, textos en {code} (nucleo2/idiomas/idiomas.py). Espanol<TAB>traduccion, pagina de codigos 437.']
    for es, *rest in T:
        lines.append(f'{es}\t{rest[k]}')
    data = b'\n'.join(l.encode('cp437') if l is lines[0] else l.split('\t')[0].replace('\u00a7', '\x15').encode('cp437') + b'\t' + enc(l.split('\t')[1], code) for l in lines) + b'\n'
    (out / f'{code}.txt').write_bytes(data)
    ext = EXT.get(code, {})
    if ext:   # the extra letters, 5 sizes: "SAIFNT1\0", count, alpha bytes, Glyph82 [5][count] (16 bytes each), alpha
        import struct
        alpha, recs = [], []
        for f in range(5):
            for ch in sorted(ext, key=ext.get):
                px, a = drawn(f, ch); recs.append(fuente.glyph_record(px, a, alpha))
        body = b''.join(struct.pack('<IHHHhhxx', *r) for r in recs) + bytes(alpha)
        (out / f'{code}.fnt').write_bytes(b'SAIFNT1\0' + struct.pack('<II', len(ext), len(alpha)) + body)
    elif (out / f'{code}.fnt').exists(): (out / f'{code}.fnt').unlink()
    if ext:   # the same letters for the windows' 8x16 font: "SAIF16\0\0", count, pad, IdiomaLetra16 [count] (include/idioma.h)
        (out / f'{code}.f16').write_bytes(b'SAIF16\0\0' + struct.pack('<II', len(ext), 0) + b''.join(letra16(ch) for ch in sorted(ext, key=ext.get)))
    elif (out / f'{code}.f16').exists(): (out / f'{code}.f16').unlink()
    print(code, len(T), 'textos,', len(data), 'bytes', f'+ {len(ext)} letras propias ({"".join(sorted(ext, key=ext.get))})' if ext else '')
