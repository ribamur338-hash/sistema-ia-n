# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import struct, sys
from pathlib import Path
R=Path(sys.argv[1]); dirs=['lib','usr/lib']
def needed(p):
    b=p.read_bytes()
    if b[:4]!=b'\x7fELF': return []
    shoff,=struct.unpack_from('<Q',b,0x28); shent,shnum=struct.unpack_from('<HH',b,0x3a)
    secs=[struct.unpack_from('<IIQQQQIIQQ',b,shoff+i*shent) for i in range(shnum)]
    out=[]
    for s in secs:
        if s[1]==6:  # DYNAMIC
            strtab=secs[s[6]]; so=strtab[4]
            for k in range(0,s[5],16):
                t,v=struct.unpack_from('<qQ',b,s[4]+k)
                if t==1: e=b.index(b'\0',so+v); out.append(b[so+v:e].decode())
                if t==0: break
    return out
def find(n):
    for d in dirs:
        p=R/d/n
        if p.exists(): return p
seen={}; st=[R/x for x in sys.argv[2:]]
while st:
    p=st.pop()
    if str(p) in seen: continue
    seen[str(p)]=p
    for n in needed(p):
        q=find(n)
        if q is None: print('FALTA',n,'de',p.name)
        else: st.append(q)
tot=sum(p.stat().st_size for p in seen.values())
print(len(seen),'archivos',tot//1048576,'MiB')
Path(__file__).with_name('needed.txt').write_text('\n'.join(str(p.relative_to(R)).replace('\\','/') for p in seen.values()),encoding='utf-8')
