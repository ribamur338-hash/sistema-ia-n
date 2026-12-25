# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Tanda 2 (2026-12-24, permiso del usuario): candidatas de Wikimedia Commons, solo licencias libres; miniaturas para elegir.
import json,urllib.request,urllib.parse,re,sys,time
from pathlib import Path
from concurrent.futures import ThreadPoolExecutor
D=Path(__file__).with_name('tanda2');UA={'User-Agent':'image-set-builder/1.0 (generic script)'}
Q=dict(mar_abierto='open sea horizon only water',mar_velero='sailboat open sea',playa_gente='beach crowded umbrellas',puerto_carga='container port cranes',cascada='waterfall forest',nieve_calle='snowy street village winter',
niebla_bosque='foggy forest path',tormenta='lightning storm night',arcoiris='rainbow over field',huerto='vegetable garden rows',cultivo='wheat field large harvest',invernadero='greenhouse interior plants',
avenida='avenue wide trees traffic city',callejon='narrow alley old town',plaza='town square fountain',metro='subway station platform',aeropuerto='airplane airport tarmac',tren='train railway countryside',
bicicletas='bicycles parked street',moto='motorcycle parked',tractor='tractor field',tienda='small grocery shop interior',mercado='market stall fruit',panaderia='bakery bread shelves',
restaurante='restaurant interior tables',salon='living room interior sofa',dormitorio='bedroom interior bed',bano='bathroom interior sink',oficina='office desk computer',biblioteca='library interior bookshelves',
hospital='hospital room bed',iglesia='church interior nave',castillo='castle hill',ruinas='ancient ruins columns',perro='dog grass portrait',gato='cat windowsill',
caballos='horses pasture',vacas='cows meadow',aves='flamingos water',insecto='butterfly flower',comida='paella pan',fruta='bowl of fruit still life photo',
herramientas='tools workbench',taller_coche='car repair garage mechanic',fabrica='factory assembly line interior',obra='construction site crane building',estadio='football match stadium',ninos_parque='playground slide park empty',
rotonda='traffic lights intersection cars',cartel='road sign stop')
def get(u):
    for i in range(6):
        time.sleep(2)
        try: return urllib.request.urlopen(urllib.request.Request(u,headers=UA),timeout=25).read()
        except urllib.error.HTTPError as e:
            err=e
            if e.code!=429: raise
            w=e.headers.get('Retry-After','');w=int(w) if w.isdigit() else 15*(i+1);print('espera',w,flush=True);time.sleep(min(w,120))
    raise err
def busca(n):
    p=dict(action='query',format='json',generator='search',gsrnamespace=6,gsrlimit=14,gsrsearch='filetype:bitmap '+Q[n],prop='imageinfo',iiprop='url|extmetadata|size|mime',iiurlwidth=330,iiextmetadatafilter='LicenseShortName|Artist|License')
    for z in range(6):
        j=json.loads(get('https://commons.wikimedia.org/w/api.php?'+urllib.parse.urlencode(p)))
        if 'error' not in j: break
        print(n,j['error']['code'],flush=True);time.sleep(15+10*z)
    else: return n,None
    o=[]
    for g in sorted(j.get('query',{}).get('pages',{}).values(),key=lambda g:g['index']):
        i=g['imageinfo'][0];m=i.get('extmetadata',{});l=m.get('LicenseShortName',{}).get('value','')
        if i['mime']!='image/jpeg' or i['width']<1000 or not .6<i['width']/i['height']<2.1 or not re.match(r'(CC BY|CC0|Public domain|CC-BY)',l) or re.search('NC|ND',l): continue
        o.append(dict(t=g['title'],l=l,a=re.sub('<[^>]+>','',m.get('Artist',{}).get('value','')).strip()[:80],u=i['thumburl'],p=i['descriptionurl']))
    return n,o[:3]
J=D/'cand.json';R=json.loads(J.read_text('utf-8')) if J.exists() else {}
for n in Q:
    if not R.get(n): R[n]=busca(n)[1] or [];J.write_text(json.dumps(R,ensure_ascii=False,indent=1),'utf-8')
print('busquedas',len(R),'vacios',[n for n in R if not R[n]],flush=True)
for n,o in R.items():
    for k,c in enumerate(o):
        f=D/'cand'/f'{n}_{k}.jpg'
        if not f.exists():
            try: f.write_bytes(get(c['u']))
            except Exception as e: print(f.name,e,flush=True)
print('fin',sum(map(len,R.values())))
