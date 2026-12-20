# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import subprocess,sys,time,hashlib,os,re
S=os.path.dirname(os.path.abspath(__file__)); W=r'C:/Users/User/Desktop/imagen systemai/trabajo_fuentes/web5'
c=[sys.executable,'-B','servicio/lenovo.py']
def r(*a,t=600): return subprocess.run([*c,*a],cwd=W,capture_output=True,text=True,timeout=t)
esc=subprocess.Popen([sys.executable,'-u','-B','servicio/lenovo.py','escuchar'],cwd=W,stdout=open(S+'/escucha.txt','w'),stderr=subprocess.STDOUT)
def espera(s=240):
    t=time.time()
    while time.time()-t<s:
        try:
            h=r('orden','hola',t=20)
            if h.returncode==0: return h.stdout
        except subprocess.TimeoutExpired: pass
        time.sleep(3)
    return None
h256=lambda p:hashlib.sha256(open(p,'rb').read()).hexdigest()
v=S+'/vuelta.bin'
def igual(src,dst):
    if os.path.exists(v): os.remove(v)
    b=r('leer',dst,v)
    if os.path.exists(v): return h256(v)==h256(src)
    return None if 'no existe' in b.stdout else 'corte'
try:
    h=espera()
    if not h: print('EL HP NO LLAMA'); sys.exit()
    print(re.findall('Datos:.*|Reloj:.*',h),flush=True)
    ok=0;cortes=0;t0=time.time()
    todo=[l.split('=') for l in open(S+'/lista_py.txt',encoding='utf-8').read().split('\n') if l]
    todo.sort(key=lambda x:os.path.getsize(x[0]))
    for src,dst in todo:
        for k in range(4):
            e=igual(src,dst)
            if e is None: r('poner',src,dst); e=igual(src,dst)
            if e is True: ok+=1; break
            if e is False: print('DISTINTO',dst,flush=True); break
            cortes+=1; print('corte en',dst,os.path.getsize(src),round(time.time()-t0),'s',flush=True)
            h=espera()
            if not h: print('EL HP NO VUELVE; iguales',ok,flush=True); sys.exit()
            print('vuelve',re.findall('Reloj:.*',h),flush=True)
    print('iguales',ok,'de',len(todo),'cortes',cortes,'en',round(time.time()-t0),'s'); print(re.findall('Datos:.*',espera() or ''))
finally: esc.kill(); esc.wait()
