# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
import sys,subprocess,threading,time,socket
q=subprocess.Popen([sys.executable,'-u','-X','utf8','linux/webkit/medir.py','ia|interfaz','--imagen',sys.argv[1],'--s','62'],stdout=subprocess.PIPE,encoding='utf-8',errors='replace'); L=[]
threading.Thread(target=lambda:[L.append(l.rstrip()) for l in q.stdout],daemon=True).start()
def o(*cs,p=.12):
    for c in cs:
        with socket.create_connection(('127.0.0.1',55557)) as m: m.sendall((c+'\n').encode()); time.sleep(p)
def k(*t): [o('sendkey '+x,p=.4) for x in t]
def clic(): time.sleep(.3); o('mouse_button 1',p=.2); o('mouse_button 0',p=.4)
def esp(x,s):
    t=time.time()
    while time.time()-t<s:
        if any(x in l for l in L): return print('si:',x)
        time.sleep(.1)
    print('NO LLEGA',x)
time.sleep(12); k('f4'); time.sleep(1.5); k('right','right','down','down','ret'); esp('carga terminada',22); time.sleep(1)
o(*['mouse_move 100 -100']*14,'mouse_move -49 17'); clic(); esp('minimizado',5); time.sleep(2); k('left','esc'); time.sleep(1); k('f1'); time.sleep(3); k('f4'); time.sleep(2)
o(*['mouse_move -100 100']*14,'mouse_move 100 0','mouse_move 100 0','mouse_move 90 -15'); clic(); esp('vuelve',5); o('mouse_move 60 -300','mouse_move 100 -20'); time.sleep(1); o('screendump '+sys.argv[2]+' -f png',p=1); k('f12'); time.sleep(2)
print('EXCEPCION' if any('EXCEP' in l for l in L) else 'sin excepciones'); q.wait()
