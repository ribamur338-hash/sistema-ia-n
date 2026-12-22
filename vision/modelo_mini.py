# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Tiny models for QEMU (2026-12-21): the metadata and tokenizer of a real GGUF, some sizes made small and random
weights, so IA.MOD's whole path (load, tools, cache, eye, answer) runs in QEMU in minutes. Their answers are noise.
  modelo_mini.py qwen35 REAL.gguf OUT.gguf
  modelo_mini.py qwen3  REAL.gguf OUT.gguf
  modelo_mini.py ojo    REAL_mmproj.gguf OUT.ojo   (projection 256, for the qwen35 mini)"""
import struct, sys
import numpy as np

def read_kv(path):
    f = open(path, 'rb'); d = f.read(16 * 1024 * 1024 * 16)  # metadata is well within this
    assert d[:4] == b'GGUF'
    ver, nt, nk = struct.unpack_from('<IQQ', d, 4); at = 24; kvs = []
    def rstr(at):
        n = struct.unpack_from('<Q', d, at)[0]; return d[at + 8:at + 8 + n], at + 8 + n
    SZ = {0: 1, 1: 1, 2: 2, 3: 2, 4: 4, 5: 4, 6: 4, 7: 1, 10: 8, 11: 8, 12: 8}
    def skip(t, at):
        if t in SZ: return at + SZ[t]
        if t == 8: return rstr(at)[1]
        if t == 9:
            e, c = struct.unpack_from('<IQ', d, at); at += 12
            for _ in range(c): at = skip(e, at)
            return at
        raise ValueError(t)
    for _ in range(nk):
        k, at = rstr(at); t = struct.unpack_from('<I', d, at)[0]; s = at + 4; e = skip(t, s)
        kvs.append((k.decode(), t, d[s:e])); at = e
    return kvs

def u32(v): return (4, struct.pack('<I', v))
def f32v(v): return (6, struct.pack('<f', v))

def write(path, kvs, tensors):
    out = bytearray(b'GGUF' + struct.pack('<IQQ', 3, len(tensors), len(kvs)))
    for k, t, raw in kvs:
        kb = k.encode(); out += struct.pack('<Q', len(kb)) + kb + struct.pack('<I', t) + raw
    off = 0; datas = []
    for name, a in tensors:
        a = np.ascontiguousarray(a, dtype=np.float32); nb = name.encode()
        dims = list(a.shape[::-1])  # GGUF: first dimension is the row length
        out += struct.pack('<Q', len(nb)) + nb + struct.pack('<I', len(dims)) + b''.join(struct.pack('<Q', x) for x in dims) + struct.pack('<IQ', 0, off)
        b = a.tobytes(); datas.append(b); off += (len(b) + 31) // 32 * 32
    out += bytes(-len(out) % 32)
    with open(path, 'wb') as f:
        f.write(out)
        for b in datas: f.write(b + bytes(-len(b) % 32))

def mini(kind, src, dst):
    rng = np.random.default_rng(1)
    def W(rows, cols, s=0.05): return (rng.standard_normal((rows, cols)) * s).astype(np.float32)
    kvs = read_kv(src)
    if kind == 'ojo':
        E, F, D, H, P = 64, 128, 2, 2, 256
        over = {'clip.vision.embedding_length': u32(E), 'clip.vision.feed_forward_length': u32(F), 'clip.vision.block_count': u32(D),
                'clip.vision.attention.head_count': u32(H), 'clip.vision.projection_dim': u32(P)}
        kvs = [(k, *over[k]) if k in over else (k, t, raw) for k, t, raw in kvs if 'deepstack' not in k]
        T = [('v.patch_embd.weight', W(E, 768).reshape(E, 3, 16, 16)), ('v.patch_embd.weight.1', W(E, 768).reshape(E, 3, 16, 16)),
             ('v.patch_embd.bias', np.zeros(E)), ('v.position_embd.weight', W(2304, E)), ('v.post_ln.weight', np.ones(E)), ('v.post_ln.bias', np.zeros(E)),
             ('mm.0.weight', W(4 * E, 4 * E)), ('mm.0.bias', np.zeros(4 * E)), ('mm.2.weight', W(P, 4 * E)), ('mm.2.bias', np.zeros(P))]
        for b in range(D):
            p = f'v.blk.{b}.'
            T += [(p + 'ln1.weight', np.ones(E)), (p + 'ln1.bias', np.zeros(E)), (p + 'ln2.weight', np.ones(E)), (p + 'ln2.bias', np.zeros(E)),
                  (p + 'attn_qkv.weight', W(3 * E, E)), (p + 'attn_qkv.bias', np.zeros(3 * E)), (p + 'attn_out.weight', W(E, E)), (p + 'attn_out.bias', np.zeros(E)),
                  (p + 'ffn_up.weight', W(F, E)), (p + 'ffn_up.bias', np.zeros(F)), (p + 'ffn_down.weight', W(E, F)), (p + 'ffn_down.bias', np.zeros(E))]
        return write(dst, kvs, T)
    a = kind
    vocab = next(struct.unpack_from('<IQ', raw, 0)[1] for k, t, raw in kvs if k == 'tokenizer.ggml.tokens')
    E, F, L, HQ, HK, DIM = 256, 512, 4, 2, 1, 128
    over = {f'{a}.block_count': u32(L), f'{a}.embedding_length': u32(E), f'{a}.feed_forward_length': u32(F), f'{a}.attention.head_count': u32(HQ),
            f'{a}.attention.head_count_kv': u32(HK), f'{a}.attention.key_length': u32(DIM), f'{a}.attention.value_length': u32(DIM)}
    KH, VH, KD, INNER = 2, 2, 128, 256
    if a == 'qwen35':
        over.update({'qwen35.ssm.state_size': u32(KD), 'qwen35.ssm.group_count': u32(KH), 'qwen35.ssm.time_step_rank': u32(VH), 'qwen35.ssm.inner_size': u32(INNER)})
    kvs = [(k, *over[k]) if k in over else (k, t, raw) for k, t, raw in kvs if 'nextn' not in k and 'recurrent_layers' not in k]
    # The answer ends at once: every token carries 10 on dimension 1 (the end token 20) and the last norm keeps only
    # that dimension, so the end token always scores highest.
    eos = next(struct.unpack_from('<I', raw, 0)[0] for k, t, raw in kvs if k == 'tokenizer.ggml.eos_token_id')
    emb = W(vocab, E, 0.5); emb[:, 1] = 10; emb[eos, 1] = 20; on = np.zeros(E, np.float32); on[1] = 1
    T = [('token_embd.weight', emb), ('output_norm.weight', on)]
    cdim = 2 * KH * KD + INNER
    for i in range(L):
        p = f'blk.{i}.'
        T += [(p + 'attn_norm.weight', np.ones(E)), (p + 'ffn_gate.weight', W(F, E)), (p + 'ffn_up.weight', W(F, E)), (p + 'ffn_down.weight', W(E, F))]
        if a == 'qwen35' and i % 4 != 3:
            T += [(p + 'attn_qkv.weight', W(cdim, E)), (p + 'attn_gate.weight', W(INNER, E)), (p + 'ssm_alpha.weight', W(VH, E)), (p + 'ssm_beta.weight', W(VH, E)),
                  (p + 'ssm_a', -np.exp(rng.standard_normal(VH)).astype(np.float32)), (p + 'ssm_dt.bias', np.zeros(VH)), (p + 'ssm_conv1d.weight', W(cdim, 4, 0.3)),
                  (p + 'ssm_norm.weight', np.ones(INNER // VH)), (p + 'ssm_out.weight', W(E, INNER)), (p + 'post_attention_norm.weight', np.ones(E))]
        else:
            q = 2 * HQ * DIM if a == 'qwen35' else HQ * DIM
            T += [(p + 'attn_q.weight', W(q, E)), (p + 'attn_k.weight', W(HK * DIM, E)), (p + 'attn_v.weight', W(HK * DIM, E)), (p + 'attn_q_norm.weight', np.ones(DIM)),
                  (p + 'attn_k_norm.weight', np.ones(DIM)), (p + 'attn_output.weight', W(E, HQ * DIM)),
                  (p + ('post_attention_norm.weight' if a == 'qwen35' else 'ffn_norm.weight'), np.ones(E))]
    write(dst, kvs, T)

if __name__ == '__main__':
    mini(sys.argv[1], sys.argv[2], sys.argv[3])
