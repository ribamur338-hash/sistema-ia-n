# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""API imitada de Anthropic y de OpenAI. Decide por el texto del usuario. api2.py PUERTO LOG"""
import json,sys,http.server,base64,zlib,struct
from pathlib import Path
S=Path(__file__).parent; LOG=open(sys.argv[2],'w',encoding='utf-8'); foto=[0]; pasos={}
def png():
    raw=b''.join(b'\0'+bytes((x*2%256,y*2%256,128) for x in range(128) for _ in (0,))  if 0 else b'\0'+b''.join(bytes((x*2,y*2,128)) for x in range(128)) for y in range(128))
    ch=lambda t,d: struct.pack('>I',len(d))+t+d+struct.pack('>I',zlib.crc32(t+d))
    return base64.b64encode(b'\x89PNG\r\n\x1a\n'+ch(b'IHDR',struct.pack('>IIBBBBB',128,128,8,2,0,0,0))+ch(b'IDAT',zlib.compress(raw))+ch(b'IEND',b'')).decode()
def guarda(b64):
    d=base64.b64decode(b64,validate=True); foto[0]+=1; (S/f'foto{foto[0]}.jpg').write_bytes(d); return f'<foto{foto[0]} {len(d)} B {d[:3].hex()}..{d[-2:].hex()}>'
MAN=[[('screenshot',{})],[('key',{'text':'F1'}),('wait',{'duration':1}),('key',{'text':'Escape'}),('wait',{'duration':1}),('type',{'text':'mem ¿Ñandú? @#[]{}|\\~"=áÉü^`\n'})],
     [('mouse_move',{'coordinate':[640,360]}),('cursor_position',{}),('zoom',{'region':[0,0,640,360]}),('key',{'text':'F12'}),('screenshot',{})],[('type',{'text':'claude permisos todo\n'})]]
class H(http.server.BaseHTTPRequestHandler):
    def do_POST(self):
        body=self.rfile.read(int(self.headers['Content-Length']))
        try: q=json.loads(body)
        except Exception as e: LOG.write(f'JSON MAL {e}\n'); LOG.flush(); q={}
        oa='input' in q; r={}; st=200
        h=self.headers; LOG.write(f"# {'OPENAI' if oa else 'CLAUDE'} {len(body)} B clave={(h.get('authorization') or h.get('x-api-key'))!r} ver={h.get('anthropic-version')} beta={h.get('anthropic-beta')} modelo={q.get('model')} tools={[t.get('name') or t['type'] for t in q.get('tools',[])]} cache={q.get('cache_control')} prev={q.get('previous_response_id')}\n")
        if not oa:
            ms=q.get('messages',[]); last=ms[-1]['content'] if ms else ''
            LOG.write('  roles '+' '.join(m['role'][0] for m in ms)+'\n')
            if isinstance(last,list):
                for b in last:
                    LOG.write(f"  {b['type']} {b.get('tool_use_id')} set={b.get('toolset_name')} err={b.get('is_error')} "+' '.join(guarda(c['source']['data']) if c['type']=='image' else repr(c['text'][:150]) for c in b['content'])+'\n')
            else: LOG.write(f'  usuario: {last!r}\n')
            user=[m['content'] for m in ms if m['role']=='user' and isinstance(m['content'],str)][-1] if ms else ''
            n=len([1 for m in ms[max(i for i,m in enumerate(ms) if m['content'] is user or m['content']==user):] if m['role']=='assistant']) if ms else 0
            def R(c,s): return {"id":"m","type":"message","role":"assistant","model":q.get('model'),"content":c,"stop_reason":s,"usage":{"input_tokens":1000,"cache_creation_input_tokens":2000,"cache_read_input_tokens":4000,"output_tokens":500}}
            T=lambda t:[{"type":"thinking","thinking":"","signature":"abc"},{"type":"text","text":t}]
            U=lambda i,nm,inp,**k:{"type":"tool_use","id":i,"name":nm,"input":inp,**k}
            if 'max_tokens' not in q: r={"input_tokens":9}; st=401 if 'mala' in h['x-api-key'] else 200
            elif 'saldo' in user: st=400; r={"type":"error","error":{"type":"invalid_request_error","message":"Your credit balance is too low to access the Anthropic API."}}
            elif user.startswith('[Manejar'):
                if n<len(MAN): r=R(T(f'Paso {n+1}.')+[U(f't{n}_{i}',a,b,toolset_name='computer') for i,(a,b) in enumerate(MAN[n])],'tool_use')
                else: r=R(T('He terminado de manejar el PC.'),'end_turn')
            elif 'archivo' in user:
                P=[[U('a1','escribir_archivo',{'nombre':'IA/Claude/nota.txt','contenido':'Línea con ñ: canción\n'})],[U('a2','leer_archivo',{'nombre':'IA/Claude/nota.txt'}),U('a3','ver_carpeta',{'carpeta':'IA/Claude'}),U('a4','leer_archivo',{'nombre':'Claude/clave.txt'})],[U('a5','ejecutar_orden',{'orden':'mem'})],[U('a6','borrar_archivo',{'nombre':'IA/Claude/nota.txt'})]]
                r=R(T('Voy.')+P[n],'tool_use') if n<len(P) else R(T('Hecho: nota escrita, leída, orden hecha y nota borrada — ¡listo!'),'end_turn')
            else: r=R(T('Hola. Soy la IA imitada: España, acción… '+'una frase larga para ver cómo se parten las líneas en la ventana, '*3),'end_turn')
        else:
            inp=q['input']; txt=inp if isinstance(inp,str) else ' '.join(m['content'] for m in inp if m.get('role')=='user')
            for m in inp if isinstance(inp,list) else []:
                o=m.get('output')
                if o is None: LOG.write(f'  {m}\n')
                elif isinstance(o,dict): LOG.write(f"  {m['type']} {m['call_id']} {o['type']} {o['detail']} {guarda(o['image_url'].split(',')[1])}\n")
                else: LOG.write(f"  {m['type']} {m['call_id']} "+' '.join(repr(c['text'][:150]) if 'text' in c else guarda(c['image_url'].split(',')[1]) for c in o)+'\n')
            pv=q.get('previous_response_id'); k=pasos.get(pv,('',0)) if not txt else (txt,0); t,n=k; rid=f"resp_{len(pasos)+1}"; pasos[rid]=(t,n+1)
            F=lambda nm,a:{"type":"function_call","id":"x","call_id":f"c{n}","name":nm,"arguments":json.dumps(a,ensure_ascii=False)}
            M=lambda s:{"type":"message","role":"assistant","content":[{"type":"output_text","text":s}]}
            if 'instructions' not in q: r={"object":"response.input_tokens","input_tokens":9}
            else:
                if 'imagen' in t: out=[{"type":"reasoning","summary":[]},{"type":"image_generation_call","id":"i","result":png()},M('Aquí tienes la imagen.')]
                elif t.startswith('[Manejar'): out=[[{"type":"computer_call","call_id":"p0","actions":[{"type":"screenshot"}],"pending_safety_checks":[]}],[{"type":"computer_call","call_id":"p1","actions":[{"type":"keypress","keys":["ESC"]},{"type":"wait"},{"type":"type","text":"mem\n"},{"type":"move","x":100,"y":90}],"pending_safety_checks":[]}],[M('Terminado.')]][min(n,2)]
                elif 'archivo' in t: out=[[F('escribir_archivo',{'nombre':'IA/Codex/nota.txt','contenido':'Línea con "ñ"\n'})],[F('leer_archivo',{'nombre':'IA/Codex/nota.txt'})],[M('Hecho.')]][min(n,2)]
                else: out=[M('Hola, soy Codex imitado.')]
                r={"id":rid,"model":q['model'],"status":"completed","output":out,"usage":{"input_tokens":3000,"input_tokens_details":{"cached_tokens":1000},"output_tokens":500},"tool_usage":{"image_gen":{"input_tokens":50,"output_tokens":4000}} if 'imagen' in t else None}
        LOG.flush(); out=json.dumps(r,ensure_ascii=False).encode()
        self.send_response(st); self.send_header('Content-Type','application/json'); self.send_header('Content-Length',str(len(out))); self.end_headers(); self.wfile.write(out)
    def log_message(self,*a): pass
http.server.ThreadingHTTPServer(('127.0.0.1',int(sys.argv[1])),H).serve_forever()
