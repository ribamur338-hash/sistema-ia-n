# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Official reference (transformers, float32) for Qwen3.5: what SYSTEM AI's engine must give.
# referencia.py MODELO_HF IMAGEN|- "PREGUNTA" SALIDA.npz
# Saves the token ids, the image pixels as the model sees them, the eye's output, the positions, the hidden
# state after every layer, the last logits and a greedy answer.
import sys, numpy as np, torch
from PIL import Image
from transformers import AutoProcessor, Qwen3_5ForConditionalGeneration
hf, img, q, out = sys.argv[1:5]
torch.set_num_threads(8)
proc = AutoProcessor.from_pretrained(hf)
model = Qwen3_5ForConditionalGeneration.from_pretrained(hf, dtype=torch.float32).eval()
content = ([{"type": "image"}] if img != '-' else []) + [{"type": "text", "text": q}]
text = proc.apply_chat_template([{"role": "user", "content": content}], add_generation_prompt=True, enable_thinking=False, tokenize=False)
inp = proc(text=[text], images=[Image.open(img).convert('RGB')] if img != '-' else None, return_tensors='pt')
r = {'texto': np.array(text), 'ids': inp['input_ids'][0].numpy()}
if img != '-':
    r['pixeles'] = inp['pixel_values'].numpy(); r['rejilla'] = inp['image_grid_thw'].numpy()
    with torch.no_grad():
        v = model.model.visual(inp['pixel_values'], grid_thw=inp['image_grid_thw'])
    r['ojo'] = v.pooler_output.numpy()
capas = []
hooks = [l.register_forward_hook(lambda m, a, o: capas.append((o[0] if isinstance(o, tuple) else o)[0].detach().numpy().copy())) for l in model.model.language_model.layers]
with torch.no_grad():
    o = model(**inp, use_cache=False)
for h in hooks: h.remove()
r['capas'] = np.stack(capas); r['logits'] = o.logits[0, -1].numpy()
with torch.no_grad():
    g = model.generate(**inp, max_new_tokens=60, do_sample=False)
r['respuesta_ids'] = g[0, inp['input_ids'].shape[1]:].numpy()
r['respuesta'] = np.array(proc.decode(r['respuesta_ids'], skip_special_tokens=True))
np.savez(out, **r)
print('tokens', len(r['ids']), 'rejilla', r.get('rejilla'), 'ojo', r.get('ojo', np.zeros(0)).shape)
print('respuesta:', str(r['respuesta']))
