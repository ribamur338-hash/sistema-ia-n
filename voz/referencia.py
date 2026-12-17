# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The Piper voice through onnxruntime (only on the Lenovo, to check VOZ.MOD's own engine): phonemes (IPA, as
espeak gives them) to ids, the model with the noise at 0 (always the same output), a WAV and the raw floats.
  referencia.py "FONEMAS" SALIDA (writes SALIDA.wav, SALIDA.f32 and SALIDA.ids)"""
import json, sys, wave, struct
import numpy as np, onnxruntime as ort
V = r'C:\Users\User\herramientas_systemai\voz\es_ES-' + (sys.argv[3] if len(sys.argv) > 3 else 'davefx') + '-medium.onnx'
cfg = json.load(open(V + '.json', encoding='utf-8')); m = cfg['phoneme_id_map']
text, out = sys.argv[1], sys.argv[2]
ids = [m['^'][0], m['_'][0]]
for ch in text:
    if ch in m: ids += [m[ch][0], m['_'][0]]
ids.append(m['$'][0])
s = ort.InferenceSession(V, providers=['CPUExecutionProvider'])
y = s.run(None, {'input': np.array([ids], dtype=np.int64), 'input_lengths': np.array([len(ids)], dtype=np.int64),
                 'scales': np.array([0.0, 1.0, 0.0], dtype=np.float32), **({'sid': np.array([1], dtype=np.int64)} if 'sharvard' in V else {})})[0].reshape(-1)
y.astype('<f4').tofile(out + '.f32'); open(out + '.ids', 'w').write(' '.join(map(str, ids)))
pcm = np.clip(y * 32767 / max(0.01, np.abs(y).max()), -32767, 32767).astype('<i2')
with wave.open(out + '.wav', 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050); w.writeframes(pcm.tobytes())
print(len(ids), 'fonemas ->', len(y), 'muestras', round(len(y) / 22050, 2), 's, pico', float(np.abs(y).max()))
