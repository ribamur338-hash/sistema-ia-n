# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 8 programming exercises for the AI's programmer (2026-12-17, user: "dale deberes para 24h"; level 7, 40
exercises, took coder about a day). Same format as ejercicios7.py, checked with Node.js, no title of levels 1-7.
  ejercicios8.py   (writes salida/ejercicios8.txt: title<TAB>task<TAB>test)"""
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

ex('Numeros amigos', 'una funcion sonAmigos(a, b) que diga si la suma de los divisores propios de a es b y la de b es a (y a distinto de b)',
   'function sonAmigos(a,b){function s(n){var t=0;for(var i=1;i<n;i++)if(n%i===0)t+=i;return t}return a!==b&&s(a)===b&&s(b)===a}',
   ('sonAmigos(220,284)', 'true'), ('sonAmigos(6,6)', 'false'), ('sonAmigos(10,12)', 'false'))
ex('Contar divisores', 'una funcion contarDivisores(n) que cuente los divisores de n (incluidos 1 y n) recorriendo solo hasta la raiz cuadrada',
   'function contarDivisores(n){var c=0;for(var i=1;i*i<=n;i++)if(n%i===0)c+=i*i===n?1:2;return c}',
   ('contarDivisores(12)', '6'), ('contarDivisores(1)', '1'), ('contarDivisores(36)', '9'), ('contarDivisores(13)', '2'))
ex('Numero triangular', 'una funcion esTriangular(n) que diga si n es 1, 3, 6, 10... (suma de 1 hasta algun k)',
   'function esTriangular(n){var s=0,k=0;while(s<n){k++;s+=k}return s===n&&n>0}',
   ('esTriangular(10)', 'true'), ('esTriangular(11)', 'false'), ('esTriangular(1)', 'true'), ('esTriangular(0)', 'false'))
ex('Raiz digital', 'una funcion raizDigital(n) que sume las cifras de n una y otra vez hasta que quede una sola cifra',
   'function raizDigital(n){while(n>9){var s=0;while(n>0){s+=n%10;n=Math.floor(n/10)}n=s}return n}',
   ('raizDigital(9875)', '2'), ('raizDigital(7)', '7'), ('raizDigital(0)', '0'))
ex('Ceros del factorial', 'una funcion cerosFactorial(n) que diga cuantos ceros hay al final de n! sin calcular el factorial',
   'function cerosFactorial(n){var c=0;while(n>=5){n=Math.floor(n/5);c+=n}return c}',
   ('cerosFactorial(5)', '1'), ('cerosFactorial(25)', '6'), ('cerosFactorial(100)', '24'), ('cerosFactorial(3)', '0'))
ex('Fraccion simplificada', 'una funcion simplificar(a, b) que devuelva el texto "x/y" de la fraccion a/b reducida, con el signo delante del numerador y y positivo',
   'function simplificar(a,b){function g(x,y){return y?g(y,x%y):x}var d=g(Math.abs(a),Math.abs(b));if(b<0){a=-a;b=-b}return (a/d)+"/"+(b/d)}',
   ('simplificar(6,8)', '"3/4"'), ('simplificar(3,-9)', '"-1/3"'), ('simplificar(0,5)', '"0/1"'))
ex('Decimal a fraccion', 'una funcion aFraccion(texto) que pase un decimal escrito como texto ("0.75", "-1.5", "2") a fraccion reducida "x/y"',
   'function aFraccion(s){var neg=s[0]==="-";if(neg)s=s.slice(1);var p=s.split("."),d=p[1]||"",den=Math.pow(10,d.length),num=Number(p[0])*den+Number(d||0);function g(x,y){return y?g(y,x%y):x}var k=g(num,den);return (neg&&num?"-":"")+(num/k)+"/"+(den/k)}',
   ('aFraccion("0.75")', '"3/4"'), ('aFraccion("-1.5")', '"-3/2"'), ('aFraccion("2")', '"2/1"'), ('aFraccion("0.125")', '"1/8"'))
ex('Redondear a medio', 'una funcion redondearMedio(x) que redondee a la media unidad mas cercana (2.3 da 2.5, 2.2 da 2, 2.75 da 3)',
   'function redondearMedio(x){return Math.round(x*2)/2}',
   ('redondearMedio(2.3)', '2.5'), ('redondearMedio(2.2)', '2'), ('redondearMedio(2.75)', '3'), ('redondearMedio(-1.2)', '-1'))
ex('Contar en romano', 'una funcion sumarRomanos(a, b) que reciba dos numeros romanos como texto y devuelva su suma tambien en romano',
   'function sumarRomanos(a,b){var v={I:1,V:5,X:10,L:50,C:100,D:500,M:1000};function d(s){var t=0;for(var i=0;i<s.length;i++){var x=v[s[i]],y=v[s[i+1]]||0;t+=x<y?-x:x}return t}var n=d(a)+d(b),r="",k=[[1000,"M"],[900,"CM"],[500,"D"],[400,"CD"],[100,"C"],[90,"XC"],[50,"L"],[40,"XL"],[10,"X"],[9,"IX"],[5,"V"],[4,"IV"],[1,"I"]];k.forEach(function(p){while(n>=p[0]){r+=p[1];n-=p[0]}});return r}',
   ('sumarRomanos("XIV","VI")', '"XX"'), ('sumarRomanos("MCM","XCIX")', '"MCMXCIX"'), ('sumarRomanos("I","I")', '"II"'))
ex('Tabla de multiplicar', 'una funcion tablaMultiplicar(n) que devuelva una lista de textos "n x 1 = n" hasta "n x 10 = ..."',
   'function tablaMultiplicar(n){var r=[];for(var i=1;i<=10;i++)r.push(n+" x "+i+" = "+n*i);return r}',
   ('tablaMultiplicar(3)[0]', '"3 x 1 = 3"'), ('tablaMultiplicar(7)[9]', '"7 x 10 = 70"'), ('tablaMultiplicar(2).length', '10'))
ex('Contar mayusculas', 'una funcion contarMayusculas(texto) que devuelva [mayusculas, minusculas] contando solo letras de la A a la Z sin tildes',
   'function contarMayusculas(s){var a=0,b=0;for(var c of s){if(c>="A"&&c<="Z")a++;else if(c>="a"&&c<="z")b++}return [a,b]}',
   ('contarMayusculas("Hola Mundo")', '[2,7]'), ('contarMayusculas("123")', '[0,0]'), ('contarMayusculas("ABCd")', '[3,1]'))
ex('Palabra mas larga', 'una funcion palabraMasLarga(texto) que devuelva la palabra mas larga (la primera si hay empate); las palabras van separadas por espacios',
   'function palabraMasLarga(s){var m="";s.split(" ").forEach(function(w){if(w.length>m.length)m=w});return m}',
   ('palabraMasLarga("el gato negro duerme")', '"duerme"'), ('palabraMasLarga("uno dos")', '"uno"'), ('palabraMasLarga("")', '""'))
ex('Iniciales', 'una funcion iniciales(nombre) que devuelva las iniciales en mayuscula seguidas de punto: "ana maria lopez" da "A.M.L."',
   'function iniciales(s){return s.split(" ").filter(function(w){return w}).map(function(w){return w[0].toUpperCase()+"."}).join("")}',
   ('iniciales("ana maria lopez")', '"A.M.L."'), ('iniciales("  pedro  ")', '"P."'), ('iniciales("")', '""'))
ex('Texto alterno', 'una funcion alternar(texto) que ponga en mayuscula las letras en posicion par (0, 2, 4...) y en minuscula las impares',
   'function alternar(s){var r="";for(var i=0;i<s.length;i++)r+=i%2?s[i].toLowerCase():s[i].toUpperCase();return r}',
   ('alternar("hola")', '"HoLa"'), ('alternar("ABC")', '"AbC"'), ('alternar("")', '""'))
ex('Pangrama', 'una funcion esPangrama(texto) que diga si contiene todas las letras de la a a la z (sin contar mayusculas aparte)',
   'function esPangrama(s){s=s.toLowerCase();for(var c=97;c<=122;c++)if(s.indexOf(String.fromCharCode(c))<0)return false;return true}',
   ('esPangrama("The quick brown fox jumps over the lazy dog")', 'true'), ('esPangrama("hola")', 'false'), ('esPangrama("")', 'false'))
ex('Cifrado atbash', 'una funcion atbash(texto) que cambie cada letra minuscula por la del otro extremo del alfabeto ingles (a por z, b por y...) y deje lo demas igual',
   'function atbash(s){var r="";for(var c of s)r+=c>="a"&&c<="z"?String.fromCharCode(219-c.charCodeAt(0)):c;return r}',
   ('atbash("abc")', '"zyx"'), ('atbash("hola, mundo")', '"sloz, nfmwl"'), ('atbash("")', '""'))
ex('Rot13', 'una funcion rot13(texto) que mueva 13 posiciones cada letra (mayusculas y minusculas, alfabeto ingles) y deje lo demas igual',
   'function rot13(s){return s.replace(/[a-zA-Z]/g,function(c){var b=c<="Z"?65:97;return String.fromCharCode((c.charCodeAt(0)-b+13)%26+b)})}',
   ('rot13("Hola")', '"Ubyn"'), ('rot13(rot13("Texto 1"))', '"Texto 1"'), ('rot13("")', '""'))
ex('Contar silabas sencillas', 'una funcion gruposVocales(texto) que cuente cuantos grupos seguidos de vocales (a e i o u, sin tildes) hay en el texto',
   'function gruposVocales(s){var c=0,d=false;for(var ch of s.toLowerCase()){var v="aeiou".indexOf(ch)>=0;if(v&&!d)c++;d=v}return c}',
   ('gruposVocales("murcielago")', '4'), ('gruposVocales("xyz")', '0'), ('gruposVocales("aeiou")', '1'))
ex('Repetir con cuenta', 'una funcion expandir(texto) que pase "a3b1c2" a "aaabcc" (cada letra seguida de cuantas veces se repite, que puede tener varias cifras)',
   'function expandir(s){var r="",i=0;while(i<s.length){var c=s[i++],n="";while(i<s.length&&s[i]>="0"&&s[i]<="9")n+=s[i++];r+=c.repeat(Number(n))}return r}',
   ('expandir("a3b1c2")', '"aaabcc"'), ('expandir("x12")', '"xxxxxxxxxxxx"'), ('expandir("")', '""'))
ex('Mismo patron de letras', 'una funcion mismaForma(a, b) que diga si los dos textos tienen la misma forma: cada letra de a se cambia siempre por la misma de b y dos letras distintas nunca dan la misma',
   'function mismaForma(a,b){if(a.length!==b.length)return false;var x={},y={};for(var i=0;i<a.length;i++){if(x[a[i]]===undefined&&y[b[i]]===undefined){x[a[i]]=b[i];y[b[i]]=a[i]}else if(x[a[i]]!==b[i]||y[b[i]]!==a[i])return false}return true}',
   ('mismaForma("egg","add")', 'true'), ('mismaForma("foo","bar")', 'false'), ('mismaForma("ab","aa")', 'false'), ('mismaForma("","")', 'true'))
ex('Cuenta atras de texto', 'una funcion cuentaAtras(n) que devuelva el texto "n, n-1, ..., 1, despegue" (si n es 0, solo "despegue")',
   'function cuentaAtras(n){var r=[];for(var i=n;i>=1;i--)r.push(String(i));r.push("despegue");return r.join(", ")}',
   ('cuentaAtras(3)', '"3, 2, 1, despegue"'), ('cuentaAtras(0)', '"despegue"'))
ex('Lista sin ceros', 'una funcion cerosAlFinal(lista) que devuelva una lista nueva con los ceros al final y el resto en su orden',
   'function cerosAlFinal(l){var a=l.filter(function(x){return x!==0});while(a.length<l.length)a.push(0);return a}',
   ('cerosAlFinal([0,1,0,3,12])', '[1,3,12,0,0]'), ('cerosAlFinal([0])', '[0]'), ('cerosAlFinal([])', '[]'))
ex('Pares e impares', 'una funcion separarParidad(lista) que devuelva [pares, impares], cada una en el orden de la lista',
   'function separarParidad(l){var p=[],q=[];l.forEach(function(x){(Math.abs(x)%2?q:p).push(x)});return [p,q]}',
   ('separarParidad([1,2,3,4,-5])', '[[2,4],[1,3,-5]]'), ('separarParidad([])', '[[],[]]'))
ex('Sumas acumuladas', 'una funcion acumular(lista) que devuelva la lista de sumas parciales: [1,2,3] da [1,3,6]',
   'function acumular(l){var s=0;return l.map(function(x){s+=x;return s})}',
   ('acumular([1,2,3])', '[1,3,6]'), ('acumular([5,-5,5])', '[5,0,5]'), ('acumular([])', '[]'))
ex('Diferencias seguidas', 'una funcion diferencias(lista) que devuelva la diferencia entre cada numero y el anterior: [1,4,9] da [3,5]',
   'function diferencias(l){var r=[];for(var i=1;i<l.length;i++)r.push(l[i]-l[i-1]);return r}',
   ('diferencias([1,4,9])', '[3,5]'), ('diferencias([7])', '[]'), ('diferencias([5,3])', '[-2]'))
ex('Contar en lista ordenada', 'una funcion vecesEnOrdenada(lista, x) que cuente cuantas veces aparece x en una lista ordenada usando dos busquedas binarias',
   'function vecesEnOrdenada(l,x){function b(f){var lo=0,hi=l.length;while(lo<hi){var m=(lo+hi)>>1;if(f(l[m]))hi=m;else lo=m+1}return lo}return b(function(v){return v>x})-b(function(v){return v>=x})}',
   ('vecesEnOrdenada([1,2,2,2,3,5],2)', '3'), ('vecesEnOrdenada([1,3],2)', '0'), ('vecesEnOrdenada([],1)', '0'))
ex('Pico de una lista', 'una funcion posicionPico(lista) que devuelva la posicion de un elemento mayor que sus vecinos (los extremos solo tienen un vecino), con busqueda binaria; la lista no tiene dos iguales seguidos',
   'function posicionPico(l){var lo=0,hi=l.length-1;while(lo<hi){var m=(lo+hi)>>1;if(l[m]<l[m+1])lo=m+1;else hi=m}return lo}',
   ('posicionPico([1,3,2])', '1'), ('posicionPico([1,2,3])', '2'), ('posicionPico([5])', '0'), ('posicionPico([3,2,1])', '0'))
ex('K mas frecuentes', 'una funcion masFrecuentes(lista, k) que devuelva los k numeros que mas se repiten, de mas a menos veces y, si empatan, de menor a mayor',
   'function masFrecuentes(l,k){var c={};l.forEach(function(x){c[x]=(c[x]||0)+1});return Object.keys(c).map(Number).sort(function(a,b){return c[b]-c[a]||a-b}).slice(0,k)}',
   ('masFrecuentes([1,1,1,2,2,3],2)', '[1,2]'), ('masFrecuentes([4,5,4,5,6],2)', '[4,5]'), ('masFrecuentes([],1)', '[]'))
ex('Ordenar por paridad y valor', 'una funcion ordenParidad(lista) que ponga primero los pares ordenados de menor a mayor y despues los impares de mayor a menor',
   'function ordenParidad(l){var p=l.filter(function(x){return x%2===0}).sort(function(a,b){return a-b}),q=l.filter(function(x){return x%2!==0}).sort(function(a,b){return b-a});return p.concat(q)}',
   ('ordenParidad([5,2,8,1,4,7])', '[2,4,8,7,5,1]'), ('ordenParidad([])', '[]'))
ex('Matriz identidad', 'una funcion identidad(n) que devuelva la matriz n x n con 1 en la diagonal y 0 en lo demas',
   'function identidad(n){var r=[];for(var i=0;i<n;i++){var f=[];for(var j=0;j<n;j++)f.push(i===j?1:0);r.push(f)}return r}',
   ('identidad(2)', '[[1,0],[0,1]]'), ('identidad(0)', '[]'), ('identidad(3)[2]', '[0,0,1]'))
ex('Sumar matrices', 'una funcion sumarMatrices(a, b) que sume dos matrices del mismo tamano casilla a casilla',
   'function sumarMatrices(a,b){return a.map(function(f,i){return f.map(function(x,j){return x+b[i][j]})})}',
   ('sumarMatrices([[1,2],[3,4]],[[10,20],[30,40]])', '[[11,22],[33,44]]'), ('sumarMatrices([],[])', '[]'))
ex('Matriz simetrica', 'una funcion esSimetrica(m) que diga si una matriz cuadrada es igual a su traspuesta',
   'function esSimetrica(m){for(var i=0;i<m.length;i++)for(var j=0;j<m.length;j++)if(m[i][j]!==m[j][i])return false;return true}',
   ('esSimetrica([[1,2],[2,1]])', 'true'), ('esSimetrica([[1,2],[3,1]])', 'false'), ('esSimetrica([])', 'true'))
ex('Recorrer en diagonal', 'una funcion diagonales(m) que recorra la matriz por diagonales que suben a la derecha, empezando en [0][0]: [[1,2],[3,4]] da [1,3,2,4]',
   'function diagonales(m){var r=[],h=m.length,w=h?m[0].length:0;for(var s=0;s<h+w-1;s++)for(var i=Math.min(s,h-1);i>=0&&s-i<w;i--)r.push(m[i][s-i]);return r}',
   ('diagonales([[1,2],[3,4]])', '[1,3,2,4]'), ('diagonales([[1,2,3],[4,5,6]])', '[1,4,2,5,3,6]'), ('diagonales([])', '[]'))
ex('Fila con mas unos', 'una funcion filaMasUnos(m) que devuelva el indice de la fila con mas unos (la primera si empatan) en una matriz de ceros y unos',
   'function filaMasUnos(m){var b=-1,r=-1;m.forEach(function(f,i){var c=f.filter(function(x){return x===1}).length;if(c>b){b=c;r=i}});return r}',
   ('filaMasUnos([[0,1],[1,1],[1,0]])', '1'), ('filaMasUnos([[0]])', '0'), ('filaMasUnos([])', '-1'))
ex('Camino mas barato en cuadricula', 'una funcion caminoBarato(m) que devuelva el menor coste para ir de arriba a la izquierda a abajo a la derecha moviendo solo a la derecha o abajo (el coste es la suma de las casillas pisadas)',
   'function caminoBarato(m){var h=m.length,w=m[0].length,d=[];for(var i=0;i<h;i++){d.push([]);for(var j=0;j<w;j++){var a=i?d[i-1][j]:Infinity,b=j?d[i][j-1]:Infinity;d[i][j]=m[i][j]+(i||j?Math.min(a,b):0)}}return d[h-1][w-1]}',
   ('caminoBarato([[1,3,1],[1,5,1],[4,2,1]])', '7'), ('caminoBarato([[5]])', '5'), ('caminoBarato([[1,2],[1,1]])', '3'))
ex('Contar caminos en grafo', 'una funcion contarCaminos(grafo, desde, hasta) que cuente los caminos distintos en un grafo sin ciclos dado como objeto {nodo: [vecinos]}',
   'function contarCaminos(g,a,b){var m={};function f(x){if(x===b)return 1;if(m[x]!==undefined)return m[x];var s=0;(g[x]||[]).forEach(function(y){s+=f(y)});return m[x]=s}return f(a)}',
   ('contarCaminos({A:["B","C"],B:["D"],C:["D"],D:[]},"A","D")', '2'), ('contarCaminos({A:[]},"A","B")', '0'), ('contarCaminos({A:["B"]},"A","A")', '1'))
ex('Nodos alcanzables', 'una funcion alcanzables(grafo, inicio) que devuelva ordenados alfabeticamente los nodos a los que se llega desde inicio (incluido), con el grafo como objeto {nodo: [vecinos]}',
   'function alcanzables(g,s){var v={},p=[s];while(p.length){var x=p.pop();if(v[x])continue;v[x]=true;(g[x]||[]).forEach(function(y){p.push(y)})}return Object.keys(v).sort()}',
   ('alcanzables({A:["B"],B:["C","A"],C:[],D:["A"]},"A")', '["A","B","C"]'), ('alcanzables({},"X")', '["X"]'))
ex('Grado de los nodos', 'una funcion grados(aristas) que reciba una lista de aristas [a, b] sin direccion y devuelva un objeto {nodo: numero de aristas que tocan el nodo}, con las claves ordenadas',
   'function grados(e){var g={};e.forEach(function(p){g[p[0]]=(g[p[0]]||0)+1;g[p[1]]=(g[p[1]]||0)+1});var r={};Object.keys(g).sort().forEach(function(k){r[k]=g[k]});return r}',
   ('grados([["a","b"],["b","c"]])', '{"a":1,"b":2,"c":1}'), ('grados([])', '{}'))
ex('Clase Contador', 'una clase Contador con metodos sumar(clave) que sume 1 a esa clave, valor(clave) que devuelva su cuenta (0 si no existe) y mayor() que devuelva la clave con mas cuenta (la primera que llego a ese valor si empatan, null si no hay)',
   'class Contador{constructor(){this.c={};this.o=[]}sumar(k){if(!(k in this.c)){this.c[k]=0;this.o.push(k)}this.c[k]++}valor(k){return this.c[k]||0}mayor(){var b=null,m=0;for(var k of this.o)if(this.c[k]>m){m=this.c[k];b=k}return b}}',
   ('(function(){var c=new Contador();c.sumar("a");c.sumar("b");c.sumar("b");return [c.valor("b"),c.valor("x"),c.mayor()]})()', '[2,0,"b"]'), ('new Contador().mayor()', 'null'))
ex('Clase Temporizador simulado', 'una clase Reloj con metodos avanzar(ms), programar(ms, nombre) que apunte un aviso para cuando hayan pasado ms desde ahora, y vencidos() que devuelva y quite los nombres ya vencidos en orden de vencimiento (empate: en el orden en que se programaron)',
   'class Reloj{constructor(){this.t=0;this.a=[];this.n=0}avanzar(ms){this.t+=ms}programar(ms,n){this.a.push([this.t+ms,this.n++,n])}vencidos(){var t=this.t,v=this.a.filter(function(x){return x[0]<=t}).sort(function(x,y){return x[0]-y[0]||x[1]-y[1]});this.a=this.a.filter(function(x){return x[0]>t});return v.map(function(x){return x[2]})}}',
   ('(function(){var r=new Reloj();r.programar(100,"b");r.programar(50,"a");r.avanzar(60);var x=r.vencidos();r.avanzar(60);return [x,r.vencidos(),r.vencidos()]})()', '[["a"],["b"],[]]'))

ex('Suma de pares', 'una funcion sumaPares(n) que sume los numeros pares desde 2 hasta n (incluido si es par)',
   'function sumaPares(n){var s=0;for(var i=2;i<=n;i+=2)s+=i;return s}',
   ('sumaPares(10)', '30'), ('sumaPares(1)', '0'), ('sumaPares(7)', '12'))
ex('Potencia sin operador', 'una funcion potencia(b, e) que calcule b elevado a e (e entero mayor o igual que 0) multiplicando, sin ** ni Math.pow',
   'function potencia(b,e){var r=1;for(var i=0;i<e;i++)r*=b;return r}',
   ('potencia(2,10)', '1024'), ('potencia(5,0)', '1'), ('potencia(-3,3)', '-27'))
ex('Numero de cifras', 'una funcion numeroCifras(n) que cuente las cifras de un entero (el 0 tiene una, el signo no cuenta) sin pasarlo a texto',
   'function numeroCifras(n){n=Math.abs(n);var c=1;while(n>=10){n=Math.floor(n/10);c++}return c}',
   ('numeroCifras(12345)', '5'), ('numeroCifras(0)', '1'), ('numeroCifras(-70)', '2'))
ex('Cifra mayor', 'una funcion cifraMayor(n) que devuelva la cifra mas alta de un entero positivo sin pasarlo a texto',
   'function cifraMayor(n){var m=0;do{m=Math.max(m,n%10);n=Math.floor(n/10)}while(n>0);return m}',
   ('cifraMayor(3829)', '9'), ('cifraMayor(0)', '0'), ('cifraMayor(111)', '1'))
ex('Primo siguiente', 'una funcion primoSiguiente(n) que devuelva el primer numero primo mayor que n',
   'function primoSiguiente(n){function p(x){if(x<2)return false;for(var i=2;i*i<=x;i++)if(x%i===0)return false;return true}var k=n+1;while(!p(k))k++;return k}',
   ('primoSiguiente(10)', '11'), ('primoSiguiente(13)', '17'), ('primoSiguiente(0)', '2'))
ex('Suma de primos', 'una funcion sumaPrimos(n) que sume todos los primos menores o iguales que n usando una criba',
   'function sumaPrimos(n){if(n<2)return 0;var c=new Array(n+1).fill(true),s=0;for(var i=2;i<=n;i++){if(!c[i])continue;s+=i;for(var j=i*i;j<=n;j+=i)c[j]=false}return s}',
   ('sumaPrimos(10)', '17'), ('sumaPrimos(1)', '0'), ('sumaPrimos(2)', '2'), ('sumaPrimos(30)', '129'))
ex('Numero abundante', 'una funcion tipoNumero(n) que devuelva "perfecto", "abundante" o "deficiente" segun la suma de los divisores propios de n sea igual, mayor o menor que n',
   'function tipoNumero(n){var s=0;for(var i=1;i<n;i++)if(n%i===0)s+=i;return s===n?"perfecto":s>n?"abundante":"deficiente"}',
   ('tipoNumero(6)', '"perfecto"'), ('tipoNumero(12)', '"abundante"'), ('tipoNumero(8)', '"deficiente"'))
ex('Media de notas', 'una funcion mediaNotas(notas) que devuelva la media redondeada a dos decimales como numero, o 0 si la lista esta vacia',
   'function mediaNotas(l){if(!l.length)return 0;var s=0;l.forEach(function(x){s+=x});return Math.round(s/l.length*100)/100}',
   ('mediaNotas([5,6,8])', '6.33'), ('mediaNotas([])', '0'), ('mediaNotas([10])', '10'))
ex('Moda de una lista', 'una funcion moda(lista) que devuelva el numero que mas se repite (el menor si empatan), o null si la lista esta vacia',
   'function moda(l){var c={},b=null,m=0;l.forEach(function(x){c[x]=(c[x]||0)+1});Object.keys(c).map(Number).forEach(function(x){if(c[x]>m||(c[x]===m&&x<b)){m=c[x];b=x}});return b}',
   ('moda([1,2,2,3,3])', '2'), ('moda([7])', '7'), ('moda([])', 'null'))
ex('Rango de una lista', 'una funcion rango(lista) que devuelva la diferencia entre el mayor y el menor, o 0 si esta vacia, recorriendo la lista una sola vez',
   'function rango(l){if(!l.length)return 0;var a=l[0],b=l[0];for(var i=1;i<l.length;i++){if(l[i]<a)a=l[i];if(l[i]>b)b=l[i]}return b-a}',
   ('rango([3,9,1,4])', '8'), ('rango([])', '0'), ('rango([5])', '0'))
ex('Hora a minutos', 'una funcion aMinutos(hora) que pase un texto "HH:MM" a minutos desde medianoche',
   'function aMinutos(h){var p=h.split(":");return Number(p[0])*60+Number(p[1])}',
   ('aMinutos("01:30")', '90'), ('aMinutos("00:00")', '0'), ('aMinutos("23:59")', '1439'))
ex('Minutos a hora', 'una funcion aHora(minutos) que pase minutos desde medianoche a texto "HH:MM" con dos cifras cada parte (si pasa de 1440 vuelve a empezar)',
   'function aHora(m){m=m%1440;var h=Math.floor(m/60),n=m%60;return (h<10?"0":"")+h+":"+(n<10?"0":"")+n}',
   ('aHora(90)', '"01:30"'), ('aHora(0)', '"00:00"'), ('aHora(1500)', '"01:00"'))
ex('Edad cumplida', 'una funcion edad(nacimiento, hoy) que reciba dos fechas como texto "AAAA-MM-DD" y devuelva los anos cumplidos',
   'function edad(a,b){var x=a.split("-").map(Number),y=b.split("-").map(Number),e=y[0]-x[0];if(y[1]<x[1]||(y[1]===x[1]&&y[2]<x[2]))e--;return e}',
   ('edad("2000-05-20","2026-05-19")', '25'), ('edad("2000-05-20","2026-05-20")', '26'), ('edad("2010-01-01","2010-12-31")', '0'))
ex('Trimestre de una fecha', 'una funcion trimestre(fecha) que devuelva el trimestre (1 a 4) de una fecha escrita "AAAA-MM-DD"',
   'function trimestre(f){return Math.floor((Number(f.split("-")[1])-1)/3)+1}',
   ('trimestre("2026-01-15")', '1'), ('trimestre("2026-06-30")', '2'), ('trimestre("2026-12-01")', '4'))
ex('Precio con descuento', 'una funcion precioFinal(precio, descuento) que aplique un descuento en tanto por ciento y redondee a centimos',
   'function precioFinal(p,d){return Math.round(p*(100-d))/100}',
   ('precioFinal(100,15)', '85'), ('precioFinal(19.99,10)', '17.99'), ('precioFinal(50,0)', '50'))
ex('Cambio en billetes', 'una funcion desglose(cantidad) que reparta una cantidad entera de euros en billetes y monedas de 50, 20, 10, 5, 2 y 1, devolviendo un objeto solo con los que se usan',
   'function desglose(c){var r={};[50,20,10,5,2,1].forEach(function(v){var n=Math.floor(c/v);if(n){r[v]=n;c-=n*v}});return r}',
   ('desglose(88)', '{"1":1,"2":1,"5":1,"10":1,"20":1,"50":1}'), ('desglose(40)', '{"20":2}'), ('desglose(0)', '{}'))
ex('Interes compuesto', 'una funcion interesCompuesto(capital, tanto, anios) que devuelva el capital final con interes compuesto anual, redondeado a centimos',
   'function interesCompuesto(c,t,a){for(var i=0;i<a;i++)c*=1+t/100;return Math.round(c*100)/100}',
   ('interesCompuesto(1000,5,2)', '1102.5'), ('interesCompuesto(500,0,10)', '500'), ('interesCompuesto(100,10,3)', '133.1'))
ex('Indice de masa corporal', 'una funcion imc(peso, altura) que devuelva [valor redondeado a un decimal, "bajo", "normal", "alto" u "obeso"] con los cortes 18.5, 25 y 30',
   'function imc(p,a){var v=p/(a*a),c=v<18.5?"bajo":v<25?"normal":v<30?"alto":"obeso";return [Math.round(v*10)/10,c]}',
   ('imc(70,1.75)', '[22.9,"normal"]'), ('imc(50,1.8)', '[15.4,"bajo"]'), ('imc(100,1.7)', '[34.6,"obeso"]'))
ex('Conversor de temperaturas', 'una funcion convertir(valor, de, a) con unidades "C", "F" y "K" que devuelva el valor convertido redondeado a dos decimales',
   'function convertir(v,d,a){var c=d==="C"?v:d==="F"?(v-32)*5/9:v-273.15,r=a==="C"?c:a==="F"?c*9/5+32:c+273.15;return Math.round(r*100)/100}',
   ('convertir(100,"C","F")', '212'), ('convertir(0,"K","C")', '-273.15'), ('convertir(32,"F","K")', '273.15'))
ex('Distancia entre puntos', 'una funcion distancia(a, b) que devuelva la distancia entre dos puntos [x, y] redondeada a dos decimales',
   'function distancia(a,b){var dx=a[0]-b[0],dy=a[1]-b[1];return Math.round(Math.sqrt(dx*dx+dy*dy)*100)/100}',
   ('distancia([0,0],[3,4])', '5'), ('distancia([1,1],[2,2])', '1.41'), ('distancia([5,5],[5,5])', '0'))
ex('Area de triangulo', 'una funcion areaTriangulo(a, b, c) que calcule el area con los tres lados (formula de Heron), redondeada a dos decimales, o 0 si no forman triangulo',
   'function areaTriangulo(a,b,c){if(a+b<=c||a+c<=b||b+c<=a)return 0;var s=(a+b+c)/2;return Math.round(Math.sqrt(s*(s-a)*(s-b)*(s-c))*100)/100}',
   ('areaTriangulo(3,4,5)', '6'), ('areaTriangulo(1,1,3)', '0'), ('areaTriangulo(2,2,2)', '1.73'))
ex('Tipo de triangulo', 'una funcion tipoTriangulo(a, b, c) que devuelva "equilatero", "isosceles", "escaleno" o "no es triangulo"',
   'function tipoTriangulo(a,b,c){if(a+b<=c||a+c<=b||b+c<=a)return "no es triangulo";if(a===b&&b===c)return "equilatero";if(a===b||b===c||a===c)return "isosceles";return "escaleno"}',
   ('tipoTriangulo(2,2,2)', '"equilatero"'), ('tipoTriangulo(2,2,3)', '"isosceles"'), ('tipoTriangulo(3,4,5)', '"escaleno"'), ('tipoTriangulo(1,2,3)', '"no es triangulo"'))
ex('Rectangulos que se tocan', 'una funcion seSolapan(a, b) que diga si dos rectangulos [x1, y1, x2, y2] (esquina inferior izquierda y superior derecha) comparten area (tocarse por un lado no cuenta)',
   'function seSolapan(a,b){return a[0]<b[2]&&b[0]<a[2]&&a[1]<b[3]&&b[1]<a[3]}',
   ('seSolapan([0,0,2,2],[1,1,3,3])', 'true'), ('seSolapan([0,0,1,1],[1,0,2,1])', 'false'), ('seSolapan([0,0,5,5],[1,1,2,2])', 'true'))
ex('Area de solape', 'una funcion areaSolape(a, b) que devuelva el area comun de dos rectangulos [x1, y1, x2, y2], o 0 si no se tocan',
   'function areaSolape(a,b){var w=Math.min(a[2],b[2])-Math.max(a[0],b[0]),h=Math.min(a[3],b[3])-Math.max(a[1],b[1]);return w>0&&h>0?w*h:0}',
   ('areaSolape([0,0,2,2],[1,1,3,3])', '1'), ('areaSolape([0,0,1,1],[2,2,3,3])', '0'), ('areaSolape([0,0,4,4],[1,1,2,3])', '2'))
ex('Bloques de letras iguales', 'una funcion bloquesDeLetras(texto) que divida el texto en trozos de letras iguales seguidas: "aaabcc" da ["aaa","b","cc"]',
   'function bloquesDeLetras(s){var r=[];for(var i=0;i<s.length;i++){if(i&&s[i]===s[i-1])r[r.length-1]+=s[i];else r.push(s[i])}return r}',
   ('bloquesDeLetras("aaabcc")', '["aaa","b","cc"]'), ('bloquesDeLetras("")', '[]'), ('bloquesDeLetras("ab")', '["a","b"]'))
ex('Mayor bloque repetido', 'una funcion mayorRacha(lista) que devuelva la longitud de la mayor racha de valores iguales seguidos',
   'function mayorRacha(l){var m=0,c=0;for(var i=0;i<l.length;i++){c=i&&l[i]===l[i-1]?c+1:1;if(c>m)m=c}return m}',
   ('mayorRacha([1,1,2,2,2,3])', '3'), ('mayorRacha([])', '0'), ('mayorRacha([5])', '1'))
ex('Racha creciente', 'una funcion rachaCreciente(lista) que devuelva la longitud del tramo seguido mas largo en que cada numero es mayor que el anterior',
   'function rachaCreciente(l){var m=0,c=0;for(var i=0;i<l.length;i++){c=i&&l[i]>l[i-1]?c+1:1;if(c>m)m=c}return m}',
   ('rachaCreciente([1,3,5,4,7])', '3'), ('rachaCreciente([2,2,2])', '1'), ('rachaCreciente([])', '0'))
ex('Dividir en partes iguales', 'una funcion repartir(lista, n) que reparta la lista en n trozos seguidos lo mas iguales posible; los primeros llevan uno mas si no sale exacto',
   'function repartir(l,n){var r=[],q=Math.floor(l.length/n),e=l.length%n,p=0;for(var i=0;i<n;i++){var t=q+(i<e?1:0);r.push(l.slice(p,p+t));p+=t}return r}',
   ('repartir([1,2,3,4,5],2)', '[[1,2,3],[4,5]]'), ('repartir([1,2],3)', '[[1],[2],[]]'), ('repartir([1,2,3,4],2)', '[[1,2],[3,4]]'))
ex('Intercalar listas', 'una funcion intercalar(a, b) que tome uno de cada lista por turnos empezando por a; lo que sobre de la mas larga va al final',
   'function intercalar(a,b){var r=[];for(var i=0;i<Math.max(a.length,b.length);i++){if(i<a.length)r.push(a[i]);if(i<b.length)r.push(b[i])}return r}',
   ('intercalar([1,2,3],["a","b"])', '[1,"a",2,"b",3]'), ('intercalar([],[1])', '[1]'), ('intercalar([],[])', '[]'))
ex('Quitar el mayor y el menor', 'una funcion mediaRecortada(lista) que haga la media quitando una vez el mayor y una vez el menor (null si hay menos de 3)',
   'function mediaRecortada(l){if(l.length<3)return null;var a=l.slice().sort(function(x,y){return x-y}).slice(1,-1),s=0;a.forEach(function(x){s+=x});return s/a.length}',
   ('mediaRecortada([1,5,5,9])', '5'), ('mediaRecortada([1,2])', 'null'), ('mediaRecortada([3,3,3])', '3'))
ex('Posiciones de un valor', 'una funcion posiciones(lista, x) que devuelva todas las posiciones en que aparece x',
   'function posiciones(l,x){var r=[];l.forEach(function(v,i){if(v===x)r.push(i)});return r}',
   ('posiciones([1,2,1,3,1],1)', '[0,2,4]'), ('posiciones([],1)', '[]'), ('posiciones(["a","b"],"b")', '[1]'))
ex('Contar parejas', 'una funcion contarParejas(lista) que cuente cuantas parejas de posiciones i < j tienen el mismo valor',
   'function contarParejas(l){var c={},r=0;l.forEach(function(x){r+=c[x]||0;c[x]=(c[x]||0)+1});return r}',
   ('contarParejas([1,2,1,1])', '3'), ('contarParejas([1,2,3])', '0'), ('contarParejas([])', '0'))
ex('Parejas con diferencia', 'una funcion parejasDiferencia(lista, k) que cuente cuantos pares distintos de valores {a, b} de la lista cumplen b - a = k (k mayor que 0)',
   'function parejasDiferencia(l,k){var s={},r=0;l.forEach(function(x){s[x]=true});Object.keys(s).forEach(function(x){if(s[Number(x)+k])r++});return r}',
   ('parejasDiferencia([1,5,3,4,2],2)', '3'), ('parejasDiferencia([1,1,3],2)', '1'), ('parejasDiferencia([],1)', '0'))
ex('Suma mas cercana', 'una funcion sumaCercana(lista, objetivo) que devuelva la suma de dos elementos distintos (por posicion) mas cercana al objetivo; en empate, la menor',
   'function sumaCercana(l,t){var b=null;for(var i=0;i<l.length;i++)for(var j=i+1;j<l.length;j++){var s=l[i]+l[j];if(b===null||Math.abs(s-t)<Math.abs(b-t)||(Math.abs(s-t)===Math.abs(b-t)&&s<b))b=s}return b}',
   ('sumaCercana([1,4,6,9],12)', '13'), ('sumaCercana([1,2],10)', '3'), ('sumaCercana([1,3,5],7)', '6'))
ex('Ordenar por insercion', 'una funcion ordenarInsercion(lista) que ordene una copia de la lista con el metodo de insercion, sin usar sort',
   'function ordenarInsercion(l){var a=l.slice();for(var i=1;i<a.length;i++){var x=a[i],j=i-1;while(j>=0&&a[j]>x){a[j+1]=a[j];j--}a[j+1]=x}return a}',
   ('ordenarInsercion([5,2,9,1])', '[1,2,5,9]'), ('ordenarInsercion([])', '[]'), ('ordenarInsercion([3,3,1])', '[1,3,3]'))
ex('Ordenar por seleccion', 'una funcion ordenarSeleccion(lista) que ordene una copia buscando cada vez el menor de lo que queda, sin usar sort',
   'function ordenarSeleccion(l){var a=l.slice();for(var i=0;i<a.length;i++){var m=i;for(var j=i+1;j<a.length;j++)if(a[j]<a[m])m=j;var t=a[i];a[i]=a[m];a[m]=t}return a}',
   ('ordenarSeleccion([5,2,9,1])', '[1,2,5,9]'), ('ordenarSeleccion([])', '[]'), ('ordenarSeleccion([-1,-5])', '[-5,-1]'))
ex('Ordenar por burbuja', 'una funcion ordenarBurbuja(lista) que devuelva [lista ordenada, numero de intercambios] usando el metodo de la burbuja',
   'function ordenarBurbuja(l){var a=l.slice(),n=0;for(var i=0;i<a.length;i++)for(var j=0;j<a.length-1-i;j++)if(a[j]>a[j+1]){var t=a[j];a[j]=a[j+1];a[j+1]=t;n++}return [a,n]}',
   ('ordenarBurbuja([3,2,1])', '[[1,2,3],3]'), ('ordenarBurbuja([1,2])', '[[1,2],0]'), ('ordenarBurbuja([])', '[[],0]'))
ex('Ordenar por cuenta', 'una funcion ordenarCuenta(lista) que ordene enteros entre 0 y 100 contando cuantas veces sale cada uno, sin usar sort',
   'function ordenarCuenta(l){var c=new Array(101).fill(0),r=[];l.forEach(function(x){c[x]++});for(var v=0;v<=100;v++)for(var k=0;k<c[v];k++)r.push(v);return r}',
   ('ordenarCuenta([3,0,3,100,1])', '[0,1,3,3,100]'), ('ordenarCuenta([])', '[]'))
ex('Ordenar palabras por longitud', 'una funcion porLongitud(palabras) que ordene por longitud de menor a mayor y, a igual longitud, alfabeticamente',
   'function porLongitud(l){return l.slice().sort(function(a,b){return a.length-b.length||(a<b?-1:a>b?1:0)})}',
   ('porLongitud(["pera","uva","kiwi","higo"])', '["uva","higo","kiwi","pera"]'), ('porLongitud([])', '[]'))
ex('Buscar en lista de objetos', 'una funcion buscarPor(lista, campo, valor) que devuelva el primer objeto cuyo campo vale valor, o null',
   'function buscarPor(l,c,v){for(var i=0;i<l.length;i++)if(l[i][c]===v)return l[i];return null}',
   ('buscarPor([{id:1,n:"a"},{id:2,n:"b"}],"id",2)', '{"id":2,"n":"b"}'), ('buscarPor([],"id",1)', 'null'))
ex('Sumar por grupo', 'una funcion sumarPorGrupo(lista) que reciba objetos {grupo, valor} y devuelva un objeto con la suma de valores de cada grupo',
   'function sumarPorGrupo(l){var r={};l.forEach(function(o){r[o.grupo]=(r[o.grupo]||0)+o.valor});return r}',
   ('sumarPorGrupo([{grupo:"a",valor:2},{grupo:"b",valor:5},{grupo:"a",valor:3}])', '{"a":5,"b":5}'), ('sumarPorGrupo([])', '{}'))
ex('Invertir objeto', 'una funcion invertirObjeto(obj) que cambie claves por valores: {a:"x", b:"y"} da {x:"a", y:"b"} (si un valor se repite gana la ultima clave)',
   'function invertirObjeto(o){var r={};Object.keys(o).forEach(function(k){r[o[k]]=k});return r}',
   ('invertirObjeto({a:"x",b:"y"})', '{"x":"a","y":"b"}'), ('invertirObjeto({a:1,b:1})', '{"1":"b"}'), ('invertirObjeto({})', '{}'))
ex('Mezclar objetos', 'una funcion mezclar(a, b) que devuelva un objeto nuevo con las claves de los dos; si una clave esta en ambos y los dos valores son numeros, se suman, si no gana b',
   'function mezclar(a,b){var r={};Object.keys(a).forEach(function(k){r[k]=a[k]});Object.keys(b).forEach(function(k){r[k]=typeof r[k]==="number"&&typeof b[k]==="number"?r[k]+b[k]:b[k]});return r}',
   ('mezclar({x:1,y:"a"},{x:2,y:"b",z:3})', '{"x":3,"y":"b","z":3}'), ('mezclar({},{})', '{}'))
ex('Leer ruta en objeto', 'una funcion leerRuta(obj, ruta) que siga una ruta con puntos como "a.b.c" y devuelva el valor o undefined si algo falta (la prueba lo pasa a null)',
   'function leerRuta(o,r){var p=r.split(".");for(var i=0;i<p.length;i++){if(o===null||typeof o!=="object"||!(p[i] in o))return undefined;o=o[p[i]]}return o}',
   ('leerRuta({a:{b:{c:5}}},"a.b.c")', '5'), ('leerRuta({a:{}},"a.b.c")===undefined', 'true'), ('leerRuta({a:[7,8]},"a.1")', '8'))
ex('Contar claves anidadas', 'una funcion contarClaves(obj) que cuente todas las claves del objeto y de los objetos que tenga dentro (las listas no se cuentan como objetos)',
   'function contarClaves(o){var n=0;Object.keys(o).forEach(function(k){n++;var v=o[k];if(v&&typeof v==="object"&&!Array.isArray(v))n+=contarClaves(v)});return n}',
   ('contarClaves({a:1,b:{c:2,d:{e:3}}})', '5'), ('contarClaves({})', '0'), ('contarClaves({a:[1,2]})', '1'))
ex('Cifras en palabras sueltas', 'una funcion deletrear(n) que devuelva las cifras del numero en palabras separadas por guiones: 305 da "tres-cero-cinco"',
   'function deletrear(n){var w=["cero","uno","dos","tres","cuatro","cinco","seis","siete","ocho","nueve"];return String(n).split("").map(function(c){return w[Number(c)]}).join("-")}',
   ('deletrear(305)', '"tres-cero-cinco"'), ('deletrear(0)', '"cero"'))
ex('Numero ordinal', 'una funcion ordinal(n) que devuelva en palabras el ordinal de n, de 1 a 10: primero, segundo, tercero, cuarto, quinto, sexto, septimo, octavo, noveno, decimo',
   'function ordinal(n){return ["primero","segundo","tercero","cuarto","quinto","sexto","septimo","octavo","noveno","decimo"][n-1]}',
   ('ordinal(1)', '"primero"'), ('ordinal(10)', '"decimo"'), ('ordinal(3)', '"tercero"'))
ex('Plural sencillo', 'una funcion plural(palabra) que forme el plural en castellano sin tildes: termina en vocal mas "s", en "z" cambia a "ces", en otra consonante mas "es"',
   'function plural(p){var u=p[p.length-1];if("aeiou".indexOf(u)>=0)return p+"s";if(u==="z")return p.slice(0,-1)+"ces";return p+"es"}',
   ('plural("casa")', '"casas"'), ('plural("luz")', '"luces"'), ('plural("papel")', '"papeles"'))
ex('Contar con plural', 'una funcion contar(n, palabra) que devuelva "1 gato", "3 gatos", "0 gatos" (plural anadiendo s salvo si n es 1)',
   'function contar(n,p){return n+" "+p+(n===1?"":"s")}',
   ('contar(1,"gato")', '"1 gato"'), ('contar(3,"gato")', '"3 gatos"'), ('contar(0,"perro")', '"0 perros"'))
ex('Rellenar a la izquierda', 'una funcion rellenar(texto, ancho, caracter) que anada caracter por la izquierda hasta llegar a ancho, sin usar padStart',
   'function rellenar(s,w,c){s=String(s);while(s.length<w)s=c+s;return s}',
   ('rellenar("7",3,"0")', '"007"'), ('rellenar("hola",2,"*")', '"hola"'), ('rellenar("",2,"-")', '"--"'))
ex('Centrar texto', 'una funcion centrar(texto, ancho) que ponga espacios a los dos lados para centrarlo; si sobra uno, va a la derecha',
   'function centrar(s,w){var f=w-s.length;if(f<=0)return s;var i=Math.floor(f/2);return " ".repeat(i)+s+" ".repeat(f-i)}',
   ('centrar("ab",6)', '"  ab  "'), ('centrar("ab",5)', '" ab  "'), ('centrar("hola",2)', '"hola"'))
ex('Cortar con puntos', 'una funcion recortar(texto, max) que deje el texto como esta si cabe en max letras y si no lo corte y acabe en "..." sin pasar de max en total',
   'function recortar(s,m){return s.length<=m?s:s.slice(0,Math.max(0,m-3))+"..."}',
   ('recortar("hola mundo",7)', '"hola..."'), ('recortar("hola",10)', '"hola"'), ('recortar("abcdef",6)', '"abcdef"'))
ex('Partir en lineas', 'una funcion partirLineas(texto, ancho) que reparta las palabras en lineas de como mucho ancho letras sin cortar palabras (una palabra mas larga va sola)',
   'function partirLineas(s,w){var r=[],l="";s.split(" ").filter(function(x){return x}).forEach(function(p){if(!l)l=p;else if(l.length+1+p.length<=w)l+=" "+p;else{r.push(l);l=p}});if(l)r.push(l);return r}',
   ('partirLineas("el perro come pan",8)', '["el perro","come pan"]'), ('partirLineas("supercalifragilistico es",5)', '["supercalifragilistico","es"]'), ('partirLineas("",5)', '[]'))
ex('Quitar espacios dobles', 'una funcion limpiarEspacios(texto) que quite los espacios del principio y del final y deje uno solo entre palabras, sin usar expresiones regulares',
   'function limpiarEspacios(s){var r="",e=false;for(var c of s){if(c===" "){e=true;continue}if(e&&r)r+=" ";e=false;r+=c}return r}',
   ('limpiarEspacios("  hola   mundo  ")', '"hola mundo"'), ('limpiarEspacios("   ")', '""'), ('limpiarEspacios("a")', '"a"'))
ex('Contar lineas y palabras', 'una funcion estadisticas(texto) que devuelva [lineas, palabras, letras] como el programa wc (lineas separadas por \\n, palabras por espacios o saltos, letras = longitud total)',
   'function estadisticas(s){if(!s)return [0,0,0];var l=s.split("\\n").length,p=s.split(/[ \\n]+/).filter(function(x){return x}).length;return [l,p,s.length]}',
   ('estadisticas("hola mundo\\nadios")', '[2,3,16]'), ('estadisticas("")', '[0,0,0]'), ('estadisticas("a")', '[1,1,1]'))
ex('Clase Termometro', 'una clase Termometro con metodos anotar(grados), maxima(), minima() y media() (null las tres si no hay datos; media redondeada a un decimal)',
   'class Termometro{constructor(){this.d=[]}anotar(g){this.d.push(g)}maxima(){return this.d.length?Math.max.apply(null,this.d):null}minima(){return this.d.length?Math.min.apply(null,this.d):null}media(){if(!this.d.length)return null;var s=0;this.d.forEach(function(x){s+=x});return Math.round(s/this.d.length*10)/10}}',
   ('(function(){var t=new Termometro();t.anotar(20);t.anotar(25);t.anotar(18);return [t.maxima(),t.minima(),t.media()]})()', '[25,18,21]'), ('new Termometro().media()', 'null'))
ex('Clase Carrito', 'una clase Carrito con metodos poner(nombre, precio, cantidad) que sume a lo que ya hubiera, quitar(nombre), total() redondeado a centimos y articulos() con los nombres ordenados',
   'class Carrito{constructor(){this.c={}}poner(n,p,k){if(this.c[n])this.c[n].k+=k;else this.c[n]={p:p,k:k}}quitar(n){delete this.c[n]}total(){var t=0;for(var n in this.c)t+=this.c[n].p*this.c[n].k;return Math.round(t*100)/100}articulos(){return Object.keys(this.c).sort()}}',
   ('(function(){var c=new Carrito();c.poner("pan",1.2,2);c.poner("leche",0.9,1);c.poner("pan",1.2,1);c.quitar("x");return [c.total(),c.articulos()]})()', '[4.5,["leche","pan"]]'))
ex('Clase Semaforo', 'una clase Semaforo que empiece en "rojo" y con siguiente() pase a "verde", luego "ambar" y vuelva a "rojo"; estado() devuelve el color actual',
   'class Semaforo{constructor(){this.i=0}siguiente(){this.i=(this.i+1)%3}estado(){return ["rojo","verde","ambar"][this.i]}}',
   ('(function(){var s=new Semaforo();var r=[s.estado()];for(var i=0;i<3;i++){s.siguiente();r.push(s.estado())}return r})()', '["rojo","verde","ambar","rojo"]'))
ex('Historial con deshacer', 'una clase Editor con metodos escribir(texto) que lo anade al final, deshacer() que quita lo ultimo escrito, rehacer() que lo vuelve a poner y texto(); escribir despues de deshacer borra lo que se podia rehacer',
   'class Editor{constructor(){this.h=[];this.r=[]}escribir(t){this.h.push(t);this.r=[]}deshacer(){if(this.h.length)this.r.push(this.h.pop())}rehacer(){if(this.r.length)this.h.push(this.r.pop())}texto(){return this.h.join("")}}',
   ('(function(){var e=new Editor();e.escribir("ho");e.escribir("la");e.deshacer();var a=e.texto();e.rehacer();var b=e.texto();e.deshacer();e.escribir("!");e.rehacer();return [a,b,e.texto()]})()', '["ho","hola","ho!"]'))

ex('Vocales distintas', 'una funcion vocalesDistintas(texto) que cuente cuantas vocales distintas (a e i o u, sin tildes, sin distinguir mayusculas) aparecen',
   'function vocalesDistintas(s){var v={};for(var c of s.toLowerCase())if("aeiou".indexOf(c)>=0)v[c]=true;return Object.keys(v).length}',
   ('vocalesDistintas("Murcielago")', '5'), ('vocalesDistintas("xyz")', '0'), ('vocalesDistintas("Ana")', '1'))

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    old = set()
    for f in ('ejercicios.txt', 'ejercicios2.txt', 'ejercicios3.txt', 'ejercicios4.txt', 'ejercicios5.txt', 'ejercicios6.txt', 'ejercicios7.txt'):
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    rep = [t for t, *_ in E if t.lower() in old]
    if rep: sys.exit(f'titulos repetidos de otros niveles: {rep}')
    if len({t for t, *_ in E}) != len(E): sys.exit('titulos repetidos dentro del nivel 8')
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E:
        assert '\t' not in t + task + test and '\n' not in t + task + test and all(ord(c) < 128 for c in t + task + test)
    (O / 'ejercicios8.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios8.txt')
