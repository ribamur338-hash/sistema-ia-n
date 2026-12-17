# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The programming library for the AI of Sistema IA Ñ (user, 2026-11-19: "dale bibliotecas de programacion y que vaya
aprendiendo"). Written here, in Spanish, from scratch. Writes the files that go to the HP's data disk:
  IA/Programacion/*.txt         notes, one entry per topic: byte 1, title, tab, source, newline, text
  IA/Programacion/ejercicios.txt one exercise per line: title, tab, what to write, tab, JavaScript test
The test prints OK when the code is right. Run: python hacer_biblioteca.py  (output in ./salida)"""
from pathlib import Path

OUT = Path(__file__).resolve().parent / 'salida'

JS = {
'js_basico': [
('JavaScript: variables, tipos y comparaciones', '''Variables: let (cambia), const (no se reasigna). Evita var.
Tipos: number (enteros y decimales son lo mismo), string, boolean, null, undefined, object, array, bigint.
typeof 5 === "number"; Array.isArray([1]) === true; Number.isInteger(4.0) === true.
Compara siempre con === y !== (sin conversiones). 0.1 + 0.2 !== 0.3: para decimales usa Math.abs(a - b) < 1e-9.
Texto a numero: Number("12") o parseInt("12", 10); numero a texto: String(12) o (12).toString().
Plantillas: `Hola ${nombre}, tienes ${edad} anos`.'''),
('JavaScript: funciones, funciones flecha y closures', '''function sumar(a, b) { return a + b; }
const doble = x => x * 2;            // flecha de una linea: devuelve sola
const saludar = (nombre = "amigo") => `Hola ${nombre}`;   // valor por defecto
Parametros resto: function total(...nums) { return nums.reduce((s, n) => s + n, 0); }
Closure: una funcion recuerda las variables de donde nacio.
function contador() { let n = 0; return () => ++n; }
const c = contador(); c(); c(); // 2
Una funcion que no hace return devuelve undefined: si el ejercicio pide devolver algo, usa return.'''),
('JavaScript: bucles y condiciones', '''for (let i = 0; i < n; i++) { ... }
for (const x of lista) { ... }        // valores de un array o de un texto
for (const clave in objeto) { ... }   // claves de un objeto
while (cond) { ... }  do { ... } while (cond);
break sale del bucle, continue pasa a la siguiente vuelta.
if / else if / else; condicion ? a : b; switch (x) { case 1: ...; break; default: ... }
Valores falsos: false, 0, "", null, undefined, NaN. Todo lo demas es verdadero.'''),
('JavaScript: errores y excepciones', '''try { ... } catch (e) { console.log("Error:", e.message); } finally { ... }
Lanzar: throw new Error("mensaje"). Comprobar argumentos al principio de la funcion:
if (!Array.isArray(lista)) throw new TypeError("se esperaba una lista");
Errores comunes: TypeError (llamar a algo que no es funcion, leer propiedad de undefined),
ReferenceError (variable sin declarar), RangeError (recursion demasiado profunda).'''),
],
'js_arrays': [
('JavaScript: arrays (listas), metodos principales', '''Crear: [1, 2, 3], Array(5).fill(0), Array.from({length: n}, (_, i) => i).
Longitud: lista.length. Ultimo: lista[lista.length - 1] o lista.at(-1).
Anadir/quitar: push (al final), pop, unshift (al principio), shift. splice(i, cuantos) quita en medio.
Copias sin tocar el original: slice(), [...lista], concat.
Buscar: includes(x), indexOf(x) (-1 si no esta), find(fn), findIndex(fn), some(fn), every(fn).
Transformar: map(fn) da otra lista; filter(fn) se queda con los que cumplen; reduce((acum, x) => ..., inicial).
Unir y partir: lista.join(", "); texto.split(",").
Ejemplo: const pares = nums.filter(n => n % 2 === 0); const suma = nums.reduce((s, n) => s + n, 0);
Maximo y minimo: Math.max(...nums), Math.min(...nums) (cuidado: con lista vacia dan -Infinity / Infinity).
Aplanar: [1, [2, [3]]].flat(Infinity) da [1, 2, 3].'''),
('JavaScript: ordenar con sort', '''sort() SIN comparador ordena como texto: [10, 9, 1].sort() da [1, 10, 9]. Para numeros usa siempre comparador:
nums.sort((a, b) => a - b)   // de menor a mayor
nums.sort((a, b) => b - a)   // de mayor a menor
Textos con acentos: palabras.sort((a, b) => a.localeCompare(b)).
Objetos por campo: personas.sort((a, b) => a.edad - b.edad).
sort cambia la lista original. Para no tocarla: [...nums].sort((a, b) => a - b).
Quitar repetidos manteniendo el orden: [...new Set(lista)].'''),
],
'js_textos': [
('JavaScript: textos (strings)', '''Longitud: t.length. Caracter: t[i] o t.charAt(i). Codigo: t.charCodeAt(i); de codigo a letra: String.fromCharCode(97) da "a".
Mayusculas/minusculas: toUpperCase(), toLowerCase(). Quitar espacios de los lados: trim().
Buscar: includes("x"), indexOf("x"), startsWith, endsWith. Trozos: slice(inicio, fin), substring.
Partir y unir: t.split(" ") da palabras; t.split("") da letras; lista.join("").
Reemplazar todo: t.replaceAll("a", "b") o t.replace(/a/g, "b").
Repetir y rellenar: "ab".repeat(3); "7".padStart(3, "0") da "007".
Invertir: t.split("").reverse().join("").
Palabras de un texto: t.trim().split(/\\s+/).filter(p => p.length > 0).
Los textos no se pueden cambiar en su sitio: cada metodo devuelve un texto nuevo.'''),
('JavaScript: expresiones regulares', '''/abc/ busca "abc"; /abc/i sin distinguir mayusculas; /x/g todas las veces.
\\d cifra, \\w letra o cifra o _, \\s espacio, . cualquier caracter, ^ inicio, $ final.
+ una o mas veces, * cero o mas, ? opcional, {2,4} de 2 a 4 veces, [aeiou] una de esas, [^0-9] cualquiera menos cifras.
Probar: /^\\d+$/.test("123") es true. Encontrar todas: "a1b22".match(/\\d+/g) da ["1", "22"] (o null si no hay).
Contar vocales: (t.match(/[aeiouáéíóú]/gi) || []).length.'''),
],
'js_objetos': [
('JavaScript: objetos, Map y Set', '''Objeto: const p = {nombre: "Ana", edad: 30}; p.nombre; p["edad"]; p.ciudad = "Sevilla".
Recorrer: Object.keys(p), Object.values(p), Object.entries(p) (pares [clave, valor]).
Copiar y mezclar: {...p, edad: 31}. Desestructurar: const {nombre, edad} = p; const [a, b] = lista.
Contar apariciones con un objeto: const cuenta = {}; for (const x of lista) cuenta[x] = (cuenta[x] || 0) + 1;
Map (claves de cualquier tipo, conserva el orden): const m = new Map(); m.set(k, v); m.get(k); m.has(k); m.size.
Set (sin repetidos): const s = new Set(lista); s.add(x); s.has(x); [...s] vuelve a lista.
Interseccion: a.filter(x => new Set(b).has(x)).'''),
('JavaScript: clases', '''class Pila {
  constructor() { this.datos = []; }
  meter(x) { this.datos.push(x); }
  sacar() { return this.datos.pop(); }
  vacia() { return this.datos.length === 0; }
  get tamano() { return this.datos.length; }
}
const p = new Pila(); p.meter(1);
Herencia: class Perro extends Animal { constructor(n) { super(n); } }
Metodo estatico: static crear() { return new Pila(); }
Una cola: encolar con push y desencolar con shift (o con un indice de inicio si son muchos datos).'''),
('JavaScript: JSON, Math y numeros grandes', '''JSON.stringify(objeto) a texto; JSON.parse(texto) a objeto. Comparar dos listas: JSON.stringify(a) === JSON.stringify(b).
Math.floor (abajo), Math.ceil (arriba), Math.round, Math.trunc, Math.abs, Math.sqrt, Math.pow(b, e) o b ** e,
Math.max, Math.min, Math.random() (entre 0 y 1), Math.PI.
Division entera: Math.floor(a / b); resto: a % b (en negativos da negativo).
Numeros enteros seguros hasta 2**53 - 1 (Number.MAX_SAFE_INTEGER). Mas grandes: BigInt: 2n ** 64n, BigInt(5) * 3n.
Decimales: (3.14159).toFixed(2) da "3.14" (es texto).
Bases: (10).toString(2) da "1010"; parseInt("1010", 2) da 10.'''),
],
'js_systemai': [
('JavaScript en Sistema IA Ñ: como se ejecuta tu codigo', '''En Sistema IA Ñ el JavaScript se ejecuta con el motor del navegador del propio sistema (QuickJS), sin Internet.
Lo que escribes con console.log es lo que se ve como resultado. Hay un limite de 1 segundo: un bucle infinito se corta.
No hay pagina web real (document solo para escribir), ni red (fetch), ni ficheros, ni temporizadores largos.
Para probar una funcion: escribela y despues llamala con console.log(funcion(datos)).
Escribe el codigo completo en un bloque ```javascript; se ejecuta solo y el resultado sale debajo.'''),
],
'algoritmos': [
('Algoritmos: busqueda lineal y binaria', '''Lineal: recorrer la lista hasta encontrarlo, O(n).
Binaria: solo en listas ORDENADAS, O(log n):
function buscarBinaria(lista, x) {
  let ini = 0, fin = lista.length - 1;
  while (ini <= fin) {
    const medio = Math.floor((ini + fin) / 2);
    if (lista[medio] === x) return medio;
    if (lista[medio] < x) ini = medio + 1; else fin = medio - 1;
  }
  return -1;
}'''),
('Algoritmos: ordenacion (burbuja, insercion, rapida, mezcla)', '''Burbuja, O(n^2): repasar comparando vecinos e intercambiarlos si estan al reves, hasta que no haya cambios.
function burbuja(a) { a = [...a]; for (let i = 0; i < a.length; i++) for (let j = 0; j < a.length - 1 - i; j++) if (a[j] > a[j + 1]) [a[j], a[j + 1]] = [a[j + 1], a[j]]; return a; }
Insercion, O(n^2) pero rapida con listas casi ordenadas: cada elemento se mete en su sitio entre los anteriores.
Mezcla (merge sort), O(n log n), estable:
function mezcla(a) { if (a.length < 2) return a; const m = a.length >> 1, i = mezcla(a.slice(0, m)), d = mezcla(a.slice(m)); const r = []; while (i.length && d.length) r.push(i[0] <= d[0] ? i.shift() : d.shift()); return r.concat(i, d); }
Rapida (quicksort), O(n log n) de media: elegir pivote, separar menores y mayores, ordenar cada parte.'''),
('Algoritmos: recursion y memoizacion', '''Una funcion recursiva se llama a si misma con un caso mas pequeno y tiene un caso base que para.
function factorial(n) { return n <= 1 ? 1 : n * factorial(n - 1); }
Fibonacci recursivo simple es muy lento (O(2^n)). Con memoria (memoizacion) o con bucle es O(n):
function fib(n) { let a = 0, b = 1; for (let i = 0; i < n; i++) [a, b] = [b, a + b]; return a; }
const memo = new Map(); function f(n) { if (n < 2) return n; if (memo.has(n)) return memo.get(n); const v = f(n - 1) + f(n - 2); memo.set(n, v); return v; }
Aplanar listas anidadas: function aplanar(l) { return l.reduce((r, x) => Array.isArray(x) ? r.concat(aplanar(x)) : r.concat([x]), []); }'''),
('Algoritmos: numeros (primos, MCD, MCM, bases, digitos)', '''Primo: n > 1 y sin divisores entre 2 y raiz de n.
function esPrimo(n) { if (n < 2) return false; for (let d = 2; d * d <= n; d++) if (n % d === 0) return false; return true; }
Criba de Eratostenes (todos los primos hasta n): marcar los multiplos de cada primo.
MCD de Euclides: function mcd(a, b) { while (b) [a, b] = [b, a % b]; return Math.abs(a); }
MCM: a / mcd(a, b) * b.
Suma de digitos: String(Math.abs(n)).split("").reduce((s, c) => s + Number(c), 0).
Binario: n.toString(2); de binario: parseInt(t, 2).
Romanos: recorrer los valores [1000,"M"],[900,"CM"],[500,"D"],[400,"CD"],[100,"C"],[90,"XC"],[50,"L"],[40,"XL"],[10,"X"],[9,"IX"],[5,"V"],[4,"IV"],[1,"I"] restando mientras quepa.'''),
('Algoritmos: pilas, colas y parentesis equilibrados', '''Pila (ultimo en entrar, primero en salir): push y pop. Cola (primero en entrar, primero en salir): push y shift.
Parentesis equilibrados con una pila:
function equilibrado(t) { const par = {")": "(", "]": "[", "}": "{"}, pila = [];
  for (const c of t) { if ("([{".includes(c)) pila.push(c); else if (c in par) { if (pila.pop() !== par[c]) return false; } }
  return pila.length === 0; }'''),
('Algoritmos: grafos (anchura y profundidad)', '''Grafo como lista de vecinos: const g = {A: ["B", "C"], B: ["D"], C: ["D"], D: []}.
En anchura (BFS), da el camino mas corto en pasos: usar una cola y un Set de visitados.
function anchura(g, ini) { const vistos = new Set([ini]), cola = [ini], orden = [];
  while (cola.length) { const n = cola.shift(); orden.push(n); for (const v of g[n] || []) if (!vistos.has(v)) { vistos.add(v); cola.push(v); } }
  return orden; }
En profundidad (DFS): lo mismo con una pila o con recursion.'''),
('Algoritmos: programacion dinamica', '''Guardar resultados de subproblemas para no repetirlos.
Escaleras (de 1 o 2 escalones): formas(n) = formas(n-1) + formas(n-2), como Fibonacci.
Subsecuencia comun mas larga, mochila 0/1, cambio de monedas: una tabla dp donde dp[i] se calcula con los anteriores.
Cambio de monedas (menor numero de monedas): dp[0] = 0; dp[x] = min(dp[x - m] + 1) para cada moneda m <= x.'''),
('Algoritmos: complejidad', '''O(1) constante, O(log n) busqueda binaria, O(n) recorrer, O(n log n) buenas ordenaciones, O(n^2) dos bucles anidados.
Buscar si un elemento esta muchas veces: mejor un Set (O(1)) que includes en una lista (O(n)).
Antes de escribir, piensa: casos vacios (lista vacia, texto vacio, n = 0), negativos, repetidos.'''),
],
'otros_lenguajes': [
('Python: lo basico', '''Bloques por sangria (4 espacios). def sumar(a, b): return a + b
Listas: l = [1, 2]; l.append(3); len(l); l[-1]; l[1:3]; sorted(l); sum(l); max(l).
Comprension: [x * 2 for x in l if x > 0]. Diccionario: d = {"a": 1}; d.get("b", 0); for k, v in d.items():
Textos: t.upper(), t.split(), " ".join(palabras), f"Hola {nombre}".
Clases: class Pila:\\n    def __init__(self): self.datos = []
En Sistema IA Ñ no se puede ejecutar Python: solo JavaScript.'''),
('C: lo basico', '''#include <stdio.h>  int main(void) { printf("%d\\n", 42); return 0; }
Tipos: int, long, double, char; arrays de tamano fijo: int a[10]; textos: char t[] = "hola"; terminan en '\\0'.
Punteros: int *p = &x; *p = 5; memoria dinamica: malloc y free.
Funciones antes de usarlas (o su prototipo). En Sistema IA Ñ no se puede compilar C: solo JavaScript.'''),
],
}

EXERCISES = [
('Sumar lista', 'una funcion sumar(lista) que devuelva la suma de los numeros de la lista (0 si esta vacia)',
 "var r=[sumar([1,2,3])===6,sumar([])===0,sumar([-1,1,5])===5];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Maximo de una lista', 'una funcion maximo(lista) que devuelva el mayor numero de la lista',
 "var r=[maximo([1,9,3])===9,maximo([-5,-2,-9])===-2,maximo([7])===7];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Invertir texto', 'una funcion invertir(texto) que devuelva el texto al reves',
 "var r=[invertir('hola')==='aloh',invertir('')==='',invertir('ab c')==='c ba'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Palindromo', 'una funcion esPalindromo(texto) que diga (true o false) si se lee igual al reves, sin contar espacios ni mayusculas',
 "var r=[esPalindromo('Anita lava la tina')===true,esPalindromo('hola')===false,esPalindromo('a')===true];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Contar vocales', 'una funcion contarVocales(texto) que devuelva cuantas vocales (a, e, i, o, u, mayusculas o minusculas) tiene',
 "var r=[contarVocales('Hola Mundo')===4,contarVocales('xyz')===0,contarVocales('AEIOU')===5];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Factorial', 'una funcion factorial(n) que devuelva el factorial de n (factorial(0) es 1)',
 "var r=[factorial(0)===1,factorial(5)===120,factorial(10)===3628800];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Fibonacci', 'una funcion fibonacci(n) que devuelva el numero n de Fibonacci, con fibonacci(0)=0 y fibonacci(1)=1',
 "var r=[fibonacci(0)===0,fibonacci(1)===1,fibonacci(10)===55,fibonacci(40)===102334155];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Es primo', 'una funcion esPrimo(n) que diga (true o false) si n es primo',
 "var r=[esPrimo(2),esPrimo(97),!esPrimo(1),!esPrimo(0),!esPrimo(91),esPrimo(7919)];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Primos hasta n', 'una funcion primosHasta(n) que devuelva una lista con todos los primos menores o iguales que n',
 "var r=[JSON.stringify(primosHasta(20))==='[2,3,5,7,11,13,17,19]',JSON.stringify(primosHasta(1))==='[]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Ordenar numeros', 'una funcion ordenar(lista) que devuelva una lista nueva con los numeros de menor a mayor, sin cambiar la original',
 "var o=[10,9,1,100,-3];var s=ordenar(o);var r=[JSON.stringify(s)==='[-3,1,9,10,100]',JSON.stringify(o)==='[10,9,1,100,-3]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Busqueda binaria', 'una funcion buscarBinaria(lista, x) que busque x en una lista ordenada con busqueda binaria y devuelva su posicion, o -1 si no esta',
 "var l=[1,3,5,7,9,11];var r=[buscarBinaria(l,7)===3,buscarBinaria(l,1)===0,buscarBinaria(l,4)===-1,buscarBinaria([],5)===-1];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Quitar repetidos', 'una funcion sinRepetidos(lista) que devuelva la lista sin elementos repetidos, en el orden en que aparecen',
 "var r=[JSON.stringify(sinRepetidos([3,1,3,2,1]))==='[3,1,2]',JSON.stringify(sinRepetidos([]))==='[]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Contar palabras', 'una funcion contarPalabras(texto) que devuelva cuantas palabras tiene el texto (separadas por uno o mas espacios)',
 "var r=[contarPalabras('hola que tal')===3,contarPalabras('  uno   dos ')===2,contarPalabras('')===0];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Frecuencia de letras', 'una funcion frecuencias(texto) que devuelva un objeto con cuantas veces aparece cada caracter',
 "var f=frecuencias('abca');var r=[f.a===2,f.b===1,f.c===1,Object.keys(f).length===3];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Maximo comun divisor', 'una funcion mcd(a, b) que devuelva el maximo comun divisor de dos enteros positivos',
 "var r=[mcd(12,18)===6,mcd(17,5)===1,mcd(100,75)===25];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Minimo comun multiplo', 'una funcion mcm(a, b) que devuelva el minimo comun multiplo de dos enteros positivos',
 "var r=[mcm(4,6)===12,mcm(7,3)===21,mcm(5,5)===5];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('A binario', 'una funcion aBinario(n) que devuelva un texto con el numero entero no negativo n escrito en binario',
 "var r=[aBinario(0)==='0',aBinario(5)==='101',aBinario(255)==='11111111'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('De binario', 'una funcion deBinario(texto) que convierta un texto en binario a numero',
 "var r=[deBinario('0')===0,deBinario('101')===5,deBinario('11111111')===255];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Numeros romanos', 'una funcion aRomano(n) que devuelva el numero n (de 1 a 3999) en numeros romanos',
 "var r=[aRomano(4)==='IV',aRomano(9)==='IX',aRomano(1994)==='MCMXCIV',aRomano(3999)==='MMMCMXCIX'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Anagramas', 'una funcion sonAnagramas(a, b) que diga (true o false) si dos palabras tienen las mismas letras, sin contar mayusculas',
 "var r=[sonAnagramas('Roma','amor')===true,sonAnagramas('hola','halo')===true,sonAnagramas('abc','abd')===false];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Matriz traspuesta', 'una funcion traspuesta(m) que devuelva la traspuesta de una matriz dada como lista de filas',
 "var r=[JSON.stringify(traspuesta([[1,2,3],[4,5,6]]))==='[[1,4],[2,5],[3,6]]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Aplanar lista', 'una funcion aplanar(lista) que convierta una lista con listas dentro (a cualquier profundidad) en una lista plana',
 "var r=[JSON.stringify(aplanar([1,[2,[3,[4]]],5]))==='[1,2,3,4,5]',JSON.stringify(aplanar([]))==='[]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Capitalizar', 'una funcion capitalizar(texto) que ponga en mayuscula la primera letra de cada palabra y el resto en minuscula',
 "var r=[capitalizar('hola MUNDO bonito')==='Hola Mundo Bonito',capitalizar('a')==='A'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Suma de digitos', 'una funcion sumaDigitos(n) que devuelva la suma de las cifras de un entero (positivo o negativo)',
 "var r=[sumaDigitos(1234)===10,sumaDigitos(0)===0,sumaDigitos(-56)===11];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Segundo mayor', 'una funcion segundoMayor(lista) que devuelva el segundo numero mas grande distinto del mayor, o null si no hay',
 "var r=[segundoMayor([5,1,9,7])===7,segundoMayor([3,3,3])===null,segundoMayor([2,8,8])===2];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Rotar lista', 'una funcion rotar(lista, k) que mueva los elementos k posiciones a la derecha (los del final pasan al principio)',
 "var r=[JSON.stringify(rotar([1,2,3,4,5],2))==='[4,5,1,2,3]',JSON.stringify(rotar([1,2,3],3))==='[1,2,3]',JSON.stringify(rotar([1,2,3],4))==='[3,1,2]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Parentesis equilibrados', 'una funcion equilibrado(texto) que diga (true o false) si los parentesis, corchetes y llaves estan bien cerrados',
 "var r=[equilibrado('(a[b]{c})')===true,equilibrado('(]')===false,equilibrado('((')===false,equilibrado('')===true];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Clase Pila', 'una clase Pila con los metodos meter(x), sacar() (devuelve el ultimo metido) y vacia() (true o false)',
 "var p=new Pila();var a=p.vacia();p.meter(1);p.meter(2);var r=[a===true,p.sacar()===2,p.vacia()===false,p.sacar()===1,p.vacia()===true];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Clase Cola', 'una clase Cola con los metodos encolar(x), desencolar() (devuelve el primero que entro) y tamano() (cuantos hay)',
 "var c=new Cola();c.encolar('a');c.encolar('b');var r=[c.tamano()===2,c.desencolar()==='a',c.tamano()===1,c.desencolar()==='b'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Palabra mas frecuente', 'una funcion masFrecuente(texto) que devuelva la palabra que mas se repite (en minusculas); si empatan, la que aparece antes',
 "var r=[masFrecuente('el perro y el gato y el raton')==='el',masFrecuente('a b b a')==='a'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Grados a Fahrenheit', 'una funcion aFahrenheit(c) que convierta grados Celsius a Fahrenheit',
 "var r=[aFahrenheit(0)===32,aFahrenheit(100)===212,aFahrenheit(-40)===-40];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Interseccion', 'una funcion interseccion(a, b) que devuelva los elementos que estan en las dos listas, sin repetir y en el orden de a',
 "var r=[JSON.stringify(interseccion([1,2,3,2],[2,3,4]))==='[2,3]',JSON.stringify(interseccion([1],[2]))==='[]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Cifrado Cesar', 'una funcion cesar(texto, n) que desplace cada letra (a-z y A-Z) n posiciones en el alfabeto ingles dando la vuelta, y deje igual lo demas',
 "var r=[cesar('abc',1)==='bcd',cesar('xyz',3)==='abc',cesar('Hola, Mundo!',13)==='Ubyn, Zhaqb!'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Fibonacci grande', 'una funcion fibonacciRapido(n) que calcule el numero n de Fibonacci rapido (por ejemplo n = 70) sin recursion lenta',
 "var r=[fibonacciRapido(50)===12586269025,fibonacciRapido(70)===190392490709135];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Recorrido en anchura', 'una funcion anchura(grafo, inicio) que recorra en anchura un grafo dado como objeto de listas de vecinos y devuelva la lista de nodos en el orden visitado',
 "var g={A:['B','C'],B:['D'],C:['D','E'],D:[],E:[]};var r=[JSON.stringify(anchura(g,'A'))==='[\"A\",\"B\",\"C\",\"D\",\"E\"]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Cambio de monedas', 'una funcion monedasMinimas(cantidad, monedas) que devuelva el menor numero de monedas para pagar la cantidad, o -1 si no se puede',
 "var r=[monedasMinimas(11,[1,2,5])===3,monedasMinimas(3,[2])===-1,monedasMinimas(0,[1])===0];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Ordenacion por mezcla', 'una funcion ordenarMezcla(lista) que ordene de menor a mayor usando el algoritmo de mezcla (merge sort), devolviendo una lista nueva',
 "var r=[JSON.stringify(ordenarMezcla([5,2,9,1,5,6]))==='[1,2,5,5,6,9]',JSON.stringify(ordenarMezcla([]))==='[]'];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
('Agrupar por', 'una funcion agruparPor(lista, campo) que agrupe una lista de objetos por el valor de un campo, devolviendo un objeto de listas',
 "var g=agruparPor([{t:'a',n:1},{t:'b',n:2},{t:'a',n:3}],'t');var r=[g.a.length===2,g.b.length===1,g.a[1].n===3];console.log(r.every(Boolean)?'OK':'FALLO '+r)"),
]


from ejercicios2 import EXERCISES2  # level 2 (2026-11-20), checked with comprobar.py
# Each level is its own numbered file (ejercicios.txt, ejercicios2.txt ... ejercicios9.txt), so the HP never needs
# a file overwritten; IA.MOD reads them in order. Limits: prog_failed[512] and PROG_LIST_BYTES in programa.h.
LEVELS = [('ejercicios', EXERCISES), ('ejercicios2', [(t, s, test) for t, s, test, _ in EXERCISES2])]
assert sum(len(x) for _, x in LEVELS) <= 512


def main():
    OUT.mkdir(exist_ok=True)
    for f in OUT.glob('*.txt'):
        f.unlink()
    for name, entries in JS.items():
        data = ''.join('\x01' + t + '\tbiblioteca\n' + body.strip() + '\n' for t, body in entries)
        (OUT / (name + '.txt')).write_bytes(data.encode('utf-8'))
    titles = set()
    for name, ex in LEVELS:
        for t, s, test in ex:
            assert '\t' not in t + s + test and '\n' not in t + s + test and all(ord(c) < 128 for c in t)
            assert t not in titles
            titles.add(t)
        (OUT / (name + '.txt')).write_bytes(''.join(f'{t}\t{s}\t{test}\n' for t, s, test in ex).encode('utf-8'))
    for f in sorted(OUT.glob('*.txt')):
        print(f.name, f.stat().st_size)


if __name__ == '__main__':
    main()
