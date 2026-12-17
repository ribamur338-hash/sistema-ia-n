# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 5 programming exercises for the AI's programmer (2026-12-11, user: "mira cuantos ejercicios le quedan por
resolver a coder y ponle mas"). Same format as ejercicios4.py: title, task (Spanish, after "Escribe en JavaScript "),
test (prints OK or FALLO with what came out) and a reference solution checked here with Node.js before it goes to the
HP. None repeats a title of levels 1-4. Only ASCII in the tests (non-ASCII letters with String.fromCharCode).
  ejercicios5.py   (writes salida/ejercicios5.txt: title<TAB>task<TAB>test)"""
import json, subprocess, sys
from pathlib import Path
O = Path(__file__).resolve().parent / 'salida'
def T(*cases):
    parts = []
    for expr, exp in cases:
        parts.append(f'[{json.dumps(expr)},function(){{return {expr}}},{json.dumps(exp)}]')
    return ('var c=[' + ','.join(parts) + '],m=[];c.forEach(function(x){var g;try{g=JSON.stringify(x[1]())}catch(e){g="ERROR "+e}'
            'if(g!==x[2])m.push(x[0]+" debia dar "+x[2]+" y dio "+g)});console.log(m.length?"FALLO "+m.join("; "):"OK")')
E = []
def ex(title, task, sol, *cases): E.append((title, task, T(*cases), sol))
J = json.dumps
ARB = '{valor:1,izq:{valor:2,izq:null,der:null},der:{valor:3,izq:{valor:4,izq:null,der:null},der:null}}'

ex('Evaluar con variables', 'una funcion evaluar(expresion, variables) que calcule una expresion con numeros, nombres de variables (sus valores estan en el objeto variables), + - * /, parentesis y el signo menos delante, respetando la prioridad de * y / sobre + y -, sin usar eval ni Function',
   r'''function evaluar(e,v){var t=[],i=0;while(i<e.length){var c=e[i];if(c===" "){i++;continue}if("+-*/()".indexOf(c)>=0){t.push(c);i++;continue}var j=i;while(j<e.length&&" +-*/()".indexOf(e[j])<0)j++;t.push(e.slice(i,j));i=j}var p=0;function pri(){var x=t[p++];if(x==="("){var r=sum();p++;return r}if(x==="-")return -pri();var n=Number(x);return isNaN(n)?v[x]:n}function mul(){var r=pri();while(t[p]==="*"||t[p]==="/"){var o=t[p++],b=pri();r=o==="*"?r*b:r/b}return r}function sum(){var r=mul();while(t[p]==="+"||t[p]==="-"){var o=t[p++],b=mul();r=o==="+"?r+b:r-b}return r}return sum()}''',
   ('evaluar("2+3*x",{x:4})', '14'), ('evaluar("(a+b)/2",{a:3,b:5})', '4'), ('evaluar("-x*(2-5)",{x:2})', '6'), ('evaluar("10/4",{})', '2.5'))
ex('Sumas de rangos', 'una funcion sumaRangos(lista, consultas) que reciba una lista de numeros y consultas [desde, hasta] (posiciones incluidas) y devuelva la suma de cada tramo; prepara antes las sumas acumuladas para no volver a sumar cada vez',
   'function sumaRangos(l,q){var p=[0];l.forEach(function(x){p.push(p[p.length-1]+x)});return q.map(function(r){return p[r[1]+1]-p[r[0]]})}',
   ('sumaRangos([1,2,3,4],[[0,1],[1,3],[2,2]])', '[3,9,3]'), ('sumaRangos([],[])', '[]'))
ex('Maximos de ventana', 'una funcion maximosVentana(lista, k) que devuelva el mayor numero de cada tramo seguido de k elementos de la lista, de izquierda a derecha',
   'function maximosVentana(l,k){var r=[];for(var i=0;i+k<=l.length;i++)r.push(Math.max.apply(null,l.slice(i,i+k)));return r}',
   ('maximosVentana([1,3,-1,-3,5,3,6,7],3)', '[3,3,5,5,6,7]'), ('maximosVentana([4],1)', '[4]'), ('maximosVentana([1,2],3)', '[]'))
ex('Siguiente mayor', 'una funcion siguienteMayor(lista) que devuelva, para cada numero, el primer numero mayor que aparece despues de el en la lista, o -1 si no hay ninguno',
   'function siguienteMayor(l){var r=l.map(function(){return -1}),s=[];l.forEach(function(x,i){while(s.length&&l[s[s.length-1]]<x)r[s.pop()]=x;s.push(i)});return r}',
   ('siguienteMayor([4,5,2,25])', '[5,25,25,-1]'), ('siguienteMayor([13,7,6,12])', '[-1,12,12,-1]'), ('siguienteMayor([])', '[]'))
ex('Rectangulo en histograma', 'una funcion rectanguloMayor(alturas) que reciba las alturas de barras de anchura 1 puestas una al lado de otra y devuelva el area del mayor rectangulo que cabe dentro de ellas',
   'function rectanguloMayor(h){var b=0;for(var i=0;i<h.length;i++){var m=Infinity;for(var j=i;j<h.length;j++){m=Math.min(m,h[j]);b=Math.max(b,m*(j-i+1))}}return b}',
   ('rectanguloMayor([2,1,5,6,2,3])', '10'), ('rectanguloMayor([2,4])', '4'), ('rectanguloMayor([])', '0'))
ex('Huecos libres', 'una funcion huecosLibres(ocupados, inicio, fin) que reciba intervalos ocupados [desde, hasta] (en cualquier orden y que pueden solaparse) y devuelva los intervalos libres entre inicio y fin, ordenados, sin los de longitud cero',
   'function huecosLibres(o,a,b){var s=o.slice().sort(function(x,y){return x[0]-y[0]}),r=[],c=a;s.forEach(function(x){if(x[0]>c)r.push([c,Math.min(x[0],b)]);c=Math.max(c,x[1])});if(c<b)r.push([c,b]);return r.filter(function(x){return x[1]>x[0]})}',
   ('huecosLibres([[2,4],[6,7]],0,10)', '[[0,2],[4,6],[7,10]]'), ('huecosLibres([[3,5],[1,4]],1,5)', '[]'), ('huecosLibres([],0,3)', '[[0,3]]'))
ex('Salas de reuniones', 'una funcion salasNecesarias(reuniones) que reciba reuniones [inicio, fin] (la sala queda libre justo en fin) y devuelva cuantas salas hacen falta como minimo para que ninguna coincida en la misma sala',
   'function salasNecesarias(r){var e=[];r.forEach(function(x){e.push([x[0],1]);e.push([x[1],-1])});e.sort(function(a,b){return a[0]-b[0]||a[1]-b[1]});var c=0,m=0;e.forEach(function(x){c+=x[1];m=Math.max(m,c)});return m}',
   ('salasNecesarias([[0,30],[5,10],[15,20]])', '2'), ('salasNecesarias([[7,10],[2,4]])', '1'), ('salasNecesarias([[1,5],[5,8]])', '1'), ('salasNecesarias([])', '0'))
ex('Trocear en palabras', 'una funcion sePuedeTrocear(texto, diccionario) que diga si el texto se puede partir entero en palabras de la lista diccionario (cada palabra se puede usar varias veces)',
   'function sePuedeTrocear(t,d){var p=[true];for(var i=1;i<=t.length;i++){p[i]=false;for(var j=0;j<i;j++)if(p[j]&&d.indexOf(t.slice(j,i))>=0){p[i]=true;break}}return p[t.length]}',
   ('sePuedeTrocear("leetcode",["leet","code"])', 'true'), ('sePuedeTrocear("catsandog",["cats","dog","sand","and","cat"])', 'false'), ('sePuedeTrocear("",["a"])', 'true'))
ex('Formas de decodificar', 'una funcion formasDecodificar(cifras) que reciba un texto de cifras y diga de cuantas formas se puede leer como letras si 1 es a, 2 es b ... y 26 es z (un 0 solo no es ninguna letra)',
   r'''function formasDecodificar(s){if(!s.length)return 0;var a=1,b=s[0]==="0"?0:1;for(var i=1;i<s.length;i++){var c=0;if(s[i]!=="0")c+=b;var d=+(s[i-1]+s[i]);if(s[i-1]!=="0"&&d<=26)c+=a;a=b;b=c}return b}''',
   ('formasDecodificar("12")', '2'), ('formasDecodificar("226")', '3'), ('formasDecodificar("06")', '0'), ('formasDecodificar("10")', '1'))
ex('Puntos mas cercanos', 'una funcion kMasCercanos(puntos, k) que devuelva los k puntos [x, y] mas cercanos al origen, del mas cercano al mas lejano; si dos estan a la misma distancia, antes el de menor x y luego el de menor y',
   'function kMasCercanos(p,k){return p.slice().sort(function(a,b){return a[0]*a[0]+a[1]*a[1]-b[0]*b[0]-b[1]*b[1]||a[0]-b[0]||a[1]-b[1]}).slice(0,k)}',
   ('kMasCercanos([[1,3],[-2,2],[5,8],[0,1]],2)', '[[0,1],[-2,2]]'), ('kMasCercanos([[1,1],[-1,-1]],1)', '[[-1,-1]]'))
ex('Contar grupos', 'una funcion contarGrupos(n, aristas) que reciba n nodos numerados de 0 a n-1 y aristas [a, b] sin direccion, y devuelva cuantos grupos de nodos conectados hay',
   'function contarGrupos(n,a){var p=[];for(var i=0;i<n;i++)p.push(i);function f(x){while(p[x]!==x)x=p[x]=p[p[x]];return x}var c=n;a.forEach(function(e){var x=f(e[0]),y=f(e[1]);if(x!==y){p[x]=y;c--}});return c}',
   ('contarGrupos(5,[[0,1],[1,2],[3,4]])', '2'), ('contarGrupos(3,[])', '3'), ('contarGrupos(1,[[0,0]])', '1'))
ex('Grafo bipartito', 'una funcion esBipartito(grafo) que diga si los nodos de un grafo sin direccion, dado como objeto {nodo: [vecinos]}, se pueden pintar con dos colores sin que dos vecinos tengan el mismo',
   'function esBipartito(g){var c={};for(var s in g){if(c[s]!==undefined)continue;c[s]=0;var q=[s];while(q.length){var u=q.shift(),vs=g[u]||[];for(var i=0;i<vs.length;i++){var v=vs[i];if(c[v]===undefined){c[v]=1-c[u];q.push(v)}else if(c[v]===c[u])return false}}}return true}',
   ('esBipartito({a:["b"],b:["a","c"],c:["b"]})', 'true'), ('esBipartito({a:["b","c"],b:["a","c"],c:["a","b"]})', 'false'), ('esBipartito({})', 'true'))
ex('Red de coste minimo', 'una funcion costeMinimoRed(n, cables) que reciba n casas numeradas de 0 a n-1 y posibles cables [a, b, coste], y devuelva el coste minimo para conectarlas todas (algoritmo de Kruskal), o -1 si no se puede',
   'function costeMinimoRed(n,a){var p=[];for(var i=0;i<n;i++)p.push(i);function f(x){while(p[x]!==x)x=p[x];return x}var t=0,u=0;a.slice().sort(function(x,y){return x[2]-y[2]}).forEach(function(e){var x=f(e[0]),y=f(e[1]);if(x!==y){p[x]=y;t+=e[2];u++}});return u===n-1?t:-1}',
   ('costeMinimoRed(4,[[0,1,1],[1,2,2],[0,2,5],[2,3,1]])', '4'), ('costeMinimoRed(3,[[0,1,3]])', '-1'), ('costeMinimoRed(1,[])', '0'))
ex('Distancias entre todos', 'una funcion distanciasTodas(n, aristas) que reciba n nodos (0 a n-1) y aristas dirigidas [desde, hasta, peso], y devuelva la matriz n por n de distancias minimas (algoritmo de Floyd), con null donde no hay camino',
   'function distanciasTodas(n,a){var d=[];for(var i=0;i<n;i++){d.push([]);for(var j=0;j<n;j++)d[i].push(i===j?0:Infinity)}a.forEach(function(e){d[e[0]][e[1]]=Math.min(d[e[0]][e[1]],e[2])});for(var k=0;k<n;k++)for(i=0;i<n;i++)for(j=0;j<n;j++)if(d[i][k]+d[k][j]<d[i][j])d[i][j]=d[i][k]+d[k][j];return d.map(function(f){return f.map(function(x){return x===Infinity?null:x})})}',
   ('distanciasTodas(3,[[0,1,4],[1,2,1],[0,2,7]])', '[[0,4,5],[null,0,1],[null,null,0]]'), ('distanciasTodas(1,[])', '[[0]]'))
ex('Ordenar por frecuencia', 'una funcion ordenarPorFrecuencia(lista) que devuelva los numeros ordenados de mas repetido a menos; si dos se repiten igual, antes el menor',
   'function ordenarPorFrecuencia(l){var f={};l.forEach(function(x){f[x]=(f[x]||0)+1});return l.slice().sort(function(a,b){return f[b]-f[a]||a-b})}',
   ('ordenarPorFrecuencia([4,6,2,6,4,4])', '[4,4,4,6,6,2]'), ('ordenarPorFrecuencia([3,1,2])', '[1,2,3]'), ('ordenarPorFrecuencia([])', '[]'))
ex('Expandir llaves', 'una funcion expandir(texto) que cambie cada grupo {a,b,c} (sin grupos dentro de otros) por cada una de sus opciones y devuelva todos los textos posibles, en el orden en que aparecen las opciones',
   'function expandir(t){var i=t.indexOf("{");if(i<0)return [t];var j=t.indexOf("}",i),r=[];t.slice(i+1,j).split(",").forEach(function(o){expandir(t.slice(j+1)).forEach(function(s){r.push(t.slice(0,i)+o+s)})});return r}',
   ('expandir("a{b,c}d")', '["abd","acd"]'), ('expandir("{x,y}{1,2}")', '["x1","x2","y1","y2"]'), ('expandir("hola")', '["hola"]'))
ex('Quitar comentarios', 'una funcion quitarComentarios(codigo) que quite de una linea de codigo los comentarios // (hasta el final) y /* ... */, pero no lo que este dentro de un texto entre comillas dobles',
   r'''function quitarComentarios(c){var r="",i=0,s=false;while(i<c.length){var ch=c[i];if(s){r+=ch;if(ch==='"')s=false;i++}else if(ch==='"'){s=true;r+=ch;i++}else if(c.substr(i,2)==="//"){i=c.length}else if(c.substr(i,2)==="/*"){var j=c.indexOf("*/",i+2);i=j<0?c.length:j+2}else{r+=ch;i++}}return r}''',
   ("quitarComentarios('var a = 1; // nota')", J('var a = 1; ')), ("quitarComentarios('x /* y */ + z')", J('x  + z')), ("quitarComentarios('s = \"no // es\"')", J('s = "no // es"')))
ex('Trocear en piezas', 'una funcion tokens(texto) que trocee una linea de codigo en sus piezas: nombres y numeros (letras, cifras y _ seguidos), los operadores de dos signos >= <= == != y cualquier otro signo suelto; los espacios solo separan',
   'function tokens(t){var r=[],i=0,L="abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_0123456789";while(i<t.length){var c=t[i];if(c===" "){i++;continue}if(L.indexOf(c)>=0){var j=i;while(j<t.length&&L.indexOf(t[j])>=0)j++;r.push(t.slice(i,j));i=j;continue}var d=t.substr(i,2);if([">=","<=","==","!="].indexOf(d)>=0){r.push(d);i+=2;continue}r.push(c);i++}return r}',
   ('tokens("x = 3+ 45*(y1-2)")', '["x","=","3","+","45","*","(","y1","-","2",")"]'), ('tokens("a>=b")', '["a",">=","b"]'), ('tokens("")', '[]'))
ex('Duracion legible', 'una funcion duracion(segundos) que escriba una duracion como "1 d 2 h 3 min 4 s", sin las partes que valen cero ("0 s" si es cero)',
   'function duracion(s){if(!s)return "0 s";var p=[[86400,"d"],[3600,"h"],[60,"min"],[1,"s"]],r=[];p.forEach(function(x){var n=Math.floor(s/x[0]);s%=x[0];if(n)r.push(n+" "+x[1])});return r.join(" ")}',
   ('duracion(3725)', '"1 h 2 min 5 s"'), ('duracion(60)', '"1 min"'), ('duracion(0)', '"0 s"'), ('duracion(90061)', '"1 d 1 h 1 min 1 s"'))
ex('Hora de 12 horas', 'una funcion a12h(hora) que pase una hora "HH:MM" de 24 horas al formato de 12 horas con AM o PM, sin cero delante de la hora (las 00 son las 12 AM y las 12 son las 12 PM)',
   'function a12h(t){var h=+t.slice(0,2),m=t.slice(3);return ((h%12)||12)+":"+m+(h<12?" AM":" PM")}',
   ('a12h("00:05")', '"12:05 AM"'), ('a12h("13:30")', '"1:30 PM"'), ('a12h("12:00")', '"12:00 PM"'), ('a12h("09:45")', '"9:45 AM"'))
ex('Potencia de matriz', 'una funcion potenciaMatriz(m, n) que eleve una matriz cuadrada a un entero n >= 0 con exponenciacion rapida (elevando al cuadrado, no multiplicando n veces); con n = 0 da la matriz identidad',
   'function potenciaMatriz(m,n){var k=m.length;function mul(a,b){return a.map(function(f,i){return b[0].map(function(_,j){var s=0;for(var t=0;t<k;t++)s+=a[i][t]*b[t][j];return s})})}var r=m.map(function(f,i){return f.map(function(_,j){return i===j?1:0})}),b=m;while(n>0){if(n%2)r=mul(r,b);b=mul(b,b);n=Math.floor(n/2)}return r}',
   ('potenciaMatriz([[1,1],[1,0]],10)', '[[89,55],[55,34]]'), ('potenciaMatriz([[2,0],[0,2]],0)', '[[1,0],[0,1]]'), ('potenciaMatriz([[5]],3)', '[[125]]'))
ex('Ecuacion de segundo grado', 'una funcion raices(a, b, c) que devuelva las soluciones reales de a*x*x + b*x + c = 0 ordenadas de menor a mayor: dos, una si es doble, ninguna si no hay; si a es 0 resuelve b*x + c = 0 (sin solucion si b tambien es 0)',
   'function raices(a,b,c){if(a===0)return b===0?[]:[-c/b];var d=b*b-4*a*c;if(d<0)return [];if(d===0)return [-b/(2*a)];var s=Math.sqrt(d);return [(-b-s)/(2*a),(-b+s)/(2*a)].sort(function(x,y){return x-y})}',
   ('raices(1,-3,2)', '[1,2]'), ('raices(1,2,1)', '[-1]'), ('raices(1,0,1)', '[]'), ('raices(0,2,-4)', '[2]'))
ex('Fraccion a decimal', 'una funcion fraccionADecimal(numerador, denominador) que escriba la division de dos enteros como texto decimal, con la parte que se repite entre parentesis, por ejemplo 1/3 es "0.(3)" y 7/6 es "1.1(6)"',
   'function fraccionADecimal(n,d){var s=(n<0)!==(d<0)&&n!==0?"-":"";n=Math.abs(n);d=Math.abs(d);var r=s+Math.floor(n/d),m=n%d;if(!m)return r;r+=".";var v={},f="";while(m&&v[m]===undefined){v[m]=f.length;m*=10;f+=Math.floor(m/d);m%=d}return m?r+f.slice(0,v[m])+"("+f.slice(v[m])+")":r+f}',
   ('fraccionADecimal(1,3)', '"0.(3)"'), ('fraccionADecimal(1,2)', '"0.5"'), ('fraccionADecimal(7,6)', '"1.1(6)"'), ('fraccionADecimal(4,2)', '"2"'), ('fraccionADecimal(-1,4)', '"-0.25"'))
ex('Rellenar region', 'una funcion rellenar(mapa, fila, columna, letra) que reciba una lista de textos y cambie por letra la casilla dada y todas las de su mismo caracter unidas a ella en horizontal o vertical (como el bote de pintura), devolviendo la lista nueva',
   'function rellenar(m,f,c,l){var g=m.map(function(x){return x.split("")}),o=g[f][c];if(o===l)return m.slice();var q=[[f,c]];g[f][c]=l;while(q.length){var p=q.pop();[[1,0],[-1,0],[0,1],[0,-1]].forEach(function(d){var i=p[0]+d[0],j=p[1]+d[1];if(i>=0&&i<g.length&&j>=0&&j<g[i].length&&g[i][j]===o){g[i][j]=l;q.push([i,j])}})}return g.map(function(x){return x.join("")})}',
   ('rellenar(["..#","..#","###"],0,0,"o")', '["oo#","oo#","###"]'), ('rellenar(["ab","bb"],1,1,"x")', '["ax","xx"]'), ('rellenar(["a"],0,0,"a")', '["a"]'))
ex('Camino con suma', 'una funcion caminoConSuma(arbol, objetivo) que diga si en un arbol binario de nodos {valor, izq, der} (null si no hay hijo) hay un camino desde la raiz hasta una hoja cuyos valores sumen el objetivo',
   'function caminoConSuma(a,o){if(!a)return false;if(!a.izq&&!a.der)return a.valor===o;return caminoConSuma(a.izq,o-a.valor)||caminoConSuma(a.der,o-a.valor)}',
   (f'caminoConSuma({ARB},3)', 'true'), (f'caminoConSuma({ARB},8)', 'true'), (f'caminoConSuma({ARB},4)', 'false'), ('caminoConSuma(null,0)', 'false'))
ex('Arbol por niveles', 'una funcion porNiveles(arbol) que devuelva los valores de un arbol binario de nodos {valor, izq, der} piso a piso, cada piso de izquierda a derecha en su propia lista',
   'function porNiveles(a){var r=[],q=a?[a]:[];while(q.length){r.push(q.map(function(n){return n.valor}));var s=[];q.forEach(function(n){if(n.izq)s.push(n.izq);if(n.der)s.push(n.der)});q=s}return r}',
   (f'porNiveles({ARB})', '[[1],[2,3],[4]]'), ('porNiveles(null)', '[]'))
ex('Cola de prioridad', 'una clase ColaPrioridad con meter(valor, prioridad), sacar() que devuelva el valor de menor prioridad (con prioridades iguales, el que entro antes) o null si esta vacia, y tamano()',
   'class ColaPrioridad{constructor(){this.l=[];this.n=0}meter(v,p){this.l.push([p,this.n++,v])}sacar(){if(!this.l.length)return null;var b=0;for(var i=1;i<this.l.length;i++){var x=this.l[i],y=this.l[b];if(x[0]<y[0]||(x[0]===y[0]&&x[1]<y[1]))b=i}return this.l.splice(b,1)[0][2]}tamano(){return this.l.length}}',
   ('(function(){var c=new ColaPrioridad();c.meter("a",3);c.meter("b",1);c.meter("c",3);c.meter("d",2);var r=[c.tamano()];while(c.tamano())r.push(c.sacar());r.push(c.sacar());return r})()', '[4,"b","d","a","c",null]'))
ex('Media movil', 'una funcion mediaMovil(lista, k) que devuelva la media de cada tramo seguido de k numeros de la lista, de izquierda a derecha',
   'function mediaMovil(l,k){var r=[];for(var i=0;i+k<=l.length;i++){var s=0;for(var j=i;j<i+k;j++)s+=l[j];r.push(s/k)}return r}',
   ('mediaMovil([1,2,3,4,5],2)', '[1.5,2.5,3.5,4.5]'), ('mediaMovil([10,20,30],3)', '[20]'), ('mediaMovil([1],2)', '[]'))
ex('Elemento mayoritario', 'una funcion elementoMayoritario(lista) que devuelva el elemento que aparece mas de la mitad de las veces, o null si no hay ninguno',
   'function elementoMayoritario(l){var f={};for(var i=0;i<l.length;i++){f[l[i]]=(f[l[i]]||0)+1;if(f[l[i]]*2>l.length)return l[i]}return null}',
   ('elementoMayoritario([3,2,3])', '3'), ('elementoMayoritario([2,2,1,1,1,2,2])', '2'), ('elementoMayoritario([1,2])', 'null'), ('elementoMayoritario([])', 'null'))
ex('Es rotacion', 'una funcion esRotacion(a, b) que diga si el texto b se obtiene pasando letras del principio de a al final (por ejemplo "cdeab" de "abcde")',
   'function esRotacion(a,b){return a.length===b.length&&(a+a).indexOf(b)>=0}',
   ('esRotacion("abcde","cdeab")', 'true'), ('esRotacion("abc","acb")', 'false'), ('esRotacion("","")', 'true'), ('esRotacion("a","aa")', 'false'))
ex('Codificar URL', 'una funcion codificarURL(texto) que deje igual las letras inglesas, las cifras y - _ . ~ y cambie cada otro caracter por los bytes de su UTF-8 escritos como %XX en hexadecimal con mayusculas, sin usar encodeURIComponent, encodeURI ni escape',
   'function codificarURL(t){var k="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_.~",h="0123456789ABCDEF",r="";for(var ch of t){if(k.indexOf(ch)>=0){r+=ch;continue}var c=ch.codePointAt(0),b=c<128?[c]:c<2048?[192|c>>6,128|c&63]:c<65536?[224|c>>12,128|c>>6&63,128|c&63]:[240|c>>18,128|c>>12&63,128|c>>6&63,128|c&63];b.forEach(function(x){r+="%"+h[x>>4]+h[x&15]})}return r}',
   ('codificarURL("hola mundo")', '"hola%20mundo"'), ('codificarURL("a&b=c")', '"a%26b%3Dc"'), ('codificarURL(String.fromCharCode(241))', '"%C3%B1"'), ('codificarURL(String.fromCharCode(8364))', '"%E2%82%AC"'), ('codificarURL("a-b_c.d~")', '"a-b_c.d~"'))
ex('Sumar horas', 'una funcion sumarHoras(lista) que sume duraciones escritas "H:MM" y devuelva el total igual, con los minutos siempre en dos cifras y las horas sin limite',
   'function sumarHoras(l){var m=0;l.forEach(function(x){var p=x.split(":");m+=(+p[0])*60+(+p[1])});var r=m%60;return Math.floor(m/60)+":"+(r<10?"0":"")+r}',
   ('sumarHoras(["1:30","0:45"])', '"2:15"'), ('sumarHoras(["23:59","0:01"])', '"24:00"'), ('sumarHoras([])', '"0:00"'))
ex('Dias del mes', 'una funcion diasDelMes(anio, mes) que devuelva cuantos dias tiene ese mes (1 a 12), con febrero de 29 dias en los bisiestos, sin usar Date',
   'function diasDelMes(a,m){if(m===2)return (a%4===0&&a%100!==0)||a%400===0?29:28;return [4,6,9,11].indexOf(m)>=0?30:31}',
   ('diasDelMes(2024,2)', '29'), ('diasDelMes(2023,2)', '28'), ('diasDelMes(1900,2)', '28'), ('diasDelMes(2000,2)', '29'), ('diasDelMes(2023,4)', '30'), ('diasDelMes(2023,12)', '31'))
ex('Saltos minimos', 'una funcion saltosMinimos(lista) en la que cada numero dice cuantas casillas se puede avanzar como mucho desde ahi, y que devuelva el menor numero de saltos para ir de la primera a la ultima casilla, o -1 si no se puede',
   'function saltosMinimos(l){var n=l.length,d=[0];for(var i=1;i<n;i++)d.push(Infinity);for(i=0;i<n;i++){if(d[i]===Infinity)continue;for(var j=1;j<=l[i]&&i+j<n;j++)d[i+j]=Math.min(d[i+j],d[i]+1)}return d[n-1]===Infinity?-1:d[n-1]}',
   ('saltosMinimos([2,3,1,1,4])', '2'), ('saltosMinimos([2,3,0,1,4])', '2'), ('saltosMinimos([0])', '0'), ('saltosMinimos([1,0,1])', '-1'))
ex('Repartir caramelos', 'una funcion caramelos(notas) que diga el minimo de caramelos para unos ninos en fila si cada uno recibe al menos uno y el que tiene mas nota que un vecino recibe mas que ese vecino',
   'function caramelos(n){var c=n.map(function(){return 1});for(var i=1;i<n.length;i++)if(n[i]>n[i-1])c[i]=c[i-1]+1;for(i=n.length-2;i>=0;i--)if(n[i]>n[i+1])c[i]=Math.max(c[i],c[i+1]+1);return c.reduce(function(a,b){return a+b},0)}',
   ('caramelos([1,0,2])', '5'), ('caramelos([1,2,2])', '4'), ('caramelos([5])', '1'), ('caramelos([])', '0'))
ex('Sublistas con suma', 'una funcion subListasConSuma(lista, k) que cuente cuantos tramos seguidos (de uno o mas elementos) de la lista suman exactamente k; los numeros pueden ser negativos',
   'function subListasConSuma(l,k){var f={0:1},s=0,r=0;l.forEach(function(x){s+=x;r+=f[s-k]||0;f[s]=(f[s]||0)+1});return r}',
   ('subListasConSuma([1,1,1],2)', '2'), ('subListasConSuma([1,2,3],3)', '2'), ('subListasConSuma([1,-1,0],0)', '3'), ('subListasConSuma([],0)', '0'))
ex('Validar IBAN', 'una funcion ibanValido(texto) que compruebe un IBAN (puede llevar espacios): pasar los 4 primeros caracteres al final, cambiar cada letra por un numero (A=10 ... Z=35) y ver que el resto de dividir entre 97 es 1, calculandolo cifra a cifra porque el numero es demasiado grande',
   'function ibanValido(t){var s=t.split(" ").join("").toUpperCase();if(s.length<5)return false;s=s.slice(4)+s.slice(0,4);var r=0;for(var ch of s){var v="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ".indexOf(ch);if(v<0)return false;for(var c of String(v))r=(r*10+(+c))%97}return r===1}',
   ('ibanValido("ES9121000418450200051332")', 'true'), ('ibanValido("ES9121000418450200051333")', 'false'), ('ibanValido("GB82 WEST 1234 5698 7654 32")', 'true'), ('ibanValido("ES")', 'false'))
ex('Columna de hoja', 'una funcion columnaExcel(n) que devuelva el nombre de la columna n de una hoja de calculo: 1 es "A", 26 es "Z", 27 es "AA", 28 es "AB"...',
   'function columnaExcel(n){var r="";while(n>0){n--;r=String.fromCharCode(65+n%26)+r;n=Math.floor(n/26)}return r}',
   ('columnaExcel(1)', '"A"'), ('columnaExcel(26)', '"Z"'), ('columnaExcel(27)', '"AA"'), ('columnaExcel(703)', '"AAA"'))
ex('Sigue el patron', 'una funcion sigueElPatron(patron, texto) que diga si las palabras del texto (separadas por un espacio) siguen el patron de letras: la misma letra siempre la misma palabra y letras distintas palabras distintas',
   'function sigueElPatron(p,t){var w=t.split(" ");if(w.length!==p.length)return false;var a=new Map(),b=new Map();for(var i=0;i<p.length;i++){if(a.has(p[i])&&a.get(p[i])!==w[i])return false;if(b.has(w[i])&&b.get(w[i])!==p[i])return false;a.set(p[i],w[i]);b.set(w[i],p[i])}return true}',
   ('sigueElPatron("abba","perro gato gato perro")', 'true'), ('sigueElPatron("abba","perro gato gato pez")', 'false'), ('sigueElPatron("aaaa","perro gato gato perro")', 'false'), ('sigueElPatron("ab","uno uno")', 'false'))
ex('Resumir rangos', 'una funcion resumirRangos(lista) que reciba numeros enteros ordenados sin repetir y junte los seguidos como "desde-hasta" (los sueltos solos, como texto)',
   'function resumirRangos(l){var r=[],i=0;while(i<l.length){var j=i;while(j+1<l.length&&l[j+1]===l[j]+1)j++;r.push(i===j?String(l[i]):l[i]+"-"+l[j]);i=j+1}return r}',
   ('resumirRangos([0,1,2,4,5,7])', '["0-2","4-5","7"]'), ('resumirRangos([])', '[]'), ('resumirRangos([3])', '["3"]'))

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    old = set()
    for f in ('ejercicios.txt', 'ejercicios2.txt', 'ejercicios3.txt', 'ejercicios4.txt'):
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    rep = [t for t, *_ in E if t.lower() in old]
    if rep: sys.exit(f'titulos repetidos de otros niveles: {rep}')
    if len({t for t, *_ in E}) != len(E): sys.exit('titulos repetidos dentro del nivel 5')
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E:
        assert '\t' not in t + task + test and '\n' not in t + task + test and all(ord(c) < 128 for c in t + task + test)
    (O / 'ejercicios5.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios5.txt')
