# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Textos que cita el código alrededor de unas direcciones de libWPEWebKit, y desensamblado."""
import subprocess,sys,re
R='C:/Users/User/herramientas_systemai/webkit/raiz/usr/lib/libWPEWebKit-2.0.so.1'; B='C:/Users/User/herramientas_systemai/clang/llvm-mingw-20261006-ucrt-x86_64/bin/'
d=open(R,'rb').read()
import struct
ph=struct.unpack_from('<Q',d,32)[0]; seg=[]
for i in range(struct.unpack_from('<H',d,56)[0]):
    t,f,o,v,p,fs,ms,al=struct.unpack_from('<IIQQQQQQ',d,ph+i*56)
    if t==1: seg.append((v,o,fs))
def off(a):
    for v,o,n in seg:
        if v<=a<v+n: return a-v+o
for x in sys.argv[2:]:
    a=int(x,16); n=int(sys.argv[1])
    o=subprocess.run([B+'llvm-objdump.exe','-d','--no-show-raw-insn',f'--start-address={a-n}',f'--stop-address={a+n//4}',R],capture_output=True,text=True).stdout
    print('==',x)
    for l in o.splitlines():
        m=re.search(r'# 0x([0-9a-f]+)',l)
        if m:
            p=off(int(m[1],16))
            if p:
                s=d[p:p+90].split(b'\0')[0]
                if len(s)>5 and all(32<=c<127 for c in s): print('  ',l.split('\t')[0].strip(),s.decode())
        elif re.search(r'\$0x[0-9a-f]+, ',l) and 'movw' in l: print('  ',l.strip())
