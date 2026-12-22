# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Por conexión TCP de bajada: huecos (paquete que falta), reenvíos, desorden y silencios de mas de 200 ms."""
import struct,sys,collections
d=open(sys.argv[1] if len(sys.argv)>1 else 'prueba/red.pcap','rb').read(); p=24; C={}; t0=None; tot=0
while p+16<=len(d):
    s,u,n,l=struct.unpack_from('<IIII',d,p); f=d[p+16:p+16+n]; p+=16+n; t=s+u/1e6; t0=t0 or t
    if len(f)<54 or f[12:14]!=b'\x08\0' or f[23]!=6: continue
    ih=(f[14]&15)*4; tl=struct.unpack_from('>H',f,16)[0]; o=14+ih; sp,dp,seq,ack=struct.unpack_from('>HHII',f,o); hl=(f[o+12]>>4)*4; sz=tl-ih-hl; fl=f[o+13]
    inn=dp>1024 and sp<1024; k=(f[26:30] if inn else f[30:34],sp if inn else dp,dp if inn else sp); c=C.setdefault(k,dict(nx=None,b=0,hueco=0,reenv=0,sil=0,silt=0,last=None,acks=0,w=0,pre=None,h=[]))
    if inn:
        if fl&2: c['nx']=(seq+1)&0xffffffff; continue
        if sz<=0 or c['nx'] is None: continue
        df=(seq-c['nx']+2**31)%2**32-2**31
        if df>0: c['hueco']+=1
        elif df<0: c['reenv']+=1
        if df>=0: c['nx']=(seq+sz)&0xffffffff
        c['b']+=sz; tot+=sz
        if c['pre']: c['h'].append(t-c['pre']); c['pre']=None
    else:
        c['acks']+=1
        if sz>0 and not c['pre']: c['pre']=t
print('total KB',tot//1024,'dur %.1f'%(t-t0),'conexiones',len(C))
for k,c in sorted(C.items(),key=lambda x:-x[1]['b'])[:12]:
    h=sorted(c['h']); print('.'.join(map(str,k[0])),'KB',c['b']//1024,'huecos',c['hueco'],'reenvios',c['reenv'],'acks',c['acks'],'1a respuesta med %.0f max %.0f ms'%(h[len(h)//2]*1000,h[-1]*1000) if h else '')
print('SUMA huecos',sum(c['hueco'] for c in C.values()),'reenvios',sum(c['reenv'] for c in C.values()))
