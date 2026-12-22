# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Spoken test orders for the recogniser (2026-12-21): Piper says them (man and woman, normal speed), 22050 Hz WAVs in
pruebas/. What was said is the name of the file's line in pruebas/lista.txt."""
import json, re, subprocess, wave
from pathlib import Path
import numpy as np, onnxruntime as ort
H = Path(__file__).resolve().parent; VZ = H.parent / 'voz'
ORDENES = ['Abre el editor.', '¿Qué hora es?', 'Léeme las noticias.', 'Sube el volumen.', 'Para.', 'Apaga el ordenador.',
           'Escribe una carta a mi hija.', 'Repite.', '¿Va a llover mañana en Torrevieja?', 'Abre la calculadora.', 'Enciende la inteligencia artificial.', '¿Cuál es la capital de Francia?']
VOCES = {'h': ('davefx', None), 'm': ('sharvard', 1)}
out = H / 'pruebas'; out.mkdir(exist_ok=True); lista = []
for v, (name, sid) in VOCES.items():
    V = rf'C:\Users\User\herramientas_systemai\voz\es_ES-{name}-medium.onnx'
    cfg = json.load(open(V + '.json', encoding='utf-8')); M = cfg['phoneme_id_map']; inf = cfg['inference']
    S = ort.InferenceSession(V, providers=['CPUExecutionProvider'])
    for i, text in enumerate(ORDENES):
        ph = ''
        for clause, punct in re.findall(r'([^,.;:?!¿¡]+)([,.;:?!]?)', text):
            if clause.strip():
                ph += subprocess.run([str(VZ / 'espeak/espeak-ng.exe'), f'--path={VZ / "espeak"}', '-q', '--ipa', '-v', 'es', clause],
                                     capture_output=True).stdout.decode('utf-8').strip().replace('\n', ' ').replace('\r', '') + (punct or ',') + ' '
        ids = [M['^'][0], M['_'][0]]
        for ch in ph.strip():
            if ch in M: ids += [M[ch][0], M['_'][0]]
        ids.append(M['$'][0])
        feed = {'input': np.array([ids], np.int64), 'input_lengths': np.array([len(ids)], np.int64),
                'scales': np.array([inf['noise_scale'], inf['length_scale'], inf['noise_w']], np.float32)}
        if sid is not None: feed['sid'] = np.array([sid], np.int64)
        y = S.run(None, feed)[0].reshape(-1)
        pcm = np.concatenate([np.zeros(5000), y * 20000 / max(0.01, np.abs(y).max()), np.zeros(5000)]).astype('<i2')
        f = f'{v}{i}.wav'
        with wave.open(str(out / f), 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050); w.writeframes(pcm.tobytes())
        lista.append(f'{f}\t{text}')
(out / 'lista.txt').write_text('\n'.join(lista) + '\n', encoding='utf-8')
print(len(lista), 'pruebas')
