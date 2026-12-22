# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import re,sys
p={};out=[];
for l in open(sys.argv[1],encoding='utf-8',errors='replace'):
    m=re.match(r' *([\d.]+) \[wk: pide (\d+) (.*)',l)
    if m: p[m[3][:150]]=float(m[1]); continue
    m=re.match(r' *([\d.]+) \[wk: (fin \d+/\d+|falla) (.*)',l)
    if m: a=p.pop(m[3][:150],None); out.append((float(m[1]),float(m[1])-a if a else -1,m[3][:90]))
out.sort(key=lambda o:-o[1])
print('mas lentos'); [print('%5.1f %5.1f %s'%o) for o in out[:14]]
print('sin terminar'); [print('%5.1f %s'%(a,u[:120])) for u,a in sorted(p.items(),key=lambda x:x[1])]
