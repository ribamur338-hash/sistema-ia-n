# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 4 programming exercises for the AI's programmer (2026-11-25, user: "entonces le pondras mas"). Same format as
ejercicios3.py: title, task (Spanish, after "Escribe en JavaScript "), test (prints OK or FALLO with what came out) and a
reference solution checked here with Node.js before it goes to the HP. None repeats a title of levels 1-3.
  ejercicios4.py   (writes salida/ejercicios4.txt: title<TAB>task<TAB>test)"""
import json, subprocess, sys
from pathlib import Path
O = Path(__file__).resolve().parent / 'salida'
def T(*cases):
    parts = []
    for expr, exp in cases:
        parts.append(f'[{json.dumps(expr)},function(){{return {expr}}},{json.dumps(exp)}]')
    pre = CODIGOS if any('codigos(' in e for e, _ in cases) else ''
    return (pre + 'var c=[' + ','.join(parts) + '],m=[];c.forEach(function(x){var g;try{g=JSON.stringify(x[1]())}catch(e){g="ERROR "+e}'
            'if(g!==x[2])m.push(x[0]+" debia dar "+x[2]+" y dio "+g)});console.log(m.length?"FALLO "+m.join("; "):"OK")')
E = []
def ex(title, task, sol, *cases): E.append((title, task, T(*cases), sol))
CODIGOS = 'function codigos(t){return Array.from(t).map(function(c){return c.codePointAt(0)})};'

ex('Fusionar intervalos', 'una funcion fusionarIntervalos(lista) que reciba intervalos [inicio, fin] en cualquier orden y devuelva los que se solapan o se tocan fusionados, ordenados por inicio',
   'function fusionarIntervalos(l){var s=l.map(function(x){return x.slice()}).sort(function(a,b){return a[0]-b[0]}),r=[];s.forEach(function(x){var u=r[r.length-1];if(u&&x[0]<=u[1])u[1]=Math.max(u[1],x[1]);else r.push(x)});return r}',
   ('fusionarIntervalos([[8,10],[1,3],[2,6]])', '[[1,6],[8,10]]'), ('fusionarIntervalos([[1,4],[4,5]])', '[[1,5]]'), ('fusionarIntervalos([])', '[]'))
ex('Rotar matriz', 'una funcion rotarMatriz(m) que devuelva la matriz cuadrada girada 90 grados en el sentido de las agujas del reloj, sin cambiar la original',
   'function rotarMatriz(m){var n=m.length;return m.map(function(_,i){return m.map(function(f,j){return m[n-1-j][i]})})}',
   ('rotarMatriz([[1,2],[3,4]])', '[[3,1],[4,2]]'), ('rotarMatriz([[1,2,3],[4,5,6],[7,8,9]])', '[[7,4,1],[8,5,2],[9,6,3]]'), ('rotarMatriz([])', '[]'))
ex('Multiplicar textos numericos', 'una funcion multiplicarTextos(a, b) que multiplique dos numeros enteros no negativos escritos como texto (pueden tener muchas cifras) y devuelva el resultado como texto, sin usar BigInt',
   'function multiplicarTextos(a,b){var r=new Array(a.length+b.length).fill(0);for(var i=a.length-1;i>=0;i--)for(var j=b.length-1;j>=0;j--){var p=(+a[i])*(+b[j])+r[i+j+1];r[i+j+1]=p%10;r[i+j]+=Math.floor(p/10)}var s=r.join("").replace(/^0+/,"");return s||"0"}',
   ('multiplicarTextos("123","456")', '"56088"'), ('multiplicarTextos("0","999")', '"0"'), ('multiplicarTextos("99999999999","99999999999")', '"9999999999800000000001"'))
ex('Raiz entera', 'una funcion raizEntera(n) que devuelva la parte entera de la raiz cuadrada de un entero n >= 0, sin usar Math.sqrt ni potencias',
   'function raizEntera(n){var a=0,b=n;while(a<b){var m=Math.ceil((a+b)/2);if(m*m<=n)a=m;else b=m-1}return a}',
   ('raizEntera(0)', '0'), ('raizEntera(15)', '3'), ('raizEntera(16)', '4'), ('raizEntera(1000000)', '1000'))
ex('Cambiar de base', 'una funcion cambiarBase(texto, desde, hasta) que pase un numero entero no negativo escrito en la base desde (2 a 36, cifras 0-9 y letras a-z) a la base hasta, en minusculas, sin usar parseInt ni toString con base',
   'function cambiarBase(t,d,h){var c="0123456789abcdefghijklmnopqrstuvwxyz",v=0;t.toLowerCase().split("").forEach(function(x){v=v*d+c.indexOf(x)});if(!v)return "0";var r="";while(v){r=c[v%h]+r;v=Math.floor(v/h)}return r}',
   ('cambiarBase("ff",16,2)', '"11111111"'), ('cambiarBase("1010",2,10)', '"10"'), ('cambiarBase("0",10,7)', '"0"'), ('cambiarBase("ZZ",36,10)', '"1295"'))
ex('Generar parentesis', 'una funcion generarParentesis(n) que devuelva todas las combinaciones bien formadas de n parejas de parentesis, ordenadas alfabeticamente',
   'function generarParentesis(n){var r=[];function g(s,a,c){if(s.length===2*n){r.push(s);return}if(a<n)g(s+"(",a+1,c);if(c<a)g(s+")",a,c+1)}g("",0,0);return r.sort()}',
   ('generarParentesis(1)', '["()"]'), ('generarParentesis(3)', '["((()))","(()())","(())()","()(())","()()()"]'), ('generarParentesis(0)', '[""]'))
ex('Combinaciones', 'una funcion combinaciones(lista, k) que devuelva todas las formas de elegir k elementos de la lista sin importar el orden, cada una en el orden de la lista y en orden de aparicion',
   'function combinaciones(l,k){var r=[];function g(i,a){if(a.length===k){r.push(a.slice());return}for(var j=i;j<l.length;j++){a.push(l[j]);g(j+1,a);a.pop()}}g(0,[]);return r}',
   ('combinaciones([1,2,3,4],2)', '[[1,2],[1,3],[1,4],[2,3],[2,4],[3,4]]'), ('combinaciones(["a","b"],0)', '[[]]'), ('combinaciones([1],2)', '[]'))
ex('Hay suma', 'una funcion haySuma(lista, objetivo) que diga si algun grupo de numeros enteros positivos de la lista (cada uno usado como mucho una vez) suma exactamente el objetivo',
   'function haySuma(l,o){var p=[true];for(var i=1;i<=o;i++)p.push(false);l.forEach(function(x){for(var s=o;s>=x;s--)if(p[s-x])p[s]=true});return p[o]}',
   ('haySuma([3,34,4,12,5,2],9)', 'true'), ('haySuma([3,34,4,12,5,2],30)', 'false'), ('haySuma([],0)', 'true'))
ex('Sopa de letras', 'una funcion buscarPalabra(tablero, palabra) que diga si la palabra se puede formar en el tablero (lista de textos de igual longitud) pasando de una letra a otra vecina en horizontal o vertical, sin usar la misma casilla dos veces',
   'function buscarPalabra(t,p){var f=t.length,c=f?t[0].length:0,u={};function g(i,j,k){if(k===p.length)return true;if(i<0||j<0||i>=f||j>=c||u[i+","+j]||t[i][j]!==p[k])return false;u[i+","+j]=1;var ok=g(i+1,j,k+1)||g(i-1,j,k+1)||g(i,j+1,k+1)||g(i,j-1,k+1);delete u[i+","+j];return ok}for(var i=0;i<f;i++)for(var j=0;j<c;j++)if(g(i,j,0))return true;return false}',
   ('buscarPalabra(["abce","sfcs","adee"],"abcced")', 'true'), ('buscarPalabra(["abce","sfcs","adee"],"see")', 'true'), ('buscarPalabra(["abce","sfcs","adee"],"abcb")', 'false'))
ex('Salir del laberinto', 'una funcion salidaLaberinto(mapa) que reciba una lista de textos con # para las paredes, . para el suelo, S para la salida y F para el final, y devuelva el menor numero de pasos (arriba, abajo, izquierda o derecha) de S a F, o -1 si no se puede',
   'function salidaLaberinto(m){var q=[],v={};m.forEach(function(f,i){var j=f.indexOf("S");if(j>=0){q.push([i,j,0]);v[i+","+j]=1}});while(q.length){var x=q.shift();if(m[x[0]][x[1]]==="F")return x[2];[[1,0],[-1,0],[0,1],[0,-1]].forEach(function(d){var i=x[0]+d[0],j=x[1]+d[1];if(i>=0&&i<m.length&&j>=0&&j<m[i].length&&m[i][j]!=="#"&&!v[i+","+j]){v[i+","+j]=1;q.push([i,j,x[2]+1])}})}return -1}',
   ('salidaLaberinto(["S.#","..#","#.F"])', '4'), ('salidaLaberinto(["S#F"])', '-1'), ('salidaLaberinto(["SF"])', '1'))
ex('Tiene ciclo', 'una funcion tieneCiclo(grafo) que diga si un grafo dirigido, dado como objeto {nodo: [nodos a los que apunta]}, tiene algun ciclo',
   'function tieneCiclo(g){var e={};function v(n){if(e[n]===1)return true;if(e[n]===2)return false;e[n]=1;var r=(g[n]||[]).some(v);e[n]=2;return r}return Object.keys(g).some(v)}',
   ('tieneCiclo({a:["b"],b:["c"],c:["a"]})', 'true'), ('tieneCiclo({a:["b","c"],b:["c"],c:[]})', 'false'), ('tieneCiclo({a:["a"]})', 'true'), ('tieneCiclo({})', 'false'))
ex('Camino con pesos', 'una funcion caminoMinimo(grafo, desde, hasta) que devuelva la menor suma de pesos para ir de un nodo a otro en un grafo dado como objeto {nodo: {vecino: peso}} con pesos positivos, o -1 si no hay camino (algoritmo de Dijkstra)',
   'function caminoMinimo(g,a,b){var d={},h={};d[a]=0;while(true){var u=null;for(var k in d)if(!h[k]&&(u===null||d[k]<d[u]))u=k;if(u===null)return -1;if(u===b)return d[u];h[u]=1;var w=g[u]||{};for(var v in w)if(d[v]===undefined||d[u]+w[v]<d[v])d[v]=d[u]+w[v]}}',
   ('caminoMinimo({A:{B:4,C:1},C:{B:2,D:7},B:{D:1}},"A","D")', '4'), ('caminoMinimo({A:{B:1}},"B","A")', '-1'), ('caminoMinimo({A:{}},"A","A")', '0'))
ex('Saltos de caballo', 'una funcion saltosCaballo(desde, hasta) que devuelva el menor numero de saltos de un caballo de ajedrez entre dos casillas escritas como "a1" a "h8"',
   'function saltosCaballo(a,b){function p(s){return [s.charCodeAt(0)-97,+s[1]-1]}var q=[p(a).concat(0)],f=p(b),v={};v[a]=1;while(q.length){var x=q.shift();if(x[0]===f[0]&&x[1]===f[1])return x[2];[[1,2],[2,1],[-1,2],[-2,1],[1,-2],[2,-1],[-1,-2],[-2,-1]].forEach(function(d){var i=x[0]+d[0],j=x[1]+d[1];if(i>=0&&i<8&&j>=0&&j<8&&!v[i+","+j]){v[i+","+j]=1;q.push([i,j,x[2]+1])}})}}',
   ('saltosCaballo("a1","h8")', '6'), ('saltosCaballo("a1","b3")', '1'), ('saltosCaballo("d4","d4")', '0'))
ex('Arbol de prefijos', 'una clase Trie con los metodos insertar(palabra), contiene(palabra) que diga si esa palabra exacta se inserto, y empiezanPor(prefijo) que devuelva las palabras insertadas que empiezan asi, ordenadas alfabeticamente',
   'class Trie{constructor(){this.r={}}insertar(p){var n=this.r;for(var c of p)n=n[c]=n[c]||{};n.$=1}contiene(p){var n=this.r;for(var c of p){n=n[c];if(!n)return false}return !!n.$}empiezanPor(p){var n=this.r;for(var c of p){n=n[c];if(!n)return []}var r=[];(function g(n,s){if(n.$)r.push(s);Object.keys(n).forEach(function(k){if(k!=="$")g(n[k],s+k)})})(n,p);return r.sort()}}',
   ('(function(){var t=new Trie();["casa","caso","cosa","ca"].forEach(function(w){t.insertar(w)});return [t.contiene("cas"),t.contiene("casa"),t.empiezanPor("cas"),t.empiezanPor("x")]})()', '[false,true,["casa","caso"],[]]'))
ex('Profundidad de arbol', 'una funcion profundidad(arbol) que devuelva cuantos niveles tiene un arbol dado como objeto {valor, hijos: [arboles]} (un arbol sin hijos tiene 1 nivel; null tiene 0)',
   'function profundidad(a){if(!a)return 0;return 1+Math.max.apply(null,[0].concat((a.hijos||[]).map(profundidad)))}',
   ('profundidad({valor:1,hijos:[{valor:2,hijos:[{valor:3,hijos:[]}]},{valor:4,hijos:[]}]})', '3'), ('profundidad({valor:1,hijos:[]})', '1'), ('profundidad(null)', '0'))
ex('Ordenar con monticulo', 'una funcion ordenarMonticulo(lista) que devuelva los numeros ordenados de menor a mayor usando un monticulo, sin usar sort y sin cambiar la lista original',
   'function ordenarMonticulo(l){var a=l.slice(),n=a.length;function b(i,n){while(true){var m=i,x=2*i+1,y=x+1;if(x<n&&a[x]>a[m])m=x;if(y<n&&a[y]>a[m])m=y;if(m===i)return;var t=a[i];a[i]=a[m];a[m]=t;i=m}}for(var i=(n>>1)-1;i>=0;i--)b(i,n);for(var e=n-1;e>0;e--){var t=a[0];a[0]=a[e];a[e]=t;b(0,e)}return a}',
   ('ordenarMonticulo([5,2,9,1,5,6])', '[1,2,5,5,6,9]'), ('ordenarMonticulo([])', '[]'), ('ordenarMonticulo([-3,10,0])', '[-3,0,10]'))
ex('Sumar fracciones', 'una funcion sumarFracciones(a, b) que sume dos fracciones escritas como "1/2" y devuelva el resultado simplificado como texto "n/d" (con d positivo; si el resultado es entero, solo el numero)',
   'function sumarFracciones(a,b){function p(s){return s.split("/").map(Number)}function m(x,y){return y?m(y,x%y):Math.abs(x)}var x=p(a),y=p(b),n=x[0]*y[1]+y[0]*x[1],d=x[1]*y[1];if(d<0){n=-n;d=-d}var g=m(n,d)||1;n/=g;d/=g;return d===1?String(n):n+"/"+d}',
   ('sumarFracciones("1/2","1/3")', '"5/6"'), ('sumarFracciones("1/4","3/4")', '"1"'), ('sumarFracciones("-1/2","1/6")', '"-1/3"'))
ex('Multiplicar polinomios', 'una funcion multiplicarPolinomios(a, b) que multiplique dos polinomios dados como listas de coeficientes empezando por el termino independiente ([1,2] es 1+2x)',
   'function multiplicarPolinomios(a,b){if(!a.length||!b.length)return [];var r=new Array(a.length+b.length-1).fill(0);a.forEach(function(x,i){b.forEach(function(y,j){r[i+j]+=x*y})});return r}',
   ('multiplicarPolinomios([1,1],[1,-1])', '[1,0,-1]'), ('multiplicarPolinomios([2],[3,4])', '[6,8]'), ('multiplicarPolinomios([1,2,3],[0,1])', '[0,1,2,3]'))
ex('Sumar dias', 'una funcion sumarDias(fecha, n) que sume n dias (puede ser negativo) a una fecha "AAAA-MM-DD" teniendo en cuenta los bisiestos y devuelva la nueva fecha igual escrita, sin usar Date',
   'function sumarDias(f,n){var p=f.split("-").map(Number),y=p[0],m=p[1],d=p[2];function L(y,m){return [31,(y%4===0&&y%100!==0)||y%400===0?29:28,31,30,31,30,31,31,30,31,30,31][m-1]}while(n>0){d++;n--;if(d>L(y,m)){d=1;m++;if(m>12){m=1;y++}}}while(n<0){d--;n++;if(d<1){m--;if(m<1){m=12;y--}d=L(y,m)}}function z(x){return (x<10?"0":"")+x}return y+"-"+z(m)+"-"+z(d)}',
   ('sumarDias("2024-02-28",2)', '"2024-03-01"'), ('sumarDias("2023-12-31",1)', '"2024-01-01"'), ('sumarDias("2024-03-01",-1)', '"2024-02-29"'), ('sumarDias("1900-02-28",1)', '"1900-03-01"'))
ex('Formato de miles', 'una funcion formatoEspanol(numero) que escriba el numero con dos decimales, coma decimal y punto cada tres cifras, por ejemplo 1234567.891 da "1.234.567,89" (los negativos llevan - delante)',
   'function formatoEspanol(x){var s=Math.abs(x).toFixed(2).split("."),e=s[0].replace(/\\B(?=(\\d{3})+(?!\\d))/g,".");return (x<0?"-":"")+e+","+s[1]}',
   ('formatoEspanol(1234567.891)', '"1.234.567,89"'), ('formatoEspanol(0)', '"0,00"'), ('formatoEspanol(-1000)', '"-1.000,00"'), ('formatoEspanol(999.5)', '"999,50"'))
ex('Escapar HTML', 'una funcion escaparHtml(texto) que cambie & < > " y \' por &amp; &lt; &gt; &quot; y &#39;',
   'function escaparHtml(t){return t.replace(/[&<>"\']/g,function(c){return {"&":"&amp;","<":"&lt;",">":"&gt;","\\"":"&quot;","\'":"&#39;"}[c]})}',
   ('escaparHtml("<a href=\\"x\\">Tom & Jerry</a>")', '"&lt;a href=&quot;x&quot;&gt;Tom &amp; Jerry&lt;/a&gt;"'), ('escaparHtml("l\'agua")', '"l&#39;agua"'), ('escaparHtml("")', '""'))
ex('Leer consulta', 'una funcion leerConsulta(texto) que lea una consulta de URL como "a=1&b=hola%20mundo" y devuelva un objeto con los valores decodificados (+ es un espacio); si una clave sale varias veces, su valor es la lista de valores',
   'function leerConsulta(t){var o={};t.split("&").filter(Boolean).forEach(function(p){var i=p.indexOf("="),k=decodeURIComponent((i<0?p:p.slice(0,i)).replace(/\\+/g," ")),v=i<0?"":decodeURIComponent(p.slice(i+1).replace(/\\+/g," "));if(k in o)o[k]=[].concat(o[k],v);else o[k]=v});return o}',
   ('leerConsulta("a=1&b=hola%20mundo&a=2")', '{"a":["1","2"],"b":"hola mundo"}'), ('leerConsulta("x=1+2&y")', '{"x":"1 2","y":""}'), ('leerConsulta("")', '{}'))
ex('Pequeno interprete', 'una funcion interpretar(programa) que ejecute una lista de instrucciones sobre registros que empiezan en 0: "pon X V" (X vale V), "suma X V", "resta X V" y "salta X N" (si X no es 0, salta N instrucciones desde esta, N puede ser negativo); V puede ser un numero o un registro. Devuelve un objeto con los registros usados',
   'function interpretar(p){var r={},i=0;function v(x){return /^-?\\d+$/.test(x)?+x:(r[x]||0)}while(i>=0&&i<p.length){var t=p[i].split(" "),x=t[1];if(!(x in r))r[x]=0;if(t[0]==="pon")r[x]=v(t[2]);else if(t[0]==="suma")r[x]+=v(t[2]);else if(t[0]==="resta")r[x]-=v(t[2]);else if(t[0]==="salta"&&r[x]!==0){i+=v(t[2]);continue}i++}return r}',
   ('interpretar(["pon a 3","pon b 0","suma b 2","resta a 1","salta a -2"])', '{"a":0,"b":6}'), ('interpretar(["pon x 5","pon y x","suma y y"])', '{"x":5,"y":10}'), ('interpretar([])', '{}'))
ex('Tabla de texto', 'una funcion tabla(filas) que reciba una lista de filas (listas de textos) y devuelva un texto con una fila por linea y cada columna rellenada con espacios hasta la anchura de su texto mas largo, con un espacio entre columnas y sin espacios al final de las lineas',
   'function tabla(f){var w=[];f.forEach(function(r){r.forEach(function(c,i){w[i]=Math.max(w[i]||0,c.length)})});return f.map(function(r){return r.map(function(c,i){return c+" ".repeat(w[i]-c.length)}).join(" ").replace(/ +$/,"")}).join("\\n")}',
   ('tabla([["a","bb"],["ccc","d"]])', '"a   bb\\nccc d"'), ('tabla([["nombre","edad"],["Ana","7"]])', '"nombre edad\\nAna    7"'), ('tabla([])', '""'))
ex('Agrupar anagramas', 'una funcion agruparAnagramas(palabras) que junte las palabras que tienen las mismas letras, con los grupos en el orden en que aparece su primera palabra y las palabras en su orden',
   'function agruparAnagramas(p){var o={},r=[];p.forEach(function(w){var k=w.split("").sort().join("");if(!o[k]){o[k]=[];r.push(o[k])}o[k].push(w)});return r}',
   ('agruparAnagramas(["amor","sol","roma","los","mora","pan"])', '[["amor","roma","mora"],["sol","los"],["pan"]]'), ('agruparAnagramas([])', '[]'))
ex('Contar inversiones', 'una funcion contarInversiones(lista) que cuente las parejas de posiciones i < j con lista[i] > lista[j], de forma eficiente para listas largas',
   'function contarInversiones(l){var c=0;function s(a){if(a.length<2)return a;var m=a.length>>1,x=s(a.slice(0,m)),y=s(a.slice(m)),r=[],i=0,j=0;while(i<x.length&&j<y.length){if(x[i]<=y[j])r.push(x[i++]);else{c+=x.length-i;r.push(y[j++])}}return r.concat(x.slice(i),y.slice(j))}s(l);return c}',
   ('contarInversiones([2,4,1,3,5])', '3'), ('contarInversiones([5,4,3,2,1])', '10'), ('contarInversiones([])', '0'), ('contarInversiones(Array.from({length:20000},function(_,i){return 20000-i}))', '199990000'))
ex('Producto maximo seguido', 'una funcion productoMaximo(lista) que devuelva el mayor producto de un trozo seguido (no vacio) de la lista de enteros',
   'function productoMaximo(l){var a=l[0],b=l[0],r=l[0];for(var i=1;i<l.length;i++){var x=l[i],p=a*x,q=b*x;a=Math.max(x,p,q);b=Math.min(x,p,q);r=Math.max(r,a)}return r}',
   ('productoMaximo([2,3,-2,4])', '6'), ('productoMaximo([-2,0,-1])', '0'), ('productoMaximo([-2,3,-4])', '24'), ('productoMaximo([-5])', '-5'))
ex('Agua atrapada', 'una funcion aguaAtrapada(alturas) que calcule cuantas unidades de agua quedan retenidas entre las barras de esas alturas despues de llover',
   'function aguaAtrapada(h){var i=0,j=h.length-1,a=0,b=0,r=0;while(i<j){if(h[i]<h[j]){a=Math.max(a,h[i]);r+=a-h[i];i++}else{b=Math.max(b,h[j]);r+=b-h[j];j--}}return r}',
   ('aguaAtrapada([0,1,0,2,1,0,1,3,2,1,2,1])', '6'), ('aguaAtrapada([4,2,0,3,2,5])', '9'), ('aguaAtrapada([])', '0'))
ex('Currificar', 'una funcion currificar(f) que devuelva una version de f que se puede llamar con sus argumentos de uno en uno o en grupos, hasta completar f.length argumentos',
   'function currificar(f){return function g(){var a=Array.prototype.slice.call(arguments);if(a.length>=f.length)return f.apply(null,a);return function(){return g.apply(null,a.concat(Array.prototype.slice.call(arguments)))}}}',
   ('currificar(function(a,b,c){return a+b+c})(1)(2)(3)', '6'), ('currificar(function(a,b,c){return a*b*c})(2,3)(4)', '24'), ('currificar(function(a,b){return a-b})(10,4)', '6'))
ex('CRC32', 'una funcion crc32(texto) que calcule el CRC-32 (el de ZIP, polinomio 0xEDB88320) de un texto ASCII y lo devuelva como numero sin signo',
   'function crc32(t){var c=0xFFFFFFFF;for(var i=0;i<t.length;i++){c^=t.charCodeAt(i);for(var k=0;k<8;k++)c=c&1?(c>>>1)^0xEDB88320:c>>>1}return (c^0xFFFFFFFF)>>>0}',
   ('crc32("")', '0'), ('crc32("a")', '3904355907'), ('crc32("The quick brown fox jumps over the lazy dog")', '1095738169'))
ex('A UTF-8', 'una funcion aUtf8(texto) que devuelva la lista de bytes UTF-8 del texto (incluidos caracteres de 2, 3 y 4 bytes), sin usar TextEncoder ni encodeURIComponent',
   'function aUtf8(t){var r=[];for(var ch of t){var c=ch.codePointAt(0);if(c<128)r.push(c);else if(c<2048)r.push(192|c>>6,128|c&63);else if(c<65536)r.push(224|c>>12,128|c>>6&63,128|c&63);else r.push(240|c>>18,128|c>>12&63,128|c>>6&63,128|c&63)}return r}',
   ('aUtf8("aN")', '[97,78]'), ('aUtf8("\\u00f1")', '[195,177]'), ('aUtf8("\\u20ac")', '[226,130,172]'), ('aUtf8("\\ud83d\\ude00")', '[240,159,152,128]'))
ex('Desde UTF-8', 'una funcion deUtf8(bytes) que convierta una lista de bytes UTF-8 en texto, sin usar TextDecoder ni decodeURIComponent',
   'function deUtf8(b){var r="",i=0;while(i<b.length){var x=b[i],c,n;if(x<128){c=x;n=0}else if(x<224){c=x&31;n=1}else if(x<240){c=x&15;n=2}else{c=x&7;n=3}for(var k=1;k<=n;k++)c=c<<6|b[i+k]&63;r+=String.fromCodePoint(c);i+=n+1}return r}',
   ('codigos(deUtf8([195,177,97]))', '[241,97]'), ('codigos(deUtf8([226,130,172]))', '[8364]'), ('codigos(deUtf8([240,159,152,128]))', '[128512]'), ('deUtf8([])', '""'))
ex('Patron con punto y asterisco', 'una funcion coincide(patron, texto) que diga si el texto entero encaja con el patron, donde . vale por cualquier caracter y * repite cero o mas veces el caracter anterior, sin usar RegExp',
   'function coincide(p,t){var m={};function g(i,j){var k=i+","+j;if(k in m)return m[k];var r;if(i===p.length)r=j===t.length;else{var f=j<t.length&&(p[i]===t[j]||p[i]===".");if(p[i+1]==="*")r=g(i+2,j)||(f&&g(i,j+1));else r=f&&g(i+1,j+1)}return m[k]=r}return g(0,0)}',
   ('coincide("a*b","aaab")', 'true'), ('coincide("c*a.b","ab")', 'false'), ('coincide(".*","cualquiera")', 'true'), ('coincide("a.c","abd")', 'false'))
ex('Comodines', 'una funcion comodin(patron, nombre) que diga si un nombre de archivo encaja con el patron, donde * vale por cualquier cantidad de caracteres (tambien ninguno) y ? por uno solo, sin usar RegExp',
   'function comodin(p,s){var i=0,j=0,e=-1,m=0;while(j<s.length){if(i<p.length&&(p[i]==="?"||p[i]===s[j])){i++;j++}else if(i<p.length&&p[i]==="*"){e=i++;m=j}else if(e>=0){i=e+1;j=++m}else return false}while(p[i]==="*")i++;return i===p.length}',
   ('comodin("*.txt","nota.txt")', 'true'), ('comodin("*.txt","nota.txt.bak")', 'false'), ('comodin("fo?o*","foto2024.jpg")', 'true'), ('comodin("*","")', 'true'))
ex('Ordenar versiones', 'una funcion ordenarVersiones(lista) que ordene numeros de version como "1.10" o "1.2.1" de menor a mayor comparando cada parte como numero (una version con menos partes, si coincide en las que tiene, va antes)',
   'function ordenarVersiones(l){return l.slice().sort(function(a,b){var x=a.split(".").map(Number),y=b.split(".").map(Number);for(var i=0;i<Math.min(x.length,y.length);i++)if(x[i]!==y[i])return x[i]-y[i];return x.length-y.length})}',
   ('ordenarVersiones(["1.10","1.2","1.2.1","0.9"])', '["0.9","1.2","1.2.1","1.10"]'), ('ordenarVersiones([])', '[]'))
ex('Subsecuencia creciente', 'una funcion subsecuenciaCreciente(lista) que devuelva la longitud de la subsecuencia estrictamente creciente mas larga (no hace falta que sea seguida)',
   'function subsecuenciaCreciente(l){var t=[];l.forEach(function(x){var a=0,b=t.length;while(a<b){var m=(a+b)>>1;if(t[m]<x)a=m+1;else b=m}t[a]=x});return t.length}',
   ('subsecuenciaCreciente([10,9,2,5,3,7,101,18])', '4'), ('subsecuenciaCreciente([7,7,7])', '1'), ('subsecuenciaCreciente([])', '0'))
ex('Caminos en cuadricula', 'una funcion caminosCuadricula(mapa) que cuente de cuantas formas se va de la esquina de arriba a la izquierda a la de abajo a la derecha moviendose solo a la derecha o hacia abajo, en una lista de textos donde # es un obstaculo',
   'function caminosCuadricula(m){var f=m.length,c=m[0].length,d=[];for(var i=0;i<f;i++){d.push([]);for(var j=0;j<c;j++)d[i][j]=m[i][j]==="#"?0:(i===0&&j===0?1:(i?d[i-1][j]:0)+(j?d[i][j-1]:0))}return d[f-1][c-1]}',
   ('caminosCuadricula(["...","...","..."])', '6'), ('caminosCuadricula(["...",".#.","..."])', '2'), ('caminosCuadricula(["#"])', '0'))
ex('Mediana de dos listas', 'una funcion medianaDos(a, b) que devuelva la mediana de todos los numeros de dos listas ya ordenadas (si hay un numero par de elementos, la media de los dos centrales)',
   'function medianaDos(a,b){var r=[],i=0,j=0;while(i<a.length||j<b.length)r.push(j>=b.length||(i<a.length&&a[i]<=b[j])?a[i++]:b[j++]);var n=r.length;return n%2?r[n>>1]:(r[n/2-1]+r[n/2])/2}',
   ('medianaDos([1,3],[2])', '2'), ('medianaDos([1,2],[3,4])', '2.5'), ('medianaDos([],[5])', '5'))
ex('Diferencias entre textos', 'una funcion diferencias(a, b) que compare dos listas de lineas y devuelva la lista de cambios minima para pasar de a a b: las lineas iguales con "  " delante, las borradas con "- " y las nuevas con "+ " (con las borradas antes que las nuevas cuando estan en el mismo sitio)',
   'function diferencias(a,b){var n=a.length,m=b.length,L=[];for(var i=0;i<=n;i++){L.push([]);for(var j=0;j<=m;j++)L[i][j]=0}for(i=n-1;i>=0;i--)for(j=m-1;j>=0;j--)L[i][j]=a[i]===b[j]?L[i+1][j+1]+1:Math.max(L[i+1][j],L[i][j+1]);var r=[];i=0;j=0;while(i<n||j<m){if(i<n&&j<m&&a[i]===b[j]){r.push("  "+a[i]);i++;j++}else if(i<n&&(j>=m||L[i+1][j]>=L[i][j+1]))r.push("- "+a[i++]);else r.push("+ "+b[j++])}return r}',
   ('diferencias(["a","b","c"],["a","x","c"])', '["  a","- b","+ x","  c"]'), ('diferencias([],["n"])', '["+ n"]'), ('diferencias(["u","v"],["v"])', '["- u","  v"]'))

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    old = set()
    for f in ('ejercicios.txt', 'ejercicios2.txt', 'ejercicios3.txt'):
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    rep = [t for t, *_ in E if t.lower() in old]
    if rep: sys.exit(f'titulos repetidos de otros niveles: {rep}')
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E: assert '\t' not in t + task + test and '\n' not in t + task + test
    (O / 'ejercicios4.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios4.txt')
