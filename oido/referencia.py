# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Whisper in numpy (only on the Lenovo, 2026-12-21): the reference the C engine of ACCESO.MOD is checked against.
Weights from a whisper.cpp ggml file (leer_ggml.py). Log-mel as Whisper computes it, the encoder over only the frames
the sound needs (audio_ctx, as whisper.cpp allows), greedy decoding in Spanish without timestamps.
  referencia.py MODELO SONIDO.wav [--ctx N] [--dump CARPETA]"""
import sys, time, wave
import numpy as np
import leer_ggml as L
from math import erf

EOT, SOT, ES, TRANSCRIBE, NOTS = 50257, 50258, 50262, 50359, 50363

def read_wav16k(path):
    w = wave.open(path); r, c = w.getframerate(), w.getnchannels()
    x = np.frombuffer(w.readframes(w.getnframes()), '<i2').astype(np.float32).reshape(-1, c).mean(1) / 32768
    if r != 16000:
        n = int(len(x) * 16000 / r); x = np.interp(np.arange(n) * r / 16000, np.arange(len(x)), x).astype(np.float32)
    return x

def log_mel(x, filters, frames):
    """frames columns of 25 ms every 10 ms, centred (reflect padding), the sound padded with silence."""
    n_fft, hop = 400, 160
    need = frames * hop
    a = np.zeros(need, np.float32); a[:min(len(x), need)] = x[:need]
    a = np.pad(a, (200, 200), mode='reflect')
    win = (0.5 - 0.5 * np.cos(2 * np.pi * np.arange(n_fft) / n_fft)).astype(np.float32)
    spec = np.empty((201, frames), np.float32)
    for f in range(frames):
        X = np.fft.rfft(a[f * hop:f * hop + n_fft] * win)
        spec[:, f] = (X.real ** 2 + X.imag ** 2)
    m = filters @ spec
    m = np.log10(np.maximum(m, 1e-10))
    m = np.maximum(m, m.max() - 8.0)
    return (m + 4.0) / 4.0

def ln(x, w, b): mu = x.mean(-1, keepdims=True); v = ((x - mu) ** 2).mean(-1, keepdims=True); return (x - mu) / np.sqrt(v + 1e-5) * w + b
_erf = np.vectorize(erf)
def gelu(x): return 0.5 * x * (1 + np.tanh(0.7978845608 * (x + 0.044715 * x ** 3)))
def lin(x, t, p, bias=True): y = x @ t[p + '.weight'].astype(np.float32).T; return y + t[p + '.bias'] if bias and p + '.bias' in t else y
def attn(q, k, v, heads, mask=None):
    n, d = q.shape; h = d // heads; out = np.empty_like(q)
    for i in range(heads):
        s = q[:, i * h:(i + 1) * h] @ k[:, i * h:(i + 1) * h].T / np.sqrt(h)
        if mask is not None: s = s + mask
        s = np.exp(s - s.max(-1, keepdims=True)); s /= s.sum(-1, keepdims=True)
        out[:, i * h:(i + 1) * h] = s @ v[:, i * h:(i + 1) * h]
    return out
def conv1d(x, w, b, stride):
    """x (cin, T), w (cout, cin, 3), padding 1"""
    cin, T = x.shape; xp = np.pad(x, ((0, 0), (1, 1))); To = (T + 2 - 3) // stride + 1
    cols = np.stack([xp[:, k:k + stride * To:stride] for k in range(3)], 1)   # cin,3,To
    return np.einsum('oik,ikt->ot', w.astype(np.float32), cols) + b.reshape(-1, 1)

def encode(t, hp, mel):
    x = gelu(conv1d(mel, t['encoder.conv1.weight'], t['encoder.conv1.bias'], 1))
    x = gelu(conv1d(x, t['encoder.conv2.weight'], t['encoder.conv2.bias'], 2)).T
    x = x + t['encoder.positional_embedding'][:x.shape[0]]
    for l in range(hp['n_audio_layer']):
        p = f'encoder.blocks.{l}.'
        h = ln(x, t[p + 'attn_ln.weight'], t[p + 'attn_ln.bias'])
        x = x + lin(attn(lin(h, t, p + 'attn.query'), lin(h, t, p + 'attn.key'), lin(h, t, p + 'attn.value'), hp['n_audio_head']), t, p + 'attn.out')
        h = ln(x, t[p + 'mlp_ln.weight'], t[p + 'mlp_ln.bias'])
        x = x + lin(gelu(lin(h, t, p + 'mlp.0')), t, p + 'mlp.2')
    return ln(x, t['encoder.ln_post.weight'], t['encoder.ln_post.bias'])

def decode(t, hp, enc, maxlen=100):
    L_ = hp['n_text_layer']; H = hp['n_text_head']
    ck = [lin(enc, t, f'decoder.blocks.{l}.cross_attn.key') for l in range(L_)]
    cv = [lin(enc, t, f'decoder.blocks.{l}.cross_attn.value') for l in range(L_)]
    emb = t['decoder.token_embedding.weight']
    toks = [SOT, ES, TRANSCRIBE, NOTS]; out = []
    while len(out) < maxlen:
        n = len(toks)
        x = emb[toks].astype(np.float32) + t['decoder.positional_embedding'][:n]
        mask = np.triu(np.full((n, n), -np.inf, np.float32), 1)
        for l in range(L_):
            p = f'decoder.blocks.{l}.'
            h = ln(x, t[p + 'attn_ln.weight'], t[p + 'attn_ln.bias'])
            x = x + lin(attn(lin(h, t, p + 'attn.query'), lin(h, t, p + 'attn.key'), lin(h, t, p + 'attn.value'), H, mask), t, p + 'attn.out')
            h = ln(x, t[p + 'cross_attn_ln.weight'], t[p + 'cross_attn_ln.bias'])
            x = x + lin(attn(lin(h, t, p + 'cross_attn.query'), ck[l], cv[l], H), t, p + 'cross_attn.out')
            h = ln(x, t[p + 'mlp_ln.weight'], t[p + 'mlp_ln.bias'])
            x = x + lin(gelu(lin(h, t, p + 'mlp.0')), t, p + 'mlp.2')
        x = ln(x[-1:], t['decoder.ln.weight'], t['decoder.ln.bias'])
        logits = (x @ emb.astype(np.float32).T)[0]
        logits[EOT + 1:] = -np.inf
        if not out: logits[EOT] = -np.inf; logits[220] = -np.inf   # no empty answer, no leading blank
        k = int(logits.argmax())
        if k == EOT: break
        out.append(k); toks.append(k)
    return out

def transcribe(model, sound, ctx=None):
    hp, filters, vocab, t, _ = model
    x = read_wav16k(sound) if isinstance(sound, str) else sound
    if ctx is None: ctx = min(1500, (len(x) // 160 + 100) // 2 + 1)   # the sound and one second of silence
    mel = log_mel(x, filters, ctx * 2)
    t0 = time.time(); enc = encode(t, hp, mel); t1 = time.time(); toks = decode(t, hp, enc); t2 = time.time()
    return b''.join(vocab[k] for k in toks).decode('utf-8', 'replace').strip(), ctx, t1 - t0, t2 - t1

if __name__ == '__main__':
    a = sys.argv[1:]; ctx = None
    if '--ctx' in a: i = a.index('--ctx'); ctx = int(a[i + 1]); del a[i:i + 2]
    m = L.load(a[0])
    for s in a[1:]:
        txt, c, te, td = transcribe(m, s, ctx)
        print(f'{s.split("/")[-1]}: «{txt}»  (ctx {c}, codificar {te:.1f} s, descifrar {td:.1f} s)')
