# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# npz of referencia.py -> files the C test reads: NAME.ids (text), NAME.logits (float32), NAME.resp (text ids)
import sys, numpy as np
r = np.load(sys.argv[1]); b = sys.argv[1][:-4]
open(b + '.ids', 'w').write(' '.join(map(str, r['ids'])))
r['logits'].astype(np.float32).tofile(b + '.logits'); open(b + '.resp', 'w').write(' '.join(map(str, r['respuesta_ids'])))
if 'ojo' in r: r['ojo'].astype(np.float32).tofile(b + '.ojo'); r['pixeles'].astype(np.float32).tofile(b + '.pix'); open(b + '.rejilla', 'w').write(' '.join(map(str, r['rejilla'][0])))
open(b + '.txt', 'w', encoding='utf-8', newline='').write(str(r['texto']))
print(len(r['ids']), 'tokens;', repr(str(r['texto'])[:300]))
