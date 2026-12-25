# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The recorded sentences of the voice mode (2026-12-21, user: the AI works on demand, so the first sentences are
recorded and an initial program plays them, not the AI). Each one is made here once with the Piper man's voice
(onnxruntime, the voice's own noise settings) and goes to the data disk as Acceso/NOMBRE.wav (22050 Hz, mono, 16 bits).
  frases.py [CARPETA]    (default: salida_frases)"""
import json, re, subprocess, sys, wave
from pathlib import Path
import numpy as np, onnxruntime as ort
H = Path(__file__).resolve().parent
V = r'C:\Users\User\herramientas_systemai\voz\es_ES-davefx-medium.onnx'
FRASES = {
    'bienvenida': 'Hola, soy Sístem Ei Ái. Ya estoy en marcha. Dime qué quieres hacer, te escucho.',
    # 2026-12-23: the program that runs the laptop with no AI (modulos/acceso/maneja.h); new names, the service never overwrites
    'bienvenida2': 'Hola, soy Sístem Ei Ái. ¿Qué quieres hacer? Puedes encender la inteligencia artificial, escribir un texto, calcular, leer un libro, o abrir un programa. Te escucho.',
    'ayuda2': 'Puedes decir: enciende la inteligencia artificial. Escribir un texto. Calcular, o directamente la cuenta, como veinticinco por cuatro. Leer un libro. Qué documentos tengo. Abre, y el nombre de un programa. Qué programas hay. Qué hora es. Qué día es hoy. Sube el volumen. Baja el volumen. Repite. Y apaga el ordenador. Si hablo demasiado, di: para.',
    'escribir': 'Vamos a escribir. Díctame frase a frase. Cuando oigas el pitido, ya está apuntada. Para oír el texto, di: lee. Para quitar la última frase, di: borra. Para guardarlo, di: guarda. Y para salir, di: termina.',
    'escribir_ayuda': 'Estás escribiendo un texto. Dicta, y lo apunto. También puedes decir: lee, borra, borra todo, punto y aparte, cambia una palabra por otra, guarda, o termina.',
    'despertando': 'Un momento, estoy despertando a la inteligencia artificial.',
    'lista': 'Ya puedo contestarte. Dime.',
    'no_entiendo': 'No te he entendido bien. ¿Puedes repetirlo?',
    'sin_micro': 'No encuentro ningún micrófono. Conecta un micrófono en la entrada rosa del ordenador.',
    'ayuda': 'Puedes pedirme cosas con tu voz. Estas órdenes las entiendo siempre: qué hora es, qué día es hoy, '
             'sube el volumen, baja el volumen, repite, para, abre y el nombre de un programa, y apaga el ordenador. '
             'Lo demás, como léeme las noticias, o va a llover mañana, se lo pregunto a la inteligencia artificial. '
             'Si digo algo largo, di para, y me callo.',
    'sin_ia': 'No he podido despertar a la inteligencia artificial. Lo siento.',
    'pensando': 'Déjame pensarlo.',
    # 2026-12-21, user: a system without the AIs downloaded must still understand every order.
    'no_hay_ia': 'Para esa pregunta hace falta la inteligencia artificial, y en este ordenador no está instalada. '
                 'Las órdenes del sistema sí las entiendo. Di ayuda, y te digo cuáles son.',
    'sin_oido': 'No encuentro el programa que entiende la voz. Hace falta el archivo Acceso, oído punto bin.',
    'apagar_seguro': '¿Quieres que apague el ordenador? Di sí, o no.',
    'apagando': 'Apagando el ordenador. Hasta luego.',
    'cancelado': 'De acuerdo, no lo hago.',
    'adios': 'De acuerdo. Si me necesitas, aquí estoy.',
}
LENTO = 1.25   # 2026-12-21, user: "es muy rapida"
cfg = json.load(open(V + '.json', encoding='utf-8')); M = cfg['phoneme_id_map']; inf = cfg['inference']
S = ort.InferenceSession(V, providers=['CPUExecutionProvider'])
def phonemes(text):
    out = ''
    for clause, punct in re.findall(r'([^,.;:?!¿¡]+)([,.;:?!]?)', text):
        if not clause.strip(): continue
        p = subprocess.run([str(H / 'espeak/espeak-ng.exe'), f'--path={H / "espeak"}', '-q', '--ipa', '-v', 'es', clause],
                           capture_output=True).stdout.decode('utf-8').strip().replace('\n', ' ').replace('\r', '')
        out += p + (punct or ',') + ' '
    return out.strip()
def speak(text):
    ids = [M['^'][0], M['_'][0]]
    for ch in phonemes(text):
        if ch in M: ids += [M[ch][0], M['_'][0]]
    ids.append(M['$'][0])
    y = S.run(None, {'input': np.array([ids], dtype=np.int64), 'input_lengths': np.array([len(ids)], dtype=np.int64),
                     'scales': np.array([inf['noise_scale'], LENTO, inf['noise_w']], dtype=np.float32)})[0].reshape(-1)
    return np.clip(y * 30000 / max(0.01, np.abs(y).max()), -32767, 32767).astype('<i2')
out = Path(sys.argv[1]) if len(sys.argv) > 1 else H / 'salida_frases'
out.mkdir(exist_ok=True)
for name, text in FRASES.items():
    if len(sys.argv) > 2 and name not in sys.argv[2:]: continue
    pcm = np.concatenate([speak(text), np.zeros(2205, '<i2')])   # 0.1 s of silence at the end
    with wave.open(str(out / f'{name}.wav'), 'wb') as w:
        w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050); w.writeframes(pcm.tobytes())
    print(f'{name}.wav {len(pcm) / 22050:.1f} s')
