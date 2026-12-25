# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# port.py base|nuevo : the five modules from the tree; base = must be the laptop's; nuevo = swapped into a copy of its image
import re,sys,struct
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
S=Path(sys.argv[1]);N=Path.cwd();P=0x9000*512
src=(N/'build.py').read_text(encoding='utf-8');ns={'__file__':str(N/'build.py')}
exec(src[:src.index('\nmbr = flat')],ns);ns['OUT']=S/'objp';ns['OUT'].mkdir(exist_ok=True)
exec(src[src.index('def module(folder)'):src.index('\nmods = []')],ns);parche=ns['parche']
img=bytearray((N/'out/instalado_portatil.img').read_bytes());n=struct.unpack_from('<I',img,P+8)[0]
ent=parche.parse(bytes(img[P:P+n]));inst=dict(ent)
L=sys.argv[3].split(',')
with ThreadPoolExecutor(3) as ex: new=dict(zip(L,ex.map(lambda f:ns['module'](N/'modulos'/f),L)))
for f in L:
    k=(f.upper()+'.MOD').encode();print(f,len(new[f]),len(inst.get(k,b'')),'IGUAL' if new[f]==inst.get(k) else 'distinto' if k in inst else 'NUEVO')
if sys.argv[2]=='nuevo':
    M0={(f.upper()+'.MOD').encode():new[f] for f in L}
    same=parche.build(ent);assert same==bytes(img[P:P+len(same)]),'el paquete instalado no se reproduce'
    pack=parche.build([(k,M0.get(k,v)) for k,v in ent]+[(k,v) for k,v in M0.items() if k not in inst]);assert len(pack)<=28671*512
    img[P:65535*512]=pack.ljust(28671*512,b'\0');n=len(pack)
    c=dict(parche.parse(bytes(img[P:P+n])));M={(f.upper()+'.MOD').encode():new[f] for f in L}
    assert all(c[k]==M.get(k,v) for k,v in inst.items());(S/'port_nuevo.img').write_bytes(img);print('port_nuevo.img hecha')
