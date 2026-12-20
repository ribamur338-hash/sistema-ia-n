# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 10 programming exercises for the AI's programmer (2026-12-18, user: "dale mas"; coder was at 92 of the 103 of
level 9, with no failures). Same format as ejercicios9.py: checked with Node.js, no title of levels 1-9, each with its
idea; it writes the exercises and the worked solutions.
  ejercicios10.py   -> salida/ejercicios10.txt (title<TAB>task<TAB>test) and salida/apuntes_ejercicios10.txt"""
import re, subprocess, sys
from pathlib import Path
sys.path.insert(0, str(Path(__file__).parent))
from ejercicios9 import T
O = Path(__file__).resolve().parent / 'salida'
E = []
def ex(title, task, idea, sol, *cases): E.append((title, task, T(*cases), sol, idea))

# --- Numeros ---
ex('Numero automorfico', 'una funcion esAutomorfico(n) que diga si el cuadrado de n termina en las mismas cifras que n (n entero no negativo)',
   'Pasa n y n*n a texto y mira si el segundo acaba en el primero con endsWith.',
   'function esAutomorfico(n){return String(n*n).endsWith(String(n))}',
   ('esAutomorfico(25)', 'true'), ('esAutomorfico(76)', 'true'), ('esAutomorfico(7)', 'false'), ('esAutomorfico(0)', 'true'))
ex('Suma digital hasta objetivo', 'una funcion cuantosSuman(limite, suma) que cuente los enteros de 0 a limite (incluido) cuyas cifras suman exactamente suma',
   'Recorre de 0 a limite, suma las cifras de cada numero con % 10 y cuenta los que dan el objetivo.',
   'function cuantosSuman(l,s){var c=0;for(var i=0;i<=l;i++){var t=0,n=i;while(n>0){t+=n%10;n=Math.floor(n/10)}if(t===s)c++}return c}',
   ('cuantosSuman(100,5)', '6'), ('cuantosSuman(9,0)', '1'), ('cuantosSuman(20,1)', '2'))
ex('Suma de divisores en criba', 'una funcion sumasDivisores(n) que devuelva una lista donde la posicion i (de 0 a n) tiene la suma de todos los divisores de i, incluido i; la posicion 0 vale 0',
   'Empieza con una lista de ceros. Para cada d de 1 a n, suma d a todas las posiciones multiplos de d: d, 2d, 3d... Asi no hay que dividir.',
   'function sumasDivisores(n){var r=[];for(var i=0;i<=n;i++)r.push(0);for(var d=1;d<=n;d++){for(var m=d;m<=n;m+=d)r[m]+=d}return r}',
   ('sumasDivisores(6)', '[0,1,3,4,7,6,12]'), ('sumasDivisores(0)', '[0]'))
ex('Funcion de Euler', 'una funcion phi(n) que cuente los enteros de 1 a n que no tienen divisores comunes con n mayores que 1 (n mayor que 0)',
   'Empieza con r = n. Por cada factor primo p de n haz r = r - r / p, y quita p de n todas las veces que se pueda. Si al final queda n > 1, tambien es primo.',
   'function phi(n){var r=n;for(var p=2;p*p<=n;p++){if(n%p===0){while(n%p===0)n=n/p;r=r-r/p}}if(n>1)r=r-r/n;return r}',
   ('phi(1)', '1'), ('phi(9)', '6'), ('phi(36)', '12'), ('phi(97)', '96'))
ex('Euclides extendido', 'una funcion euclidesExtendido(a, b) que devuelva [g, x, y] con g el maximo comun divisor y a*x + b*y = g, por el algoritmo recursivo: si b es 0 devuelve [a, 1, 0]',
   'Llama a la funcion con (b, a % b), que da [g, x1, y1]. Entonces x = y1 e y = x1 - Math.floor(a / b) * y1.',
   'function euclidesExtendido(a,b){if(b===0)return [a,1,0];var r=euclidesExtendido(b,a%b);return [r[0],r[2],r[1]-Math.floor(a/b)*r[2]]}',
   ('euclidesExtendido(30,12)', '[6,1,-2]'), ('euclidesExtendido(7,0)', '[7,1,0]'), ('euclidesExtendido(240,46)', '[2,-9,47]'))
ex('Inverso modular', 'una funcion inversoModular(a, m) que devuelva el menor x de 1 a m-1 con (a * x) % m igual a 1, o -1 si no existe (m mayor que 1)',
   'Prueba x desde 1 hasta m-1 y devuelve el primero que cumpla (a * x) % m === 1. Si acaba el bucle, no hay inverso.',
   'function inversoModular(a,m){for(var x=1;x<m;x++){if((a*x)%m===1)return x}return -1}',
   ('inversoModular(3,11)', '4'), ('inversoModular(2,4)', '-1'), ('inversoModular(7,26)', '15'))
ex('Parte periodica', 'una funcion largoPeriodo(n) que diga cuantas cifras tiene la parte que se repite en 1/n (0 si el decimal es exacto)',
   'Haz la division a mano: resto = 1 % n y luego resto = (resto * 10) % n. Guarda en un objeto en que paso salio cada resto; al repetirse uno, el periodo es la diferencia de pasos. Si el resto llega a 0, es 0.',
   'function largoPeriodo(n){var visto={},r=1%n,p=0;while(r!==0&&visto[r]===undefined){visto[r]=p;r=(r*10)%n;p++}return r===0?0:p-visto[r]}',
   ('largoPeriodo(7)', '6'), ('largoPeriodo(3)', '1'), ('largoPeriodo(8)', '0'), ('largoPeriodo(12)', '1'))
ex('Generador congruencial', 'una funcion aleatorios(semilla, cuantos) que devuelva una lista con cuantos numeros, donde cada uno es (anterior * 137 + 29) % 1000 y el primero se calcula desde la semilla',
   'Guarda el ultimo valor en una variable; en cada vuelta calcula el siguiente con la formula y anadelo a la lista.',
   'function aleatorios(s,c){var r=[];for(var i=0;i<c;i++){s=(s*137+29)%1000;r.push(s)}return r}',
   ('aleatorios(1,3)', '[166,771,656]'), ('aleatorios(5,0)', '[]'))
ex('Porcentajes que suman cien', 'una funcion porcentajes(votos) que reciba una lista de enteros (con suma mayor que 0) y devuelva sus porcentajes enteros sumando siempre 100: redondea hacia abajo y reparte los puntos que falten, de uno en uno, a los de mayor parte decimal (si empatan, el que este antes)',
   'Calcula la parte entera con Math.floor(v * 100 / total) y el resto con (v * 100) % total, que es entero y no tiene errores. Ordena los indices por resto de mayor a menor (en empate, por indice) y suma 1 a los primeros hasta llegar a 100.',
   'function porcentajes(v){var t=v.reduce(function(a,b){return a+b},0),r=v.map(function(x){return Math.floor(x*100/t)}),f=100-r.reduce(function(a,b){return a+b},0);var ix=v.map(function(x,i){return i});ix.sort(function(a,b){return (v[b]*100)%t-(v[a]*100)%t||a-b});for(var i=0;i<f;i++)r[ix[i]]++;return r}',
   ('porcentajes([1,1,1])', '[34,33,33]'), ('porcentajes([2,1])', '[67,33]'), ('porcentajes([5,0,5])', '[50,0,50]'))
ex('Leer base menos dos', 'una funcion desdeBaseMenosDos(s) que convierta un texto de ceros y unos escrito en base -2 a numero',
   'Recorre el texto de izquierda a derecha: valor = valor * -2 + cifra. Es igual que leer en base 2 pero con -2.',
   'function desdeBaseMenosDos(s){var v=0;for(var i=0;i<s.length;i++)v=v*-2+Number(s[i]);return v}',
   ('desdeBaseMenosDos("110")', '2'), ('desdeBaseMenosDos("11")', '-1'), ('desdeBaseMenosDos("1")', '1'), ('desdeBaseMenosDos("111")', '3'))
# --- Textos ---
ex('Alinear columnas', 'una funcion alinear(filas) que reciba una lista de filas (listas de textos, todas igual de largas) y devuelva una lista de lineas: cada celda rellena con espacios a la derecha hasta el ancho de su columna, celdas unidas con " | "',
   'Primero calcula el ancho maximo de cada columna. Luego, para cada fila, usa padEnd con ese ancho en cada celda y une con " | ".',
   'function alinear(f){var an=[];f.forEach(function(r){r.forEach(function(c,i){an[i]=Math.max(an[i]||0,c.length)})});return f.map(function(r){return r.map(function(c,i){return c.padEnd(an[i])}).join(" | ")})}',
   ('alinear([["a","bb"],["ccc","d"]])', '["a   | bb","ccc | d "]'), ('alinear([])', '[]'))
ex('Resaltar busqueda', 'una funcion resaltar(texto, palabra) que ponga entre corchetes cada aparicion de palabra sin distinguir mayusculas, conservando como estaba escrita',
   'Busca con indexOf en las versiones en minusculas, desde una posicion que avanza. Copia del texto original el trozo anterior y la aparicion entre corchetes. Si la palabra esta vacia devuelve el texto igual.',
   'function resaltar(t,p){if(!p)return t;var a=t.toLowerCase(),b=p.toLowerCase(),r="",i=0,k=a.indexOf(b);while(k>=0){r+=t.slice(i,k)+"["+t.slice(k,k+p.length)+"]";i=k+p.length;k=a.indexOf(b,i)}return r+t.slice(i)}',
   ('resaltar("Sol y sol","sol")', '"[Sol] y [sol]"'), ('resaltar("luna","x")', '"luna"'), ('resaltar("abc","")', '"abc"'))
ex('Leer configuracion', 'una funcion leerConfig(texto) que lea lineas "clave = valor" y devuelva un objeto; ignora las lineas vacias y las que empiezan por #, y quita los espacios de los lados de clave y valor (el valor puede llevar mas signos =)',
   'Separa por saltos de linea, limpia con trim y salta vacias y comentarios. Corta solo en el primer = con indexOf, no con split, porque el valor puede llevar otro =.',
   'function leerConfig(t){var o={};t.split("\\n").forEach(function(l){l=l.trim();if(l===""||l[0]==="#")return;var k=l.indexOf("=");if(k<0)return;o[l.slice(0,k).trim()]=l.slice(k+1).trim()});return o}',
   ('leerConfig("a = 1\\n# nota\\n\\nb= x=y ")', '{"a":"1","b":"x=y"}'), ('leerConfig("")', '{}'))
ex('Leer secciones', 'una funcion leerSecciones(texto) que lea lineas "[nombre]" y "clave=valor" y devuelva un objeto con un objeto por seccion',
   'Guarda en una variable la seccion actual. Si la linea empieza por [ crea un objeto nuevo con ese nombre; si lleva = guarda la clave en la seccion actual.',
   'function leerSecciones(t){var o={},s=null;t.split("\\n").forEach(function(l){l=l.trim();if(l[0]==="["){s=l.slice(1,l.length-1);o[s]={}}else if(s!==null&&l.indexOf("=")>0){var k=l.indexOf("=");o[s][l.slice(0,k)]=l.slice(k+1)}});return o}',
   ('leerSecciones("[red]\\nip=1\\npuerto=80\\n[disco]\\nletra=C")', '{"red":{"ip":"1","puerto":"80"},"disco":{"letra":"C"}}'), ('leerSecciones("")', '{}'))
ex('Negritas de Markdown', 'una funcion negritas(texto) que cambie cada pareja de ** por <b> y </b>; si sobra un ** sin pareja se deja como esta',
   'Parte el texto con split("**"). Los trozos de posicion impar van en negrita, salvo el ultimo si la cantidad de trozos es par, porque su ** no se cierra.',
   'function negritas(t){var p=t.split("**"),r=p[0];for(var i=1;i<p.length;i++){if(i%2===1){if(i+1<p.length)r+="<b>"+p[i]+"</b>";else r+="**"+p[i]}else r+=p[i]}return r}',
   ('negritas("a **b** c")', '"a <b>b</b> c"'), ('negritas("2 ** 3")', '"2 ** 3"'), ('negritas("**x****y**")', '"<b>x</b><b>y</b>"'))
ex('Titulos de Markdown', 'una funcion indiceDe(texto) que devuelva la lista de [nivel, titulo] de las lineas que empiezan por una a seis # seguidas de un espacio',
   'En cada linea cuenta los # del principio. Vale si hay entre 1 y 6 y despues viene un espacio; el titulo es el resto sin espacios a los lados.',
   'function indiceDe(t){var r=[];t.split("\\n").forEach(function(l){var n=0;while(l[n]==="#")n++;if(n>=1&&n<=6&&l[n]===" ")r.push([n,l.slice(n).trim()])});return r}',
   ('indiceDe("# Uno\\ntexto\\n## Dos\\n#No")', '[[1,"Uno"],[2,"Dos"]]'), ('indiceDe("")', '[]'))
ex('Cifrado Polibio', 'una funcion polibio(s) que cifre letras minusculas de la a a la z (la j cuenta como i) en una tabla de 5x5: cada letra da fila y columna de 1 a 5; une las parejas con espacios',
   'Usa el alfabeto sin j: "abcdefghiklmnopqrstuvwxyz". La posicion p de la letra da fila Math.floor(p / 5) + 1 y columna p % 5 + 1.',
   'function polibio(s){var a="abcdefghiklmnopqrstuvwxyz";return s.split("").map(function(c){var p=a.indexOf(c==="j"?"i":c);return String(Math.floor(p/5)+1)+String(p%5+1)}).join(" ")}',
   ('polibio("hola")', '"23 34 31 11"'), ('polibio("j")', '"24"'), ('polibio("z")', '"55"'))
ex('Cifrado valla', 'una funcion valla(s, n) que escriba el texto en zigzag bajando y subiendo por n railes (n mayor que 1) y devuelva los railes leidos uno tras otro',
   'Ten una lista de n textos y un rail actual con un paso de +1 o -1. Anade cada letra a su rail y cambia el paso al llegar al primero o al ultimo.',
   'function valla(s,n){var f=[],i,r=0,d=1;for(i=0;i<n;i++)f.push("");for(i=0;i<s.length;i++){f[r]+=s[i];if(r===0)d=1;if(r===n-1)d=-1;r+=d}return f.join("")}',
   ('valla("HOLAMUNDO",3)', '"HMOOAUDLN"'), ('valla("abcd",2)', '"acbd"'), ('valla("",2)', '""'))
ex('Esqueleto de una palabra', 'una funcion esqueleto(palabra) que devuelva la palabra en minusculas sin vocales (a e i o u) salvo que sea la primera letra, y sin dos letras iguales seguidas en el resultado',
   'Recorre las letras. Salta las vocales si no son la primera, y salta la letra si es igual a la ultima que ya pusiste en el resultado.',
   'function esqueleto(p){p=p.toLowerCase();var r="";for(var i=0;i<p.length;i++){var c=p[i];if(i>0&&"aeiou".indexOf(c)>=0)continue;if(r.length&&r[r.length-1]===c)continue;r+=c}return r}',
   ('esqueleto("Carro")', '"cr"'), ('esqueleto("Anana")', '"an"'), ('esqueleto("perro")', '"pr"'), ('esqueleto("")', '""'))
ex('Parecido entre palabras', 'una funcion parecido(a, b) que devuelva el coeficiente de Dice de sus parejas de letras seguidas: 2 * comunes / (parejas de a + parejas de b), contando cada pareja repetida una sola vez por aparicion; si no hay parejas devuelve 0',
   'Saca las parejas de letras seguidas de cada palabra. Por cada pareja de a, si esta en la lista de b, cuenta una y quitala de b con splice para no usarla dos veces.',
   'function parecido(a,b){function g(s){var r=[];for(var i=0;i+1<s.length;i++)r.push(s.slice(i,i+2));return r}var x=g(a),y=g(b),t=x.length+y.length,c=0;if(t===0)return 0;x.forEach(function(p){var k=y.indexOf(p);if(k>=0){c++;y.splice(k,1)}});return 2*c/t}',
   ('parecido("noche","noche")', '1'), ('parecido("casa","caso")', '0.6666666666666666'), ('parecido("a","b")', '0'), ('parecido("aaa","aa")', '0.6666666666666666'))
ex('Numeros dentro de un texto', 'una funcion sacarNumeros(s) que devuelva la lista de numeros que hay en el texto, con signo menos si va pegado delante y con decimales separados por punto',
   'Usa s.match con la expresion regular /-?[0-9]+([.][0-9]+)?/g y pasa cada trozo con Number. match devuelve null si no hay ninguno: usa entonces una lista vacia.',
   'function sacarNumeros(s){return (s.match(/-?[0-9]+([.][0-9]+)?/g)||[]).map(Number)}',
   ('sacarNumeros("de -3 a 4.5 grados")', '[-3,4.5]'), ('sacarNumeros("nada")', '[]'), ('sacarNumeros("12 y 7.")', '[12,7]'))
ex('Quitar sangria comun', 'una funcion quitarSangria(texto) que quite a todas las lineas los espacios del principio que tengan en comun; las lineas en blanco no cuentan para calcularlos y quedan vacias',
   'Calcula el minimo de espacios iniciales entre las lineas que no estan en blanco. Luego corta ese numero con slice; las lineas en blanco pasan a "".',
   'function quitarSangria(t){var l=t.split("\\n"),m=Infinity;l.forEach(function(x){if(x.trim()!==""){var n=0;while(x[n]===" ")n++;m=Math.min(m,n)}});return l.map(function(x){return x.trim()===""?"":x.slice(m)}).join("\\n")}',
   ('quitarSangria("  a\\n    b\\n\\n  c")', '"a\\n  b\\n\\nc"'), ('quitarSangria("a\\n b")', '"a\\n b"'))
# --- Listas ---
ex('Barajar con semilla', 'una funcion barajar(lista, azar) que baraje una copia por Fisher-Yates: para i desde el ultimo hasta 1, toma j = azar(i + 1), un entero de 0 a i, y cambia las posiciones i y j; no toca la lista original',
   'Copia con slice. Recorre i hacia atras y llama a azar(i + 1) exactamente una vez en cada vuelta; cambia r[i] y r[j] usando una variable auxiliar.',
   'function barajar(l,azar){var r=l.slice();for(var i=r.length-1;i>0;i--){var j=azar(i+1),t=r[i];r[i]=r[j];r[j]=t}return r}',
   ('barajar([1,2,3,4],function(n){return 0})', '[2,3,4,1]'), ('barajar([1,2,3],function(n){return n-1})', '[1,2,3]'), ('(function(){var a=[1,2];barajar(a,function(){return 0});return a})()', '[1,2]'))
ex('Eliminacion de Josefo', 'una funcion josefo(n, k) que ponga en circulo los numeros de 1 a n, vaya eliminando el que hace k contando desde el siguiente al ultimo eliminado, y devuelva el que queda',
   'Guarda la lista y una posicion. En cada vuelta la posicion es (posicion + k - 1) % largo, y se quita con splice. Para cuando quede uno.',
   'function josefo(n,k){var l=[],p=0;for(var i=1;i<=n;i++)l.push(i);while(l.length>1){p=(p+k-1)%l.length;l.splice(p,1)}return l[0]}',
   ('josefo(7,3)', '4'), ('josefo(1,5)', '1'), ('josefo(5,2)', '3'))
ex('Paginar resultados', 'una funcion pagina(lista, numero, porPagina) que devuelva {elementos, total, anterior, siguiente}: los elementos de esa pagina (la primera es la 1), el total de paginas, y si hay pagina anterior y siguiente (true o false)',
   'El total es Math.ceil(largo / porPagina). El principio es (numero - 1) * porPagina. Hay anterior si numero > 1 y siguiente si numero < total.',
   'function pagina(l,n,p){var t=Math.ceil(l.length/p),i=(n-1)*p;return {elementos:l.slice(i,i+p),total:t,anterior:n>1,siguiente:n<t}}',
   ('pagina([1,2,3,4,5],2,2)', '{"elementos":[3,4],"total":3,"anterior":true,"siguiente":true}'), ('pagina([1],1,10)', '{"elementos":[1],"total":1,"anterior":false,"siguiente":false}'))
ex('Puestos con empates', 'una funcion puestos(puntos) que devuelva el puesto de cada jugador, 1 para la mayor puntuacion; los empatados comparten puesto y el siguiente salta los ocupados (1, 2, 2, 4)',
   'El puesto de un jugador es 1 mas la cantidad de jugadores con una puntuacion estrictamente mayor que la suya.',
   'function puestos(p){return p.map(function(x){return 1+p.filter(function(y){return y>x}).length})}',
   ('puestos([50,80,50,20])', '[2,1,2,4]'), ('puestos([])', '[]'), ('puestos([1,1])', '[1,1]'))
ex('Unir tablas', 'una funcion unirTablas(clientes, pedidos) que, con clientes {id, nombre} y pedidos {cliente, total}, devuelva la lista de {nombre, total} en el orden de los pedidos, sin los pedidos de clientes que no existen',
   'Haz primero un objeto que de el nombre por id. Luego recorre los pedidos y anade solo los que tienen nombre en ese objeto.',
   'function unirTablas(c,p){var n={},r=[];c.forEach(function(x){n[x.id]=x.nombre});p.forEach(function(x){if(n[x.cliente]!==undefined)r.push({nombre:n[x.cliente],total:x.total})});return r}',
   ('unirTablas([{id:1,nombre:"Ana"},{id:2,nombre:"Luis"}],[{cliente:2,total:5},{cliente:9,total:1},{cliente:1,total:7}])', '[{"nombre":"Luis","total":5},{"nombre":"Ana","total":7}]'), ('unirTablas([],[])', '[]'))
ex('Tabla cruzada', 'una funcion tablaCruzada(ventas) que, con ventas {mes, producto, total}, devuelva un objeto por mes que a su vez tenga la suma de total por producto',
   'Por cada venta, crea el objeto del mes si no existe, y suma en el producto partiendo de 0 si aun no estaba.',
   'function tablaCruzada(v){var o={};v.forEach(function(x){if(!o[x.mes])o[x.mes]={};o[x.mes][x.producto]=(o[x.mes][x.producto]||0)+x.total});return o}',
   ('tablaCruzada([{mes:"ene",producto:"pan",total:2},{mes:"ene",producto:"pan",total:3},{mes:"feb",producto:"te",total:1}])', '{"ene":{"pan":5},"feb":{"te":1}}'), ('tablaCruzada([])', '{}'))
ex('Cambios entre objetos', 'una funcion cambios(antes, despues) que devuelva {nuevas, quitadas, cambiadas}: listas de claves en orden alfabetico, comparando valores sencillos con ===',
   'Recorre las claves de despues: si no esta en antes es nueva; si esta con otro valor es cambiada. Recorre las de antes: si no esta en despues es quitada. Ordena las tres listas. Usa "clave in objeto" para saber si esta.',
   'function cambios(a,d){var r={nuevas:[],quitadas:[],cambiadas:[]};Object.keys(d).sort().forEach(function(k){if(!(k in a))r.nuevas.push(k);else if(a[k]!==d[k])r.cambiadas.push(k)});Object.keys(a).sort().forEach(function(k){if(!(k in d))r.quitadas.push(k)});return r}',
   ('cambios({a:1,b:2,c:3},{b:5,c:3,d:4})', '{"nuevas":["d"],"quitadas":["a"],"cambiadas":["b"]}'), ('cambios({},{})', '{"nuevas":[],"quitadas":[],"cambiadas":[]}'))
ex('Arbol desde lista', 'una funcion hacerArbol(nodos) que, con nodos {id, padre} (padre null en las raices), devuelva la lista de raices como {id, hijos}, con los hijos en el orden de la lista',
   'Primera pasada: crea un objeto {id, hijos: []} por cada nodo y guardalo por id. Segunda pasada: mete cada uno en los hijos de su padre, o en las raices si padre es null.',
   'function hacerArbol(n){var m={},r=[];n.forEach(function(x){m[x.id]={id:x.id,hijos:[]}});n.forEach(function(x){if(x.padre===null)r.push(m[x.id]);else m[x.padre].hijos.push(m[x.id])});return r}',
   ('hacerArbol([{id:2,padre:1},{id:1,padre:null},{id:3,padre:2}])', '[{"id":1,"hijos":[{"id":2,"hijos":[{"id":3,"hijos":[]}]}]}]'), ('hacerArbol([])', '[]'))
ex('Buscar por trozos', 'una funcion filtrar(lista, consulta) que devuelva los textos que contienen todas las palabras de la consulta, en cualquier orden y sin distinguir mayusculas; con la consulta vacia devuelve todos',
   'Parte la consulta en palabras en minusculas y quita las vacias. Un texto vale si every palabra esta en el texto en minusculas.',
   'function filtrar(l,q){var p=q.toLowerCase().split(" ").filter(function(x){return x!==""});return l.filter(function(t){t=t.toLowerCase();return p.every(function(x){return t.indexOf(x)>=0})})}',
   ('filtrar(["Pan con tomate","Tomate frito","Pan"],"tomate pan")', '["Pan con tomate"]'), ('filtrar(["a"],"")', '["a"]'))
ex('Suma de submatriz', 'una funcion sumaRectangulo(m, f1, c1, f2, c2) que sume los valores de la matriz entre las filas f1 y f2 y las columnas c1 y c2, todas incluidas',
   'Dos bucles: filas de f1 a f2 y columnas de c1 a c2, con <= porque los extremos entran.',
   'function sumaRectangulo(m,f1,c1,f2,c2){var s=0;for(var f=f1;f<=f2;f++){for(var c=c1;c<=c2;c++)s+=m[f][c]}return s}',
   ('sumaRectangulo([[1,2,3],[4,5,6],[7,8,9]],0,1,1,2)', '16'), ('sumaRectangulo([[5]],0,0,0,0)', '5'))
ex('Desenfocar imagen', 'una funcion desenfocar(m) que devuelva una matriz donde cada casilla es la media, redondeada hacia abajo, de ella y sus vecinas (hasta 8) que existan',
   'Por cada casilla suma y cuenta las de f-1 a f+1 y c-1 a c+1 que esten dentro de la matriz. Escribe en una matriz nueva para no mezclar valores ya cambiados.',
   'function desenfocar(m){return m.map(function(r,f){return r.map(function(v,c){var s=0,n=0;for(var y=f-1;y<=f+1;y++){for(var x=c-1;x<=c+1;x++){if(y>=0&&y<m.length&&x>=0&&x<r.length){s+=m[y][x];n++}}}return Math.floor(s/n)})})}',
   ('desenfocar([[1,1,1],[1,10,1],[1,1,1]])', '[[3,2,3],[2,2,2],[3,2,3]]'), ('desenfocar([[7]])', '[[7]]'))
ex('Histograma de barras', 'una funcion barras(valores) que devuelva las lineas de un grafico vertical: una columna por valor, "#" si la barra llega a esa altura y "." si no, de arriba a abajo',
   'La altura es el maximo de los valores. Para h desde la altura hasta 1 haz una linea: "#" si valor >= h, "." si no.',
   'function barras(v){var a=v.length?Math.max.apply(null,v):0,r=[];for(var h=a;h>=1;h--)r.push(v.map(function(x){return x>=h?"#":"."}).join(""));return r}',
   ('barras([1,3,2])', '[".#.",".##","###"]'), ('barras([])', '[]'), ('barras([0,1])', '[".#"]'))
# --- Dibujo y geometria ---
ex('Linea de Bresenham', 'una funcion linea(x0, y0, x1, y1) que devuelva la lista de puntos [x, y] de la recta entre los dos puntos, incluidos, con el algoritmo de Bresenham con enteros (dx = |x1-x0|, dy = -|y1-y0|, error = dx + dy)',
   'En cada vuelta guarda el punto y para si es el final. e2 = 2 * error: si e2 >= dy suma dy al error y mueve x; si e2 <= dx suma dx al error y mueve y. Los dos if van seguidos, sin else.',
   'function linea(x0,y0,x1,y1){var dx=Math.abs(x1-x0),dy=-Math.abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,e=dx+dy,r=[];while(true){r.push([x0,y0]);if(x0===x1&&y0===y1)break;var e2=2*e;if(e2>=dy){e+=dy;x0+=sx}if(e2<=dx){e+=dx;y0+=sy}}return r}',
   ('linea(0,0,3,3)', '[[0,0],[1,1],[2,2],[3,3]]'), ('linea(0,0,4,2)', '[[0,0],[1,1],[2,1],[3,2],[4,2]]'), ('linea(2,2,2,2)', '[[2,2]]'), ('linea(0,2,0,0)', '[[0,2],[0,1],[0,0]]'))
ex('Recortar rectangulo', 'una funcion recortar(r, pantalla) que reciba dos rectangulos {x, y, ancho, alto} y devuelva la parte de r que cae dentro de pantalla, o null si no se ve nada',
   'El borde izquierdo es el mayor de los dos y el derecho el menor (x + ancho); igual en vertical. Si el ancho o el alto que sale no es mayor que 0, devuelve null.',
   'function recortar(r,p){var x=Math.max(r.x,p.x),y=Math.max(r.y,p.y),w=Math.min(r.x+r.ancho,p.x+p.ancho)-x,h=Math.min(r.y+r.alto,p.y+p.alto)-y;return w>0&&h>0?{x:x,y:y,ancho:w,alto:h}:null}',
   ('recortar({x:-5,y:10,ancho:20,alto:5},{x:0,y:0,ancho:100,alto:100})', '{"x":0,"y":10,"ancho":15,"alto":5}'), ('recortar({x:100,y:0,ancho:5,alto:5},{x:0,y:0,ancho:100,alto:100})', 'null'))
ex('Encajar imagen', 'una funcion encajar(ancho, alto, maxAncho, maxAlto) que devuelva [ancho, alto] redondeados para que quepa en el hueco sin deformarse, agrandando o reduciendo',
   'La escala es el menor de maxAncho / ancho y maxAlto / alto. Multiplica las dos medidas por ella y redondea con Math.round.',
   'function encajar(a,h,ma,mh){var e=Math.min(ma/a,mh/h);return [Math.round(a*e),Math.round(h*e)]}',
   ('encajar(1920,1080,960,960)', '[960,540]'), ('encajar(100,200,100,100)', '[50,100]'), ('encajar(10,10,40,30)', '[30,30]'))
ex('Circulos que chocan', 'una funcion chocan(a, b) que diga si dos circulos {x, y, r} se tocan o se solapan, sin usar raices',
   'Compara cuadrados: la distancia al cuadrado entre centros debe ser menor o igual que (r1 + r2) al cuadrado.',
   'function chocan(a,b){var x=a.x-b.x,y=a.y-b.y,r=a.r+b.r;return x*x+y*y<=r*r}',
   ('chocan({x:0,y:0,r:2},{x:3,y:4,r:3})', 'true'), ('chocan({x:0,y:0,r:2},{x:3,y:4,r:2})', 'false'), ('chocan({x:0,y:0,r:5},{x:1,y:0,r:1})', 'true'))
ex('Pelota que rebota', 'una funcion rebote(x, v, ancho, pasos) que mueva una pelota pasos veces entre 0 y ancho: suma v a x; si x sale por debajo de 0, x = -x y v = -v; si pasa de ancho, x = 2 * ancho - x y v = -v; devuelve la lista de posiciones',
   'En cada paso suma primero, corrige despues el borde que se haya pasado cambiando el signo de v, y guarda x.',
   'function rebote(x,v,w,p){var r=[];for(var i=0;i<p;i++){x+=v;if(x<0){x=-x;v=-v}else if(x>w){x=2*w-x;v=-v}r.push(x)}return r}',
   ('rebote(8,3,10,4)', '[9,6,3,0]'), ('rebote(1,-3,10,3)', '[2,5,8]'), ('rebote(0,1,5,0)', '[]'))
ex('Mezcla con transparencia', 'una funcion mezclar(fondo, encima, alfa) que mezcle dos colores [r, g, b] con alfa de 0 a 255: cada canal es Math.floor((encima * alfa + fondo * (255 - alfa)) / 255)',
   'Recorre los tres canales con map y aplica la formula. Con alfa 255 sale el de encima y con 0 el fondo.',
   'function mezclar(f,e,a){return f.map(function(v,i){return Math.floor((e[i]*a+v*(255-a))/255)})}',
   ('mezclar([0,0,0],[255,255,255],128)', '[128,128,128]'), ('mezclar([10,20,30],[1,2,3],0)', '[10,20,30]'), ('mezclar([10,20,30],[1,2,3],255)', '[1,2,3]'))
# --- Sistema: memoria, procesos, archivos ---
ex('Reservar memoria primer hueco', 'una funcion primerHueco(huecos, pide) que reciba huecos [inicio, tamano] ordenados, reserve pide en el primero donde quepa y devuelva [inicio reservado, huecos que quedan]; si el hueco se gasta entero desaparece, y si no cabe en ninguno devuelve [-1, huecos]',
   'Copia los huecos. En el primero con tamano >= pide, la reserva empieza en su inicio; el hueco pasa a [inicio + pide, tamano - pide] o se quita con splice si queda a 0.',
   'function primerHueco(h,p){var r=h.map(function(x){return x.slice()});for(var i=0;i<r.length;i++){if(r[i][1]>=p){var a=r[i][0];r[i][0]+=p;r[i][1]-=p;if(r[i][1]===0)r.splice(i,1);return [a,r]}}return [-1,r]}',
   ('primerHueco([[0,10],[50,100]],20)', '[50,[[0,10],[70,80]]]'), ('primerHueco([[0,10]],10)', '[0,[]]'), ('primerHueco([[0,10]],11)', '[-1,[[0,10]]]'))
ex('Liberar y juntar huecos', 'una funcion liberar(huecos, inicio, tamano) que anada el hueco [inicio, tamano], los ordene por inicio y junte los que quedan pegados',
   'Anade el hueco a una copia y ordena por inicio. Recorre: si el anterior acaba justo donde empieza este (inicio + tamano), sumale el tamano; si no, anadelo aparte.',
   'function liberar(h,i,t){var l=h.concat([[i,t]]).sort(function(a,b){return a[0]-b[0]}),r=[];l.forEach(function(x){var u=r[r.length-1];if(u&&u[0]+u[1]===x[0])u[1]+=x[1];else r.push([x[0],x[1]])});return r}',
   ('liberar([[0,10],[20,5]],10,10)', '[[0,25]]'), ('liberar([[0,10]],50,5)', '[[0,10],[50,5]]'), ('liberar([],3,4)', '[[3,4]]'))
ex('Turnos de procesos', 'una funcion turnos(procesos, quantum) que reparta el procesador por turnos a procesos [nombre, tiempo] y devuelva los nombres en el orden en que terminan',
   'Usa una cola. Saca el primero con shift y restale el quantum; si le queda tiempo mayor que 0 vuelve al final con push, si no ha terminado y se apunta su nombre.',
   'function turnos(p,q){var c=p.map(function(x){return [x[0],x[1]]}),r=[];while(c.length){var x=c.shift();x[1]-=q;if(x[1]>0)c.push(x);else r.push(x[0])}return r}',
   ('turnos([["a",5],["b",2],["c",4]],2)', '["b","c","a"]'), ('turnos([],1)', '[]'), ('turnos([["a",1],["b",1]],5)', '["a","b"]'))
ex('Fallos de pagina', 'una funcion fallosFIFO(paginas, marcos) que cuente los fallos de pagina con reemplazo FIFO: si la pagina no esta cargada hay un fallo y, si no queda marco libre, sale la que entro primero',
   'Guarda las paginas cargadas en una lista en orden de entrada. Si no esta la pedida: suma un fallo, quita la primera con shift si ya hay marcos paginas, y mete la nueva con push.',
   'function fallosFIFO(p,m){var c=[],f=0;p.forEach(function(x){if(c.indexOf(x)<0){f++;if(c.length===m)c.shift();c.push(x)}});return f}',
   ('fallosFIFO([1,2,3,4,1,2,5,1,2,3,4,5],3)', '9'), ('fallosFIFO([1,2,3,4,1,2,5,1,2,3,4,5],4)', '10'), ('fallosFIFO([],2)', '0'))
ex('Permisos en letras', 'una funcion permisos(octal) que convierta un texto de tres cifras octales como "754" en "rwxr-xr--"',
   'Cada cifra da tres letras: r si (n & 4), w si (n & 2), x si (n & 1), y "-" en las que falten.',
   'function permisos(o){return o.split("").map(function(c){var n=Number(c);return (n&4?"r":"-")+(n&2?"w":"-")+(n&1?"x":"-")}).join("")}',
   ('permisos("754")', '"rwxr-xr--"'), ('permisos("000")', '"---------"'), ('permisos("777")', '"rwxrwxrwx"'))
ex('Volcado hexadecimal', 'una funcion volcado(bytes) que devuelva una lista de lineas con 4 bytes cada una: la posicion en hexadecimal con 4 cifras, ": ", y los bytes con 2 cifras separados por espacios',
   'Recorre de 4 en 4. Usa toString(16) con padStart(4, "0") para la posicion y padStart(2, "0") para cada byte del trozo.',
   'function volcado(b){var r=[];for(var i=0;i<b.length;i+=4)r.push(i.toString(16).padStart(4,"0")+": "+b.slice(i,i+4).map(function(x){return x.toString(16).padStart(2,"0")}).join(" "));return r}',
   ('volcado([1,2,255,16,9])', '["0000: 01 02 ff 10","0004: 09"]'), ('volcado([])', '[]'))
ex('Leer enteros de bytes', 'una funcion leerU32(bytes, pos) que lea 4 bytes desde pos con el menos importante primero (little endian) y devuelva el entero sin signo',
   'Suma b0 + b1*256 + b2*65536 + b3*16777216. Con << el ultimo byte podria dar un numero negativo, por eso es mejor multiplicar.',
   'function leerU32(b,p){return b[p]+b[p+1]*256+b[p+2]*65536+b[p+3]*16777216}',
   ('leerU32([1,0,0,0],0)', '1'), ('leerU32([9,255,255,255,255],1)', '4294967295'), ('leerU32([120,86,52,18],0)', '305419896'))
ex('Adler 32', 'una funcion adler32(s) para texto ASCII: a empieza en 1 y b en 0; por cada caracter a = (a + codigo) % 65521 y b = (b + a) % 65521; devuelve b * 65536 + a',
   'Recorre el texto con charCodeAt actualizando primero a y despues b. Al final multiplica b por 65536, sin usar <<, para que no salga negativo.',
   'function adler32(s){var a=1,b=0;for(var i=0;i<s.length;i++){a=(a+s.charCodeAt(i))%65521;b=(b+a)%65521}return b*65536+a}',
   ('adler32("Wikipedia")', '300286872'), ('adler32("")', '1'))
ex('Resumen FNV', 'una funcion fnv1a(s) que calcule el FNV-1a de 32 bits de un texto ASCII: h empieza en 2166136261 y, por cada caracter, h = h XOR codigo y despues h = h * 16777619 en 32 bits; devuelve h sin signo',
   'Usa Math.imul(h, 16777619) para multiplicar en 32 bits sin perder cifras, y al final h >>> 0 para quitar el signo.',
   'function fnv1a(s){var h=2166136261;for(var i=0;i<s.length;i++){h=h^s.charCodeAt(i);h=Math.imul(h,16777619)}return h>>>0}',
   ('fnv1a("")', '2166136261'), ('fnv1a("a")', '3826002220'), ('fnv1a("foobar")', '3214735720'))
ex('IP a numero y mascara', 'una funcion mismaRed(ip1, ip2, bits) que diga si dos direcciones IPv4 tienen iguales los primeros bits de la direccion (bits de 0 a 32)',
   'Pasa cada IP a numero: n = n * 256 + parte. Divide las dos entre 2 elevado a (32 - bits) con Math.floor y compara: asi se comparan solo los primeros bits.',
   'function mismaRed(a,b,n){function f(s){return s.split(".").reduce(function(t,x){return t*256+Number(x)},0)}var d=Math.pow(2,32-n);return Math.floor(f(a)/d)===Math.floor(f(b)/d)}',
   ('mismaRed("192.168.1.10","192.168.1.200",24)', 'true'), ('mismaRed("192.168.1.10","192.168.2.10",24)', 'false'), ('mismaRed("10.0.0.1","200.0.0.1",0)', 'true'), ('mismaRed("10.0.0.1","10.0.0.2",32)', 'false'))
# --- Interpretes ---
ex('Maquina de pila', 'una funcion ejecutar(programa) que ejecute instrucciones sobre una pila: ["push", n], ["suma"], ["resta"], ["mult"], ["dup"], ["cambia"] (cambia de orden los dos de arriba), y devuelva la pila al final; la resta es el de abajo menos el de arriba',
   'Recorre las instrucciones. En las de dos valores saca primero b (el de arriba) y despues a, y mete el resultado de a con b.',
   'function ejecutar(p){var s=[];p.forEach(function(i){var a,b;if(i[0]==="push")s.push(i[1]);else if(i[0]==="dup")s.push(s[s.length-1]);else{b=s.pop();a=s.pop();if(i[0]==="suma")s.push(a+b);else if(i[0]==="resta")s.push(a-b);else if(i[0]==="mult")s.push(a*b);else if(i[0]==="cambia"){s.push(b);s.push(a)}}});return s}',
   ('ejecutar([["push",5],["push",3],["resta"],["dup"],["mult"]])', '[4]'), ('ejecutar([["push",1],["push",2],["cambia"]])', '[2,1]'), ('ejecutar([])', '[]'))
ex('Maquina con saltos', 'una funcion maquina(programa) con un registro r que empieza en 0 y un contador c que empieza en 0: ["r", n] suma n a r, ["c", n] suma n a c, ["salta", destino] va a esa instruccion si c es mayor que 0; acaba al salir del programa y devuelve r',
   'Lleva la posicion pc en un while (pc < programa.length). En "salta", si c > 0 pon pc = destino; en todo lo demas suma 1 a pc.',
   'function maquina(p){var r=0,c=0,pc=0;while(pc<p.length){var i=p[pc];if(i[0]==="salta"&&c>0){pc=i[1];continue}if(i[0]==="r")r+=i[1];if(i[0]==="c")c+=i[1];pc++}return r}',
   ('maquina([["c",3],["r",5],["c",-1],["salta",1]])', '15'), ('maquina([["salta",0],["r",2]])', '2'), ('maquina([])', '0'))
ex('Interprete Brainfuck', 'una funcion bf(programa) que ejecute Brainfuck sin entrada (ordenes > < + - . [ ]), con celdas de 0 a 255, y devuelva el texto de salida',
   'Antes de ejecutar, empareja los corchetes con una pila y guarda el destino de cada uno. Al ejecutar, "[" salta a su pareja si la celda es 0 y "]" vuelve a la suya si no es 0. Usa (valor + 256) % 256 al restar.',
   'function bf(p){var s=[],d={},i,m=[0],k=0,o="";for(i=0;i<p.length;i++){if(p[i]==="[")s.push(i);if(p[i]==="]"){var a=s.pop();d[a]=i;d[i]=a}}for(i=0;i<p.length;i++){var c=p[i];if(c===">"){k++;if(m[k]===undefined)m[k]=0}if(c==="<")k--;if(c==="+")m[k]=(m[k]+1)%256;if(c==="-")m[k]=(m[k]+255)%256;if(c===".")o+=String.fromCharCode(m[k]);if(c==="["&&m[k]===0)i=d[i];if(c==="]"&&m[k]!==0)i=d[i]}return o}',
   ('bf("++++++++[>++++++++<-]>+.+.")', '"AB"'), ('bf("")', '""'), ('bf("[.]")', '""'))
ex('Expresiones logicas', 'una funcion logica(texto, valores) que evalue una expresion con palabras separadas por espacios: nombres, "no", "y", "o" (sin parentesis); "no" va antes que "y", e "y" antes que "o"; valores es un objeto con true o false',
   'Parte primero por " o ": basta con que una parte sea verdad. Cada parte se parte por " y ": deben serlo todas. En cada trozo cuenta los "no" del principio y cambia el valor una vez por cada uno.',
   'function logica(t,v){return t.split(" o ").some(function(a){return a.split(" y ").every(function(b){var w=b.split(" "),r=v[w[w.length-1]];for(var i=0;i<w.length-1;i++)r=!r;return r})})}',
   ('logica("a y b o c",{a:true,b:false,c:true})', 'true'), ('logica("no a y b",{a:true,b:true})', 'false'), ('logica("no no a",{a:true})', 'true'), ('logica("a o b",{a:false,b:false})', 'false'))
ex('Contar atomos', 'una funcion atomos(formula) que cuente los atomos de una formula quimica sin parentesis, como "H2O" o "C6H12O6", sumando si un elemento se repite',
   'Cada elemento es una mayuscula y quiza minusculas, y despues quiza un numero. Recorre con indices: lee el simbolo, lee las cifras, y si no hay cifras cuenta 1.',
   'function atomos(f){var o={},i=0;while(i<f.length){var s=f[i++],n="";while(i<f.length&&f[i]>="a"&&f[i]<="z")s+=f[i++];while(i<f.length&&f[i]>="0"&&f[i]<="9")n+=f[i++];o[s]=(o[s]||0)+(n===""?1:Number(n))}return o}',
   ('atomos("H2O")', '{"H":2,"O":1}'), ('atomos("C6H12O6")', '{"C":6,"H":12,"O":6}'), ('atomos("NaCl")', '{"Na":1,"Cl":1}'), ('atomos("CH3COOH")', '{"C":2,"H":4,"O":2}'))
# --- Juegos y simulacion ---
ex('Serpiente', 'una funcion serpiente(cuerpo, direccion, comida) que mueva una casilla: cuerpo es una lista de [x, y] con la cabeza primero, direccion "N", "S", "E" u "O" (N resta 1 a y); si la cabeza nueva cae en la comida crece, si no se quita la cola; devuelve el cuerpo nuevo',
   'Calcula la cabeza nueva y ponla delante con concat. Si sus dos coordenadas no son las de la comida, quita el ultimo con slice(0, -1).',
   'function serpiente(c,d,f){var m={N:[0,-1],S:[0,1],E:[1,0],O:[-1,0]}[d],h=[c[0][0]+m[0],c[0][1]+m[1]],r=[h].concat(c);return h[0]===f[0]&&h[1]===f[1]?r:r.slice(0,-1)}',
   ('serpiente([[2,2],[1,2]],"E",[9,9])', '[[3,2],[2,2]]'), ('serpiente([[2,2],[1,2]],"N",[2,1])', '[[2,1],[2,2],[1,2]]'))
ex('Filas completas de bloques', 'una funcion quitarFilas(tablero) que quite las filas llenas (todo unos) y anada arriba tantas filas de ceros como haya quitado; devuelve [tablero nuevo, filas quitadas]',
   'Quedate con filter con las filas que tienen algun 0. Las quitadas son la diferencia de largo; con unshift pon arriba filas de ceros nuevas.',
   'function quitarFilas(t){var r=t.filter(function(f){return f.indexOf(0)>=0}),n=t.length-r.length;for(var i=0;i<n;i++)r.unshift(t[0].map(function(){return 0}));return [r,n]}',
   ('quitarFilas([[0,1],[1,1],[1,0]])', '[[[0,0],[0,1],[1,0]],1]'), ('quitarFilas([[1,1],[1,1]])', '[[[0,0],[0,0]],2]'), ('quitarFilas([[0,0]])', '[[[0,0]],0]'))
ex('Juego 2048 mover fila', 'una funcion moverFila(fila) que mueva los numeros a la izquierda juntando dos iguales seguidos en su suma (cada uno se junta una sola vez) y rellene con ceros a la derecha',
   'Quita los ceros. Recorre: si el actual es igual al siguiente anade el doble y salta los dos; si no, anade el actual. Rellena con ceros hasta el largo de antes.',
   'function moverFila(f){var a=f.filter(function(x){return x!==0}),r=[];for(var i=0;i<a.length;i++){if(a[i]===a[i+1]){r.push(a[i]*2);i++}else r.push(a[i])}while(r.length<f.length)r.push(0);return r}',
   ('moverFila([2,0,2,4])', '[4,4,0,0]'), ('moverFila([2,2,2,2])', '[4,4,0,0]'), ('moverFila([0,0,0,0])', '[0,0,0,0]'), ('moverFila([4,2,2,0])', '[4,4,0,0]'))
ex('Pistas de Mastermind', 'una funcion pistas(secreto, intento) que devuelva [bien, descolocados]: cuantas letras estan en su sitio y cuantas estan en otro sitio, sin contar ninguna dos veces (los dos textos igual de largos)',
   'Primera pasada: cuenta las que coinciden y guarda las demas del secreto y del intento. Segunda: por cada letra sobrante del intento, si esta entre las sobrantes del secreto, cuenta una y quitala con splice.',
   'function pistas(s,t){var b=0,d=0,x=[],y=[];for(var i=0;i<s.length;i++){if(s[i]===t[i])b++;else{x.push(s[i]);y.push(t[i])}}y.forEach(function(c){var k=x.indexOf(c);if(k>=0){d++;x.splice(k,1)}});return [b,d]}',
   ('pistas("RGBA","RBGN")', '[1,2]'), ('pistas("AABB","BBAA")', '[0,4]'), ('pistas("AAAB","BBBB")', '[1,0]'))
ex('Automata de una fila', 'una funcion automata(celdas, regla) que calcule el paso siguiente de un automata elemental (regla de 0 a 255): con izquierda, centro y derecha forma el numero izquierda*4 + centro*2 + derecha, y la celda nueva es ese bit de la regla; fuera de los bordes hay ceros',
   'Para cada celda calcula el numero de 0 a 7 y saca su bit con (regla >> numero) & 1. Usa (celdas[i - 1] || 0) para los bordes.',
   'function automata(c,r){return c.map(function(v,i){var n=(c[i-1]||0)*4+v*2+(c[i+1]||0);return (r>>n)&1})}',
   ('automata([0,0,1,0,0],90)', '[0,1,0,1,0]'), ('automata([0,0,1,0,0],30)', '[0,1,1,1,0]'), ('automata([1],0)', '[0]'))
ex('Jugadas de Nim', 'una funcion jugadaNim(montones) que devuelva [monton, cuantas] para ganar al Nim (pierde quien no puede jugar): deja en 0 el XOR de todos los montones con el primer monton que sirva; si el XOR ya es 0 devuelve null',
   'Calcula x, el XOR de todos. Para cada monton m, el tamano al que debe quedar es m ^ x; si es menor que m, quita m - (m ^ x).',
   'function jugadaNim(m){var x=0;m.forEach(function(v){x^=v});if(x===0)return null;for(var i=0;i<m.length;i++){var q=m[i]^x;if(q<m[i])return [i,m[i]-q]}return null}',
   ('jugadaNim([3,4,5])', '[0,2]'), ('jugadaNim([1,1])', 'null'), ('jugadaNim([0,7])', '[1,7]'))
# --- Clases y programas ---
ex('Clase Almacen con transacciones', 'una clase Almacen con poner(clave, valor), leer(clave) (undefined si no esta), empezar() que abre una transaccion, deshacer() que vuelve a como estaba al empezar la ultima, y aceptar() que la cierra conservando los cambios',
   'Guarda los datos en un objeto y una pila de copias. empezar mete una copia con Object.assign({}, datos), deshacer recupera la de arriba con pop, y aceptar solo hace pop.',
   'class Almacen{constructor(){this.d={};this.p=[]}poner(k,v){this.d[k]=v}leer(k){return this.d[k]}empezar(){this.p.push(Object.assign({},this.d))}deshacer(){if(this.p.length)this.d=this.p.pop()}aceptar(){this.p.pop()}}',
   ('(function(){var a=new Almacen();a.poner("x",1);a.empezar();a.poner("x",2);a.deshacer();return a.leer("x")})()', '1'),
   ('(function(){var a=new Almacen();a.empezar();a.poner("x",5);a.empezar();a.poner("x",6);a.aceptar();var m=a.leer("x");a.deshacer();return [m,a.leer("x")===undefined]})()', '[6,true]'))
ex('Clase Limitador', 'una clase Limitador(maximo, ventana) con permitir(t) que reciba el tiempo t en milisegundos (nunca decrece) y devuelva true si en los ultimos ventana milisegundos (tiempos mayores que t - ventana) se han permitido menos de maximo; solo apunta las permitidas',
   'Guarda los tiempos permitidos. Al llegar t quita del principio los que sean <= t - ventana; si quedan menos de maximo, apunta t y devuelve true.',
   'class Limitador{constructor(m,v){this.m=m;this.v=v;this.t=[]}permitir(t){while(this.t.length&&this.t[0]<=t-this.v)this.t.shift();if(this.t.length<this.m){this.t.push(t);return true}return false}}',
   ('(function(){var l=new Limitador(2,100);return [0,10,20,100,105,110].map(function(t){return l.permitir(t)})})()', '[true,true,false,true,false,true]'))
ex('Clase Matriz dispersa', 'una clase Dispersa con poner(f, c, v), leer(f, c) (0 si no hay nada) y cuantos() que diga cuantas casillas distintas de 0 guarda; poner un 0 borra la casilla',
   'Guarda en un objeto con la clave f + "," + c. Al poner 0 usa delete, y cuantos es Object.keys(objeto).length.',
   'class Dispersa{constructor(){this.d={}}poner(f,c,v){var k=f+","+c;if(v===0)delete this.d[k];else this.d[k]=v}leer(f,c){return this.d[f+","+c]||0}cuantos(){return Object.keys(this.d).length}}',
   ('(function(){var m=new Dispersa();m.poner(1,2,5);m.poner(9,9,1);m.poner(9,9,0);return [m.leer(1,2),m.leer(0,0),m.cuantos()]})()', '[5,0,1]'))
ex('Clase Texto editable', 'una clase Editor con escribir(s), que inserta s donde esta el cursor y lo deja detras; borrar(), que quita la letra anterior al cursor; mover(n), que mueve el cursor n posiciones (negativo a la izquierda) sin salirse; y ver(), que devuelve el texto con "|" en el cursor',
   'Guarda el texto y la posicion. Insertar es texto.slice(0, pos) + s + texto.slice(pos). Al mover limita con Math.max(0, Math.min(largo, pos + n)). Borrar no hace nada con el cursor al principio.',
   'class Editor{constructor(){this.t="";this.p=0}escribir(s){this.t=this.t.slice(0,this.p)+s+this.t.slice(this.p);this.p+=s.length}borrar(){if(this.p>0){this.t=this.t.slice(0,this.p-1)+this.t.slice(this.p);this.p--}}mover(n){this.p=Math.max(0,Math.min(this.t.length,this.p+n))}ver(){return this.t.slice(0,this.p)+"|"+this.t.slice(this.p)}}',
   ('(function(){var e=new Editor();e.escribir("hola");e.mover(-2);e.borrar();e.escribir("XY");return e.ver()})()', '"hXY|la"'),
   ('(function(){var e=new Editor();e.borrar();e.mover(5);return e.ver()})()', '"|"'))
ex('Clase Tuberia', 'una funcion tuberia(valor) que devuelva un objeto con pasar(f), que aplica f al valor y devuelve otra tuberia para poder encadenar, y valor(), que da el resultado',
   'pasar devuelve tuberia(f(valor)), es decir, un objeto nuevo; asi la tuberia de antes no cambia.',
   'function tuberia(v){return {pasar:function(f){return tuberia(f(v))},valor:function(){return v}}}',
   ('tuberia(3).pasar(function(x){return x+1}).pasar(function(x){return x*2}).valor()', '8'), ('(function(){var a=tuberia(1);a.pasar(function(x){return x+9});return a.valor()})()', '1'))
ex('Orden de compilacion', 'una funcion compilar(dependencias, objetivo) que reciba un objeto con la lista de dependencias de cada archivo y devuelva en que orden hay que compilar para llegar a objetivo: cada dependencia antes (en el orden de su lista) y sin repetir',
   'Funcion recursiva visitar(x): si ya esta visto sal; marcalo, visita todas sus dependencias y despues anade x a la lista. Usa (dependencias[x] || []) para los que no tienen.',
   'function compilar(d,o){var r=[],v={};function f(x){if(v[x])return;v[x]=true;(d[x]||[]).forEach(f);r.push(x)}f(o);return r}',
   ('compilar({app:["red","video"],red:["base"],video:["base"]},"app")', '["base","red","video","app"]'), ('compilar({},"solo")', '["solo"]'))
ex('Detectar dependencias en circulo', 'una funcion hayCirculo(dependencias) que diga si en el objeto de dependencias algun archivo acaba dependiendo de si mismo',
   'Recorrido en profundidad con tres estados: sin ver, en curso y terminado. Si al visitar llegas a uno que esta en curso, hay circulo. Al acabar sus dependencias pasa a terminado.',
   'function hayCirculo(d){var e={};function f(x){if(e[x]===1)return true;if(e[x]===2)return false;e[x]=1;if((d[x]||[]).some(f))return true;e[x]=2;return false}return Object.keys(d).some(f)}',
   ('hayCirculo({a:["b"],b:["c"],c:["a"]})', 'true'), ('hayCirculo({a:["b","c"],b:["c"],c:[]})', 'false'), ('hayCirculo({a:["a"]})', 'true'), ('hayCirculo({})', 'false'))

def main():
    from types import SimpleNamespace
    src = (Path(__file__).parent / 'apuntes_ejercicios9.py').read_text(encoding='utf-8')
    ns = {}; exec(src[src.index('WHY = '):src.index("out, bad = ''")], ns)      # the same layout and heading as level 9
    old = set()
    for f in ['ejercicios.txt'] + [f'ejercicios{i}.txt' for i in range(2, 10)] + ['programas_c.txt', 'programas_qb.txt']:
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
    (O / 'ejercicios10.txt').write_text('\n'.join(lst) + '\n', encoding='utf-8', newline='\n')
    (O / 'apuntes_ejercicios10.txt').write_text(notes, encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios y apuntes comprobados con Node.js;', sum(len(x) + 1 for x in lst), 'y', len(notes), 'bytes')
if __name__ == '__main__': main()
