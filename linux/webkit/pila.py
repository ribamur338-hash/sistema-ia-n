# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import re,sys,subprocess,bisect
t=open(sys.argv[1],encoding='utf-8',errors='replace').read(); nm=r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin\llvm-nm.exe'; R='C:/Users/User/herramientas_systemai/webkit/raiz/'
m=sorted((int(a),int(a)+int(n),int(o),f) for a,n,o,p,f in re.findall(r'\[mapa (\d+) (\d+) (\d+) (\d+) ([^\]]+)\]',t))
u=t[t.rindex('[hilos'):]; S={}
def s(f,a):
    if f not in S: S[f]=sorted((int(l.split()[0],16),l.split()[2]) for l in subprocess.run([nm,'-D','-C' if 0 else '--defined-only',R+f.lstrip('/')],capture_output=True,text=True).stdout.splitlines() if len(l.split())==3)
    i=bisect.bisect(S[f],(a,'~'))-1; return (S[f][i][1][:90]+'+%x'%(a-S[f][i][0])) if i>=0 else '?'
for h in sys.argv[2:]:
    l=re.search(r' h'+h+r' .*pila(.*)',u)
    if not l: continue
    print('== h'+h)
    for a in map(int,l[1].split()):
        if a<4096: continue
        c=[x for x in m if x[0]<=a<x[1]]
        if c:
            x=min(c,key=lambda x:x[1]-x[0]); d=a-x[0]+x[2]; print('  ',x[3].split('/')[-1][:22],hex(d),s(x[3],d))
