# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# Tanda 2: baja a 960 las elegidas y escribe t2_fuentes.txt (autor, licencia y pagina de cada una).
import json,re
from pathlib import Path
s=Path('tanda2_busca.py').read_text('utf-8');exec(s[:s.index('J=D/')].replace('__file__',"'tanda2_busca.py'"))
R=json.loads((D/'cand.json').read_text('utf-8'))
E=dict(flamencos='aves_2',bano_lavabo='bano_2',biblioteca='biblioteca_1',bicicletas='bicicletas_2',caballos_prado='caballos_1',senal_stop='cartel_0',dormitorio='dormitorio_2',bosque_niebla='niebla_bosque_2',calle_nieve='nieve_calle_1',playa_sombrillas='playa_gente_1',puerto_gruas='puerto_carga_1',
avenida_arboles='avenida_1',callejon_piedra='callejon_2',paella='comida_0',estadio_futbol='estadio_1',gato_ventana='gato_0',banco_herramientas='herramientas_0',hospital_habitacion='hospital_1',mariposa_flor='insecto_1',invernadero='invernadero_1',mercado_fruta='mercado_2',moto_calle='moto_0',
parque_infantil='ninos_parque_0',monitor_mesa='oficina_2',obra_gruas='obra_2',panaderia='panaderia_0',perro_negro='perro_1',plaza_fuente='plaza_2',restaurante_alto='restaurante_2',cruce_noche='rotonda_1',cuadro_ruinas='ruinas_0',salon='salon_2',tienda_pequena='tienda_1',tormenta_rayos='tormenta_0',tractor_aereo='tractor_0',avion_pista='aeropuerto_1',costa_farallones='mar_abierto_1')
L=[]
for n,o in E.items():
    b,k=o.rsplit('_',1);c=R[b][int(k)];f=D/f't2_{n}.jpg'
    if not f.exists(): f.write_bytes(get(re.sub(r'/\d+px-','/960px-',c['u'])))
    L.append(f"t2_{n}.jpg: {c['t'][5:]} - autor: {c['a']} - licencia: {c['l']} - {c['p']}")
(D/'t2_fuentes.txt').write_text('Fotos de Wikimedia Commons, reducidas de tamano. Cada una con su autor y su licencia.\n'+'\n'.join(L)+'\n','utf-8');print('listas',len(L))
