# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 3 programming exercises for the AI's programmer (2026-11-22, user: "ponle mas ejercicios"). Each one: title,
task (Spanish, after "Escribe en JavaScript "), test (prints OK or FALLO with what came out) and a reference solution.
Every test is checked here with Node.js against its solution before it goes to the HP.
  ejercicios3.py   (writes salida/ejercicios3.txt: title<TAB>task<TAB>test)"""
import json, subprocess, sys
from pathlib import Path
O = Path(__file__).resolve().parent / 'salida'
def T(*cases):
    """cases: (expression, expected JSON). The test says which case failed, what was expected and what came out."""
    parts = []
    for expr, exp in cases:
        parts.append(f'[{json.dumps(expr)},function(){{return {expr}}},{json.dumps(exp)}]')
    return ('var c=[' + ','.join(parts) + '],m=[];c.forEach(function(x){var g;try{g=JSON.stringify(x[1]())}catch(e){g="ERROR "+e}'
            'if(g!==x[2])m.push(x[0]+" debia dar "+x[2]+" y dio "+g)});console.log(m.length?"FALLO "+m.join("; "):"OK")')
E = []
def ex(title, task, sol, *cases): E.append((title, task, T(*cases), sol))

ex('Invertir palabras', 'una funcion invertirPalabras(frase) que devuelva las palabras de la frase en orden inverso, separadas por un espacio (sin espacios de mas)',
   'function invertirPalabras(f){return f.trim().split(/\\s+/).filter(Boolean).reverse().join(" ")}',
   ('invertirPalabras("hola que tal")', '"tal que hola"'), ('invertirPalabras("  uno   dos ")', '"dos uno"'), ('invertirPalabras("")', '""'))
ex('Contar vocales', 'una funcion contarVocales(texto) que cuente las vocales a, e, i, o, u (mayusculas o minusculas)',
   'function contarVocales(t){return (t.match(/[aeiou]/gi)||[]).length}',
   ('contarVocales("Murcielago")', '5'), ('contarVocales("xyz")', '0'), ('contarVocales("AEIOU aeiou")', '10'))
ex('Capitalizar', 'una funcion capitalizar(frase) que ponga en mayuscula la primera letra de cada palabra y el resto en minuscula',
   'function capitalizar(f){return f.split(" ").map(function(w){return w?w[0].toUpperCase()+w.slice(1).toLowerCase():w}).join(" ")}',
   ('capitalizar("hola MUNDO cruel")', '"Hola Mundo Cruel"'), ('capitalizar("a")', '"A"'), ('capitalizar("")', '""'))
ex('Comprimir texto', 'una funcion comprimir(texto) que cambie cada racha de letras iguales por la letra seguida de cuantas veces se repite, por ejemplo "aaab" da "a3b1"',
   'function comprimir(t){var r="",i=0;while(i<t.length){var j=i;while(j<t.length&&t[j]===t[i])j++;r+=t[i]+(j-i);i=j}return r}',
   ('comprimir("aaabcc")', '"a3b1c2"'), ('comprimir("")', '""'), ('comprimir("z")', '"z1"'))
ex('Descomprimir texto', 'una funcion descomprimir(texto) que haga lo contrario de comprimir: "a3b1" da "aaab" (los numeros pueden tener varias cifras)',
   'function descomprimir(t){return t.replace(/(\\D)(\\d+)/g,function(_,c,n){return c.repeat(+n)})}',
   ('descomprimir("a3b1c2")', '"aaabcc"'), ('descomprimir("x12")', '"xxxxxxxxxxxx"'), ('descomprimir("")', '""'))
ex('Es isograma', 'una funcion esIsograma(palabra) que diga si ninguna letra se repite (sin distinguir mayusculas)',
   'function esIsograma(p){p=p.toLowerCase();return new Set(p).size===p.length}',
   ('esIsograma("murcielago")', 'true'), ('esIsograma("Alba")', 'false'), ('esIsograma("")', 'true'))
ex('Segundo mayor', 'una funcion segundoMayor(lista) que devuelva el segundo numero mas grande distinto del mayor, o null si no lo hay',
   'function segundoMayor(l){var u=Array.from(new Set(l)).sort(function(a,b){return b-a});return u.length>1?u[1]:null}',
   ('segundoMayor([4,1,9,7,9])', '7'), ('segundoMayor([5,5])', 'null'), ('segundoMayor([-1,-5])', '-5'))
ex('Rotar lista', 'una funcion rotar(lista, k) que mueva los elementos k posiciones a la derecha (k puede ser mayor que la longitud o negativo), sin cambiar la lista original',
   'function rotar(l,k){var n=l.length;if(!n)return [];k=((k%n)+n)%n;return l.slice(n-k).concat(l.slice(0,n-k))}',
   ('rotar([1,2,3,4,5],2)', '[4,5,1,2,3]'), ('rotar([1,2,3],-1)', '[2,3,1]'), ('rotar([1,2,3],7)', '[3,1,2]'), ('rotar([],3)', '[]'))
ex('Aplanar lista', 'una funcion aplanar(lista) que convierta una lista con listas dentro (a cualquier profundidad) en una lista plana',
   'function aplanar(l){return l.reduce(function(a,x){return a.concat(Array.isArray(x)?aplanar(x):[x])},[])}',
   ('aplanar([1,[2,[3,[4]],5]])', '[1,2,3,4,5]'), ('aplanar([])', '[]'), ('aplanar([[[]]])', '[]'))
ex('Trocear lista', 'una funcion trocear(lista, n) que parta la lista en trozos de n elementos (el ultimo puede ser mas corto)',
   'function trocear(l,n){var r=[];for(var i=0;i<l.length;i+=n)r.push(l.slice(i,i+n));return r}',
   ('trocear([1,2,3,4,5],2)', '[[1,2],[3,4],[5]]'), ('trocear([],3)', '[]'), ('trocear([1,2],5)', '[[1,2]]'))
ex('Agrupar por longitud', 'una funcion agruparPorLongitud(palabras) que devuelva un objeto cuyas claves son las longitudes y los valores las palabras de esa longitud en su orden',
   'function agruparPorLongitud(p){var o={};p.forEach(function(w){(o[w.length]=o[w.length]||[]).push(w)});return o}',
   ('agruparPorLongitud(["sol","mar","cielo","ola"])', '{"3":["sol","mar","ola"],"5":["cielo"]}'), ('agruparPorLongitud([])', '{}'))
ex('Frecuencia de palabras', 'una funcion frecuencias(texto) que devuelva un objeto con cuantas veces sale cada palabra en minusculas (las palabras son letras seguidas)',
   'function frecuencias(t){var o={};(t.toLowerCase().match(/[a-z]+/g)||[]).forEach(function(w){o[w]=(o[w]||0)+1});return o}',
   ('frecuencias("El perro y el gato. EL fin")', '{"el":3,"perro":1,"y":1,"gato":1,"fin":1}'), ('frecuencias("")', '{}'))
ex('Interseccion', 'una funcion interseccion(a, b) que devuelva los elementos que estan en las dos listas, sin repetir y en el orden de la primera',
   'function interseccion(a,b){var s=new Set(b),r=[];a.forEach(function(x){if(s.has(x)&&r.indexOf(x)<0)r.push(x)});return r}',
   ('interseccion([1,2,2,3,4],[2,4,6])', '[2,4]'), ('interseccion([],[1])', '[]'), ('interseccion(["a","b"],["b","a"])', '["a","b"]'))
ex('Diferencia simetrica', 'una funcion difSimetrica(a, b) que devuelva los elementos que estan en una sola de las listas, ordenados de menor a mayor y sin repetir',
   'function difSimetrica(a,b){var A=new Set(a),B=new Set(b),r=[];A.forEach(function(x){if(!B.has(x))r.push(x)});B.forEach(function(x){if(!A.has(x))r.push(x)});return r.sort(function(x,y){return x-y})}',
   ('difSimetrica([1,2,3],[3,4])', '[1,2,4]'), ('difSimetrica([1,1],[1])', '[]'))
ex('Matriz transpuesta', 'una funcion transponer(m) que devuelva la matriz transpuesta (filas por columnas) de una matriz rectangular',
   'function transponer(m){return m.length?m[0].map(function(_,j){return m.map(function(f){return f[j]})}):[]}',
   ('transponer([[1,2,3],[4,5,6]])', '[[1,4],[2,5],[3,6]]'), ('transponer([])', '[]'))
ex('Multiplicar matrices', 'una funcion multiplicar(a, b) que multiplique dos matrices compatibles',
   'function multiplicar(a,b){return a.map(function(f){return b[0].map(function(_,j){return f.reduce(function(s,v,k){return s+v*b[k][j]},0)})})}',
   ('multiplicar([[1,2],[3,4]],[[5,6],[7,8]])', '[[19,22],[43,50]]'), ('multiplicar([[2]],[[3]])', '[[6]]'))
ex('Espiral', 'una funcion espiral(m) que devuelva los elementos de la matriz recorrida en espiral desde arriba a la izquierda en el sentido de las agujas del reloj',
   'function espiral(m){var r=[];m=m.map(function(f){return f.slice()});while(m.length){r=r.concat(m.shift());m.forEach(function(f){if(f.length)r.push(f.pop())});if(m.length)r=r.concat(m.pop().reverse());for(var i=m.length-1;i>=0;i--)if(m[i].length)r.push(m[i].shift());m=m.filter(function(f){return f.length})}return r}',
   ('espiral([[1,2,3],[4,5,6],[7,8,9]])', '[1,2,3,6,9,8,7,4,5]'), ('espiral([[1,2],[3,4],[5,6]])', '[1,2,4,6,5,3]'), ('espiral([])', '[]'))
ex('Maximo comun divisor', 'una funcion mcd(a, b) que calcule el maximo comun divisor de dos enteros no negativos',
   'function mcd(a,b){while(b){var t=b;b=a%b;a=t}return a}',
   ('mcd(48,18)', '6'), ('mcd(7,0)', '7'), ('mcd(17,5)', '1'))
ex('Minimo comun multiplo', 'una funcion mcmLista(lista) que calcule el minimo comun multiplo de una lista de enteros positivos',
   'function mcmLista(l){function g(a,b){while(b){var t=b;b=a%b;a=t}return a}return l.reduce(function(a,b){return a/g(a,b)*b},1)}',
   ('mcmLista([4,6,8])', '24'), ('mcmLista([5])', '5'), ('mcmLista([2,3,5,7])', '210'))
ex('Factores primos', 'una funcion factoresPrimos(n) que devuelva la lista de factores primos de n (n mayor que 1) de menor a mayor, repetidos si hace falta',
   'function factoresPrimos(n){var r=[];for(var d=2;d*d<=n;d++)while(n%d===0){r.push(d);n/=d}if(n>1)r.push(n);return r}',
   ('factoresPrimos(60)', '[2,2,3,5]'), ('factoresPrimos(97)', '[97]'), ('factoresPrimos(1024)', '[2,2,2,2,2,2,2,2,2,2]'))
ex('Criba de primos', 'una funcion primosHasta(n) que devuelva todos los primos menores o iguales que n',
   'function primosHasta(n){var c=[],r=[];for(var i=2;i<=n;i++){if(!c[i]){r.push(i);for(var j=i*i;j<=n;j+=i)c[j]=1}}return r}',
   ('primosHasta(20)', '[2,3,5,7,11,13,17,19]'), ('primosHasta(1)', '[]'), ('primosHasta(2)', '[2]'))
ex('Numero perfecto', 'una funcion esPerfecto(n) que diga si n es igual a la suma de sus divisores menores que el',
   'function esPerfecto(n){if(n<2)return false;var s=1;for(var d=2;d*d<=n;d++)if(n%d===0){s+=d;if(d*d!==n)s+=n/d}return s===n}',
   ('esPerfecto(28)', 'true'), ('esPerfecto(12)', 'false'), ('esPerfecto(1)', 'false'), ('esPerfecto(8128)', 'true'))
ex('Digitos sumados', 'una funcion raizDigital(n) que sume las cifras de n una y otra vez hasta que quede una sola cifra',
   'function raizDigital(n){while(n>9){n=String(n).split("").reduce(function(a,c){return a+ +c},0)}return n}',
   ('raizDigital(9875)', '2'), ('raizDigital(5)', '5'), ('raizDigital(0)', '0'))
ex('Binario a decimal', 'una funcion binarioADecimal(texto) que convierta un numero escrito en binario a su valor, sin usar parseInt',
   'function binarioADecimal(t){var v=0;for(var i=0;i<t.length;i++)v=v*2+(t[i]==="1"?1:0);return v}',
   ('binarioADecimal("1011")', '11'), ('binarioADecimal("0")', '0'), ('binarioADecimal("11111111")', '255'))
ex('Decimal a base', 'una funcion aBase(n, base) que escriba el entero no negativo n en una base de 2 a 16 con cifras 0-9 y a-f, sin usar toString(base)',
   'function aBase(n,b){var d="0123456789abcdef",r="";do{r=d[n%b]+r;n=Math.floor(n/b)}while(n>0);return r}',
   ('aBase(255,16)', '"ff"'), ('aBase(10,2)', '"1010"'), ('aBase(0,8)', '"0"'))
ex('Contar bits', 'una funcion contarBits(n) que cuente cuantos unos tiene n (entero no negativo) en binario',
   'function contarBits(n){var c=0;while(n){c+=n&1;n=n>>>1}return c}',
   ('contarBits(7)', '3'), ('contarBits(0)', '0'), ('contarBits(1024)', '1'))
ex('Fibonacci rapido', 'una funcion fib(n) que devuelva el n-esimo numero de Fibonacci (fib(0)=0, fib(1)=1) rapido aunque n sea 90',
   'function fib(n){var a=0,b=1;for(var i=0;i<n;i++){var t=a+b;a=b;b=t}return a}',
   ('fib(10)', '55'), ('fib(0)', '0'), ('fib(50)', '12586269025'))
ex('Escalera', 'una funcion formasEscalera(n) que cuente de cuantas formas se sube una escalera de n peldanos subiendo 1 o 2 cada vez',
   'function formasEscalera(n){var a=1,b=1;for(var i=0;i<n;i++){var t=a+b;a=b;b=t}return a}',
   ('formasEscalera(1)', '1'), ('formasEscalera(4)', '5'), ('formasEscalera(10)', '89'))
ex('Monedas', 'una funcion cambioMinimo(monedas, cantidad) que devuelva el menor numero de monedas para formar la cantidad (hay de cada valor las que hagan falta), o -1 si no se puede',
   'function cambioMinimo(m,c){var d=[0];for(var i=1;i<=c;i++){d[i]=Infinity;m.forEach(function(v){if(v<=i&&d[i-v]+1<d[i])d[i]=d[i-v]+1})}return d[c]===Infinity?-1:d[c]}',
   ('cambioMinimo([1,2,5],11)', '3'), ('cambioMinimo([2],3)', '-1'), ('cambioMinimo([1],0)', '0'))
ex('Busqueda binaria', 'una funcion buscarBinaria(lista, x) que busque x en una lista ordenada partiendo en mitades y devuelva su posicion o -1',
   'function buscarBinaria(l,x){var a=0,b=l.length-1;while(a<=b){var m=(a+b)>>1;if(l[m]===x)return m;if(l[m]<x)a=m+1;else b=m-1}return -1}',
   ('buscarBinaria([1,3,5,7,9,11],7)', '3'), ('buscarBinaria([1,3,5],4)', '-1'), ('buscarBinaria([],1)', '-1'))
ex('Ordenar por mezcla', 'una funcion ordenarMezcla(lista) que ordene numeros de menor a mayor con el metodo de mezcla (merge sort), sin usar sort',
   'function ordenarMezcla(l){if(l.length<2)return l.slice();var m=l.length>>1,a=ordenarMezcla(l.slice(0,m)),b=ordenarMezcla(l.slice(m)),r=[];while(a.length&&b.length)r.push(a[0]<=b[0]?a.shift():b.shift());return r.concat(a,b)}',
   ('ordenarMezcla([5,2,9,1,5,6])', '[1,2,5,5,6,9]'), ('ordenarMezcla([])', '[]'), ('ordenarMezcla([3,-1])', '[-1,3]'))
ex('Parentesis equilibrados', 'una funcion equilibrado(texto) que diga si los ( ) [ ] { } del texto estan bien emparejados y anidados (lo demas se ignora)',
   'function equilibrado(t){var p=[],o={")":"(","]":"[","}":"{"};for(var i=0;i<t.length;i++){var c=t[i];if("([{".indexOf(c)>=0)p.push(c);else if(o[c]){if(p.pop()!==o[c])return false}}return p.length===0}',
   ('equilibrado("a(b[c]{d}e)f")', 'true'), ('equilibrado("(]")', 'false'), ('equilibrado("((")', 'false'), ('equilibrado("")', 'true'))
ex('Numeros romanos', 'una funcion aRomano(n) que escriba un numero de 1 a 3999 en numeros romanos',
   'function aRomano(n){var v=[1000,900,500,400,100,90,50,40,10,9,5,4,1],s=["M","CM","D","CD","C","XC","L","XL","X","IX","V","IV","I"],r="";v.forEach(function(x,i){while(n>=x){r+=s[i];n-=x}});return r}',
   ('aRomano(1994)', '"MCMXCIV"'), ('aRomano(4)', '"IV"'), ('aRomano(3999)', '"MMMCMXCIX"'))
ex('Desde romanos', 'una funcion deRomano(texto) que convierta un numero romano valido a entero',
   'function deRomano(t){var v={I:1,V:5,X:10,L:50,C:100,D:500,M:1000},s=0;for(var i=0;i<t.length;i++){var a=v[t[i]],b=v[t[i+1]]||0;s+=a<b?-a:a}return s}',
   ('deRomano("MCMXCIV")', '1994'), ('deRomano("III")', '3'), ('deRomano("XLII")', '42'))
ex('Fecha valida', 'una funcion fechaValida(dia, mes, anio) que diga si la fecha existe en el calendario gregoriano (con anios bisiestos)',
   'function fechaValida(d,m,a){if(m<1||m>12||d<1)return false;var b=(a%4===0&&a%100!==0)||a%400===0,dm=[31,b?29:28,31,30,31,30,31,31,30,31,30,31];return d<=dm[m-1]}',
   ('fechaValida(29,2,2024)', 'true'), ('fechaValida(29,2,1900)', 'false'), ('fechaValida(31,4,2023)', 'false'), ('fechaValida(29,2,2000)', 'true'))
ex('Dia del anio', 'una funcion diaDelAnio(dia, mes, anio) que diga que dia del anio es (el 1 de enero es el 1)',
   'function diaDelAnio(d,m,a){var b=(a%4===0&&a%100!==0)||a%400===0,dm=[31,b?29:28,31,30,31,30,31,31,30,31,30,31],s=d;for(var i=0;i<m-1;i++)s+=dm[i];return s}',
   ('diaDelAnio(1,1,2023)', '1'), ('diaDelAnio(1,3,2024)', '61'), ('diaDelAnio(31,12,2023)', '365'))
ex('Pila con minimo', 'una clase PilaMin con los metodos meter(x), sacar() y minimo(), donde minimo() devuelve el menor elemento de la pila sin recorrerla',
   'class PilaMin{constructor(){this.p=[];this.m=[]}meter(x){this.p.push(x);this.m.push(this.m.length?Math.min(x,this.m[this.m.length-1]):x)}sacar(){this.m.pop();return this.p.pop()}minimo(){return this.m[this.m.length-1]}}',
   ('(function(){var p=new PilaMin();p.meter(5);p.meter(2);p.meter(8);var a=p.minimo();p.sacar();p.sacar();return [a,p.minimo()]})()', '[2,5]'))
ex('Cola con dos pilas', 'una clase Cola con los metodos poner(x), quitar() (devuelve el primero que entro, o undefined si esta vacia) y tam(), usando solo dos listas como pilas',
   'class Cola{constructor(){this.a=[];this.b=[]}poner(x){this.a.push(x)}quitar(){if(!this.b.length)while(this.a.length)this.b.push(this.a.pop());return this.b.pop()}tam(){return this.a.length+this.b.length}}',
   ('(function(){var c=new Cola();c.poner(1);c.poner(2);var x=c.quitar();c.poner(3);return [x,c.quitar(),c.quitar(),c.tam(),c.quitar()===undefined]})()', '[1,2,3,0,true]'))
ex('Memorizar', 'una funcion memorizar(f) que devuelva otra funcion igual a f (de un argumento) pero que recuerde los resultados ya calculados y no vuelva a llamar a f para ellos',
   'function memorizar(f){var c=new Map();return function(x){if(!c.has(x))c.set(x,f(x));return c.get(x)}}',
   ('(function(){var n=0,g=memorizar(function(x){n++;return x*2});return [g(3),g(3),g(4),n]})()', '[6,6,8,2]'))
ex('Plantilla', 'una funcion rellenar(plantilla, datos) que cambie cada {clave} de la plantilla por el valor de esa clave en el objeto datos (si no esta, deja {clave} tal cual)',
   'function rellenar(p,d){return p.replace(/\\{(\\w+)\\}/g,function(m,k){return k in d?String(d[k]):m})}',
   ('rellenar("Hola {nombre}, tienes {n} mensajes",{nombre:"Ana",n:3})', '"Hola Ana, tienes 3 mensajes"'), ('rellenar("{x}{y}",{x:1})', '"1{y}"'))
ex('Validar correo', 'una funcion correoValido(texto) que diga si parece una direccion de correo: algo sin espacios, una @, y un dominio con al menos un punto que no este al principio ni al final',
   'function correoValido(t){return /^[^\\s@]+@[^\\s@.]+(\\.[^\\s@.]+)+$/.test(t)}',
   ('correoValido("ana.perez@correo.es")', 'true'), ('correoValido("ana@correo")', 'false'), ('correoValido("a b@c.es")', 'false'), ('correoValido("@c.es")', 'false'))

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E: assert '\t' not in t + task + test and '\n' not in t + task + test
    (O / 'ejercicios3.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios3.txt')
