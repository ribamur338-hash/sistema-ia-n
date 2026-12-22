# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Reads a whisper.cpp ggml model file (format of whisper.cpp, MIT): hyperparameters, mel filters, vocabulary and
tensors. Used by the reference (referencia.py) and to check what the C engine expects.
  leer_ggml.py MODELO   (prints the summary)"""
import struct, sys
import numpy as np
HP = ['n_vocab', 'n_audio_ctx', 'n_audio_state', 'n_audio_head', 'n_audio_layer', 'n_text_ctx', 'n_text_state',
      'n_text_head', 'n_text_layer', 'n_mels', 'ftype']
def load(path):
    b = open(path, 'rb').read(); p = 0
    def i32():
        nonlocal p; v = struct.unpack_from('<i', b, p)[0]; p += 4; return v
    assert i32() == 0x67676d6c, 'no es ggml'
    hp = {k: i32() for k in HP}
    nm, nf = i32(), i32(); mel = np.frombuffer(b, '<f4', nm * nf, p).reshape(nm, nf); p += nm * nf * 4
    nv = i32(); vocab = []
    for _ in range(nv):
        n = i32(); vocab.append(b[p:p + n]); p += n
    t = {}; offs = {}
    while p < len(b):
        nd, nl, tt = i32(), i32(), i32(); ne = [i32() for _ in range(nd)]
        name = b[p:p + nl].decode(); p += nl
        cnt = int(np.prod(ne)); dt = {0: '<f4', 1: '<f2'}[tt]
        offs[name] = (p, tt, ne)
        t[name] = np.frombuffer(b, dt, cnt, p).reshape(ne[::-1]); p += cnt * np.dtype(dt).itemsize
    return hp, mel, vocab, t, offs
if __name__ == '__main__':
    hp, mel, vocab, t, offs = load(sys.argv[1])
    print(hp, mel.shape, len(vocab))
    for k in list(t)[:20] + [k for k in t if k.startswith('decoder')][:22]: print(k, t[k].dtype, t[k].shape)
    print(len(t), 'tensores')
