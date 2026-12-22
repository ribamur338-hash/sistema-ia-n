# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# GGUF (llama.cpp conversion) against the official weights: which transformations the converter made.
import numpy as np, torch
from safetensors.torch import load_file
from gguf_leer import Gguf
V = 'C:/Users/User/herramientas_systemai/vision/'
H = {k: v.float().numpy() for k, v in load_file(V + 'hf08/model.safetensors-00001-of-00001.safetensors').items()}
G = Gguf(V + 'Qwen3.5-0.8B-Q4_K_M.gguf'); M = Gguf(V + 'mmproj-0.8B-F16.gguf')
L = 'model.language_model.layers.'
def cmp(nombre, g, h):
    g = np.asarray(g, np.float32); h = np.asarray(h, np.float32)
    if g.shape != h.shape: print(nombre, 'forma', g.shape, h.shape); g = g.reshape(h.shape) if g.size == h.size else g
    if g.shape != h.shape: return
    e = np.abs(g - h).max() / (np.abs(h).max() + 1e-9); print(f'{nombre:40s} err rel {e:.4f}')
cmp('attn_norm = w', G.get('blk.0.attn_norm.weight'), H[L + '0.input_layernorm.weight'])
cmp('attn_norm = 1+w', G.get('blk.0.attn_norm.weight'), 1 + H[L + '0.input_layernorm.weight'])
cmp('q_norm = 1+w', G.get('blk.3.attn_q_norm.weight'), 1 + H[L + '3.self_attn.q_norm.weight'])
cmp('output_norm = 1+w', G.get('output_norm.weight'), 1 + H['model.language_model.norm.weight'])
cmp('ssm_norm = w', G.get('blk.0.ssm_norm.weight'), H[L + '0.linear_attn.norm.weight'])
cmp('ssm_a = -exp(A_log)', G.get('blk.0.ssm_a'), -np.exp(H[L + '0.linear_attn.A_log']))
cmp('ssm_dt = dt_bias', G.get('blk.0.ssm_dt.bias'), H[L + '0.linear_attn.dt_bias'])
cmp('conv1d', G.get('blk.0.ssm_conv1d.weight'), H[L + '0.linear_attn.conv1d.weight'][:, 0, :])
cmp('attn_qkv', G.get('blk.0.attn_qkv.weight'), H[L + '0.linear_attn.in_proj_qkv.weight'])
cmp('attn_gate = z', G.get('blk.0.attn_gate.weight'), H[L + '0.linear_attn.in_proj_z.weight'])
cmp('ssm_alpha = a', G.get('blk.0.ssm_alpha.weight'), H[L + '0.linear_attn.in_proj_a.weight'])
cmp('ssm_beta = b', G.get('blk.0.ssm_beta.weight'), H[L + '0.linear_attn.in_proj_b.weight'])
cmp('ssm_out', G.get('blk.0.ssm_out.weight'), H[L + '0.linear_attn.out_proj.weight'])
cmp('attn_q', G.get('blk.3.attn_q.weight'), H[L + '3.self_attn.q_proj.weight'])
cmp('attn_output', G.get('blk.3.attn_output.weight'), H[L + '3.self_attn.o_proj.weight'])
cmp('ffn_down', G.get('blk.0.ffn_down.weight'), H[L + '0.mlp.down_proj.weight'])
cmp('token_embd', G.get('token_embd.weight')[:2000], H['model.language_model.embed_tokens.weight'][:2000])
v = 'model.visual.'
pe = H[v + 'patch_embed.proj.weight']; print('patch_embed HF', pe.shape)
cmp('patch t0', M.get('v.patch_embd.weight'), pe[:, :, 0]); cmp('patch t1', M.get('v.patch_embd.weight.1'), pe[:, :, 1])
cmp('pos_embd', M.get('v.position_embd.weight'), H[v + 'pos_embed.weight'])
cmp('qkv', M.get('v.blk.0.attn_qkv.weight'), H[v + 'blocks.0.attn.qkv.weight'])
cmp('ln1', M.get('v.blk.0.ln1.weight'), H[v + 'blocks.0.norm1.weight'])
cmp('post_ln = merger.norm', M.get('v.post_ln.weight'), H[v + 'merger.norm.weight'])
cmp('mm.0', M.get('mm.0.weight'), H[v + 'merger.linear_fc1.weight']); cmp('mm.2', M.get('mm.2.weight'), H[v + 'merger.linear_fc2.weight'])
print([k for k in H if 'mtp' in k][:3], len(H))
