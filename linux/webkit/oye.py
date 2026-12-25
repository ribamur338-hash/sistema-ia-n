# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import sys,array
d=open(sys.argv[1],'rb').read()[44:];a=array.array('h');a.frombytes(d[:len(d)//2*2])
b=[max(map(abs,a[i:i+8820:3]),default=0) for i in range(0,len(a),8820)];s=[i for i,x in enumerate(b) if x>50]
if s:
    h=[i/10 for i in range(s[0],s[-1]) if b[i]<=50];print('suena de',s[0]/10,'a',s[-1]/10,'decimas mudas',len(h),h[:40])
else: print('mudo')
