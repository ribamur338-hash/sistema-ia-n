# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 6 programming exercises for the AI's programmer (2026-12-12, user: "dale los apuntes y ponle una tanda mas
de ejercicios"). Same format as ejercicios5.py: title, task (Spanish, after "Escribe en JavaScript "), test (prints OK
or FALLO with what came out) and a reference solution checked here with Node.js before it goes to the HP. None
repeats a title of levels 1-5. Only ASCII in the tests.
  ejercicios6.py   (writes salida/ejercicios6.txt: title<TAB>task<TAB>test)"""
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

ex('Robar casas', 'una funcion robarCasas(dinero) que devuelva la mayor suma que se puede coger de una fila de casas sin coger nunca dos casas vecinas',
   'function robarCasas(d){var a=0,b=0;d.forEach(function(x){var c=Math.max(b,a+x);a=b;b=c});return b}',
   ('robarCasas([1,2,3,1])', '4'), ('robarCasas([2,7,9,3,1])', '12'), ('robarCasas([])', '0'))
ex('Busqueda en matriz ordenada', 'una funcion buscarEnMatriz(m, x) que diga si x esta en una matriz donde cada fila y cada columna estan ordenadas de menor a mayor, empezando por la esquina de arriba a la derecha',
   'function buscarEnMatriz(m,x){if(!m.length)return false;var i=0,j=m[0].length-1;while(i<m.length&&j>=0){if(m[i][j]===x)return true;if(m[i][j]>x)j--;else i++}return false}',
   ('buscarEnMatriz([[1,4,7],[2,5,8],[3,6,9]],5)', 'true'), ('buscarEnMatriz([[1,4,7],[2,5,8],[3,6,9]],10)', 'false'), ('buscarEnMatriz([],1)', 'false'))
ex('Primera posicion', 'una funcion primeraPosicion(lista, x) que con busqueda binaria devuelva la primera posicion de x en una lista ordenada que puede tener repetidos, o -1',
   'function primeraPosicion(l,x){var a=0,b=l.length-1,r=-1;while(a<=b){var m=(a+b)>>1;if(l[m]>=x){if(l[m]===x)r=m;b=m-1}else a=m+1}return r}',
   ('primeraPosicion([1,2,2,2,3],2)', '1'), ('primeraPosicion([1,3,5],4)', '-1'), ('primeraPosicion([],1)', '-1'))
ex('Minimo en lista girada', 'una funcion minimoGirada(lista) que encuentre el menor numero de una lista ordenada sin repetidos que se ha girado (por ejemplo [4,5,1,2,3]) con busqueda binaria',
   'function minimoGirada(l){var a=0,b=l.length-1;while(a<b){var m=(a+b)>>1;if(l[m]>l[b])a=m+1;else b=m}return l[a]}',
   ('minimoGirada([4,5,1,2,3])', '1'), ('minimoGirada([1,2,3])', '1'), ('minimoGirada([2,1])', '1'))
ex('Mezclar k listas', 'una funcion mezclarListas(listas) que reciba varias listas ordenadas y devuelva una sola lista ordenada con todos sus elementos',
   'function mezclarListas(ls){var r=[],p=ls.map(function(){return 0});while(true){var k=-1;for(var i=0;i<ls.length;i++)if(p[i]<ls[i].length&&(k<0||ls[i][p[i]]<ls[k][p[k]]))k=i;if(k<0)return r;r.push(ls[k][p[k]++])}}',
   ('mezclarListas([[1,4,5],[1,3,4],[2,6]])', '[1,1,2,3,4,4,5,6]'), ('mezclarListas([])', '[]'), ('mezclarListas([[],[1]])', '[1]'))
ex('Mayor envase de agua', 'una funcion mayorEnvase(alturas) que, tomando dos lineas verticales de la lista como paredes, devuelva la mayor cantidad de agua que caben entre ellas (anchura por la pared mas baja)',
   'function mayorEnvase(h){var a=0,b=h.length-1,r=0;while(a<b){r=Math.max(r,(b-a)*Math.min(h[a],h[b]));if(h[a]<h[b])a++;else b--}return r}',
   ('mayorEnvase([1,8,6,2,5,4,8,3,7])', '49'), ('mayorEnvase([1,1])', '1'), ('mayorEnvase([5])', '0'))
ex('Tres que suman cero', 'una funcion tresCero(lista) que devuelva todos los trios distintos de numeros de la lista que suman 0, cada trio de menor a mayor y los trios ordenados',
   'function tresCero(l){var s=l.slice().sort(function(a,b){return a-b}),r=[];for(var i=0;i<s.length;i++){if(i&&s[i]===s[i-1])continue;var a=i+1,b=s.length-1;while(a<b){var t=s[i]+s[a]+s[b];if(t===0){r.push([s[i],s[a],s[b]]);a++;while(a<b&&s[a]===s[a-1])a++}else if(t<0)a++;else b--}}return r}',
   ('tresCero([-1,0,1,2,-1,-4])', '[[-1,-1,2],[-1,0,1]]'), ('tresCero([0,0,0,0])', '[[0,0,0]]'), ('tresCero([1,2])', '[]'))
ex('Producto sin el propio', 'una funcion productoExcepto(lista) que devuelva para cada posicion el producto de todos los demas numeros, sin usar division',
   'function productoExcepto(l){var r=[],p=1;for(var i=0;i<l.length;i++){r.push(p);p*=l[i]}p=1;for(i=l.length-1;i>=0;i--){r[i]*=p;p*=l[i]}return r}',
   ('productoExcepto([1,2,3,4])', '[24,12,8,6]'), ('productoExcepto([2,0,3])', '[0,6,0]'), ('productoExcepto([])', '[]'))
ex('Comprar y vender', 'una funcion mejorGanancia(precios) que devuelva la mayor ganancia comprando un dia y vendiendo un dia posterior, o 0 si no se puede ganar',
   'function mejorGanancia(p){var m=Infinity,r=0;p.forEach(function(x){m=Math.min(m,x);r=Math.max(r,x-m)});return r}',
   ('mejorGanancia([7,1,5,3,6,4])', '5'), ('mejorGanancia([7,6,4,3,1])', '0'), ('mejorGanancia([])', '0'))
ex('Saltar hasta el final', 'una funcion puedeLlegar(saltos) que diga si se puede llegar a la ultima posicion empezando en la primera, si cada numero dice cuantas posiciones como mucho se puede saltar desde ahi',
   'function puedeLlegar(s){var m=0;for(var i=0;i<s.length;i++){if(i>m)return false;m=Math.max(m,i+s[i])}return true}',
   ('puedeLlegar([2,3,1,1,4])', 'true'), ('puedeLlegar([3,2,1,0,4])', 'false'), ('puedeLlegar([0])', 'true'))
ex('Gasolineras en circulo', 'una funcion inicioGasolina(gasolina, coste) que, con gasolineras en circulo donde se carga gasolina[i] y gastar coste[i] lleva a la siguiente, devuelva la posicion desde la que se puede dar la vuelta entera, o -1',
   'function inicioGasolina(g,c){var t=0,s=0,r=0;for(var i=0;i<g.length;i++){t+=g[i]-c[i];s+=g[i]-c[i];if(s<0){s=0;r=i+1}}return t<0?-1:r}',
   ('inicioGasolina([1,2,3,4,5],[3,4,5,1,2])', '3'), ('inicioGasolina([2,3,4],[3,4,3])', '-1'))
ex('Intervalos que se cruzan', 'una funcion quitarSolapes(intervalos) que diga cuantos intervalos [inicio, fin] hay que quitar como minimo para que los demas no se solapen (tocarse en un extremo no es solaparse)',
   'function quitarSolapes(iv){var s=iv.slice().sort(function(a,b){return a[1]-b[1]}),f=-Infinity,r=0;s.forEach(function(x){if(x[0]>=f)f=x[1];else r++});return r}',
   ('quitarSolapes([[1,2],[2,3],[3,4],[1,3]])', '1'), ('quitarSolapes([[1,2],[1,2],[1,2]])', '2'), ('quitarSolapes([])', '0'))
ex('Robar casas en circulo', 'una funcion robarCirculo(dinero) que devuelva la mayor suma que se puede coger de casas puestas en circulo (la primera y la ultima son vecinas) sin coger nunca dos casas vecinas',
   'function robarCirculo(d){function f(l){var a=0,b=0;l.forEach(function(x){var c=Math.max(b,a+x);a=b;b=c});return b}if(d.length===1)return d[0];return Math.max(f(d.slice(0,-1)),f(d.slice(1)))}',
   ('robarCirculo([2,3,2])', '3'), ('robarCirculo([1,2,3,1])', '4'), ('robarCirculo([5])', '5'), ('robarCirculo([])', '0'))
ex('Numero feliz', 'una funcion esFeliz(n) que diga si un numero es feliz: sumando los cuadrados de sus cifras una y otra vez se llega a 1 (si entra en un bucle sin llegar a 1, no lo es)',
   'function esFeliz(n){var v={};while(n!==1&&!v[n]){v[n]=1;var s=0;String(n).split("").forEach(function(c){s+=c*c});n=s}return n===1}',
   ('esFeliz(19)', 'true'), ('esFeliz(2)', 'false'), ('esFeliz(1)', 'true'))
ex('Numero de Armstrong', 'una funcion esArmstrong(n) que diga si n es igual a la suma de sus cifras elevadas cada una al numero de cifras que tiene (como 153 = 1*1*1 + 5*5*5 + 3*3*3)',
   'function esArmstrong(n){var s=String(n),k=s.length,t=0;for(var c of s)t+=Math.pow(+c,k);return t===n}',
   ('esArmstrong(153)', 'true'), ('esArmstrong(9474)', 'true'), ('esArmstrong(10)', 'false'), ('esArmstrong(0)', 'true'))
ex('Control de ISBN', 'una funcion controlISBN(nueve) que reciba las 9 primeras cifras de un ISBN-10 como texto y devuelva su cifra de control como texto: suma cada cifra por su peso (10, 9, ... 2), el control es (11 - suma % 11) % 11 y si sale 10 es "X"',
   'function controlISBN(t){var s=0;for(var i=0;i<9;i++)s+=(+t[i])*(10-i);var c=(11-s%11)%11;return c===10?"X":String(c)}',
   ('controlISBN("030640615")', '"2"'), ('controlISBN("080442957")', '"X"'))
ex('Sumar en binario', 'una funcion sumarBinario(a, b) que sume dos numeros escritos en binario como texto y devuelva el resultado tambien en binario como texto, sin pasarlos a numero',
   'function sumarBinario(a,b){var r="",i=a.length-1,j=b.length-1,c=0;while(i>=0||j>=0||c){var s=c+(i>=0?+a[i--]:0)+(j>=0?+b[j--]:0);r=(s%2)+r;c=s>>1}return r||"0"}',
   ('sumarBinario("11","1")', '"100"'), ('sumarBinario("1010","1011")', '"10101"'), ('sumarBinario("0","0")', '"0"'))
ex('Restar textos numericos', 'una funcion restarTextos(a, b) que reste dos numeros enteros no negativos escritos como texto (a mayor o igual que b, pueden ser enormes) y devuelva el resultado como texto sin ceros delante',
   'function restarTextos(a,b){var r=[],i=a.length-1,j=b.length-1,p=0;while(i>=0){var d=(+a[i--])-p-(j>=0?+b[j--]:0);p=d<0?1:0;r.unshift(d<0?d+10:d)}var s=r.join("").replace(/^0+/,"");return s||"0"}',
   ('restarTextos("1000","1")', '"999"'), ('restarTextos("123","123")', '"0"'), ('restarTextos("100000000000000000000","99999999999999999999")', '"1"'))
ex('Comparar numeros grandes', 'una funcion compararGrandes(a, b) que compare dos enteros no negativos escritos como texto (pueden llevar ceros delante y ser enormes) y devuelva -1, 0 o 1',
   'function compararGrandes(a,b){a=a.replace(/^0+/,"");b=b.replace(/^0+/,"");if(a.length!==b.length)return a.length<b.length?-1:1;return a<b?-1:a>b?1:0}',
   ('compararGrandes("123","45")', '1'), ('compararGrandes("0045","45")', '0'), ('compararGrandes("99","100")', '-1'))
ex('Distancia de Hamming', 'una funcion hamming(a, b) que cuente en cuantas posiciones son distintos dos textos de la misma longitud, o devuelva -1 si tienen longitudes distintas',
   'function hamming(a,b){if(a.length!==b.length)return -1;var n=0;for(var i=0;i<a.length;i++)if(a[i]!==b[i])n++;return n}',
   ('hamming("karolin","kathrin")', '3'), ('hamming("","")', '0'), ('hamming("a","ab")', '-1'))
ex('Codigo Gray', 'una funcion codigoGray(n) que devuelva la lista de los 2 elevado a n numeros en orden de codigo Gray (cada uno se diferencia del anterior en un solo bit), empezando por 0: el i-esimo es i XOR (i desplazado un bit a la derecha)',
   'function codigoGray(n){var r=[];for(var i=0;i<(1<<n);i++)r.push(i^(i>>1));return r}',
   ('codigoGray(2)', '[0,1,3,2]'), ('codigoGray(3)', '[0,1,3,2,6,7,5,4]'), ('codigoGray(0)', '[0]'))
ex('Perimetro de isla', 'una funcion perimetroIsla(mapa) que reciba textos con "1" (tierra) y "0" (agua) y devuelva el perimetro total de la tierra: cada casilla de tierra suma 4 lados menos los que toca con otra tierra',
   'function perimetroIsla(m){var p=0;for(var i=0;i<m.length;i++)for(var j=0;j<m[i].length;j++)if(m[i][j]==="1"){p+=4;if(i&&m[i-1][j]==="1")p-=2;if(j&&m[i][j-1]==="1")p-=2}return p}',
   ('perimetroIsla(["0100","1110","0100","1100"])', '16'), ('perimetroIsla(["1"])', '4'), ('perimetroIsla(["11"])', '6'))
ex('Texto en zigzag', 'una funcion zigzag(texto, filas) que escriba el texto en zigzag bajando y subiendo por el numero de filas dado y devuelva las filas leidas una tras otra',
   'function zigzag(t,n){if(n<2)return t;var f=[],r=0,d=1;for(var i=0;i<n;i++)f.push("");for(var c of t){f[r]+=c;if(r===0)d=1;else if(r===n-1)d=-1;r+=d}return f.join("")}',
   ('zigzag("PAYPALISHIRING",3)', '"PAHNAPLSIIGYIR"'), ('zigzag("ABC",1)', '"ABC"'), ('zigzag("AB",4)', '"AB"'))
ex('Cuadrado magico', 'una funcion esMagico(m) que diga si una matriz cuadrada de n por n tiene los numeros del 1 a n*n una vez cada uno y todas las filas, columnas y las dos diagonales suman lo mismo',
   'function esMagico(m){var n=m.length,v={},s=n*(n*n+1)/2,d1=0,d2=0;for(var i=0;i<n;i++){var f=0,c=0;for(var j=0;j<n;j++){var x=m[i][j];if(x<1||x>n*n||v[x])return false;v[x]=1;f+=x;c+=m[j][i]}if(f!==s||c!==s)return false;d1+=m[i][i];d2+=m[i][n-1-i]}return d1===s&&d2===s}',
   ('esMagico([[2,7,6],[9,5,1],[4,3,8]])', 'true'), ('esMagico([[1,2],[3,4]])', 'false'), ('esMagico([[1]])', 'true'))
ex('Primer caracter unico', 'una funcion primerUnico(texto) que devuelva la posicion del primer caracter que no se repite en el texto, o -1 si todos se repiten',
   'function primerUnico(t){var f={};for(var c of t)f[c]=(f[c]||0)+1;for(var i=0;i<t.length;i++)if(f[t[i]]===1)return i;return -1}',
   ('primerUnico("leetcode")', '0'), ('primerUnico("loveleetcode")', '2'), ('primerUnico("aabb")', '-1'))
ex('Ventana minima', 'una funcion ventanaMinima(texto, letras) que devuelva el tramo seguido mas corto del texto que contiene todas las letras de letras (con sus repeticiones), el primero si hay varios igual de cortos, o "" si no hay ninguno',
   'function ventanaMinima(s,t){if(!t)return "";var need={},falta=t.length,a=0,best="";for(var c of t)need[c]=(need[c]||0)+1;for(var b=0;b<s.length;b++){if(need[s[b]]!==undefined){if(need[s[b]]>0)falta--;need[s[b]]--}while(falta===0){if(!best||b-a+1<best.length)best=s.slice(a,b+1);if(need[s[a]]!==undefined){need[s[a]]++;if(need[s[a]]>0)falta++}a++}}return best}',
   ('ventanaMinima("ADOBECODEBANC","ABC")', '"BANC"'), ('ventanaMinima("a","aa")', '""'), ('ventanaMinima("a","a")', '"a"'))
ex('Letras del telefono', 'una funcion letrasTelefono(cifras) que devuelva todas las palabras que se pueden formar con las teclas de un telefono (2 abc, 3 def, 4 ghi, 5 jkl, 6 mno, 7 pqrs, 8 tuv, 9 wxyz), en orden, o [] si no hay cifras',
   'function letrasTelefono(d){if(!d)return [];var k={2:"abc",3:"def",4:"ghi",5:"jkl",6:"mno",7:"pqrs",8:"tuv",9:"wxyz"},r=[""];for(var c of d){var n=[];r.forEach(function(p){for(var l of k[c])n.push(p+l)});r=n}return r}',
   ('letrasTelefono("23")', '["ad","ae","af","bd","be","bf","cd","ce","cf"]'), ('letrasTelefono("7")', '["p","q","r","s"]'), ('letrasTelefono("")', '[]'))
ex('Puntuacion de bolos', 'una funcion bolos(tiradas) que calcule la puntuacion de una partida de bolos de 10 turnos a partir de la lista de bolos tirados en cada tirada (pleno: 10 mas las dos tiradas siguientes; semipleno: 10 mas la tirada siguiente)',
   'function bolos(t){var s=0,i=0;for(var f=0;f<10;f++){if(t[i]===10){s+=10+t[i+1]+t[i+2];i++}else if(t[i]+t[i+1]===10){s+=10+t[i+2];i+=2}else{s+=t[i]+t[i+1];i+=2}}return s}',
   ('bolos([10,10,10,10,10,10,10,10,10,10,10,10])', '300'), ('bolos([5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5])', '150'), ('bolos([0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0])', '0'), ('bolos([10,7,3,9,0,10,0,8,8,2,0,6,10,10,10,8,1])', '167'))
ex('Profundidad de parentesis', 'una funcion profundidad(texto) que devuelva cuantos parentesis hay como maximo unos dentro de otros en el texto (que esta bien escrito)',
   'function profundidad(t){var d=0,m=0;for(var c of t){if(c==="(")m=Math.max(m,++d);else if(c===")")d--}return m}',
   ('profundidad("(1+(2*3)+((8)/4))+1")', '3'), ('profundidad("1")', '0'), ('profundidad("()(())")', '2'))
ex('Simplificar ruta', 'una funcion simplificarRuta(ruta) que simplifique una ruta de carpetas al estilo Unix: quita "." y barras repetidas, ".." sube una carpeta (en la raiz no hace nada) y el resultado empieza por "/" y no acaba en "/"',
   'function simplificarRuta(r){var p=[];r.split("/").forEach(function(x){if(x===".."){p.pop()}else if(x&&x!==".")p.push(x)});return "/"+p.join("/")}',
   ('simplificarRuta("/home/")', '"/home"'), ('simplificarRuta("/../")', '"/"'), ('simplificarRuta("/a/./b/../../c/")', '"/c"'), ('simplificarRuta("/home//foo/")', '"/home/foo"'))
ex('Texto a entero', 'una funcion textoAEntero(texto) que, sin usar parseInt ni Number, salte los espacios del principio, lea un signo + o - si lo hay y las cifras que siguen hasta el primer caracter que no sea cifra, y devuelva el numero (0 si no hay cifras)',
   'function textoAEntero(t){var i=0,s=1,n=0;while(t[i]===" ")i++;if(t[i]==="+"||t[i]==="-"){if(t[i]==="-")s=-1;i++}while(i<t.length&&t[i]>="0"&&t[i]<="9"){n=n*10+(t.charCodeAt(i)-48);i++}return s*n}',
   ('textoAEntero("42")', '42'), ('textoAEntero("   -42")', '-42'), ('textoAEntero("4193 con palabras")', '4193'), ('textoAEntero("palabras 987")', '0'), ('textoAEntero("+7")', '7'))
ex('Contar minas', 'una funcion contarMinas(tablero) que reciba textos con "*" (mina) y "." (libre) y devuelva el tablero con cada "." cambiado por la cifra de minas que tiene alrededor (las 8 casillas vecinas)',
   'function contarMinas(t){return t.map(function(f,i){return f.split("").map(function(c,j){if(c==="*")return c;var n=0;for(var a=-1;a<=1;a++)for(var b=-1;b<=1;b++){var r=t[i+a];if(r&&r[j+b]==="*")n++}return String(n)}).join("")})}',
   ('contarMinas(["*..","...",".*."])', '["*10","221","1*1"]'), ('contarMinas(["."])', '["0"]'))
ex('Reina amenaza', 'una funcion reinaAmenaza(a, b) que diga si una reina de ajedrez en la casilla a (como "d4") amenaza la casilla b: misma columna, misma fila o misma diagonal (a y b son distintas)',
   'function reinaAmenaza(a,b){var x=a.charCodeAt(0)-b.charCodeAt(0),y=a.charCodeAt(1)-b.charCodeAt(1);return x===0||y===0||Math.abs(x)===Math.abs(y)}',
   ('reinaAmenaza("d4","d8")', 'true'), ('reinaAmenaza("a1","h8")', 'true'), ('reinaAmenaza("b2","c4")', 'false'), ('reinaAmenaza("e5","a5")', 'true'))
ex('Punto de encuentro', 'una funcion puntoEncuentro(posiciones) que reciba las posiciones de varias personas en una calle recta y devuelva la menor suma de distancias que tendrian que andar todas para reunirse en un mismo punto (pista: la mediana)',
   'function puntoEncuentro(p){if(!p.length)return 0;var s=p.slice().sort(function(a,b){return a-b}),m=s[(s.length-1)>>1];return s.reduce(function(t,x){return t+Math.abs(x-m)},0)}',
   ('puntoEncuentro([1,6,2])', '5'), ('puntoEncuentro([3,3])', '0'), ('puntoEncuentro([])', '0'), ('puntoEncuentro([1,2,3,10])', '10'))
ex('Angulo del reloj', 'una funcion anguloReloj(hora, minutos) que devuelva el angulo menor, en grados, entre la aguja de las horas y la de los minutos de un reloj de agujas',
   'function anguloReloj(h,m){var a=Math.abs((h%12)*30+m*0.5-m*6);return Math.min(a,360-a)}',
   ('anguloReloj(3,0)', '90'), ('anguloReloj(12,30)', '165'), ('anguloReloj(3,15)', '7.5'), ('anguloReloj(9,0)', '90'))
ex('Numeros de Catalan', 'una funcion catalan(n) que devuelva el n-esimo numero de Catalan (1, 1, 2, 5, 14, 42 ...), donde cada uno es la suma de catalan(i) * catalan(n-1-i) para i de 0 a n-1',
   'function catalan(n){var c=[1];for(var k=1;k<=n;k++){c[k]=0;for(var i=0;i<k;i++)c[k]+=c[i]*c[k-1-i]}return c[n]}',
   ('catalan(0)', '1'), ('catalan(3)', '5'), ('catalan(5)', '42'), ('catalan(10)', '16796'))
ex('Dividir sin dividir', 'una funcion dividir(a, b) que devuelva la division entera de a entre b truncada hacia cero, sin usar /, % ni *, restando b duplicado (b no es 0)',
   'function dividir(a,b){var neg=(a<0)!==(b<0),x=Math.abs(a),y=Math.abs(b),q=0;while(x>=y){var t=y,k=1;while(x>=t+t){t+=t;k+=k}x-=t;q+=k}return neg?-q:q}',
   ('dividir(10,3)', '3'), ('dividir(7,-3)', '-2'), ('dividir(0,5)', '0'), ('dividir(-20,4)', '-5'))
ex('Primos gemelos', 'una funcion primosGemelos(n) que devuelva las parejas [p, p+2] de primos con p+2 menor o igual que n, en orden',
   'function primosGemelos(n){var c=[],r=[];for(var i=2;i<=n;i++)c[i]=true;for(i=2;i*i<=n;i++)if(c[i])for(var j=i*i;j<=n;j+=i)c[j]=false;for(i=2;i+2<=n;i++)if(c[i]&&c[i+2])r.push([i,i+2]);return r}',
   ('primosGemelos(20)', '[[3,5],[5,7],[11,13],[17,19]]'), ('primosGemelos(4)', '[]'), ('primosGemelos(5)', '[[3,5]]'))
ex('Suma de diagonales', 'una funcion sumaDiagonales(m) que sume los numeros de las dos diagonales de una matriz cuadrada, contando una sola vez el del centro si lo hay',
   'function sumaDiagonales(m){var n=m.length,s=0;for(var i=0;i<n;i++){s+=m[i][i];if(i!==n-1-i)s+=m[i][n-1-i]}return s}',
   ('sumaDiagonales([[1,2,3],[4,5,6],[7,8,9]])', '25'), ('sumaDiagonales([[1,1],[1,1]])', '4'), ('sumaDiagonales([[5]])', '5'))
ex('Numero solitario', 'una funcion numeroSolitario(lista) que devuelva el unico numero que aparece una sola vez en una lista donde todos los demas aparecen exactamente dos veces (pista: XOR)',
   'function numeroSolitario(l){return l.reduce(function(a,b){return a^b},0)}',
   ('numeroSolitario([4,1,2,1,2])', '4'), ('numeroSolitario([7])', '7'), ('numeroSolitario([2,2,1])', '1'))
ex('Numero que falta', 'una funcion numeroQueFalta(lista) que reciba n numeros distintos del 0 al n y devuelva el que falta',
   'function numeroQueFalta(l){var n=l.length,s=n*(n+1)/2;l.forEach(function(x){s-=x});return s}',
   ('numeroQueFalta([3,0,1])', '2'), ('numeroQueFalta([0,1])', '2'), ('numeroQueFalta([1])', '0'))

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    old = set()
    for f in ('ejercicios.txt', 'ejercicios2.txt', 'ejercicios3.txt', 'ejercicios4.txt', 'ejercicios5.txt'):
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    rep = [t for t, *_ in E if t.lower() in old]
    if rep: sys.exit(f'titulos repetidos de otros niveles: {rep}')
    if len({t for t, *_ in E}) != len(E): sys.exit('titulos repetidos dentro del nivel 6')
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E:
        assert '\t' not in t + task + test and '\n' not in t + task + test and all(ord(c) < 128 for c in t + task + test)
    (O / 'ejercicios6.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios6.txt')
