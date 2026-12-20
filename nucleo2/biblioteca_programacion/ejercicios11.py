# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 11 programming exercises for the AI's programmer (2026-12-19, user: "dale mas ejercicios a coder"; coder was at
61 of the 68 of level 10). Same format as ejercicios10.py: checked with Node.js, no title of levels 1-10, each with its idea.
  ejercicios11.py   -> salida/ejercicios11.txt (title<TAB>task<TAB>test) and salida/apuntes_ejercicios11.txt"""
import re, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from ejercicios9 import T
O = Path(__file__).resolve().parent / 'salida'
E = []
def ex(title, task, idea, sol, *cases): E.append((title, task, T(*cases), sol, idea))

# --- Bytes y bits ---
ex('Escribir entero en bytes', 'una funcion bytesU32(n) que devuelva los 4 bytes de n (de 0 a 4294967295) en una lista, empezando por el de menos valor',
   'El primer byte es n % 256. Divide n entre 256 hacia abajo y repite 4 veces. Con divisiones no hay problemas de signo.',
   'function bytesU32(n){var r=[];for(var i=0;i<4;i++){r.push(n%256);n=Math.floor(n/256)}return r}',
   ('bytesU32(1)', '[1,0,0,0]'), ('bytesU32(305419896)', '[120,86,52,18]'), ('bytesU32(4294967295)', '[255,255,255,255]'))
ex('Leer entero corto con signo', 'una funcion leerI16(bytes, pos) que lea 2 bytes desde pos, primero el de menos valor, y devuelva un entero con signo (de -32768 a 32767)',
   'El valor sin signo es bytes[pos] + bytes[pos+1] * 256: el primer byte es el que menos vale. Si sale 32768 o mas, resta 65536.',
   'function leerI16(b,p){var n=b[p]+b[p+1]*256;return n>=32768?n-65536:n}',
   ('leerI16([1,0],0)', '1'), ('leerI16([0,255,255],1)', '-1'), ('leerI16([0,128],0)', '-32768'), ('leerI16([255,127],0)', '32767'))
ex('Leer entero en orden de red', 'una funcion leerRed32(bytes, pos) que lea 4 bytes desde pos, primero el de mas valor, y devuelva un entero sin signo',
   'Empieza con n = 0 y por cada byte haz n = n * 256 + byte. Al multiplicar en vez de usar << no sale negativo.',
   'function leerRed32(b,p){var n=0;for(var i=0;i<4;i++)n=n*256+b[p+i];return n}',
   ('leerRed32([0,0,0,1],0)', '1'), ('leerRed32([9,255,255,255,255],1)', '4294967295'), ('leerRed32([18,52,86,120],0)', '305419896'))
ex('Invertir bits de un byte', 'una funcion invertirBits(b) que devuelva el byte con sus 8 bits en orden contrario',
   'Repite 8 veces: r = r * 2 + (b % 2) y b = Math.floor(b / 2). Siempre 8 vueltas, aunque b llegue a 0 antes.',
   'function invertirBits(b){var r=0;for(var i=0;i<8;i++){r=r*2+b%2;b=Math.floor(b/2)}return r}',
   ('invertirBits(1)', '128'), ('invertirBits(6)', '96'), ('invertirBits(255)', '255'), ('invertirBits(0)', '0'))
ex('Campo de bits', 'una funcion campo(n, desde, cuantos) que devuelva el valor de los cuantos bits de n que empiezan en el bit desde (el bit 0 es el de menos valor)',
   'Quita los bits de abajo dividiendo entre 2 elevado a desde, y quedate con el resto de dividir entre 2 elevado a cuantos.',
   'function campo(n,d,c){return Math.floor(n/Math.pow(2,d))%Math.pow(2,c)}',
   ('campo(0xABCD,4,8)', '188'), ('campo(5,0,1)', '1'), ('campo(5,1,1)', '0'), ('campo(4294967295,28,4)', '15'))
ex('Bit de paridad', 'una funcion paridad(bytes) que devuelva 1 si el total de bits a uno de la lista es impar y 0 si es par',
   'Junta todos los bytes con ^ en una variable. Despues cuenta los bits a uno del resultado y devuelve ese numero % 2.',
   'function paridad(l){var x=0,c=0;l.forEach(function(b){x=x^b});while(x>0){c+=x&1;x=x>>1}return c%2}',
   ('paridad([1])', '1'), ('paridad([3,1])', '1'), ('paridad([255,0])', '0'), ('paridad([])', '0'))
ex('Girar bits', 'una funcion girarBits(n, k) que gire un entero de 32 bits sin signo k lugares a la izquierda (k de 0 a 31): lo que sale por arriba entra por abajo',
   'Une con | la parte que sube (n << k) y la que da la vuelta (n >>> (32 - k)). Si k es 0 devuelve n. Acaba con >>> 0 con todo entre parentesis para que no salga negativo.',
   'function girarBits(n,k){if(k===0)return n;return ((n<<k)|(n>>>(32-k)))>>>0}',
   ('girarBits(1,4)', '16'), ('girarBits(2147483648,1)', '1'), ('girarBits(4026531840,4)', '15'), ('girarBits(4294967295,0)', '4294967295'))
ex('Primer bloque libre', 'una funcion primerLibre(mapa) que reciba una lista de bytes donde cada bit a 1 es un bloque ocupado (el bloque 0 es el bit de menos valor del primer byte) y devuelva el numero del primer bloque libre o -1',
   'Para cada byte i y cada bit j de 0 a 7 mira (mapa[i] >> j) & 1. El primero que valga 0 es el bloque i * 8 + j.',
   'function primerLibre(m){for(var i=0;i<m.length;i++)for(var j=0;j<8;j++)if(((m[i]>>j)&1)===0)return i*8+j;return -1}',
   ('primerLibre([255,7])', '11'), ('primerLibre([0])', '0'), ('primerLibre([255])', '-1'), ('primerLibre([253])', '1'))
ex('Empaquetar bits', 'una funcion empaquetar(bits) que reciba un texto de ceros y unos y devuelva una lista de bytes, cada 8 bits un byte con el primero como el de mas valor; si faltan bits al final, se rellena con ceros',
   'Anade ceros al texto hasta que su largo sea multiplo de 8. Corta de 8 en 8 y convierte cada trozo con parseInt(trozo, 2).',
   'function empaquetar(t){while(t.length%8!==0)t+="0";var r=[];for(var i=0;i<t.length;i+=8)r.push(parseInt(t.slice(i,i+8),2));return r}',
   ('empaquetar("0000000111111111")', '[1,255]'), ('empaquetar("101")', '[160]'), ('empaquetar("")', '[]'))

# --- Red ---
ex('Suma de control de Internet', 'una funcion sumaInternet(palabras) que sume una lista de enteros de 16 bits; mientras la suma pase de 65535, vuelve a sumar lo que sobra por arriba; devuelve 65535 menos el resultado',
   'Suma todo. Mientras s > 65535 haz s = (s % 65536) + Math.floor(s / 65536). Al final devuelve 65535 - s.',
   'function sumaInternet(l){var s=0;l.forEach(function(x){s+=x});while(s>65535)s=s%65536+Math.floor(s/65536);return 65535-s}',
   ('sumaInternet([1,2])', '65532'), ('sumaInternet([65535,1])', '65534'), ('sumaInternet([])', '65535'))
ex('Direccion de tarjeta', 'una funcion textoMac(bytes) que devuelva los 6 bytes en hexadecimal con mayusculas, dos cifras cada uno y separados por dos puntos',
   'Pasa cada byte con toString(16).toUpperCase(), pon un "0" delante si tiene una sola cifra y une con ":".',
   'function textoMac(b){return b.map(function(x){var h=x.toString(16).toUpperCase();return h.length<2?"0"+h:h}).join(":")}',
   ('textoMac([0,26,255,1,16,171])', '"00:1A:FF:01:10:AB"'))
ex('Leer cabeceras', 'una funcion cabeceras(texto) que reciba lineas "Nombre: valor" separadas por \\r\\n y devuelva un objeto con los nombres en minusculas y los valores sin espacios a los lados; se para en la primera linea vacia',
   'Parte por "\\r\\n". En cada linea busca los primeros dos puntos con indexOf, porque el valor puede llevar mas. Corta el bucle en la linea vacia.',
   'function cabeceras(t){var r={},l=t.split("\\r\\n");for(var i=0;i<l.length;i++){if(l[i]==="")break;var p=l[i].indexOf(":");r[l[i].slice(0,p).toLowerCase()]=l[i].slice(p+1).trim()}return r}',
   ('cabeceras("Host: a.es:80\\r\\nContent-Length: 12\\r\\n\\r\\nx: y")', '{"host":"a.es:80","content-length":"12"}'), ('cabeceras("")', '{}'))
ex('Nombre de dominio a bytes', 'una funcion nombreDns(nombre) que por cada parte entre puntos ponga su largo y despues los codigos de sus letras, y acabe con un 0',
   'Parte por "."; por cada parte anade parte.length y luego charCodeAt de cada letra a una unica lista. Al final anade 0.',
   'function nombreDns(n){var r=[];n.split(".").forEach(function(p){r.push(p.length);for(var i=0;i<p.length;i++)r.push(p.charCodeAt(i))});r.push(0);return r}',
   ('nombreDns("ab.es")', '[2,97,98,2,101,115,0]'), ('nombreDns("a")', '[1,97,0]'))
ex('Unir paquetes', 'una funcion unirPaquetes(paquetes) que reciba una lista de [posicion, texto] desordenada y quiza con repetidos iguales, y devuelva el texto seguido desde la posicion 0, parando en el primer hueco',
   'Ordena una copia por posicion. Guarda el texto unido: si el paquete empieza justo en su largo, lo pegas; si empieza antes es repetido y lo saltas; si empieza despues hay hueco y paras.',
   'function unirPaquetes(l){var r="",o=l.slice().sort(function(a,b){return a[0]-b[0]});for(var i=0;i<o.length;i++){if(o[i][0]>r.length)break;if(o[i][0]===r.length)r+=o[i][1]}return r}',
   ('unirPaquetes([[3,"def"],[0,"abc"],[3,"def"]])', '"abcdef"'), ('unirPaquetes([[0,"ab"],[5,"z"]])', '"ab"'), ('unirPaquetes([[1,"b"]])', '""'))
ex('Esperas de reintento', 'una funcion esperas(intentos, base, tope) que devuelva la lista de esperas: la primera es base y cada una dobla la anterior, sin pasar nunca de tope',
   'Guarda la espera actual. En cada vuelta anade Math.min(actual, tope) y despues dobla actual.',
   'function esperas(n,b,t){var r=[];for(var i=0;i<n;i++){r.push(Math.min(b,t));b=b*2}return r}',
   ('esperas(5,100,1000)', '[100,200,400,800,1000]'), ('esperas(0,1,1)', '[]'))

# --- Archivos y compresion ---
ex('Cadena de bloques', 'una funcion cadena(tabla, inicio) que siga los bloques de un archivo: tabla[b] es el bloque siguiente a b, o -1 si es el ultimo; devuelve la lista de bloques, o null si la cadena da vueltas',
   'Empieza en inicio y sigue hasta -1 guardando cada bloque. Si un bloque ya esta en la lista, hay vuelta: devuelve null.',
   'function cadena(t,b){var r=[];while(b!==-1){if(r.indexOf(b)>=0)return null;r.push(b);b=t[b]}return r}',
   ('cadena([2,-1,3,1],0)', '[0,2,3,1]'), ('cadena([1,0],0)', 'null'), ('cadena([-1],0)', '[0]'))
ex('Extension de archivo', 'una funcion extension(ruta) que devuelva la extension en minusculas sin el punto, o "" si no tiene; un nombre que solo tiene el punto al principio, como ".config", no tiene extension',
   'Quedate con lo que hay tras la ultima "/". Busca el ultimo punto con lastIndexOf: si es -1 o 0 no hay extension.',
   'function extension(r){var n=r.slice(r.lastIndexOf("/")+1),p=n.lastIndexOf(".");return p<=0?"":n.slice(p+1).toLowerCase()}',
   ('extension("a/b/Foto.JPG")', '"jpg"'), ('extension("a.b/nota")', '""'), ('extension(".config")', '""'), ('extension("x.tar.gz")', '"gz"'))
ex('Archivos iguales', 'una funcion archivosIguales(archivos) que reciba un objeto nombre a contenido y devuelva los grupos de nombres con el mismo contenido, solo los de dos o mas, en orden de aparicion',
   'Recorre Object.keys y agrupa los nombres en otro objeto cuya clave es "c" + contenido, guardando el orden de las claves. Luego filtra los grupos con 2 o mas.',
   'function archivosIguales(a){var g={},o=[];Object.keys(a).forEach(function(n){var k="c"+a[n];if(!g[k]){g[k]=[];o.push(g[k])}g[k].push(n)});return o.filter(function(x){return x.length>1})}',
   ('archivosIguales({a:"1",b:"2",c:"1",d:"3",e:"2"})', '[["a","c"],["b","e"]]'), ('archivosIguales({a:"1"})', '[]'))
ex('Descomprimir con copias', 'una funcion descomprimirCopias(piezas) que reciba una lista donde cada pieza es un texto o un par [atras, largo], que copia largo letras empezando atras posiciones antes del final, y devuelva el texto',
   'Para el par copia letra a letra: r += r[r.length - atras]. Asi funciona aunque largo sea mayor que atras, porque lo recien copiado ya se puede leer.',
   'function descomprimirCopias(l){var r="";l.forEach(function(p){if(typeof p==="string")r+=p;else for(var i=0;i<p[1];i++)r+=r[r.length-p[0]]});return r}',
   ('descomprimirCopias(["abc",[3,3],"x"])', '"abcabcx"'), ('descomprimirCopias(["a",[1,4]])', '"aaaaa"'), ('descomprimirCopias([])', '""'))
ex('Codificar por diccionario', 'una funcion lzw(texto) que comprima texto en minusculas: el diccionario empieza con a=0 hasta z=25 y los trozos nuevos reciben 26, 27...; devuelve la lista de codigos',
   'Guarda el trozo actual w. Con cada letra c: si w+c esta en el diccionario, w = w+c; si no, emite el codigo de w, anade w+c con el numero siguiente y w = c. Al final emite w si no esta vacio.',
   'function lzw(t){var d={},n=26,r=[],w="";for(var i=0;i<26;i++)d[String.fromCharCode(97+i)]=i;for(i=0;i<t.length;i++){var c=t[i];if(d[w+c]!==undefined)w+=c;else{r.push(d[w]);d[w+c]=n++;w=c}}if(w!=="")r.push(d[w]);return r}',
   ('lzw("ababab")', '[0,1,26,26]'), ('lzw("aaaa")', '[0,26,0]'), ('lzw("")', '[]'))
ex('Mover al frente', 'una funcion moverAlFrente(texto, alfabeto) que por cada letra de la posicion que ocupa en la lista del alfabeto y despues ponga esa letra la primera de la lista; devuelve las posiciones',
   'Pasa el alfabeto a lista con split(""). Por cada letra: indexOf, guarda el indice, sacala con splice y ponla delante con unshift.',
   'function moverAlFrente(t,a){var l=a.split("");return t.split("").map(function(c){var i=l.indexOf(c);l.splice(i,1);l.unshift(c);return i})}',
   ('moverAlFrente("bbac","abc")', '[1,0,1,2]'), ('moverAlFrente("","abc")', '[]'))
ex('Transformar por giros', 'una funcion giros(texto) que haga la lista de todos los giros de texto (empezando en cada letra), los ordene alfabeticamente y devuelva la ultima letra de cada uno, juntas',
   'El giro i es texto.slice(i) + texto.slice(0, i). Usa sort() y despues une la ultima letra de cada giro.',
   'function giros(t){var l=[];for(var i=0;i<t.length;i++)l.push(t.slice(i)+t.slice(0,i));return l.sort().map(function(g){return g[g.length-1]}).join("")}',
   ('giros("banana$")', '"annb$aa"'), ('giros("abc")', '"cab"'))

# --- Memoria y procesos ---
ex('Reservar mejor hueco', 'una funcion mejorHueco(huecos, tamano) que reciba una lista de [inicio, largo] y devuelva el inicio del hueco mas pequeno donde cabe tamano (el primero si empatan), o -1',
   'Recorre los huecos guardando el mejor. Un hueco vale si su largo es >= tamano, y es mejor si su largo es menor que el del guardado.',
   'function mejorHueco(h,t){var m=null;h.forEach(function(x){if(x[1]>=t&&(m===null||x[1]<m[1]))m=x});return m===null?-1:m[0]}',
   ('mejorHueco([[0,50],[100,20],[200,30]],15)', '100'), ('mejorHueco([[0,5]],6)', '-1'), ('mejorHueco([[8,9],[30,9]],9)', '8'))
ex('Traducir direccion', 'una funcion traducir(tabla, direccion) con paginas de 4096 bytes: tabla[pagina] da el marco, y la direccion real es marco * 4096 mas el desplazamiento; devuelve -1 si la pagina no esta en el objeto',
   'La pagina es Math.floor(direccion / 4096) y el desplazamiento direccion % 4096. Compara con undefined, porque el marco 0 es valido.',
   'function traducir(t,d){var m=t[Math.floor(d/4096)];return m===undefined?-1:m*4096+d%4096}',
   ('traducir({0:5,1:0},10)', '20490'), ('traducir({0:5,1:0},4100)', '4'), ('traducir({0:5},8192)', '-1'))
ex('Alinear direccion', 'una funcion alinear(direccion, a) que devuelva el primer multiplo de a que sea igual o mayor que direccion',
   'Divide, redondea hacia arriba y multiplica: Math.ceil(direccion / a) * a.',
   'function alinear(d,a){return Math.ceil(d/a)*a}',
   ('alinear(4097,4096)', '8192'), ('alinear(4096,4096)', '4096'), ('alinear(0,16)', '0'), ('alinear(5,8)', '8'))
ex('Unir regiones de memoria', 'una funcion unirRegiones(regiones) que reciba una lista de [inicio, largo] sin solapes y devuelva otra ordenada donde las que se tocan (una acaba justo donde empieza la siguiente) son una sola con los largos sumados',
   'Copia y ordena por inicio. Si ultima[0] + ultima[1] === inicio de la siguiente, suma su largo al de la ultima: se SUMA, no se coge el mayor. Si no, anade una region nueva.',
   'function unirRegiones(l){var r=[];l.map(function(x){return x.slice()}).sort(function(a,b){return a[0]-b[0]}).forEach(function(x){var u=r[r.length-1];if(u&&u[0]+u[1]===x[0])u[1]+=x[1];else r.push(x)});return r}',
   ('unirRegiones([[10,5],[0,10],[20,1]])', '[[0,15],[20,1]]'), ('unirRegiones([[4,2],[2,2],[0,2]])', '[[0,6]]'), ('unirRegiones([])', '[]'))
ex('Trabajo mas corto primero', 'una funcion esperaTotal(duraciones) que haga los trabajos del mas corto al mas largo y devuelva la suma de lo que espera cada uno antes de empezar',
   'Ordena una copia de menor a mayor. Lleva el tiempo pasado: cada trabajo espera ese tiempo, y luego le sumas su duracion.',
   'function esperaTotal(l){var t=0,s=0;l.slice().sort(function(a,b){return a-b}).forEach(function(d){s+=t;t+=d});return s}',
   ('esperaTotal([6,8,7,3])', '28'), ('esperaTotal([5])', '0'), ('esperaTotal([10,2])', '2'))
ex('Estado seguro', 'una funcion esSeguro(libres, tiene, necesita) que diga si todos los procesos pueden acabar: el proceso i acaba si necesita[i] <= libres, y entonces devuelve lo que tiene[i]',
   'Repite: busca un proceso sin acabar que quepa en libres, marcalo y suma lo que tenia. Si una pasada entera no encuentra ninguno, para. Es seguro si acabaron todos.',
   'function esSeguro(l,t,n){var h=t.map(function(){return false}),c=true;while(c){c=false;for(var i=0;i<t.length;i++)if(!h[i]&&n[i]<=l){h[i]=true;l+=t[i];c=true}}return h.every(function(x){return x})}',
   ('esSeguro(3,[1,4,5],[3,4,8])', 'true'), ('esSeguro(1,[1,4],[2,3])', 'false'), ('esSeguro(0,[],[])', 'true'))
ex('Recorrido del disco', 'una funcion recorridoDisco(posicion, pedidos) que atienda primero los pedidos iguales o mayores que posicion de menor a mayor, y despues los menores de mayor a menor; devuelve el orden',
   'Separa con filter en dos listas, ordena la primera hacia arriba y la segunda hacia abajo, y juntalas con concat.',
   'function recorridoDisco(p,l){var a=l.filter(function(x){return x>=p}).sort(function(x,y){return x-y}),b=l.filter(function(x){return x<p}).sort(function(x,y){return y-x});return a.concat(b)}',
   ('recorridoDisco(50,[10,95,60,40])', '[60,95,40,10]'), ('recorridoDisco(5,[5,100,20])', '[5,20,100]'))

# --- Textos y ordenes ---
ex('Partir orden con comillas', 'una funcion partirOrden(linea) que separe una orden por espacios, pero lo que va entre comillas dobles es un solo trozo, sin las comillas; varios espacios cuentan como uno',
   'Recorre letra a letra con una marca dentro/fuera de comillas. La comilla cambia la marca. Un espacio fuera de comillas cierra el trozo si hay algo empezado.',
   'function partirOrden(l){var r=[],a="",q=false,e=false;for(var i=0;i<l.length;i++){var c=l[i];if(c===\'"\'){q=!q;e=true}else if(c===" "&&!q){if(e)r.push(a);a="";e=false}else{a+=c;e=true}}if(e)r.push(a);return r}',
   ("partirOrden('copiar \"mis fotos\"  destino')", '["copiar","mis fotos","destino"]'), ('partirOrden("")', '[]'), ("partirOrden('a \"\"')", '["a",""]'))
ex('Leer opciones', 'una funcion opciones(trozos) que reciba una lista de textos: "--clave=valor" guarda el valor, "--clave" guarda true y lo demas va a la lista resto; devuelve {opciones, resto}',
   'Mira si empieza por "--". Quita esos dos signos y busca "=": con el, parte en clave y valor; sin el, guarda true.',
   'function opciones(l){var o={},r=[];l.forEach(function(t){if(t.slice(0,2)!=="--"){r.push(t);return}var s=t.slice(2),p=s.indexOf("=");if(p<0)o[s]=true;else o[s.slice(0,p)]=s.slice(p+1)});return {opciones:o,resto:r}}',
   ('opciones(["--color=rojo","a.txt","--ver"])', '{"opciones":{"color":"rojo","ver":true},"resto":["a.txt"]}'), ('opciones([])', '{"opciones":{},"resto":[]}'))
ex('Autocompletar', 'una funcion completar(palabras, inicio) que devuelva el trozo mas largo con el que empiezan todas las palabras que empiezan por inicio, o inicio si no hay ninguna',
   'Filtra las que empiezan por inicio. Toma la primera como respuesta y ve quitandole la ultima letra mientras alguna de las otras no empiece por ella.',
   'function completar(l,s){var f=l.filter(function(p){return p.indexOf(s)===0});if(f.length===0)return s;var r=f[0];f.forEach(function(p){while(p.indexOf(r)!==0)r=r.slice(0,-1)});return r}',
   ('completar(["servicio","servir","sol"],"se")', '"servi"'), ('completar(["a"],"x")', '"x"'), ('completar(["disco"],"d")', '"disco"'))
ex('Tabla de prefijos', 'una funcion tablaPrefijos(p) que devuelva para cada posicion i el largo del mayor trozo inicial de p, mas corto que el trozo 0..i, que es tambien final de ese trozo',
   'Lleva k, el largo que coincide. Para i desde 1: mientras k > 0 y p[i] !== p[k], k = r[k-1]; si p[i] === p[k], k++; guarda k. La posicion 0 vale 0.',
   'function tablaPrefijos(p){if(p==="")return [];var r=[0],k=0;for(var i=1;i<p.length;i++){while(k>0&&p[i]!==p[k])k=r[k-1];if(p[i]===p[k])k++;r.push(k)}return r}',
   ('tablaPrefijos("ababaca")', '[0,0,1,2,3,0,1]'), ('tablaPrefijos("aaa")', '[0,1,2]'), ('tablaPrefijos("")', '[]'))
ex('Giro menor de un texto', 'una funcion giroMenor(t) que devuelva, de todos los giros del texto (pasar letras del principio al final), el primero alfabeticamente',
   'Guarda el mejor giro empezando por el propio texto. Prueba cada i con t.slice(i) + t.slice(0, i) y cambialo si es menor con <.',
   'function giroMenor(t){var m=t;for(var i=1;i<t.length;i++){var g=t.slice(i)+t.slice(0,i);if(g<m)m=g}return m}',
   ('giroMenor("cab")', '"abc"'), ('giroMenor("baab")', '"aabb"'), ('giroMenor("")', '""'))
ex('Sufijos ordenados', 'una funcion sufijos(t) que devuelva las posiciones donde empieza cada final del texto, ordenadas segun el orden alfabetico de esos finales',
   'Haz la lista 0, 1, 2... y ordenala con una comparacion que mire t.slice(a) y t.slice(b): -1 si el primero es menor, 1 si no.',
   'function sufijos(t){var l=[];for(var i=0;i<t.length;i++)l.push(i);return l.sort(function(a,b){return t.slice(a)<t.slice(b)?-1:1})}',
   ('sufijos("banana")', '[5,3,1,0,4,2]'), ('sufijos("")', '[]'))
ex('Numero con coma', 'una funcion numeroConComa(n, decimales) que escriba un numero con coma decimal y punto cada tres cifras enteras, por ejemplo 1234.5 con 2 decimales es "1.234,50"',
   'Usa toFixed sobre el valor absoluto y parte por ".". En la parte entera mete un punto cada 3 cifras desde el final. Anade "," y los decimales si hay, y el signo delante.',
   'function numeroConComa(n,d){var p=Math.abs(n).toFixed(d).split("."),e=p[0],r="";while(e.length>3){r="."+e.slice(-3)+r;e=e.slice(0,-3)}return (n<0?"-":"")+e+r+(p[1]?","+p[1]:"")}',
   ('numeroConComa(1234.5,2)', '"1.234,50"'), ('numeroConComa(-1000000,0)', '"-1.000.000"'), ('numeroConComa(12,1)', '"12,0"'))

# --- Interpretes y algebra ---
ex('Negaciones seguidas', 'una funcion negar(texto, valores) que reciba algo como "no no a" (cero o mas "no" y al final un nombre) y devuelva el valor del nombre cambiado una vez por cada "no"',
   'Parte por un espacio: split(" "). El ultimo trozo es el nombre y todos los anteriores son "no", asi que hay trozos.length - 1 cambios. No partas por " no ", porque el primero no tiene espacio delante.',
   'function negar(t,v){var w=t.split(" "),r=v[w[w.length-1]];for(var i=0;i<w.length-1;i++)r=!r;return r}',
   ('negar("a",{a:true})', 'true'), ('negar("no a",{a:true})', 'false'), ('negar("no no a",{a:true})', 'true'), ('negar("no no no b",{b:false})', 'true'))
ex('Infija a polaca', 'una funcion aPolaca(piezas) que pase una lista de piezas con numeros, + - * / y parentesis a notacion polaca inversa (lista), con * y / antes que + y -',
   'Usa una pila de operadores. Los numeros van a la salida. Antes de apilar un operador saca los de igual o mayor prioridad. "(" se apila y ")" saca hasta encontrar "(". Al final saca todo.',
   'function aPolaca(l){var r=[],p=[],o={"+":1,"-":1,"*":2,"/":2};l.forEach(function(x){if(x==="(")p.push(x);else if(x===")"){while(p[p.length-1]!=="(")r.push(p.pop());p.pop()}else if(o[x]){while(p.length&&o[p[p.length-1]]>=o[x])r.push(p.pop());p.push(x)}else r.push(x)});while(p.length)r.push(p.pop());return r}',
   ('aPolaca(["1","+","2","*","3"])', '["1","2","3","*","+"]'), ('aPolaca(["(","1","+","2",")","*","3"])', '["1","2","+","3","*"]'), ('aPolaca(["8","-","3","-","2"])', '["8","3","-","2","-"]'))
ex('Interprete con lineas numeradas', 'una funcion ejecutarLineas(programa) que reciba lineas como ["PON","x",3], ["SUMA","x",-1], ["ESCRIBE","x"] y ["SALTA","x",n] (va a la linea n, desde 0, si x no es 0) y devuelva la lista de lo escrito',
   'Lleva un indice de linea y un objeto de variables. Cada orden hace lo suyo y el indice sube uno, salvo si SALTA cumple: entonces el indice pasa a ser n.',
   'function ejecutarLineas(p){var v={},r=[],i=0;while(i<p.length){var o=p[i];i++;if(o[0]==="PON")v[o[1]]=o[2];else if(o[0]==="SUMA")v[o[1]]+=o[2];else if(o[0]==="ESCRIBE")r.push(v[o[1]]);else if(v[o[1]]!==0)i=o[2]}return r}',
   ('ejecutarLineas([["PON","x",3],["ESCRIBE","x"],["SUMA","x",-1],["SALTA","x",1]])', '[3,2,1]'), ('ejecutarLineas([])', '[]'))
ex('Derivar polinomio', 'una funcion derivar(c) que reciba los coeficientes de un polinomio (la posicion i es el de x elevado a i) y devuelva los de su derivada; la de una constante es [0]',
   'El coeficiente i pasa a la posicion i-1 multiplicado por i. Si queda vacia, devuelve [0].',
   'function derivar(c){var r=[];for(var i=1;i<c.length;i++)r.push(c[i]*i);return r.length?r:[0]}',
   ('derivar([5,3,2])', '[3,4]'), ('derivar([7])', '[0]'), ('derivar([0,0,0,1])', '[0,0,3]'))
ex('Valor de un polinomio', 'una funcion valorPolinomio(c, x) que calcule el polinomio con coeficientes c (la posicion i es el de x elevado a i) sin usar potencias',
   'Empieza por el ultimo coeficiente y ve hacia atras: r = r * x + c[i].',
   'function valorPolinomio(c,x){var r=0;for(var i=c.length-1;i>=0;i--)r=r*x+c[i];return r}',
   ('valorPolinomio([1,2,3],2)', '17'), ('valorPolinomio([],5)', '0'), ('valorPolinomio([4,0,-1],3)', '-5'))
ex('Tabla de verdad', 'una funcion casosVerdad(n) que devuelva todas las listas de n valores 0 y 1, en orden como numeros binarios de menor a mayor',
   'Hay 2 elevado a n casos. Para cada i, el valor de la posicion j es el bit n-1-j de i.',
   'function casosVerdad(n){var r=[];for(var i=0;i<Math.pow(2,n);i++){var f=[];for(var j=n-1;j>=0;j--)f.push((i>>j)&1);r.push(f)}return r}',
   ('casosVerdad(2)', '[[0,0],[0,1],[1,0],[1,1]]'), ('casosVerdad(1)', '[[0],[1]]'), ('casosVerdad(0)', '[[]]'))
ex('Automata que acepta', 'una funcion acepta(reglas, inicial, finales, texto) donde reglas[estado][letra] da el estado siguiente; devuelve true si tras leer todo el texto el estado esta en finales, y false si falta una regla',
   'Empieza en inicial. Por cada letra mira (reglas[estado] || {})[letra]; si no existe, devuelve false. Al acabar mira si finales contiene el estado.',
   'function acepta(g,e,f,t){for(var i=0;i<t.length;i++){e=(g[e]||{})[t[i]];if(e===undefined)return false}return f.indexOf(e)>=0}',
   ('acepta({p:{a:"q"},q:{a:"p"}},"p",["p"],"aa")', 'true'), ('acepta({p:{a:"q"},q:{a:"p"}},"p",["p"],"a")', 'false'), ('acepta({p:{a:"p"}},"p",["p"],"ab")', 'false'))

# --- Grafos y arboles ---
ex('Distancias con pesos negativos', 'una funcion distancias(n, aristas, origen) con aristas [de, a, peso] de un solo sentido y nodos de 0 a n-1; devuelve la lista de distancias minimas, null en los que no se alcanzan (no hay ciclos negativos)',
   'Empieza con todo null menos origen a 0. Repite n-1 veces: por cada arista cuyo inicio tenga distancia, mejora el final si de + peso es menor o si el final es null.',
   'function distancias(n,l,o){var d=[];for(var i=0;i<n;i++)d.push(null);d[o]=0;for(i=1;i<n;i++)l.forEach(function(a){if(d[a[0]]!==null){var s=d[a[0]]+a[2];if(d[a[1]]===null||s<d[a[1]])d[a[1]]=s}});return d}',
   ('distancias(4,[[0,1,4],[0,2,5],[2,1,-3]],0)', '[0,2,5,null]'), ('distancias(1,[],0)', '[0]'))
ex('Puentes de una red', 'una funcion puentes(n, cables) que reciba cables [a, b] de doble sentido entre nodos de 0 a n-1 y devuelva los cables que, al quitarlos, aumentan el numero de grupos conectados',
   'Haz una funcion que cuente los grupos sin el cable k. Comparala con el numero de grupos con todos: si al quitar k salen mas, ese cable es un puente.',
   'function puentes(n,l){function g(k){var v=[],c=0;function f(x){v[x]=true;l.forEach(function(a,i){if(i===k)return;if(a[0]===x&&!v[a[1]])f(a[1]);if(a[1]===x&&!v[a[0]])f(a[0])})}for(var i=0;i<n;i++)if(!v[i]){c++;f(i)}return c}var t=g(-1);return l.filter(function(a,i){return g(i)>t})}',
   ('puentes(4,[[0,1],[1,2],[2,0],[2,3]])', '[[2,3]]'), ('puentes(2,[[0,1]])', '[[0,1]]'), ('puentes(3,[[0,1],[1,2],[2,0]])', '[]'))
ex('Dibujo de un trazo', 'una funcion unTrazo(lineas) que diga si un dibujo conectado, dado como lista de lineas [a, b], se puede hacer sin levantar el lapiz ni repetir linea',
   'Cuenta cuantas lineas llegan a cada punto. Se puede si los puntos con numero impar son 0 o 2.',
   'function unTrazo(l){var g={};l.forEach(function(a){g[a[0]]=(g[a[0]]||0)+1;g[a[1]]=(g[a[1]]||0)+1});var i=Object.keys(g).filter(function(k){return g[k]%2===1}).length;return i===0||i===2}',
   ('unTrazo([["a","b"],["b","c"],["c","a"]])', 'true'), ('unTrazo([["a","b"],["b","c"]])', 'true'), ('unTrazo([["x","a"],["x","b"],["x","c"]])', 'false'))
ex('Antepasado comun', 'una funcion antepasadoComun(padres, a, b) que reciba un objeto hijo a padre (el de arriba no aparece) y devuelva el antepasado comun mas cercano; cada uno cuenta como antepasado de si mismo',
   'Sube desde a guardando todos los que pasas, incluido a. Despues sube desde b y devuelve el primero que este guardado.',
   'function antepasadoComun(p,a,b){var v=[];while(a!==undefined){v.push(a);a=p[a]}while(b!==undefined){if(v.indexOf(b)>=0)return b;b=p[b]}return null}',
   ('antepasadoComun({b:"a",c:"a",d:"b",e:"b"},"d","e")', '"b"'), ('antepasadoComun({b:"a",c:"a",d:"b"},"d","c")', '"a"'), ('antepasadoComun({b:"a",d:"b"},"d","b")', '"b"'))
ex('Colorear mapa', 'una funcion colorear(vecinos) que reciba una lista donde vecinos[i] son los paises que tocan al i, y de a cada pais, por orden, el menor color (desde 0) que no tenga ya un vecino',
   'Recorre los paises. Junta los colores ya puestos de sus vecinos y prueba c = 0, 1, 2... hasta uno que no este.',
   'function colorear(v){var r=[];v.forEach(function(l){var u=l.map(function(x){return r[x]}),c=0;while(u.indexOf(c)>=0)c++;r.push(c)});return r}',
   ('colorear([[1,2],[0,2],[0,1]])', '[0,1,2]'), ('colorear([[1],[0,2],[1]])', '[0,1,0]'), ('colorear([[],[]])', '[0,0]'))

# --- Programacion dinamica ---
ex('Cortar la barra', 'una funcion mejorCorte(precios, n) donde precios[i] es lo que vale un trozo de largo i+1; devuelve lo maximo que se gana cortando una barra de largo n',
   'Guarda el mejor precio m[L] para cada largo L desde 0. Para L prueba todos los primeros trozos k: precios[k-1] + m[L-k], y quedate con el mayor.',
   'function mejorCorte(p,n){var m=[0];for(var l=1;l<=n;l++){m[l]=0;for(var k=1;k<=l&&k<=p.length;k++)m[l]=Math.max(m[l],p[k-1]+m[l-k])}return m[n]}',
   ('mejorCorte([1,5,8,9],4)', '10'), ('mejorCorte([3],5)', '15'), ('mejorCorte([1,5],0)', '0'))
ex('Subsecuencia capicua', 'una funcion largoCapicua(t) que devuelva el largo de la mayor subsecuencia (quitando letras sin cambiar el orden) que se lee igual al reves',
   'Funcion f(i, j): si i > j es 0; si i === j es 1; si t[i] === t[j] es 2 + f(i+1, j-1); si no, el mayor de f(i+1, j) y f(i, j-1). Guarda los resultados en un objeto.',
   'function largoCapicua(t){var m={};function f(i,j){if(i>j)return 0;if(i===j)return 1;var k=i+","+j;if(m[k]===undefined)m[k]=t[i]===t[j]?2+f(i+1,j-1):Math.max(f(i+1,j),f(i,j-1));return m[k]}return f(0,t.length-1)}',
   ('largoCapicua("bbbab")', '4'), ('largoCapicua("abc")', '1'), ('largoCapicua("")', '0'), ('largoCapicua("abca")', '3'))
ex('Trabajos con ganancia', 'una funcion mejorGanancia(trabajos) que reciba una lista de [inicio, fin, ganancia] y devuelva lo maximo que se gana sin hacer dos a la vez (uno puede empezar cuando acaba otro)',
   'Ordena por fin. Para cada trabajo calcula lo mejor que acaba en el: su ganancia mas el mayor de los anteriores cuyo fin <= su inicio. La respuesta es el mayor de todos.',
   'function mejorGanancia(l){var o=l.slice().sort(function(a,b){return a[1]-b[1]}),g=[],m=0;o.forEach(function(t,i){var b=0;for(var j=0;j<i;j++)if(o[j][1]<=t[0])b=Math.max(b,g[j]);g.push(b+t[2]);m=Math.max(m,g[i])});return m}',
   ('mejorGanancia([[1,3,50],[2,5,20],[3,6,40]])', '90'), ('mejorGanancia([[1,10,100],[1,3,30],[4,6,30]])', '100'), ('mejorGanancia([])', '0'))
ex('Coger de los extremos', 'una funcion ventaja(l) para un juego donde dos jugadores cogen por turnos un numero de un extremo de la lista, jugando los dos lo mejor posible; devuelve los puntos del primero menos los del segundo',
   'Funcion f(i, j) = ventaja del que mueve: el mayor de l[i] - f(i+1, j) y l[j] - f(i, j-1), porque despues mueve el otro. Si i > j es 0.',
   'function ventaja(l){function f(i,j){return i>j?0:Math.max(l[i]-f(i+1,j),l[j]-f(i,j-1))}return f(0,l.length-1)}',
   ('ventaja([1,5,2])', '-2'), ('ventaja([7])', '7'), ('ventaja([3,9,1,2])', '7'))
ex('Huevos y pisos', 'una funcion lanzamientos(huevos, pisos) que diga el menor numero de lanzamientos que asegura encontrar desde que piso se rompe un huevo',
   'Con t lanzamientos y h huevos se cubren c[h] pisos. En cada lanzamiento nuevo, de mas a menos huevos: c[h] = c[h] + c[h-1] + 1. Cuenta hasta que c[huevos] >= pisos.',
   'function lanzamientos(h,p){var c=[],t=0;for(var i=0;i<=h;i++)c.push(0);while(c[h]<p){t++;for(i=h;i>0;i--)c[i]=c[i]+c[i-1]+1}return t}',
   ('lanzamientos(1,5)', '5'), ('lanzamientos(2,10)', '4'), ('lanzamientos(2,100)', '14'), ('lanzamientos(3,0)', '0'))

# --- Graficos y ventanas ---
ex('Girar un punto', 'una funcion girarPunto(x, y, veces) que gire el punto 90 grados alrededor del origen tantas veces, donde cada giro lleva (x, y) a (-y, x); devuelve [x, y] sin ceros negativos',
   'Repite el cambio veces % 4. Guarda x antes de cambiarlo. Para evitar -0 usa 0 - y en lugar de -y.',
   'function girarPunto(x,y,v){for(var i=0;i<v%4;i++){var a=x;x=0-y;y=a}return [x,y]}',
   ('girarPunto(2,1,1)', '[-1,2]'), ('girarPunto(2,1,6)', '[-2,-1]'), ('girarPunto(3,0,4)', '[3,0]'))
ex('Ventana bajo el raton', 'una funcion ventanaEn(ventanas, x, y) que reciba ventanas {nombre, x, y, ancho, alto} de la del fondo a la de delante y devuelva el nombre de la que se ve en ese punto, o null; el borde derecho y el de abajo quedan fuera',
   'Recorre la lista desde el final, que es la de delante. La primera con x >= v.x, x < v.x + ancho y lo mismo con y es la buena.',
   'function ventanaEn(l,x,y){for(var i=l.length-1;i>=0;i--){var v=l[i];if(x>=v.x&&x<v.x+v.ancho&&y>=v.y&&y<v.y+v.alto)return v.nombre}return null}',
   ('ventanaEn([{nombre:"a",x:0,y:0,ancho:10,alto:10},{nombre:"b",x:5,y:5,ancho:10,alto:10}],6,6)', '"b"'), ('ventanaEn([{nombre:"a",x:0,y:0,ancho:10,alto:10}],10,3)', 'null'), ('ventanaEn([{nombre:"a",x:0,y:0,ancho:10,alto:10},{nombre:"b",x:5,y:5,ancho:10,alto:10}],1,1)', '"a"'))
ex('Barra de desplazamiento', 'una funcion barra(total, visibles, primera, alto) que devuelva [posicion, largo] del tirador: el largo es alto*visibles/total y la posicion alto*primera/total, redondeados hacia abajo; si todo cabe devuelve [0, alto]',
   'Mira primero si total <= visibles. Si no, aplica las dos formulas con Math.floor.',
   'function barra(t,v,p,a){if(t<=v)return [0,a];return [Math.floor(a*p/t),Math.floor(a*v/t)]}',
   ('barra(100,20,40,200)', '[80,40]'), ('barra(5,10,0,200)', '[0,200]'), ('barra(3,1,1,100)', '[33,33]'))
ex('Reducir imagen a la mitad', 'una funcion reducir(m) que reciba una matriz de grises con ancho y alto pares y devuelva otra de la mitad, donde cada punto es la media de su cuadro de 2 por 2 redondeada hacia abajo',
   'Recorre filas y columnas de 2 en 2. Suma los cuatro puntos, divide entre 4 y redondea hacia abajo.',
   'function reducir(m){var r=[];for(var i=0;i<m.length;i+=2){var f=[];for(var j=0;j<m[i].length;j+=2)f.push(Math.floor((m[i][j]+m[i][j+1]+m[i+1][j]+m[i+1][j+1])/4));r.push(f)}return r}',
   ('reducir([[0,4,10,10],[4,8,10,11]])', '[[4,10]]'), ('reducir([[1,1],[1,0],[8,8],[8,8]])', '[[0],[8]]'))
ex('Animar un valor', 'una funcion pasosAnimacion(desde, hasta, pasos) que devuelva pasos + 1 valores repartidos por igual entre desde y hasta, los dos incluidos (pasos mayor que 0)',
   'El valor i es desde + (hasta - desde) * i / pasos, con i de 0 a pasos incluido.',
   'function pasosAnimacion(a,b,n){var r=[];for(var i=0;i<=n;i++)r.push(a+(b-a)*i/n);return r}',
   ('pasosAnimacion(0,10,4)', '[0,2.5,5,7.5,10]'), ('pasosAnimacion(8,0,2)', '[8,4,0]'))
ex('Tono a color', 'una funcion tonoAColor(h) que pase un tono de 0 a 359 con color pleno a [r, g, b] de 0 a 255, redondeando con Math.round',
   'x = 1 - Math.abs((h / 60) % 2 - 1). Segun Math.floor(h / 60) los tres valores son: 0 [1,x,0], 1 [x,1,0], 2 [0,1,x], 3 [0,x,1], 4 [x,0,1], 5 [1,0,x]. Multiplica por 255.',
   'function tonoAColor(h){var x=1-Math.abs((h/60)%2-1),t=[[1,x,0],[x,1,0],[0,1,x],[0,x,1],[x,0,1],[1,0,x]][Math.floor(h/60)];return t.map(function(c){return Math.round(c*255)})}',
   ('tonoAColor(0)', '[255,0,0]'), ('tonoAColor(60)', '[255,255,0]'), ('tonoAColor(240)', '[0,0,255]'), ('tonoAColor(30)', '[255,128,0]'))

# --- Hoja de calculo ---
ex('Celda a fila y columna', 'una funcion celda(nombre) que pase un nombre como "B3" o "AA10" a [fila, columna], las dos empezando en 0',
   'Las letras son un numero en base 26 con A = 1: c = c * 26 + valor. Las cifras son la fila. Resta 1 a las dos al final.',
   'function celda(n){var c=0,i=0;while(n[i]>="A"&&n[i]<="Z"){c=c*26+n.charCodeAt(i)-64;i++}return [Number(n.slice(i))-1,c-1]}',
   ('celda("A1")', '[0,0]'), ('celda("B3")', '[2,1]'), ('celda("AA10")', '[9,26]'))
ex('Recalcular celdas', 'una funcion recalcular(celdas) donde cada celda es un numero o una lista de nombres de otras celdas que hay que sumar; devuelve un objeto con el valor final de todas (no hay circulos)',
   'Funcion recursiva valor(n): si celdas[n] es un numero lo devuelve; si es una lista, suma valor de cada nombre. Aplicala a todas las claves.',
   'function recalcular(c){function v(n){if(typeof c[n]==="number")return c[n];var s=0;c[n].forEach(function(x){s+=v(x)});return s}var r={};Object.keys(c).forEach(function(k){r[k]=v(k)});return r}',
   ('recalcular({A1:2,A2:3,A3:["A1","A2"],A4:["A3","A3"]})', '{"A1":2,"A2":3,"A3":5,"A4":10}'), ('recalcular({B1:[]})', '{"B1":0}'))

# --- Clases ---
ex('Clase Vector', 'una clase Vector(x, y) con mas(otro) y por(numero), que devuelven un Vector nuevo sin cambiar el original, y largo(), que da su longitud',
   'En mas y por devuelve new Vector(...) en vez de tocar this. El largo es Math.sqrt(x*x + y*y).',
   'class Vector{constructor(x,y){this.x=x;this.y=y}mas(o){return new Vector(this.x+o.x,this.y+o.y)}por(n){return new Vector(this.x*n,this.y*n)}largo(){return Math.sqrt(this.x*this.x+this.y*this.y)}}',
   ('new Vector(1,2).mas(new Vector(2,2)).largo()', '5'), ('(function(){var v=new Vector(1,2);v.por(3);return [v.x,v.y]})()', '[1,2]'))
ex('Clase Fraccion', 'una clase Fraccion(n, d) con d mayor que 0, que guarde la fraccion simplificada, con mas(otra), por(otra), que devuelven una Fraccion nueva, y texto(), que da "n/d" o solo "n" si d es 1',
   'En el constructor divide n y d entre su maximo comun divisor, calculado con el valor absoluto de n. Suma: (a*d + c*b) / (b*d). Al crear la nueva ya se simplifica sola.',
   'class Fraccion{constructor(n,d){var a=Math.abs(n),b=d;while(b>0){var t=a%b;a=b;b=t}this.n=n/a;this.d=d/a}mas(o){return new Fraccion(this.n*o.d+o.n*this.d,this.d*o.d)}por(o){return new Fraccion(this.n*o.n,this.d*o.d)}texto(){return this.d===1?String(this.n):this.n+"/"+this.d}}',
   ('new Fraccion(1,2).mas(new Fraccion(1,3)).texto()', '"5/6"'), ('new Fraccion(2,4).por(new Fraccion(4,1)).texto()', '"2"'), ('new Fraccion(-2,4).texto()', '"-1/2"'))
ex('Clase Archivo en memoria', 'una clase ArchivoMemoria() con escribir(texto), que escribe en la posicion actual tapando lo que haya y avanza; ir(pos); leer(n), que devuelve hasta n letras y avanza; y todo(), que da el contenido',
   'Guarda el texto y la posicion. Al escribir une: lo de antes de la posicion + lo nuevo + lo que queda despues de pos + largo. Al leer avanza solo lo que se ha leido de verdad.',
   'class ArchivoMemoria{constructor(){this.t="";this.p=0}escribir(x){this.t=this.t.slice(0,this.p)+x+this.t.slice(this.p+x.length);this.p+=x.length}ir(p){this.p=p}leer(n){var r=this.t.slice(this.p,this.p+n);this.p+=r.length;return r}todo(){return this.t}}',
   ('(function(){var a=new ArchivoMemoria();a.escribir("hola mundo");a.ir(5);a.escribir("M");return [a.todo(),a.leer(2),a.leer(9),a.leer(1)]})()', '["hola Mundo","un","do",""]'))
ex('Clase Planificador', 'una clase Planificador() con poner(nombre, prioridad) y siguiente(), que saca y devuelve el de mayor prioridad (a igualdad, el que entro antes) o null si no hay',
   'Guarda una lista en orden de llegada. En siguiente busca el indice del mayor con > estricto, para que en los empates gane el primero, y sacalo con splice.',
   'class Planificador{constructor(){this.l=[]}poner(n,p){this.l.push([n,p])}siguiente(){if(this.l.length===0)return null;var m=0;for(var i=1;i<this.l.length;i++)if(this.l[i][1]>this.l[m][1])m=i;return this.l.splice(m,1)[0][0]}}',
   ('(function(){var p=new Planificador();p.poner("a",1);p.poner("b",5);p.poner("c",5);return [p.siguiente(),p.siguiente(),p.siguiente(),p.siguiente()]})()', '["b","c","a",null]'))
ex('Clase Conjunto de bits', 'una clase ConjuntoBits() para enteros desde 0, con poner(n), quitar(n), tiene(n) y cuantos(), guardando 32 numeros en cada entero de una lista',
   'El entero es Math.floor(n / 32) y el bit 1 << (n % 32). Pon con |, quita con & ~ y mira con & distinto de 0. Usa (lista[i] || 0) cuando aun no exista.',
   'class ConjuntoBits{constructor(){this.l=[]}poner(n){var i=Math.floor(n/32);this.l[i]=(this.l[i]||0)|(1<<(n%32))}quitar(n){var i=Math.floor(n/32);this.l[i]=(this.l[i]||0)&~(1<<(n%32))}tiene(n){return ((this.l[Math.floor(n/32)]||0)&(1<<(n%32)))!==0}cuantos(){var c=0;for(var i=0;i<this.l.length*32;i++)if(this.tiene(i))c++;return c}}',
   ('(function(){var c=new ConjuntoBits();c.poner(3);c.poner(31);c.poner(100);c.poner(3);c.quitar(100);return [c.tiene(3),c.tiene(31),c.tiene(100),c.tiene(500),c.cuantos()]})()', '[true,true,false,false,2]'))
ex('Clase Registro circular', 'una clase RegistroCircular(n) que guarde solo las ultimas n lineas, con anotar(linea), lineas(), de la mas antigua a la mas nueva, y perdidas(), que dice cuantas se han tirado',
   'Anade con push. Si la lista pasa de n, quita la primera con shift y suma uno a las perdidas. En lineas devuelve una copia.',
   'class RegistroCircular{constructor(n){this.n=n;this.l=[];this.p=0}anotar(x){this.l.push(x);if(this.l.length>this.n){this.l.shift();this.p++}}lineas(){return this.l.slice()}perdidas(){return this.p}}',
   ('(function(){var r=new RegistroCircular(2);r.anotar("a");r.anotar("b");r.anotar("c");return [r.lineas(),r.perdidas()]})()', '[["b","c"],1]'), ('new RegistroCircular(3).lineas()', '[]'))

def main():
    from types import SimpleNamespace
    src = (Path(__file__).parent / 'apuntes_ejercicios9.py').read_text(encoding='utf-8')
    ns = {}; exec(src[src.index('WHY = '):src.index("out, bad = ''")], ns)      # the same layout and heading as level 9
    old = set()
    for f in ['ejercicios.txt'] + [f'ejercicios{i}.txt' for i in range(2, 11)] + ['programas_c.txt', 'programas_qb.txt']:
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    ts = [e[0].lower() for e in E]; bad = [t for t in ts if t in old or ts.count(t) > 1]
    names = [re.sub('[^a-z0-9]', '_', t)[:63] for t in ts]
    assert len(set(names)) == len(names)
    if bad: sys.exit(f'titulos repetidos: {bad}')
    nerr, lst, notes = 0, [], ''
    for t, task, test, sol, idea in E:
        code = ns['layout'](sol)
        for s in (sol, code):
            r = subprocess.run(['node', '-e', s + '\n;' + test], capture_output=True, text=True); o = (r.stdout + r.stderr).strip()
            if o != 'OK': nerr += 1; print('MAL:', t, '->', o[:300]); break
        # the test must not pass without a solution, and everything stays ASCII on one line
        assert not any(c in t + task + test for c in '\t\n') and all(ord(c) < 128 for c in t + task + test + idea + sol), t
        lst.append(f'{t}\t{task}\t{test}')
        n = f"\x01Apunte: {t} (en JavaScript)\tprofesor\n{ns['WHY']}\nIdea: {idea}\n```javascript\n{code}```\n"
        if len(n) >= 2200: nerr += 1; print('LARGO:', t, len(n))
        notes += n
    if nerr: sys.exit(f'{nerr} mal')
    (O / 'ejercicios11.txt').write_text('\n'.join(lst) + '\n', encoding='utf-8', newline='\n')
    (O / 'apuntes_ejercicios11.txt').write_text(notes, encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios y apuntes comprobados con Node.js;', sum(len(x) + 1 for x in lst), 'y', len(notes), 'bytes')
if __name__ == '__main__': main()
