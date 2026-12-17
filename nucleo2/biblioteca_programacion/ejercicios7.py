# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 7 programming exercises for the AI's programmer (2026-12-13, user: "si" to notes and one more set
). Same format as ejercicios6.py: title, task (Spanish, after "Escribe en JavaScript "), test (prints OK
or FALLO with what came out) and a reference solution checked here with Node.js before it goes to the HP. None
repeats a title of levels 1-6. Only ASCII in the tests.
  ejercicios7.py   (writes salida/ejercicios7.txt: title<TAB>task<TAB>test)"""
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

ex('Invertir numero', 'una funcion invertirNumero(n) que devuelva el entero con las cifras al reves conservando el signo, sin pasarlo a texto',
   'function invertirNumero(n){var s=n<0?-1:1,x=Math.abs(n),r=0;while(x>0){r=r*10+x%10;x=Math.floor(x/10)}return s*r}',
   ('invertirNumero(123)', '321'), ('invertirNumero(-450)', '-54'), ('invertirNumero(0)', '0'))
ex('Numero capicua', 'una funcion esCapicua(n) que diga si un entero se lee igual al reves, sin pasarlo a texto (los negativos no lo son)',
   'function esCapicua(n){if(n<0)return false;var x=n,r=0;while(x>0){r=r*10+x%10;x=Math.floor(x/10)}return r===n}',
   ('esCapicua(12321)', 'true'), ('esCapicua(-121)', 'false'), ('esCapicua(10)', 'false'), ('esCapicua(0)', 'true'))
ex('Suma de dos cuadrados', 'una funcion sumaDeCuadrados(n) que diga si n es igual a a*a + b*b para algun par de enteros a y b mayores o iguales que 0',
   'function sumaDeCuadrados(n){var a=0,b=Math.floor(Math.sqrt(n));while(a<=b){var s=a*a+b*b;if(s===n)return true;if(s<n)a++;else b--}return false}',
   ('sumaDeCuadrados(5)', 'true'), ('sumaDeCuadrados(3)', 'false'), ('sumaDeCuadrados(0)', 'true'), ('sumaDeCuadrados(25)', 'true'))
ex('Siguiente permutacion', 'una funcion siguientePermutacion(lista) que devuelva una lista nueva con la siguiente ordenacion de los mismos numeros en orden de diccionario, o la menor de todas si ya era la ultima',
   'function siguientePermutacion(l){var a=l.slice(),i=a.length-2;while(i>=0&&a[i]>=a[i+1])i--;if(i>=0){var j=a.length-1;while(a[j]<=a[i])j--;var t=a[i];a[i]=a[j];a[j]=t}var b=a.slice(i+1).reverse();return a.slice(0,i+1).concat(b)}',
   ('siguientePermutacion([1,2,3])', '[1,3,2]'), ('siguientePermutacion([3,2,1])', '[1,2,3]'), ('siguientePermutacion([1,1,5])', '[1,5,1]'), ('siguientePermutacion([1,3,2])', '[2,1,3]'))
ex('Permutacion numero k', 'una funcion permutacionK(n, k) que devuelva como texto la permutacion numero k (contando desde 1) de las cifras 1..n en orden de diccionario, sin generarlas todas',
   'function permutacionK(n,k){var c=[],f=[1],r="";for(var i=1;i<=n;i++){c.push(i);f[i]=f[i-1]*i}k--;for(i=n;i>=1;i--){var p=Math.floor(k/f[i-1]);r+=c[p];c.splice(p,1);k%=f[i-1]}return r}',
   ('permutacionK(3,3)', '"213"'), ('permutacionK(4,9)', '"2314"'), ('permutacionK(1,1)', '"1"'))
ex('Mayor numero formado', 'una funcion mayorNumero(lista) que junte los numeros de la lista en el orden que forme el mayor numero posible y lo devuelva como texto (sin ceros sobrantes delante)',
   'function mayorNumero(l){var s=l.map(String).sort(function(a,b){return (b+a)<(a+b)?-1:(b+a)>(a+b)?1:0}).join("");return s[0]==="0"?"0":s}',
   ('mayorNumero([10,2])', '"210"'), ('mayorNumero([3,30,34,5,9])', '"9534330"'), ('mayorNumero([0,0])', '"0"'))
ex('Regiones rodeadas', 'una funcion rodear(tablero) que reciba una lista de textos con X y O y devuelva otra donde toda O que no este unida (arriba, abajo, izquierda o derecha) a una O del borde pasa a ser X',
   'function rodear(t){var g=t.map(function(f){return f.split("")}),h=g.length,w=h?g[0].length:0;function m(i,j){if(i<0||j<0||i>=h||j>=w||g[i][j]!=="O")return;g[i][j]="S";m(i+1,j);m(i-1,j);m(i,j+1);m(i,j-1)}for(var i=0;i<h;i++){m(i,0);m(i,w-1)}for(var j=0;j<w;j++){m(0,j);m(h-1,j)}return g.map(function(f){return f.map(function(c){return c==="S"?"O":"X"}).join("")})}',
   ('rodear(["XXXX","XOOX","XXOX","XOXX"])', '["XXXX","XXXX","XXXX","XOXX"]'), ('rodear(["O"])', '["O"]'), ('rodear([])', '[]'))
ex('Puntos en una recta', 'una funcion puntosEnRecta(puntos) que devuelva cuantos puntos [x, y] hay como maximo sobre una misma linea recta (los puntos son distintos)',
   'function puntosEnRecta(p){if(p.length<3)return p.length;var r=0;function g(a,b){return b?g(b,a%b):a}for(var i=0;i<p.length;i++){var m={},b=0;for(var j=i+1;j<p.length;j++){var dx=p[j][0]-p[i][0],dy=p[j][1]-p[i][1],d=g(Math.abs(dx),Math.abs(dy));dx/=d;dy/=d;if(dx<0||(dx===0&&dy<0)){dx=-dx;dy=-dy}var k=dx+","+dy;m[k]=(m[k]||0)+1;b=Math.max(b,m[k])}r=Math.max(r,b+1)}return r}',
   ('puntosEnRecta([[1,1],[2,2],[3,3]])', '3'), ('puntosEnRecta([[1,1],[3,2],[5,3],[4,1],[2,3],[1,4]])', '4'), ('puntosEnRecta([[0,0]])', '1'))
ex('Area de poligono', 'una funcion areaPoligono(puntos) que devuelva el area de un poligono simple dado por sus vertices [x, y] en orden (formula del cordon de zapato)',
   'function areaPoligono(p){var s=0;for(var i=0;i<p.length;i++){var j=(i+1)%p.length;s+=p[i][0]*p[j][1]-p[j][0]*p[i][1]}return Math.abs(s)/2}',
   ('areaPoligono([[0,0],[4,0],[4,3],[0,3]])', '12'), ('areaPoligono([[0,0],[4,0],[0,3]])', '6'), ('areaPoligono([[0,0],[2,0],[2,2],[1,1],[0,2]])', '3'))
ex('Punto dentro de poligono', 'una funcion puntoDentro(punto, poligono) que diga si el punto [x, y] esta dentro del poligono (lista de vertices) contando cuantas veces corta los lados un rayo hacia la derecha',
   'function puntoDentro(q,p){var d=false;for(var i=0,j=p.length-1;i<p.length;j=i++){var a=p[i],b=p[j];if((a[1]>q[1])!==(b[1]>q[1])&&q[0]<(b[0]-a[0])*(q[1]-a[1])/(b[1]-a[1])+a[0])d=!d}return d}',
   ('puntoDentro([2,2],[[0,0],[4,0],[4,4],[0,4]])', 'true'), ('puntoDentro([5,2],[[0,0],[4,0],[4,4],[0,4]])', 'false'), ('puntoDentro([1,3],[[0,0],[4,0],[0,4]])', 'false'))
ex('Envolvente convexa', 'una funcion envolvente(puntos) que devuelva los vertices de la envolvente convexa de los puntos, sin puntos que esten en medio de un lado, empezando por el de menor x (y menor y si empatan) y en sentido contrario a las agujas del reloj',
   'function envolvente(p){var s=p.slice().sort(function(a,b){return a[0]-b[0]||a[1]-b[1]});if(s.length<3)return s;function c(o,a,b){return (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])}var lo=[],up=[];s.forEach(function(q){while(lo.length>1&&c(lo[lo.length-2],lo[lo.length-1],q)<=0)lo.pop();lo.push(q)});s.slice().reverse().forEach(function(q){while(up.length>1&&c(up[up.length-2],up[up.length-1],q)<=0)up.pop();up.push(q)});return lo.slice(0,-1).concat(up.slice(0,-1))}',
   ('envolvente([[0,0],[2,0],[1,1],[2,2],[0,2],[1,0]])', '[[0,0],[2,0],[2,2],[0,2]]'), ('envolvente([[1,1]])', '[[1,1]]'), ('envolvente([[0,0],[3,1],[1,3],[1,1]])', '[[0,0],[3,1],[1,3]]'))
ex('Insertar intervalo', 'una funcion insertarIntervalo(lista, nuevo) que meta el intervalo nuevo [inicio, fin] en una lista ordenada de intervalos que no se solapan, juntando los que se toquen o solapen, y devuelva la lista ordenada',
   'function insertarIntervalo(l,n){var r=[],i=0,a=n[0],b=n[1];while(i<l.length&&l[i][1]<a)r.push(l[i++]);while(i<l.length&&l[i][0]<=b){a=Math.min(a,l[i][0]);b=Math.max(b,l[i][1]);i++}r.push([a,b]);while(i<l.length)r.push(l[i++]);return r}',
   ('insertarIntervalo([[1,3],[6,9]],[2,5])', '[[1,5],[6,9]]'), ('insertarIntervalo([[1,2],[3,5],[6,7],[8,10]],[4,8])', '[[1,2],[3,10]]'), ('insertarIntervalo([],[5,7])', '[[5,7]]'), ('insertarIntervalo([[1,5]],[6,8])', '[[1,5],[6,8]]'))
ex('Escalera de palabras', 'una funcion escaleraPalabras(inicio, fin, lista) que devuelva cuantas palabras tiene la cadena mas corta de inicio a fin cambiando una sola letra cada vez y usando solo palabras de la lista (inicio y fin incluidas), o 0 si no se puede',
   'function escaleraPalabras(a,z,l){var d=new Set(l);if(!d.has(z))return 0;var c=[a],n=1,v=new Set([a]);while(c.length){var s=[];for(var w of c){if(w===z)return n;for(var i=0;i<w.length;i++)for(var k=97;k<123;k++){var x=w.slice(0,i)+String.fromCharCode(k)+w.slice(i+1);if(d.has(x)&&!v.has(x)){v.add(x);s.push(x)}}}c=s;n++}return 0}',
   ('escaleraPalabras("hit","cog",["hot","dot","dog","lot","log","cog"])', '5'), ('escaleraPalabras("hit","cog",["hot","dot","dog","lot","log"])', '0'), ('escaleraPalabras("a","c",["a","b","c"])', '2'))
ex('Cuadrado de unos', 'una funcion cuadradoDeUnos(m) que reciba una lista de textos de 0 y 1 y devuelva el area del mayor cuadrado formado solo por unos',
   'function cuadradoDeUnos(m){var b=0,d=[];for(var i=0;i<m.length;i++){d[i]=[];for(var j=0;j<m[i].length;j++){d[i][j]=m[i][j]==="1"?(i&&j?Math.min(d[i-1][j],d[i][j-1],d[i-1][j-1])+1:1):0;b=Math.max(b,d[i][j])}}return b*b}',
   ('cuadradoDeUnos(["10100","10111","11111","10010"])', '4'), ('cuadradoDeUnos(["0"])', '0'), ('cuadradoDeUnos(["11","11"])', '4'))
ex('Es subsecuencia', 'una funcion esSubsecuencia(corto, largo) que diga si las letras de corto aparecen en largo en el mismo orden, aunque haya otras letras en medio',
   'function esSubsecuencia(a,b){var i=0;for(var j=0;j<b.length&&i<a.length;j++)if(a[i]===b[j])i++;return i===a.length}',
   ('esSubsecuencia("abc","ahbgdc")', 'true'), ('esSubsecuencia("axc","ahbgdc")', 'false'), ('esSubsecuencia("","abc")', 'true'))
ex('Ordenar tres colores', 'una funcion ordenarColores(lista) que ordene una lista de 0, 1 y 2 en una sola pasada con tres indices, sin sort ni contar, y la devuelva',
   'function ordenarColores(l){var a=l.slice(),lo=0,i=0,hi=a.length-1;while(i<=hi){if(a[i]===0){var t=a[i];a[i]=a[lo];a[lo]=t;lo++;i++}else if(a[i]===2){t=a[i];a[i]=a[hi];a[hi]=t;hi--}else i++}return a}',
   ('ordenarColores([2,0,2,1,1,0])', '[0,0,1,1,2,2]'), ('ordenarColores([2,0,1])', '[0,1,2]'), ('ordenarColores([])', '[]'))
ex('Numero repetido', 'una funcion numeroRepetido(lista) que, en una lista de n+1 numeros entre 1 y n con un solo numero repetido (quiza varias veces), lo encuentre sin cambiar la lista (pista: tortuga y liebre)',
   'function numeroRepetido(l){var a=l[0],b=l[0];do{a=l[a];b=l[l[b]]}while(a!==b);a=l[0];while(a!==b){a=l[a];b=l[b]}return a}',
   ('numeroRepetido([1,3,4,2,2])', '2'), ('numeroRepetido([3,1,3,4,2])', '3'), ('numeroRepetido([2,2,2,2,2])', '2'))
ex('Primer positivo que falta', 'una funcion primerPositivo(lista) que devuelva el menor entero positivo que no esta en la lista',
   'function primerPositivo(l){var s=new Set(l),i=1;while(s.has(i))i++;return i}',
   ('primerPositivo([1,2,0])', '3'), ('primerPositivo([3,4,-1,1])', '2'), ('primerPositivo([7,8,9])', '1'), ('primerPositivo([])', '1'))
ex('Rectangulo de unos', 'una funcion rectanguloDeUnos(m) que reciba una lista de textos de 0 y 1 y devuelva el area del mayor rectangulo formado solo por unos (pista: cada fila es un histograma de alturas)',
   'function rectanguloDeUnos(m){if(!m.length)return 0;var w=m[0].length,h=new Array(w).fill(0),b=0;m.forEach(function(f){for(var j=0;j<w;j++)h[j]=f[j]==="1"?h[j]+1:0;var s=[];for(j=0;j<=w;j++){var x=j<w?h[j]:0;while(s.length&&h[s[s.length-1]]>=x){var t=h[s.pop()],i=s.length?s[s.length-1]:-1;b=Math.max(b,t*(j-i-1))}s.push(j)}});return b}',
   ('rectanguloDeUnos(["10100","10111","11111","10010"])', '6'), ('rectanguloDeUnos(["0"])', '0'), ('rectanguloDeUnos(["111","111"])', '6'), ('rectanguloDeUnos([])', '0'))
ex('Pares delante', 'una funcion paresDelante(lista) que devuelva una lista con los numeros pares primero y luego los impares, cada grupo en el orden que tenia',
   'function paresDelante(l){return l.filter(function(x){return x%2===0}).concat(l.filter(function(x){return x%2!==0}))}',
   ('paresDelante([3,1,2,4])', '[2,4,3,1]'), ('paresDelante([1,3])', '[1,3]'), ('paresDelante([])', '[]'))
ex('Contar palindromos', 'una funcion contarPalindromos(texto) que cuente cuantos tramos seguidos del texto (contando cada posicion por separado) se leen igual al reves',
   'function contarPalindromos(s){var r=0;for(var c=0;c<2*s.length-1;c++){var a=c>>1,b=a+(c&1);while(a>=0&&b<s.length&&s[a]===s[b]){r++;a--;b++}}return r}',
   ('contarPalindromos("abc")', '3'), ('contarPalindromos("aaa")', '6'), ('contarPalindromos("")', '0'))
ex('Cortes en palindromos', 'una funcion cortesPalindromos(texto) que devuelva el menor numero de cortes para partir el texto en trozos que se lean todos igual al reves',
   'function cortesPalindromos(s){var n=s.length,c=[],p=[];for(var i=0;i<n;i++){p[i]=[];c[i]=i;for(var j=0;j<=i;j++)if(s[j]===s[i]&&(i-j<2||p[j+1][i-1])){p[j][i]=true;c[i]=j===0?0:Math.min(c[i],c[j-1]+1)}}return n?c[n-1]:0}',
   ('cortesPalindromos("aab")', '1'), ('cortesPalindromos("a")', '0'), ('cortesPalindromos("abcba")', '0'), ('cortesPalindromos("abcd")', '3'))
ex('Constante de Kaprekar', 'una funcion pasosKaprekar(n) que, para un numero de 4 cifras con al menos dos cifras distintas, cuente cuantas veces hay que restar (cifras de mayor a menor) menos (cifras de menor a mayor), con ceros delante si hace falta, hasta llegar a 6174',
   'function pasosKaprekar(n){var k=0;while(n!==6174){var d=String(n).padStart(4,"0").split("").sort();n=Number(d.slice().reverse().join(""))-Number(d.join(""));k++}return k}',
   ('pasosKaprekar(3524)', '3'), ('pasosKaprekar(6174)', '0'), ('pasosKaprekar(2111)', '5'))
ex('Conjetura de Collatz', 'una funcion pasosCollatz(n) que cuente los pasos hasta llegar a 1 si en cada paso un par se divide entre 2 y un impar pasa a 3*n+1',
   'function pasosCollatz(n){var k=0;while(n!==1){n=n%2===0?n/2:3*n+1;k++}return k}',
   ('pasosCollatz(1)', '0'), ('pasosCollatz(6)', '8'), ('pasosCollatz(27)', '111'))
ex('Suma de Fibonacci', 'una funcion sumaFibonacci(n) que escriba n (mayor que 0) como suma de numeros de Fibonacci distintos no seguidos, cogiendo siempre el mayor que quepa, y devuelva la lista de mayor a menor',
   'function sumaFibonacci(n){var f=[1,2];while(f[f.length-1]+f[f.length-2]<=n)f.push(f[f.length-1]+f[f.length-2]);var r=[];for(var i=f.length-1;i>=0;i--)if(f[i]<=n){r.push(f[i]);n-=f[i]}return r}',
   ('sumaFibonacci(100)', '[89,8,3]'), ('sumaFibonacci(1)', '[1]'), ('sumaFibonacci(64)', '[55,8,1]'))
ex('Raiz cubica entera', 'una funcion raizCubica(n) que devuelva el mayor entero r con r*r*r menor o igual que n (n entero mayor o igual que 0), con busqueda binaria y sin Math.cbrt ni potencias',
   'function raizCubica(n){var a=0,b=n;while(a<b){var m=Math.floor((a+b+1)/2);if(m*m*m<=n)a=m;else b=m-1}return a}',
   ('raizCubica(27)', '3'), ('raizCubica(26)', '2'), ('raizCubica(0)', '0'), ('raizCubica(1000000)', '100'))
ex('Base menos dos', 'una funcion baseMenosDos(n) que devuelva como texto el entero n escrito en base -2 (solo cifras 0 y 1)',
   'function baseMenosDos(n){if(n===0)return "0";var r="";while(n!==0){var d=((n%-2)+2)%2;r=d+r;n=(n-d)/-2}return r}',
   ('baseMenosDos(2)', '"110"'), ('baseMenosDos(3)', '"111"'), ('baseMenosDos(4)', '"100"'), ('baseMenosDos(0)', '"0"'), ('baseMenosDos(-1)', '"11"'))
ex('Mirar y decir', 'una funcion mirarYDecir(n) que devuelva el termino n de la serie "1", "11", "21", "1211", "111221" ... donde cada termino describe el anterior (cuantas veces seguidas sale cada cifra)',
   'function mirarYDecir(n){var s="1";for(var k=1;k<n;k++){var r="",i=0;while(i<s.length){var j=i;while(j<s.length&&s[j]===s[i])j++;r+=(j-i)+s[i];i=j}s=r}return s}',
   ('mirarYDecir(1)', '"1"'), ('mirarYDecir(4)', '"1211"'), ('mirarYDecir(6)', '"312211"'))
ex('Indice de equilibrio', 'una funcion indiceEquilibrio(lista) que devuelva la primera posicion donde la suma de lo que hay a su izquierda es igual a la suma de lo que hay a su derecha, o -1',
   'function indiceEquilibrio(l){var t=l.reduce(function(a,b){return a+b},0),s=0;for(var i=0;i<l.length;i++){if(s===t-s-l[i])return i;s+=l[i]}return -1}',
   ('indiceEquilibrio([1,7,3,6,5,6])', '3'), ('indiceEquilibrio([1,2,3])', '-1'), ('indiceEquilibrio([2,1,-1])', '0'))
ex('Lista montana', 'una funcion esMontana(lista) que diga si la lista sube estrictamente y luego baja estrictamente, con al menos 3 numeros y subida y bajada no vacias',
   'function esMontana(l){var i=0,n=l.length;while(i+1<n&&l[i]<l[i+1])i++;if(i===0||i===n-1)return false;while(i+1<n&&l[i]>l[i+1])i++;return i===n-1}',
   ('esMontana([0,3,2,1])', 'true'), ('esMontana([3,5,5])', 'false'), ('esMontana([1,2,3])', 'false'), ('esMontana([2,1])', 'false'))
ex('Texto repetido', 'una funcion esRepeticion(texto) que diga si el texto se puede formar repitiendo dos o mas veces un trozo suyo',
   'function esRepeticion(s){for(var k=1;k<=s.length/2;k++)if(s.length%k===0&&s.slice(0,k).repeat(s.length/k)===s)return true;return false}',
   ('esRepeticion("abab")', 'true'), ('esRepeticion("aba")', 'false'), ('esRepeticion("abcabcabc")', 'true'), ('esRepeticion("a")', 'false'))
ex('Caminos con obstaculos', 'una funcion caminosObstaculos(m) que reciba una lista de textos con . (libre) y # (obstaculo) y cuente los caminos de la esquina de arriba a la izquierda a la de abajo a la derecha moviendose solo a la derecha o hacia abajo',
   'function caminosObstaculos(m){var w=m[0].length,d=new Array(w).fill(0);d[0]=1;m.forEach(function(f){for(var j=0;j<w;j++){if(f[j]==="#")d[j]=0;else if(j)d[j]+=d[j-1]}});return d[w-1]}',
   ('caminosObstaculos(["...",".#.","..."])', '2'), ('caminosObstaculos(["#"])', '0'), ('caminosObstaculos(["...","...","..."])', '6'))
ex('Orden natural', 'una funcion ordenNatural(lista) que ordene textos comparando los trozos de cifras como numeros y el resto como texto, de forma que "a2" vaya antes que "a10"',
   'function ordenNatural(l){function p(s){return s.match(/\\d+|\\D+/g)||[]}return l.slice().sort(function(x,y){var a=p(x),b=p(y);for(var i=0;i<Math.min(a.length,b.length);i++){var u=a[i],v=b[i];if(/^\\d/.test(u)&&/^\\d/.test(v)){if(Number(u)!==Number(v))return Number(u)-Number(v)}else if(u!==v)return u<v?-1:1}return a.length-b.length})}',
   ('ordenNatural(["a10","a2","a1"])', '["a1","a2","a10"]'), ('ordenNatural(["foto12.jpg","foto3.jpg","doc.txt"])', '["doc.txt","foto3.jpg","foto12.jpg"]'), ('ordenNatural([])', '[]'))
ex('Camello a serpiente', 'una funcion aSerpiente(texto) que pase un nombre escrito asi "holaMundoBonito" a "hola_mundo_bonito" (cada mayuscula pasa a _ y minuscula)',
   'function aSerpiente(s){var r="";for(var c of s)r+=c>="A"&&c<="Z"?"_"+c.toLowerCase():c;return r}',
   ('aSerpiente("holaMundoBonito")', '"hola_mundo_bonito"'), ('aSerpiente("x")', '"x"'), ('aSerpiente("")', '""'))
ex('Serpiente a camello', 'una funcion aCamello(texto) que pase un nombre escrito asi "hola_mundo_bonito" a "holaMundoBonito" (cada letra detras de _ en mayuscula y sin el _)',
   'function aCamello(s){var r="",m=false;for(var c of s){if(c==="_"){m=true;continue}r+=m?c.toUpperCase():c;m=false}return r}',
   ('aCamello("hola_mundo_bonito")', '"holaMundoBonito"'), ('aCamello("x")', '"x"'), ('aCamello("")', '""'))
ex('Torres que se ven', 'una funcion torresVisibles(alturas) que cuente cuantas torres se ven mirando desde la izquierda (una se ve si es mas alta que todas las que tiene delante)',
   'function torresVisibles(h){var m=-Infinity,r=0;h.forEach(function(x){if(x>m){r++;m=x}});return r}',
   ('torresVisibles([3,1,4,1,5])', '3'), ('torresVisibles([5,4,3])', '1'), ('torresVisibles([])', '0'))
ex('Dias calurosos', 'una funcion diasParaCalor(temperaturas) que devuelva para cada dia cuantos dias hay que esperar a uno mas caluroso, o 0 si no lo hay (usa una pila)',
   'function diasParaCalor(t){var r=new Array(t.length).fill(0),s=[];for(var i=0;i<t.length;i++){while(s.length&&t[s[s.length-1]]<t[i]){var j=s.pop();r[j]=i-j}s.push(i)}return r}',
   ('diasParaCalor([73,74,75,71,69,72,76,73])', '[1,1,4,2,1,1,0,0]'), ('diasParaCalor([30,20])', '[0,0]'), ('diasParaCalor([])', '[]'))
ex('Asteroides que chocan', 'una funcion chocarAsteroides(lista) donde cada numero es un asteroide (positivo va a la derecha, negativo a la izquierda, el valor absoluto es su tamano): al chocar desaparece el menor, y si son iguales los dos. Devuelve los que quedan',
   'function chocarAsteroides(l){var s=[];l.forEach(function(a){var vivo=true;while(vivo&&a<0&&s.length&&s[s.length-1]>0){var t=s[s.length-1];if(t<-a){s.pop()}else{if(t===-a)s.pop();vivo=false}}if(vivo)s.push(a)});return s}',
   ('chocarAsteroides([5,10,-5])', '[5,10]'), ('chocarAsteroides([8,-8])', '[]'), ('chocarAsteroides([10,2,-5])', '[10]'), ('chocarAsteroides([-2,-1,1,2])', '[-2,-1,1,2]'))
ex('Quitar k cifras', 'una funcion quitarCifras(numero, k) que quite k cifras del texto numero para que quede el menor numero posible, sin ceros delante, y lo devuelva como texto ("0" si no queda nada)',
   'function quitarCifras(n,k){var s=[];for(var c of n){while(k>0&&s.length&&s[s.length-1]>c){s.pop();k--}s.push(c)}while(k-->0)s.pop();var r=s.join("").replace(/^0+/,"");return r||"0"}',
   ('quitarCifras("1432219",3)', '"1219"'), ('quitarCifras("10200",1)', '"200"'), ('quitarCifras("10",2)', '"0"'))
ex('Letras sin repetir en orden', 'una funcion letrasMenores(texto) que quite letras repetidas dejando cada letra una sola vez, de forma que el resultado sea el menor posible en orden de diccionario',
   'function letrasMenores(s){var u={},v={},r=[];for(var i=0;i<s.length;i++)u[s[i]]=i;for(i=0;i<s.length;i++){var c=s[i];if(v[c])continue;while(r.length&&r[r.length-1]>c&&u[r[r.length-1]]>i){v[r.pop()]=false}r.push(c);v[c]=true}return r.join("")}',
   ('letrasMenores("bcabc")', '"abc"'), ('letrasMenores("cbacdcbc")', '"acdb"'), ('letrasMenores("")', '""'))

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    old = set()
    for f in ('ejercicios.txt', 'ejercicios2.txt', 'ejercicios3.txt', 'ejercicios4.txt', 'ejercicios5.txt', 'ejercicios6.txt'):
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    rep = [t for t, *_ in E if t.lower() in old]
    if rep: sys.exit(f'titulos repetidos de otros niveles: {rep}')
    if len({t for t, *_ in E}) != len(E): sys.exit('titulos repetidos dentro del nivel 7')
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E:
        assert '\t' not in t + task + test and '\n' not in t + task + test and all(ord(c) < 128 for c in t + task + test)
    (O / 'ejercicios7.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios7.txt')
