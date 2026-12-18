# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Level 9 programming exercises for the AI's programmer (2026-12-18, user: "preparale una tanda grande de ejercicios
con sus explicaciones"; coder had solved levels 1-8, QBasic and the C modules). Same format as ejercicios8.py, checked
with Node.js, no title of levels 1-8. Each exercise also carries its idea (IDEA), used by apuntes_ejercicios9.py.
  ejercicios9.py   (writes salida/ejercicios9.txt: title<TAB>task<TAB>test)"""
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
IDEA = {}
def ex(title, task, idea, sol, *cases):
    E.append((title, task, T(*cases), sol)); IDEA[title] = idea

# --- Numeros ---
ex('Suma de cuadrados de cifras', 'una funcion sumaCuadradosCifras(n) que sume el cuadrado de cada cifra de n',
   'Saca las cifras con n % 10 y n = Math.floor(n / 10) hasta que n sea 0, sumando cada cifra por si misma.',
   'function sumaCuadradosCifras(n){var s=0;while(n>0){var d=n%10;s+=d*d;n=Math.floor(n/10)}return s}',
   ('sumaCuadradosCifras(123)', '14'), ('sumaCuadradosCifras(0)', '0'), ('sumaCuadradosCifras(99)', '162'))
ex('Numero alegre', 'una funcion esAlegre(n) que diga si al repetir "sumar los cuadrados de sus cifras" se llega a 1 (si entra en un ciclo que no pasa por 1, no lo es)',
   'Repite la suma de cuadrados de cifras guardando en un objeto los numeros ya vistos; si sale 1 es alegre, si sale uno repetido hay ciclo y no lo es.',
   'function esAlegre(n){var visto={};while(n!==1&&!visto[n]){visto[n]=true;var s=0;while(n>0){var d=n%10;s+=d*d;n=Math.floor(n/10)}n=s}return n===1}',
   ('esAlegre(19)', 'true'), ('esAlegre(4)', 'false'), ('esAlegre(7)', 'true'), ('esAlegre(1)', 'true'))
ex('Numero de Harshad', 'una funcion esHarshad(n) que diga si n (mayor que 0) es divisible por la suma de sus cifras',
   'Suma las cifras y mira si n % suma es 0.',
   'function esHarshad(n){var s=0,m=n;while(m>0){s+=m%10;m=Math.floor(m/10)}return n%s===0}',
   ('esHarshad(18)', 'true'), ('esHarshad(19)', 'false'), ('esHarshad(21)', 'true'))
ex('Persistencia multiplicativa', 'una funcion persistencia(n) que cuente cuantas veces hay que multiplicar las cifras de n entre si hasta que quede una sola cifra',
   'Mientras n tenga dos o mas cifras (n > 9): multiplica sus cifras, ese producto es el nuevo n, y suma 1 al contador.',
   'function persistencia(n){var c=0;while(n>9){var p=1;while(n>0){p*=n%10;n=Math.floor(n/10)}n=p;c++}return c}',
   ('persistencia(39)', '3'), ('persistencia(999)', '4'), ('persistencia(4)', '0'))
ex('Siguiente primo', 'una funcion siguientePrimo(n) que devuelva el primo mas pequeno que sea mayor que n',
   'Prueba n+1, n+2... con una funcion esPrimo que divide solo hasta la raiz cuadrada; devuelve el primero que sea primo.',
   'function siguientePrimo(n){function p(x){if(x<2)return false;for(var i=2;i*i<=x;i++)if(x%i===0)return false;return true}var k=n+1;while(!p(k))k++;return k}',
   ('siguientePrimo(10)', '11'), ('siguientePrimo(13)', '17'), ('siguientePrimo(1)', '2'), ('siguientePrimo(-5)', '2'))
ex('Primos gemelos', 'una funcion primosGemelos(limite) que devuelva la lista de parejas [p, p+2] de primos con p+2 menor o igual que limite',
   'Recorre p desde 2 hasta limite-2 y guarda [p, p+2] cuando los dos son primos.',
   'function primosGemelos(l){function p(x){if(x<2)return false;for(var i=2;i*i<=x;i++)if(x%i===0)return false;return true}var r=[];for(var q=2;q+2<=l;q++)if(p(q)&&p(q+2))r.push([q,q+2]);return r}',
   ('primosGemelos(20)', '[[3,5],[5,7],[11,13],[17,19]]'), ('primosGemelos(4)', '[]'))
ex('Conjetura de Goldbach', 'una funcion goldbach(n) que, para n par mayor que 2, devuelva [p, q] con p y q primos, p + q = n y p lo mas pequeno posible',
   'Prueba p = 2, 3, 4... y devuelve [p, n-p] en cuanto p y n-p sean los dos primos.',
   'function goldbach(n){function p(x){if(x<2)return false;for(var i=2;i*i<=x;i++)if(x%i===0)return false;return true}for(var a=2;a<=n/2;a++)if(p(a)&&p(n-a))return [a,n-a];return null}',
   ('goldbach(28)', '[5,23]'), ('goldbach(4)', '[2,2]'), ('goldbach(10)', '[3,7]'))
ex('Bits a uno', 'una funcion contarUnos(n) que cuente cuantos unos tiene n (entero no negativo) escrito en binario',
   'Mientras n > 0: suma n % 2 y divide n entre 2 con Math.floor.',
   'function contarUnos(n){var c=0;while(n>0){c+=n%2;n=Math.floor(n/2)}return c}',
   ('contarUnos(7)', '3'), ('contarUnos(8)', '1'), ('contarUnos(0)', '0'), ('contarUnos(255)', '8'))
ex('Potencia de dos', 'una funcion esPotenciaDeDos(n) que diga si n es 1, 2, 4, 8, 16...',
   'Si n < 1 no lo es; divide entre 2 mientras sea par; es potencia de dos si queda 1.',
   'function esPotenciaDeDos(n){if(n<1)return false;while(n%2===0)n/=2;return n===1}',
   ('esPotenciaDeDos(1)', 'true'), ('esPotenciaDeDos(16)', 'true'), ('esPotenciaDeDos(18)', 'false'), ('esPotenciaDeDos(0)', 'false'))
ex('Siguiente capicua', 'una funcion siguienteCapicua(n) que devuelva el numero capicua mas pequeno que sea mayor que n',
   'Prueba n+1, n+2... y para cada uno compara String(k) con su texto al reves.',
   'function siguienteCapicua(n){var k=n+1;while(String(k)!==String(k).split("").reverse().join(""))k++;return k}',
   ('siguienteCapicua(123)', '131'), ('siguienteCapicua(99)', '101'), ('siguienteCapicua(808)', '818'))
ex('Suma de progresion aritmetica', 'una funcion sumaAritmetica(a1, d, n) que sume los n primeros terminos que empiezan en a1 y suben de d en d',
   'La suma es n * (primero + ultimo) / 2, y el ultimo es a1 + (n-1)*d. Tambien vale un bucle.',
   'function sumaAritmetica(a,d,n){return n*(2*a+(n-1)*d)/2}',
   ('sumaAritmetica(1,1,100)', '5050'), ('sumaAritmetica(2,3,4)', '26'), ('sumaAritmetica(5,0,3)', '15'))
ex('Media movil', 'una funcion mediaMovil(lista, k) que devuelva la media de cada ventana de k elementos seguidos, redondeada a dos decimales ([] si k es mayor que la lista)',
   'Para cada inicio i desde 0 hasta lista.length-k suma los k elementos, divide entre k y redondea con Math.round(x*100)/100.',
   'function mediaMovil(a,k){var r=[];for(var i=0;i+k<=a.length;i++){var s=0;for(var j=i;j<i+k;j++)s+=a[j];r.push(Math.round(s/k*100)/100)}return r}',
   ('mediaMovil([1,2,3,4,5],2)', '[1.5,2.5,3.5,4.5]'), ('mediaMovil([1,2,3],3)', '[2]'), ('mediaMovil([1,2],3)', '[]'))
ex('Mediana de una lista', 'una funcion mediana(lista) que devuelva la mediana de unos numeros (la media de los dos centrales si hay un numero par de ellos; null si la lista esta vacia)',
   'Copia la lista y ordenala con sort(function(a,b){return a-b}) (sin la funcion ordena como texto). Si la longitud es impar es el del centro; si es par, la media de los dos centrales.',
   'function mediana(a){if(!a.length)return null;var b=a.slice().sort(function(x,y){return x-y}),m=Math.floor(b.length/2);return b.length%2?b[m]:(b[m-1]+b[m])/2}',
   ('mediana([3,1,2])', '2'), ('mediana([4,1,3,2])', '2.5'), ('mediana([])', 'null'), ('mediana([10,9,100])', '10'))
ex('Moda de una lista', 'una funcion moda(lista) que devuelva el valor que mas se repite (el menor si hay empate; null si la lista esta vacia)',
   'Cuenta cada valor en un objeto. Despues recorre los valores y quedate con el de mas apariciones, y si empata, con el menor.',
   'function moda(a){if(!a.length)return null;var c={};a.forEach(function(x){c[x]=(c[x]||0)+1});var m=null;a.forEach(function(x){if(m===null||c[x]>c[m]||(c[x]===c[m]&&x<m))m=x});return m}',
   ('moda([1,2,2,3,3])', '2'), ('moda([5])', '5'), ('moda([])', 'null'), ('moda([4,4,1])', '4'))
ex('Desviacion tipica', 'una funcion desviacion(lista) que devuelva la desviacion tipica de poblacion (raiz de la media de los cuadrados de las diferencias con la media), redondeada a dos decimales',
   'Calcula la media; suma (x - media) al cuadrado de cada x; divide entre la longitud; saca la raiz con Math.sqrt y redondea.',
   'function desviacion(a){var m=0;a.forEach(function(x){m+=x});m/=a.length;var v=0;a.forEach(function(x){v+=(x-m)*(x-m)});return Math.round(Math.sqrt(v/a.length)*100)/100}',
   ('desviacion([2,4,4,4,5,5,7,9])', '2'), ('desviacion([1,1])', '0'), ('desviacion([1,2,3,4])', '1.12'))
ex('Interes compuesto', 'una funcion interesCompuesto(capital, tantoPorCiento, anios) que devuelva el dinero final redondeado a centimos',
   'Cada anio el dinero se multiplica por (1 + tanto/100): capital * Math.pow(1 + t/100, anios), y redondea con Math.round(x*100)/100.',
   'function interesCompuesto(c,t,n){return Math.round(c*Math.pow(1+t/100,n)*100)/100}',
   ('interesCompuesto(1000,5,2)', '1102.5'), ('interesCompuesto(100,10,3)', '133.1'), ('interesCompuesto(500,0,5)', '500'))
ex('Monedas del cambio', 'una funcion monedasCambio(centimos) que devuelva la lista de monedas (de mayor a menor, de entre 200, 100, 50, 20, 10, 5, 2 y 1) que dan esa cantidad con el menor numero de monedas',
   'Recorre las monedas de mayor a menor; mientras la moneda quepa en lo que falta, mete la moneda en la lista y restala.',
   'function monedasCambio(c){var r=[];[200,100,50,20,10,5,2,1].forEach(function(m){while(c>=m){r.push(m);c-=m}});return r}',
   ('monedasCambio(388)', '[200,100,50,20,10,5,2,1]'), ('monedasCambio(6)', '[5,1]'), ('monedasCambio(0)', '[]'), ('monedasCambio(40)', '[20,20]'))
ex('Minutos a horas', 'una funcion horasMinutos(minutos) que devuelva el texto "H h M min" (125 da "2 h 5 min")',
   'Horas = Math.floor(minutos / 60) y minutos sueltos = minutos % 60; luego une el texto.',
   'function horasMinutos(m){return Math.floor(m/60)+" h "+(m%60)+" min"}',
   ('horasMinutos(125)', '"2 h 5 min"'), ('horasMinutos(60)', '"1 h 0 min"'), ('horasMinutos(45)', '"0 h 45 min"'))
ex('Dia del anio', 'una funcion diaDelAnio(dia, mes, anio) que diga que numero de dia del anio es (1 de enero es 1), teniendo en cuenta los bisiestos',
   'Suma los dias de los meses anteriores (febrero tiene 29 si el anio es divisible por 4 y no por 100, o divisible por 400) y anade el dia.',
   'function diaDelAnio(d,m,a){var b=(a%4===0&&a%100!==0)||a%400===0,ms=[31,b?29:28,31,30,31,30,31,31,30,31,30,31],s=d;for(var i=0;i<m-1;i++)s+=ms[i];return s}',
   ('diaDelAnio(1,1,2024)', '1'), ('diaDelAnio(1,3,2024)', '61'), ('diaDelAnio(31,12,2023)', '365'), ('diaDelAnio(1,3,1900)', '60'))
ex('Dias entre fechas', 'una funcion diasEntre(a, b) que reciba dos fechas "AAAA-MM-DD" y diga cuantos dias van de a a b',
   'Convierte cada fecha con Date.UTC(anio, mes-1, dia) (los meses empiezan en 0), resta y divide entre 86400000 milisegundos; Math.round evita decimales.',
   'function diasEntre(a,b){function d(s){var p=s.split("-");return Date.UTC(Number(p[0]),Number(p[1])-1,Number(p[2]))}return Math.round((d(b)-d(a))/86400000)}',
   ('diasEntre("2024-01-01","2024-03-01")', '60'), ('diasEntre("2024-05-05","2024-05-05")', '0'), ('diasEntre("2023-12-31","2024-01-01")', '1'))

# --- Textos ---
ex('Descomprimir repeticiones', 'una funcion descomprimir(texto) que convierta "a3b2c1" en "aaabbc": cada letra va seguida de cuantas veces se repite (el numero puede tener varias cifras)',
   'Recorre el texto: toma la letra, luego junta todas las cifras que la siguen para formar el numero, y repite la letra ese numero de veces.',
   'function descomprimir(s){var r="",i=0;while(i<s.length){var c=s[i++],n="";while(i<s.length&&s[i]>="0"&&s[i]<="9")n+=s[i++];r+=c.repeat(Number(n))}return r}',
   ('descomprimir("a3b2c1")', '"aaabbc"'), ('descomprimir("x10")', '"xxxxxxxxxx"'), ('descomprimir("")', '""'))
MORSE = 'var M={A:".-",B:"-...",C:"-.-.",D:"-..",E:".",F:"..-.",G:"--.",H:"....",I:"..",J:".---",K:"-.-",L:".-..",M:"--",N:"-.",O:"---",P:".--.",Q:"--.-",R:".-.",S:"...",T:"-",U:"..-",V:"...-",W:".--",X:"-..-",Y:"-.--",Z:"--.."};'
ex('Escribir en Morse', 'una funcion aMorse(texto) que pase letras de la A a la Z (sin distinguir mayusculas) a Morse: las letras separadas por un espacio y las palabras por " / "',
   'Pon una tabla con el codigo de cada letra. Parte el texto en palabras, cada palabra en letras, traduce y une las letras con " " y las palabras con " / ".',
   'function aMorse(s){' + MORSE + 'return s.toUpperCase().split(" ").filter(function(w){return w}).map(function(w){return w.split("").map(function(c){return M[c]}).join(" ")}).join(" / ")}',
   ('aMorse("sos")', '"... --- ..."'), ('aMorse("a b")', '".- / -..."'), ('aMorse("Hola")', '".... --- .-.. .-"'))
ex('Leer Morse', 'una funcion deMorse(texto) que pase Morse a letras mayusculas: letras separadas por un espacio y palabras por " / "',
   'Con la tabla de letras a Morse, haz la tabla al reves (codigo a letra). Parte por " / " en palabras y cada palabra por " " en codigos.',
   'function deMorse(s){' + MORSE + 'var R={};for(var k in M)R[M[k]]=k;return s.split(" / ").map(function(w){return w.split(" ").map(function(c){return R[c]}).join("")}).join(" ")}',
   ('deMorse("... --- ...")', '"SOS"'), ('deMorse(".- / -...")', '"A B"'))
ex('Cifrado de Vigenere', 'una funcion vigenere(texto, clave) que cifre un texto de mayusculas A-Z sumando a cada letra la letra de la clave que le toca (A suma 0, B suma 1...; la clave se repite)',
   'Para la letra i: (codigo del texto - 65) + (codigo de clave[i % clave.length] - 65), modulo 26, mas 65, y String.fromCharCode.',
   'function vigenere(t,k){var r="";for(var i=0;i<t.length;i++)r+=String.fromCharCode((t.charCodeAt(i)-65+k.charCodeAt(i%k.length)-65)%26+65);return r}',
   ('vigenere("ATAQUE","LIMON")', '"LBMEHP"'), ('vigenere("HOLA","A")', '"HOLA"'), ('vigenere("ZZ","B")', '"AA"'))
ex('Cifrado ROT13', 'una funcion rot13(texto) que mueva 13 puestos cada letra de la A a la Z (mayusculas y minusculas, dando la vuelta al llegar a la Z) y deje lo demas igual',
   'Para cada caracter: si es mayuscula, base 65; si es minuscula, base 97; nueva letra = (codigo - base + 13) % 26 + base. Lo demas se copia.',
   'function rot13(s){var r="";for(var c of s){var b=c>="A"&&c<="Z"?65:c>="a"&&c<="z"?97:0;r+=b?String.fromCharCode((c.charCodeAt(0)-b+13)%26+b):c}return r}',
   ('rot13("Hola")', '"Ubyn"'), ('rot13("Ubyn")', '"Hola"'), ('rot13("123!")', '"123!"'))
ex('Partir en lineas', 'una funcion partirLineas(texto, ancho) que reparta las palabras en lineas de como mucho ancho caracteres (una palabra mas larga que el ancho va sola en su linea) y devuelva la lista de lineas',
   'Ve llenando la linea actual: si la palabra cabe (linea + " " + palabra no pasa del ancho) se anade; si no, guarda la linea y empieza otra con esa palabra.',
   'function partirLineas(s,w){var r=[],l="";s.split(" ").filter(function(x){return x}).forEach(function(p){if(!l)l=p;else if((l+" "+p).length<=w)l+=" "+p;else{r.push(l);l=p}});if(l)r.push(l);return r}',
   ('partirLineas("el perro come pan",8)', '["el perro","come pan"]'), ('partirLineas("hola",2)', '["hola"]'), ('partirLineas("",5)', '[]'))
ex('Camel a guiones', 'una funcion aGuiones(texto) que pase "nombreDeUsuario" a "nombre-de-usuario" (cada mayuscula pasa a guion y minuscula)',
   'Recorre el texto: si el caracter es mayuscula (entre "A" y "Z") pon "-" y la letra en minuscula; si no, copialo.',
   'function aGuiones(s){var r="";for(var c of s)r+=c>="A"&&c<="Z"?"-"+c.toLowerCase():c;return r}',
   ('aGuiones("nombreDeUsuario")', '"nombre-de-usuario"'), ('aGuiones("id")', '"id"'), ('aGuiones("unaURL")', '"una-u-r-l"'))
ex('Guiones a camel', 'una funcion aCamel(texto) que pase "nombre-de-usuario" a "nombreDeUsuario" (la letra que va detras de cada guion, en mayuscula, y sin guiones)',
   'Parte por "-": la primera parte se queda igual y a las demas se les pone la primera letra en mayuscula; luego une sin nada.',
   'function aCamel(s){return s.split("-").map(function(p,i){return i&&p?p[0].toUpperCase()+p.slice(1):p}).join("")}',
   ('aCamel("nombre-de-usuario")', '"nombreDeUsuario"'), ('aCamel("hola")', '"hola"'), ('aCamel("a-b-c")', '"aBC"'))
ex('Agrupar anagramas', 'una funcion agruparAnagramas(palabras) que junte en grupos las palabras que tienen las mismas letras, con los grupos y las palabras en el orden en que aparecen por primera vez',
   'La clave de cada palabra son sus letras ordenadas (split, sort, join). Un objeto guarda la posicion del grupo de cada clave; si la clave es nueva se crea un grupo.',
   'function agruparAnagramas(a){var g=[],pos={};a.forEach(function(w){var k=w.split("").sort().join("");if(!(k in pos)){pos[k]=g.length;g.push([])}g[pos[k]].push(w)});return g}',
   ('agruparAnagramas(["amor","roma","mora","gato","toga","sol"])', '[["amor","roma","mora"],["gato","toga"],["sol"]]'), ('agruparAnagramas([])', '[]'))
ex('Primera letra sin repetir', 'una funcion primeraUnica(texto) que devuelva el primer caracter que aparece una sola vez en el texto (null si no hay)',
   'Primera pasada: cuenta cuantas veces sale cada caracter. Segunda pasada: devuelve el primero con cuenta 1.',
   'function primeraUnica(s){var c={};for(var x of s)c[x]=(c[x]||0)+1;for(var y of s)if(c[y]===1)return y;return null}',
   ('primeraUnica("aabbcdc")', '"d"'), ('primeraUnica("aabb")', 'null'), ('primeraUnica("x")', '"x"'))
ex('Trozo comun mas largo', 'una funcion trozoComun(a, b) que devuelva el trozo seguido de texto mas largo que esta en los dos textos (el que aparece antes en a si hay empate; "" si no hay)',
   'Tabla L[i][j] = largo del trozo comun que acaba en a[i-1] y b[j-1]: si las letras son iguales vale L[i-1][j-1] + 1, si no 0. Guarda el mayor y donde acaba en a.',
   'function trozoComun(a,b){var L=[],m=0,fin=0;for(var i=0;i<=a.length;i++){L.push([]);for(var j=0;j<=b.length;j++){L[i][j]=i&&j&&a[i-1]===b[j-1]?L[i-1][j-1]+1:0;if(L[i][j]>m){m=L[i][j];fin=i}}}return a.slice(fin-m,fin)}',
   ('trozoComun("abcdef","zcdemn")', '"cde"'), ('trozoComun("abc","xyz")', '""'), ('trozoComun("hola","hola")', '"hola"'))
ex('Distancia de Hamming', 'una funcion hamming(a, b) que cuente en cuantas posiciones son distintos dos textos del mismo largo (null si tienen distinto largo)',
   'Si los largos no coinciden devuelve null; si no, recorre las posiciones y cuenta las que tienen letras distintas.',
   'function hamming(a,b){if(a.length!==b.length)return null;var c=0;for(var i=0;i<a.length;i++)if(a[i]!==b[i])c++;return c}',
   ('hamming("karolin","kathrin")', '3'), ('hamming("a","a")', '0'), ('hamming("ab","abc")', 'null'))
ex('Parentesis que sobran', 'una funcion sobran(texto) que diga cuantos parentesis "(" o ")" hay que quitar como minimo para que queden bien emparejados',
   'Lleva la cuenta de "(" abiertos. Un ")" cierra uno si hay abiertos; si no hay, ese ")" sobra. Al final tambien sobran los "(" que quedan abiertos.',
   'function sobran(s){var a=0,x=0;for(var c of s){if(c==="(")a++;else if(c===")"){if(a)a--;else x++}}return a+x}',
   ('sobran("())(")', '2'), ('sobran("(()")', '1'), ('sobran("()()")', '0'), ('sobran("")', '0'))
ex('Palabras repetidas', 'una funcion palabrasRepetidas(texto) que devuelva, ordenadas alfabeticamente, las palabras que salen mas de una vez (separadas por espacios)',
   'Cuenta cada palabra en un objeto, quedate con las de cuenta mayor que 1 y ordenalas con sort().',
   'function palabrasRepetidas(s){var c={};s.split(" ").filter(function(w){return w}).forEach(function(w){c[w]=(c[w]||0)+1});return Object.keys(c).filter(function(w){return c[w]>1}).sort()}',
   ('palabrasRepetidas("el sol y el mar y el")', '["el","y"]'), ('palabrasRepetidas("a b")', '[]'))
ex('Cada palabra al reves', 'una funcion cadaPalabraAlReves(texto) que de la vuelta a cada palabra dejandolas en su sitio ("hola mundo" da "aloh odnum")',
   'Parte por " ", da la vuelta a cada trozo con split("").reverse().join("") y vuelve a unir con " ".',
   'function cadaPalabraAlReves(s){return s.split(" ").map(function(w){return w.split("").reverse().join("")}).join(" ")}',
   ('cadaPalabraAlReves("hola mundo")', '"aloh odnum"'), ('cadaPalabraAlReves("")', '""'), ('cadaPalabraAlReves("ab  c")', '"ba  c"'))
ex('Texto en zigzag', 'una funcion zigzag(texto, filas) que escriba el texto bajando y subiendo en zigzag por esas filas y devuelva las filas leidas una detras de otra',
   'Ten una lista de textos, uno por fila. Pon cada letra en la fila actual y mueve la fila hacia abajo hasta la ultima y luego hacia arriba hasta la primera. Con una sola fila el texto queda igual.',
   'function zigzag(s,n){if(n<2)return s;var f=[],r=0,d=1;for(var i=0;i<n;i++)f.push("");for(var c of s){f[r]+=c;if(r===0)d=1;else if(r===n-1)d=-1;r+=d}return f.join("")}',
   ('zigzag("PAYPALISHIRING",3)', '"PAHNAPLSIIGYIR"'), ('zigzag("AB",1)', '"AB"'), ('zigzag("ABCD",2)', '"ACBD"'))
ex('Comparar versiones', 'una funcion compararVersiones(a, b) que compare versiones como "1.2.10" y devuelva 1 si a es mayor, -1 si es menor y 0 si son iguales ("1.0" es igual que "1.0.0")',
   'Parte por "." y compara numero a numero (con Number, asi 10 es mayor que 9); si una version es mas corta, lo que falta cuenta como 0.',
   'function compararVersiones(a,b){var x=a.split("."),y=b.split(".");for(var i=0;i<Math.max(x.length,y.length);i++){var p=Number(x[i]||0),q=Number(y[i]||0);if(p>q)return 1;if(p<q)return -1}return 0}',
   ('compararVersiones("1.2.10","1.2.9")', '1'), ('compararVersiones("1.0","1.0.0")', '0'), ('compararVersiones("0.9","1")', '-1'))
ex('Validar correo', 'una funcion esCorreo(texto) que diga si parece un correo: sin espacios, una sola @, algo antes de la @, y detras un punto que no este ni al principio ni al final',
   'Comprueba por partes: que no haya espacios, que al partir por "@" salgan dos trozos y el primero no este vacio, y que en el segundo haya un "." que no sea el primer ni el ultimo caracter.',
   'function esCorreo(s){if(s.indexOf(" ")>=0)return false;var p=s.split("@");if(p.length!==2||!p[0])return false;var d=p[1];return d.indexOf(".")>0&&d[d.length-1]!=="."}',
   ('esCorreo("ana@x.com")', 'true'), ('esCorreo("ana@com")', 'false'), ('esCorreo("@x.com")', 'false'), ('esCorreo("a b@x.com")', 'false'), ('esCorreo("ana@x.com.")', 'false'), ('esCorreo("a@b@c.com")', 'false'))
ex('Validar direccion IP', 'una funcion esIPv4(texto) que diga si es una direccion IPv4: cuatro numeros de 0 a 255 separados por puntos, solo cifras y sin ceros a la izquierda',
   'Parte por "."; tiene que haber 4 trozos, cada uno de 1 a 3 cifras, sin empezar por 0 salvo que sea "0", y con valor hasta 255.',
   'function esIPv4(s){var p=s.split(".");return p.length===4&&p.every(function(x){return x.length>0&&x.length<=3&&x.split("").every(function(c){return c>="0"&&c<="9"})&&(x==="0"||x[0]!=="0")&&Number(x)<=255})}',
   ('esIPv4("192.168.1.1")', 'true'), ('esIPv4("256.1.1.1")', 'false'), ('esIPv4("1.2.3")', 'false'), ('esIPv4("01.2.3.4")', 'false'), ('esIPv4("0.0.0.0")', 'true'), ('esIPv4("1.a.3.4")', 'false'))
ex('Ocultar tarjeta', 'una funcion enmascarar(numero) que cambie por * todas las cifras menos las 4 ultimas (si tiene 4 o menos, lo deja igual)',
   'Repite "*" tantas veces como largo - 4 y pega las 4 ultimas con slice(-4).',
   'function enmascarar(s){return s.length<=4?s:"*".repeat(s.length-4)+s.slice(-4)}',
   ('enmascarar("1234567812345678")', '"************5678"'), ('enmascarar("123")', '"123"'))
ex('Algoritmo de Luhn', 'una funcion luhn(numero) que diga si un numero de tarjeta (texto de cifras) es valido segun Luhn: desde la derecha se dobla una cifra si y otra no, restando 9 si pasa de 9, y la suma debe acabar en 0',
   'Recorre desde la ultima cifra hacia la primera; las de posicion impar contando desde la derecha (la segunda, la cuarta...) se doblan y si pasan de 9 se les resta 9; la suma total % 10 debe ser 0.',
   'function luhn(s){var t=0;for(var i=0;i<s.length;i++){var d=Number(s[s.length-1-i]);if(i%2){d*=2;if(d>9)d-=9}t+=d}return t%10===0}',
   ('luhn("79927398713")', 'true'), ('luhn("4539578763621486")', 'true'), ('luhn("1234567812345678")', 'false'))
ex('Contar apariciones solapadas', 'una funcion contarApariciones(texto, trozo) que cuente cuantas veces esta el trozo en el texto, contando tambien las que se pisan ("aaaa" tiene 3 veces "aa")',
   'Busca con indexOf desde la posicion 0; cada vez que lo encuentras suma 1 y vuelve a buscar desde la posicion encontrada + 1.',
   'function contarApariciones(s,t){var c=0,i=s.indexOf(t);while(i>=0){c++;i=s.indexOf(t,i+1)}return c}',
   ('contarApariciones("aaaa","aa")', '3'), ('contarApariciones("hola","x")', '0'), ('contarApariciones("abab","ab")', '2'))
ex('Expandir rangos', 'una funcion expandirRangos(texto) que pase "1-3,5,7-8" a la lista [1,2,3,5,7,8]',
   'Parte por ","; si el trozo tiene "-", mete todos los numeros desde el primero hasta el segundo; si no, mete el numero. Texto vacio da [].',
   'function expandirRangos(s){var r=[];if(!s)return r;s.split(",").forEach(function(p){var q=p.split("-");if(q.length===2){for(var i=Number(q[0]);i<=Number(q[1]);i++)r.push(i)}else r.push(Number(p))});return r}',
   ('expandirRangos("1-3,5,7-8")', '[1,2,3,5,7,8]'), ('expandirRangos("4")', '[4]'), ('expandirRangos("")', '[]'))
ex('Resumir en rangos', 'una funcion resumirRangos(lista) que pase una lista ordenada de enteros como [1,2,3,5,7,8] al texto "1-3,5,7-8"',
   'Recorre la lista marcando el inicio de cada tramo; el tramo termina cuando el siguiente no es el actual + 1. Un tramo de un numero se escribe solo, uno largo "inicio-fin".',
   'function resumirRangos(a){var r=[],i=0;while(i<a.length){var j=i;while(j+1<a.length&&a[j+1]===a[j]+1)j++;r.push(i===j?String(a[i]):a[i]+"-"+a[j]);i=j+1}return r.join(",")}',
   ('resumirRangos([1,2,3,5,7,8])', '"1-3,5,7-8"'), ('resumirRangos([])', '""'), ('resumirRangos([4])', '"4"'))
ex('Rellenar plantilla', 'una funcion rellenar(plantilla, datos) que cambie cada {nombre} por datos[nombre]; si el nombre no esta en datos, deja {nombre} tal cual',
   'Recorre la plantilla; al ver "{" busca el "}" siguiente con indexOf, toma el nombre de en medio y pon el dato si existe (nombre in datos) o el trozo original si no.',
   'function rellenar(s,d){var r="",i=0;while(i<s.length){if(s[i]==="{"){var j=s.indexOf("}",i);if(j<0){r+=s.slice(i);break}var k=s.slice(i+1,j);r+=k in d?String(d[k]):s.slice(i,j+1);i=j+1}else r+=s[i++]}return r}',
   ('rellenar("Hola {nombre}, tienes {n}",{nombre:"Ana",n:3})', '"Hola Ana, tienes 3"'), ('rellenar("{x} y {y}",{y:1})', '"{x} y 1"'), ('rellenar("nada",{})', '"nada"'))

# --- Listas ---
ex('Rotar a la derecha', 'una funcion rotarDerecha(lista, k) que mueva los elementos k puestos a la derecha, pasando los del final al principio (k puede ser mayor que el largo)',
   'Usa k % largo (si la lista esta vacia devuelvela). El resultado son los k ultimos seguidos de los demas: lista.slice(n-k).concat(lista.slice(0, n-k)).',
   'function rotarDerecha(a,k){var n=a.length;if(!n)return [];k%=n;return a.slice(n-k).concat(a.slice(0,n-k))}',
   ('rotarDerecha([1,2,3,4,5],2)', '[4,5,1,2,3]'), ('rotarDerecha([1,2],0)', '[1,2]'), ('rotarDerecha([1,2,3],4)', '[3,1,2]'), ('rotarDerecha([],3)', '[]'))
ex('Partir en trozos', 'una funcion trozos(lista, n) que parta la lista en trozos de n elementos (el ultimo puede ser mas corto)',
   'Avanza de n en n y mete en el resultado lista.slice(i, i+n).',
   'function trozos(a,n){var r=[];for(var i=0;i<a.length;i+=n)r.push(a.slice(i,i+n));return r}',
   ('trozos([1,2,3,4,5],2)', '[[1,2],[3,4],[5]]'), ('trozos([],3)', '[]'), ('trozos([1,2],5)', '[[1,2]]'))
ex('Aplanar a cualquier profundidad', 'una funcion aplanarTodo(lista) que saque todos los elementos de listas dentro de listas, a cualquier profundidad, en una sola lista',
   'Funcion recursiva: para cada elemento, si es una lista (Array.isArray) aplanala y anade lo que devuelva; si no, anade el elemento.',
   'function aplanarTodo(a){var r=[];a.forEach(function(x){if(Array.isArray(x))r=r.concat(aplanarTodo(x));else r.push(x)});return r}',
   ('aplanarTodo([1,[2,[3,[4]]],5])', '[1,2,3,4,5]'), ('aplanarTodo([])', '[]'), ('aplanarTodo([[["a"]],"b"])', '["a","b"]'))
ex('Intercalar listas', 'una funcion intercalar(a, b) que alterne los elementos de a y b (primero a[0], luego b[0]...) y ponga al final lo que sobre de la mas larga',
   'Recorre i desde 0 hasta el largo mayor; mete a[i] si i < a.length y despues b[i] si i < b.length.',
   'function intercalar(a,b){var r=[];for(var i=0;i<Math.max(a.length,b.length);i++){if(i<a.length)r.push(a[i]);if(i<b.length)r.push(b[i])}return r}',
   ('intercalar([1,2,3],["a","b"])', '[1,"a",2,"b",3]'), ('intercalar([],[1])', '[1]'))
ex('Diferencia simetrica', 'una funcion difSimetrica(a, b) que devuelva, ordenados de menor a mayor, los numeros que estan en una de las dos listas pero no en las dos',
   'Toma los de a que no estan en b (indexOf < 0) y los de b que no estan en a; une las dos listas y ordena con sort(function(x,y){return x-y}).',
   'function difSimetrica(a,b){return a.filter(function(x){return b.indexOf(x)<0}).concat(b.filter(function(x){return a.indexOf(x)<0})).sort(function(x,y){return x-y})}',
   ('difSimetrica([1,2,3],[2,3,4])', '[1,4]'), ('difSimetrica([],[1])', '[1]'), ('difSimetrica([10,2],[2,1])', '[1,10]'))
ex('Segundo mayor', 'una funcion segundoMayor(lista) que devuelva el segundo valor mas grande distinto del mayor (null si no hay)',
   'Recorre guardando el mayor y el segundo; un valor mayor que el mayor baja el mayor a segundo; uno entre los dos (y distinto del mayor) pasa a segundo.',
   'function segundoMayor(a){var m=null,s=null;a.forEach(function(x){if(m===null||x>m){if(m!==null)s=m;m=x}else if(x<m&&(s===null||x>s))s=x});return s}',
   ('segundoMayor([5,1,5,3])', '3'), ('segundoMayor([2,2])', 'null'), ('segundoMayor([1,9])', '1'), ('segundoMayor([])', 'null'))
ex('Pareja que suma', 'una funcion parejaQueSuma(lista, objetivo) que devuelva [i, j] (i menor que j, el primer j posible) con lista[i] + lista[j] igual a objetivo, o null',
   'Un objeto guarda la posicion de cada numero ya visto. Para cada j, si objetivo - lista[j] ya se vio, la respuesta es [su posicion, j].',
   'function parejaQueSuma(a,t){var v={};for(var j=0;j<a.length;j++){if((t-a[j]) in v)return [v[t-a[j]],j];if(!(a[j] in v))v[a[j]]=j}return null}',
   ('parejaQueSuma([2,7,11,15],9)', '[0,1]'), ('parejaQueSuma([1,2],5)', 'null'), ('parejaQueSuma([3,3],6)', '[0,1]'), ('parejaQueSuma([1,5,4,2],6)', '[0,1]'))
ex('Tres que suman cero', 'una funcion tresCero(lista) que devuelva todos los trios distintos [a, b, c] con a+b+c = 0, cada trio de menor a mayor y los trios ordenados',
   'Ordena la lista. Para cada i (saltando valores repetidos) busca con dos punteros, uno al principio y otro al final del resto: si la suma es pequena sube el izquierdo, si es grande baja el derecho; al encontrar uno, salta los repetidos.',
   'function tresCero(a){a=a.slice().sort(function(x,y){return x-y});var r=[];for(var i=0;i<a.length-2;i++){if(i&&a[i]===a[i-1])continue;var l=i+1,h=a.length-1;while(l<h){var s=a[i]+a[l]+a[h];if(s<0)l++;else if(s>0)h--;else{r.push([a[i],a[l],a[h]]);while(l<h&&a[l]===a[l+1])l++;while(l<h&&a[h]===a[h-1])h--;l++;h--}}}return r}',
   ('tresCero([-1,0,1,2,-1,-4])', '[[-1,-1,2],[-1,0,1]]'), ('tresCero([0,0,0,0])', '[[0,0,0]]'), ('tresCero([1,2])', '[]'))
ex('Creciente mas larga', 'una funcion crecienteMasLarga(lista) que diga el largo de la subsecuencia estrictamente creciente mas larga (no hace falta que los elementos esten seguidos)',
   'L[i] = largo de la mejor que acaba en lista[i]: 1 + el mayor L[j] con j < i y lista[j] < lista[i]. La respuesta es el mayor L.',
   'function crecienteMasLarga(a){var L=[],m=0;for(var i=0;i<a.length;i++){L[i]=1;for(var j=0;j<i;j++)if(a[j]<a[i]&&L[j]+1>L[i])L[i]=L[j]+1;if(L[i]>m)m=L[i]}return m}',
   ('crecienteMasLarga([10,9,2,5,3,7,101,18])', '4'), ('crecienteMasLarga([])', '0'), ('crecienteMasLarga([5,4,3])', '1'))
ex('Producto maximo seguido', 'una funcion productoMaximo(lista) que devuelva el mayor producto de un trozo seguido de la lista (con al menos un elemento)',
   'Lleva el mayor y el menor producto que acaban en la posicion actual: un negativo convierte el menor en el mayor. Para cada x: nuevo mayor = max(x, x*mayor, x*menor), nuevo menor = min de lo mismo.',
   'function productoMaximo(a){var mx=a[0],mn=a[0],r=a[0];for(var i=1;i<a.length;i++){var x=a[i],p=x*mx,q=x*mn;mx=Math.max(x,p,q);mn=Math.min(x,p,q);if(mx>r)r=mx}return r}',
   ('productoMaximo([2,3,-2,4])', '6'), ('productoMaximo([-2,0,-1])', '0'), ('productoMaximo([-2,3,-4])', '24'))
ex('Elemento mayoritario', 'una funcion mayoritario(lista) que devuelva el valor que aparece mas de la mitad de las veces (null si ninguno)',
   'Cuenta cada valor en un objeto y devuelve el que pase de lista.length / 2.',
   'function mayoritario(a){var c={};for(var i=0;i<a.length;i++){c[a[i]]=(c[a[i]]||0)+1;if(c[a[i]]*2>a.length)return a[i]}return null}',
   ('mayoritario([3,3,4,2,3,3,3])', '3'), ('mayoritario([1,2])', 'null'), ('mayoritario([7])', '7'))
ex('Mover ceros al final', 'una funcion moverCeros(lista) que devuelva la lista con los ceros al final y los demas en el mismo orden',
   'Junta primero los que no son 0 (filter) y despues tantos ceros como habia.',
   'function moverCeros(a){var r=a.filter(function(x){return x!==0});while(r.length<a.length)r.push(0);return r}',
   ('moverCeros([0,1,0,3,12])', '[1,3,12,0,0]'), ('moverCeros([])', '[]'), ('moverCeros([0])', '[0]'))
ex('Juntar dos ordenadas', 'una funcion juntarOrdenadas(a, b) que junte dos listas ordenadas en una sola ordenada sin usar sort',
   'Dos indices, uno por lista: mete siempre el menor de los dos que tocan y avanza ese indice; al acabar una, copia lo que quede de la otra.',
   'function juntarOrdenadas(a,b){var r=[],i=0,j=0;while(i<a.length&&j<b.length)r.push(a[i]<=b[j]?a[i++]:b[j++]);return r.concat(a.slice(i),b.slice(j))}',
   ('juntarOrdenadas([1,4,9],[2,3,10])', '[1,2,3,4,9,10]'), ('juntarOrdenadas([],[1])', '[1]'), ('juntarOrdenadas([1,1],[1])', '[1,1,1]'))
ex('Primer mayor o igual', 'una funcion primerMayorIgual(ordenada, x) que diga, buscando por mitades, la posicion del primer elemento mayor o igual que x (el largo de la lista si no hay)',
   'Busqueda binaria con lo = 0 y hi = largo: mira el centro; si es menor que x, lo = centro + 1; si no, hi = centro. Cuando lo = hi esa es la posicion.',
   'function primerMayorIgual(a,x){var lo=0,hi=a.length;while(lo<hi){var m=(lo+hi)>>1;if(a[m]<x)lo=m+1;else hi=m}return lo}',
   ('primerMayorIgual([1,3,5,7],4)', '2'), ('primerMayorIgual([1,3],0)', '0'), ('primerMayorIgual([1,3],9)', '2'), ('primerMayorIgual([1,3,3,3],3)', '1'))
ex('Sumar por grupo', 'una funcion sumarPorGrupo(pares) que reciba [[nombre, cantidad], ...] y devuelva un objeto con la suma de cada nombre (claves en el orden en que aparecen)',
   'Recorre los pares y suma en r[nombre] (empezando en 0 la primera vez).',
   'function sumarPorGrupo(p){var r={};p.forEach(function(x){r[x[0]]=(r[x[0]]||0)+x[1]});return r}',
   ('sumarPorGrupo([["ene",10],["feb",5],["ene",3]])', '{"ene":13,"feb":5}'), ('sumarPorGrupo([])', '{}'))
ex('Picos de una lista', 'una funcion picos(lista) que devuelva las posiciones de los elementos mayores que sus dos vecinos (sin contar el primero ni el ultimo)',
   'Recorre desde la posicion 1 hasta la penultima y guarda i si lista[i] es mayor que lista[i-1] y que lista[i+1].',
   'function picos(a){var r=[];for(var i=1;i<a.length-1;i++)if(a[i]>a[i-1]&&a[i]>a[i+1])r.push(i);return r}',
   ('picos([1,3,2,4,1,5])', '[1,3]'), ('picos([1,2,3])', '[]'), ('picos([])', '[]'))
ex('Saltos hasta el final', 'una funcion puedeLlegar(lista) que diga si se llega a la ultima posicion empezando en la primera, sabiendo que desde la posicion i se puede saltar como mucho lista[i] puestos',
   'Lleva el puesto mas lejano alcanzable. Recorre i: si i pasa de ese alcance no se puede seguir; si no, alcance = max(alcance, i + lista[i]).',
   'function puedeLlegar(a){var m=0;for(var i=0;i<a.length;i++){if(i>m)return false;m=Math.max(m,i+a[i])}return true}',
   ('puedeLlegar([2,3,1,1,4])', 'true'), ('puedeLlegar([3,2,1,0,4])', 'false'), ('puedeLlegar([0])', 'true'))
ex('Agua entre muros', 'una funcion aguaEntreMuros(alturas) que diga cuanta agua de lluvia queda retenida entre los muros (cada muro ancho 1)',
   'Encima de cada posicion queda min(muro mas alto a su izquierda, muro mas alto a su derecha) - su altura, si es positivo. Calcula los maximos de izquierda y derecha en dos pasadas.',
   'function aguaEntreMuros(h){var n=h.length,L=[],R=[],t=0;for(var i=0;i<n;i++)L[i]=Math.max(i?L[i-1]:0,h[i]);for(var j=n-1;j>=0;j--)R[j]=Math.max(j<n-1?R[j+1]:0,h[j]);for(var k=0;k<n;k++)t+=Math.min(L[k],R[k])-h[k];return t}',
   ('aguaEntreMuros([0,1,0,2,1,0,1,3,2,1,2,1])', '6'), ('aguaEntreMuros([4,2,0,3,2,5])', '9'), ('aguaEntreMuros([])', '0'))
ex('Girar matriz', 'una funcion girarMatriz(m) que devuelva la matriz girada 90 grados en el sentido de las agujas del reloj (puede no ser cuadrada)',
   'La nueva matriz tiene tantas filas como columnas tenia la vieja. La fila r nueva es la columna r vieja leida de abajo arriba: nueva[r][c] = vieja[filas-1-c][r].',
   'function girarMatriz(m){var R=m.length,C=m[0].length,r=[];for(var i=0;i<C;i++){r.push([]);for(var j=0;j<R;j++)r[i].push(m[R-1-j][i])}return r}',
   ('girarMatriz([[1,2],[3,4]])', '[[3,1],[4,2]]'), ('girarMatriz([[1,2,3]])', '[[1],[2],[3]]'), ('girarMatriz([[1],[2]])', '[[2,1]]'))
ex('Suma de las dos diagonales', 'una funcion sumaDiagonales(m) que sume las dos diagonales de una matriz cuadrada sin contar dos veces la casilla central',
   'Suma m[i][i] y m[i][n-1-i] para cada i; si n es impar, la central se ha sumado dos veces: restala una vez.',
   'function sumaDiagonales(m){var n=m.length,s=0;for(var i=0;i<n;i++)s+=m[i][i]+m[i][n-1-i];if(n%2)s-=m[(n-1)/2][(n-1)/2];return s}',
   ('sumaDiagonales([[1,2,3],[4,5,6],[7,8,9]])', '25'), ('sumaDiagonales([[5]])', '5'), ('sumaDiagonales([[1,2],[3,4]])', '10'))
ex('Buscar en matriz ordenada', 'una funcion enMatriz(m, x) que diga si x esta en una matriz cuyas filas estan ordenadas y cada fila empieza por un numero mayor que el ultimo de la anterior',
   'Puedes verla como una lista ordenada de filas*columnas: la posicion k es m[Math.floor(k / columnas)][k % columnas], y buscar por mitades.',
   'function enMatriz(m,x){if(!m.length)return false;var C=m[0].length,lo=0,hi=m.length*C-1;while(lo<=hi){var k=(lo+hi)>>1,v=m[Math.floor(k/C)][k%C];if(v===x)return true;if(v<x)lo=k+1;else hi=k-1}return false}',
   ('enMatriz([[1,3,5],[7,9,11]],9)', 'true'), ('enMatriz([[1,3,5],[7,9,11]],4)', 'false'), ('enMatriz([],1)', 'false'))
ex('Isla mas grande', 'una funcion islaMasGrande(mapa) que reciba una lista de textos de "0" y "1" y devuelva cuantas casillas tiene la isla de unos mas grande (unidas por arriba, abajo, izquierda o derecha)',
   'Recorre las casillas; al encontrar un "1" sin visitar, cuenta su isla con una pila (o recursion) visitando los vecinos "1"; guarda el mayor recuento.',
   'function islaMasGrande(g){var R=g.length,v={},m=0;for(var r=0;r<R;r++)for(var c=0;c<g[r].length;c++){if(g[r][c]!=="1"||v[r+","+c])continue;var p=[[r,c]],n=0;v[r+","+c]=1;while(p.length){var q=p.pop();n++;[[1,0],[-1,0],[0,1],[0,-1]].forEach(function(d){var y=q[0]+d[0],x=q[1]+d[1];if(y>=0&&y<R&&x>=0&&x<g[y].length&&g[y][x]==="1"&&!v[y+","+x]){v[y+","+x]=1;p.push([y,x])}})}if(n>m)m=n}return m}',
   ('islaMasGrande(["110","100","011"])', '3'), ('islaMasGrande(["000"])', '0'), ('islaMasGrande(["111","111"])', '6'))
ex('Salir del laberinto', 'una funcion pasosLaberinto(mapa) que reciba una lista de textos con S (salida), E (fin), # (muro) y . (paso) y diga el menor numero de pasos de S a E moviendose arriba, abajo, izquierda o derecha (-1 si no se puede)',
   'Busqueda en anchura: una cola empieza en S con 0 pasos; se saca una casilla, se meten sus vecinas que no son muro ni estan vistas con pasos + 1. La primera vez que sale E esos son los pasos minimos.',
   'function pasosLaberinto(g){var R=g.length,s,v={};for(var r=0;r<R;r++){var c=g[r].indexOf("S");if(c>=0)s=[r,c,0]}var q=[s],h=0;v[s[0]+","+s[1]]=1;while(h<q.length){var p=q[h++];if(g[p[0]][p[1]]==="E")return p[2];[[1,0],[-1,0],[0,1],[0,-1]].forEach(function(d){var y=p[0]+d[0],x=p[1]+d[1];if(y>=0&&y<R&&x>=0&&x<g[y].length&&g[y][x]!=="#"&&!v[y+","+x]){v[y+","+x]=1;q.push([y,x,p[2]+1])}})}return -1}',
   ('pasosLaberinto(["S.#","..#","#.E"])', '4'), ('pasosLaberinto(["S#E"])', '-1'), ('pasosLaberinto(["SE"])', '1'))
ex('Bote de pintura', 'una funcion pintar(m, fila, col, color) que, como el bote de pintura, cambie al color nuevo la casilla dada y todas las del mismo color unidas a ella (arriba, abajo, izquierda, derecha); devuelve la matriz',
   'Guarda el color viejo; si es igual al nuevo no hay nada que hacer. Si no, con una pila: saca una casilla, si tiene el color viejo pintala y mete sus cuatro vecinas.',
   'function pintar(m,f,c,col){var o=m[f][c];if(o===col)return m;var p=[[f,c]];while(p.length){var q=p.pop(),y=q[0],x=q[1];if(y<0||y>=m.length||x<0||x>=m[y].length||m[y][x]!==o)continue;m[y][x]=col;p.push([y+1,x],[y-1,x],[y,x+1],[y,x-1])}return m}',
   ('pintar([[1,1,0],[1,0,0],[1,1,1]],0,0,2)', '[[2,2,0],[2,0,0],[2,2,2]]'), ('pintar([[0,0],[0,1]],1,1,1)', '[[0,0],[0,1]]'), ('pintar([[0,0],[0,1]],0,0,3)', '[[3,3],[3,1]]'))
ex('Paso de la vida de Conway', 'una funcion pasoVida(m) que reciba una matriz de 0 y 1 y devuelva la siguiente generacion: una celda viva sigue viva con 2 o 3 vecinas vivas, una muerta nace con 3 exactas (las 8 casillas de alrededor; fuera del borde no hay nada)',
   'Crea una matriz nueva (no cambies la vieja mientras cuentas). Para cada casilla cuenta las vecinas vivas de las 8 de alrededor dentro de los limites y aplica la regla.',
   'function pasoVida(m){var R=m.length,r=[];for(var i=0;i<R;i++){r.push([]);for(var j=0;j<m[i].length;j++){var n=0;for(var a=-1;a<=1;a++)for(var b=-1;b<=1;b++)if((a||b)&&m[i+a]&&m[i+a][j+b])n++;r[i].push(n===3||(n===2&&m[i][j])?1:0)}}return r}',
   ('pasoVida([[0,1,0],[0,1,0],[0,1,0]])', '[[0,0,0],[1,1,1],[0,0,0]]'), ('pasoVida([[1,1],[1,1]])', '[[1,1],[1,1]]'), ('pasoVida([[1]])', '[[0]]'))

# --- Objetos ---
ex('Invertir objeto', 'una funcion invertirObjeto(o) que cambie claves por valores: {a:1, b:2} da {"1":"a", "2":"b"}',
   'Recorre las claves con for (var k in o) y pon r[o[k]] = k.',
   'function invertirObjeto(o){var r={};for(var k in o)r[o[k]]=k;return r}',
   ('invertirObjeto({a:1,b:2})', '{"1":"a","2":"b"}'), ('invertirObjeto({})', '{}'))
ex('Contar por tipo', 'una funcion contarTipos(lista) que cuente los elementos por tipo ("number", "string", "boolean", "null", "array", "object"...), con las claves en el orden en que aparecen',
   'typeof da "object" para null y para las listas, asi que mira primero x === null y Array.isArray(x); para lo demas usa typeof.',
   'function contarTipos(a){var r={};a.forEach(function(x){var t=x===null?"null":Array.isArray(x)?"array":typeof x;r[t]=(r[t]||0)+1});return r}',
   ('contarTipos([1,"a",true,2,null,[1],{}])', '{"number":2,"string":1,"boolean":1,"null":1,"array":1,"object":1}'), ('contarTipos([])', '{}'))
ex('Iguales por dentro', 'una funcion igualesPorDentro(a, b) que diga si dos valores son iguales mirando dentro de listas y objetos (mismas claves y mismos valores, a cualquier profundidad)',
   'Si a === b son iguales. Si alguno no es objeto (o es null), no. Si uno es lista y el otro no, no. Si no, mismas claves en numero y cada clave igual por dentro (recursion).',
   'function igualesPorDentro(a,b){if(a===b)return true;if(typeof a!=="object"||typeof b!=="object"||!a||!b)return false;if(Array.isArray(a)!==Array.isArray(b))return false;var ka=Object.keys(a),kb=Object.keys(b);if(ka.length!==kb.length)return false;return ka.every(function(k){return k in b&&igualesPorDentro(a[k],b[k])})}',
   ('igualesPorDentro({a:[1,{b:2}]},{a:[1,{b:2}]})', 'true'), ('igualesPorDentro({a:1},{a:1,b:2})', 'false'), ('igualesPorDentro([1,2],[2,1])', 'false'), ('igualesPorDentro(null,{})', 'false'), ('igualesPorDentro({a:undefined},{b:1})', 'false'))
ex('Copia completa', 'una funcion copiaCompleta(v) que devuelva una copia de listas y objetos a cualquier profundidad, de modo que cambiar la copia no cambie el original',
   'Recursion: si v es una lista, devuelve la lista de copias de sus elementos; si es objeto (y no null), un objeto nuevo con la copia de cada valor; si no, el propio valor.',
   'function copiaCompleta(v){if(Array.isArray(v))return v.map(copiaCompleta);if(v&&typeof v==="object"){var r={};for(var k in v)r[k]=copiaCompleta(v[k]);return r}return v}',
   ('(function(){var a={x:[1,{y:2}]};var b=copiaCompleta(a);b.x[1].y=5;b.x.push(3);return [a.x[1].y,a.x.length,b.x[1].y]})()', '[2,2,5]'), ('copiaCompleta(7)', '7'))
ex('Leer parametros de URL', 'una funcion leerParametros(texto) que pase "?a=1&b=hola" a {"a":"1","b":"hola"}, descodificando %20 y similares con decodeURIComponent ("" da {})',
   'Quita el "?" del principio, parte por "&", cada trozo por el primer "=" y guarda clave y valor descodificados.',
   'function leerParametros(s){var r={};if(s[0]==="?")s=s.slice(1);if(!s)return r;s.split("&").forEach(function(p){var i=p.indexOf("=");if(i<0)r[decodeURIComponent(p)]="";else r[decodeURIComponent(p.slice(0,i))]=decodeURIComponent(p.slice(i+1))});return r}',
   ('leerParametros("?a=1&b=hola&c=")', '{"a":"1","b":"hola","c":""}'), ('leerParametros("")', '{}'), ('leerParametros("?n=Ana%20Lopez")', '{"n":"Ana Lopez"}'))
ex('Ordenar por dos campos', 'una funcion ordenarPersonas(lista) que reciba objetos {n: nombre, e: edad} y devuelva los nombres ordenados por edad de menor a mayor y, a igual edad, por nombre',
   'sort con una funcion que compare primero la edad (a.e - b.e) y, si es 0, los nombres (a.n < b.n ? -1 : 1). Copia la lista antes para no cambiar la original.',
   'function ordenarPersonas(a){return a.slice().sort(function(x,y){return x.e-y.e||(x.n<y.n?-1:x.n>y.n?1:0)}).map(function(p){return p.n})}',
   ('ordenarPersonas([{n:"Eva",e:30},{n:"Ana",e:30},{n:"Luis",e:20}])', '["Luis","Ana","Eva"]'), ('ordenarPersonas([])', '[]'))
ex('Clase Visitas', 'una clase Visitas con metodos visitar(pagina), veces(pagina) (0 si nunca) y masVisitada() (la de mas visitas, la primera por orden alfabetico si hay empate; null si no hay ninguna)',
   'Guarda un objeto pagina -> visitas. masVisitada recorre las claves ordenadas y se queda con la de mas visitas (solo cambia si es estrictamente mayor).',
   'class Visitas{constructor(){this.c={}}visitar(p){this.c[p]=(this.c[p]||0)+1}veces(p){return this.c[p]||0}masVisitada(){var m=null,c=this.c;Object.keys(c).sort().forEach(function(k){if(m===null||c[k]>c[m])m=k});return m}}',
   ('(function(){var v=new Visitas();v.visitar("b");v.visitar("a");v.visitar("b");v.visitar("a");v.visitar("c");return [v.veces("a"),v.veces("x"),v.masVisitada()]})()', '[2,0,"a"]'), ('new Visitas().masVisitada()', 'null'))
ex('Clase Pila con minimo', 'una clase PilaMin con metodos meter(x), sacar() (devuelve el de arriba o null), minimo() (el menor de la pila o null), todos sin recorrer la pila',
   'Guarda dos pilas: la de valores y la de minimos, donde cada posicion tiene el minimo hasta ese punto. Al meter x, mete tambien min(x, minimo actual); al sacar, saca de las dos.',
   'class PilaMin{constructor(){this.v=[];this.m=[]}meter(x){this.v.push(x);this.m.push(this.m.length?Math.min(x,this.m[this.m.length-1]):x)}sacar(){if(!this.v.length)return null;this.m.pop();return this.v.pop()}minimo(){return this.m.length?this.m[this.m.length-1]:null}}',
   ('(function(){var p=new PilaMin();p.meter(5);p.meter(3);p.meter(7);var a=p.minimo();p.sacar();p.sacar();return [a,p.minimo(),p.sacar(),p.sacar(),p.minimo()]})()', '[3,5,5,null,null]'))
ex('Clase Cola circular', 'una clase ColaCircular(capacidad) con meter(x) (false si esta llena, true si entra), sacar() (el mas antiguo, o null si esta vacia) y tamano()',
   'Usa una lista fija de capacidad, un indice de cabeza y un contador: meter escribe en (cabeza + contador) % capacidad; sacar lee en cabeza y la avanza con % capacidad.',
   'class ColaCircular{constructor(n){this.a=new Array(n);this.h=0;this.k=0}meter(x){if(this.k===this.a.length)return false;this.a[(this.h+this.k)%this.a.length]=x;this.k++;return true}sacar(){if(!this.k)return null;var x=this.a[this.h];this.h=(this.h+1)%this.a.length;this.k--;return x}tamano(){return this.k}}',
   ('(function(){var c=new ColaCircular(2);var r=[c.meter(1),c.meter(2),c.meter(3),c.sacar(),c.meter(4),c.sacar(),c.sacar(),c.sacar(),c.tamano()];return r})()', '[true,true,false,1,true,2,4,null,0]'))
ex('Clase Fraccion', 'una clase Fraccion(num, den) con sumar(otra) y multiplicar(otra), que devuelven una Fraccion nueva reducida, y texto() que da "num/den"',
   'Guarda numerador y denominador reducidos con el maximo comun divisor (Euclides). a/b + c/d = (a*d + c*b)/(b*d); a/b * c/d = (a*c)/(b*d).',
   'class Fraccion{constructor(n,d){function g(x,y){return y?g(y,x%y):x}var k=g(Math.abs(n),Math.abs(d))||1;if(d<0)k=-k;this.n=n/k;this.d=d/k}sumar(o){return new Fraccion(this.n*o.d+o.n*this.d,this.d*o.d)}multiplicar(o){return new Fraccion(this.n*o.n,this.d*o.d)}texto(){return this.n+"/"+this.d}}',
   ('new Fraccion(1,2).sumar(new Fraccion(1,3)).texto()', '"5/6"'), ('new Fraccion(1,4).sumar(new Fraccion(1,4)).texto()', '"1/2"'), ('new Fraccion(2,3).multiplicar(new Fraccion(3,4)).texto()', '"1/2"'), ('new Fraccion(2,-4).texto()', '"-1/2"'))
ex('Clase Citas', 'una clase Citas con anadir(dia, hora, texto) (false si ese dia a esa hora ya hay cita, true si la anota) y delDia(dia) (los textos de ese dia ordenados por hora "HH:MM")',
   'Guarda un objeto por dia con hora -> texto. delDia ordena las horas (como texto "HH:MM" se ordenan bien) y devuelve sus textos.',
   'class Citas{constructor(){this.d={}}anadir(d,h,t){var x=this.d[d]||(this.d[d]={});if(h in x)return false;x[h]=t;return true}delDia(d){var x=this.d[d]||{};return Object.keys(x).sort().map(function(h){return x[h]})}}',
   ('(function(){var c=new Citas();return [c.anadir("lunes","10:00","medico"),c.anadir("lunes","09:30","pan"),c.anadir("lunes","10:00","otra"),c.delDia("lunes"),c.delDia("martes")]})()', '[true,true,false,["pan","medico"],[]]'))
ex('Clase Cuenta con movimientos', 'una clase Cuenta con ingresar(x), retirar(x) (false si no hay saldo suficiente, sin cambiar nada), saldo() y movimientos() (lista de textos "+100", "-30" en orden)',
   'Guarda el saldo y una lista de movimientos; ingresar suma y anota "+x"; retirar comprueba el saldo antes de restar y anotar "-x".',
   'class Cuenta{constructor(){this.s=0;this.m=[]}ingresar(x){this.s+=x;this.m.push("+"+x)}retirar(x){if(x>this.s)return false;this.s-=x;this.m.push("-"+x);return true}saldo(){return this.s}movimientos(){return this.m.slice()}}',
   ('(function(){var c=new Cuenta();c.ingresar(100);var a=c.retirar(30),b=c.retirar(500);return [a,b,c.saldo(),c.movimientos()]})()', '[true,false,70,["+100","-30"]]'))

# --- Recursion y vuelta atras ---
ex('Todos los subconjuntos', 'una funcion subconjuntos(lista) que devuelva todos los subconjuntos, ordenados primero por tamano y, a igual tamano, en el orden de la lista ([1,2,3] da [[],[1],[2],[3],[1,2],[1,3],[2,3],[1,2,3]])',
   'Para cada tamano k de 0 a n, genera las combinaciones de k elementos con una funcion recursiva que elige el siguiente elemento siempre despues del anterior.',
   'function subconjuntos(a){var r=[];function f(k,i,c){if(c.length===k){r.push(c.slice());return}for(var j=i;j<a.length;j++){c.push(a[j]);f(k,j+1,c);c.pop()}}for(var k=0;k<=a.length;k++)f(k,0,[]);return r}',
   ('subconjuntos([1,2,3])', '[[],[1],[2],[3],[1,2],[1,3],[2,3],[1,2,3]]'), ('subconjuntos([])', '[[]]'))
ex('Combinaciones de k', 'una funcion combinaciones(n, k) que devuelva todas las formas de elegir k numeros de 1 a n, cada una ordenada y en orden ([[1,2],[1,3],...])',
   'Recursion con la combinacion a medias: si ya tiene k, guardala; si no, prueba cada numero desde el siguiente al ultimo puesto, llama y quitalo (vuelta atras).',
   'function combinaciones(n,k){var r=[];function f(i,c){if(c.length===k){r.push(c.slice());return}for(var j=i;j<=n;j++){c.push(j);f(j+1,c);c.pop()}}f(1,[]);return r}',
   ('combinaciones(4,2)', '[[1,2],[1,3],[1,4],[2,3],[2,4],[3,4]]'), ('combinaciones(3,3)', '[[1,2,3]]'), ('combinaciones(2,0)', '[[]]'))
ex('Formas de pagar', 'una funcion formasDePagar(cantidad, monedas) que cuente de cuantas formas distintas se paga la cantidad con esas monedas, pudiendo repetirlas (el orden no importa)',
   'Lista f con f[0] = 1. Para cada moneda m (de una en una, asi no cuentas el orden), para cada cantidad c desde m: f[c] += f[c - m].',
   'function formasDePagar(n,m){var f=[1];for(var i=1;i<=n;i++)f[i]=0;m.forEach(function(x){for(var c=x;c<=n;c++)f[c]+=f[c-x]});return f[n]}',
   ('formasDePagar(5,[1,2,5])', '4'), ('formasDePagar(3,[2])', '0'), ('formasDePagar(0,[1])', '1'), ('formasDePagar(10,[10])', '1'))
ex('Generar parentesis', 'una funcion generarParentesis(n) que devuelva, ordenadas, todas las formas bien emparejadas de escribir n pares de parentesis',
   'Recursion con el texto a medias, abiertos y cerrados: puedes poner "(" si abiertos < n y ")" si cerrados < abiertos. Probando "(" antes que ")" salen ya ordenadas.',
   'function generarParentesis(n){var r=[];function f(s,a,c){if(s.length===2*n){r.push(s);return}if(a<n)f(s+"(",a+1,c);if(c<a)f(s+")",a,c+1)}f("",0,0);return r}',
   ('generarParentesis(3)', '["((()))","(()())","(())()","()(())","()()()"]'), ('generarParentesis(1)', '["()"]'))
ex('Letras del telefono', 'una funcion letrasTelefono(cifras) que devuelva todas las palabras posibles con las letras de las teclas del telefono (2 abc, 3 def, 4 ghi, 5 jkl, 6 mno, 7 pqrs, 8 tuv, 9 wxyz), en orden ("" da [])',
   'Empieza con [""] y, para cada cifra, cambia la lista por todas las combinaciones de lo que habia con cada letra de esa tecla.',
   'function letrasTelefono(d){if(!d)return [];var t={2:"abc",3:"def",4:"ghi",5:"jkl",6:"mno",7:"pqrs",8:"tuv",9:"wxyz"},r=[""];for(var c of d){var n=[];r.forEach(function(p){for(var l of t[c])n.push(p+l)});r=n}return r}',
   ('letrasTelefono("23")', '["ad","ae","af","bd","be","bf","cd","ce","cf"]'), ('letrasTelefono("")', '[]'), ('letrasTelefono("7").length', '4'))
ex('Sumas con repeticion', 'una funcion sumasConRepeticion(numeros, objetivo) que devuelva todas las listas de numeros (pudiendo repetir cada uno) que suman el objetivo, cada lista de menor a mayor y en orden',
   'Ordena los numeros. Recursion con lo que falta y desde que posicion se puede elegir (la misma, para repetir): si falta 0 guarda; si no, prueba cada numero que no pase de lo que falta.',
   'function sumasConRepeticion(a,t){a=a.slice().sort(function(x,y){return x-y});var r=[];function f(i,s,c){if(s===0){r.push(c.slice());return}for(var j=i;j<a.length&&a[j]<=s;j++){c.push(a[j]);f(j,s-a[j],c);c.pop()}}f(0,t,[]);return r}',
   ('sumasConRepeticion([2,3,6,7],7)', '[[2,2,3],[7]]'), ('sumasConRepeticion([2],3)', '[]'), ('sumasConRepeticion([3,2],6)', '[[2,2,2],[3,3]]'))
ex('Cuadricula de cuatro valida', 'una funcion cuadriculaValida(m) que diga si una matriz 4x4 con numeros del 1 al 4 tiene cada numero una vez en cada fila, en cada columna y en cada cuadro de 2x2 de las esquinas',
   'Escribe una ayuda que diga si 4 numeros son 1, 2, 3 y 4 sin repetir. Comprueba con ella las 4 filas, las 4 columnas y los 4 cuadros (empiezan en filas 0 y 2 y columnas 0 y 2).',
   'function cuadriculaValida(m){function ok(v){return v.slice().sort().join()==="1,2,3,4"}for(var i=0;i<4;i++){if(!ok(m[i]))return false;if(!ok([m[0][i],m[1][i],m[2][i],m[3][i]]))return false}for(var r=0;r<4;r+=2)for(var c=0;c<4;c+=2)if(!ok([m[r][c],m[r][c+1],m[r+1][c],m[r+1][c+1]]))return false;return true}',
   ('cuadriculaValida([[1,2,3,4],[3,4,1,2],[2,1,4,3],[4,3,2,1]])', 'true'), ('cuadriculaValida([[1,2,3,4],[2,1,4,3],[3,4,1,2],[4,3,2,1]])', 'false'), ('cuadriculaValida([[1,2,3,4],[3,4,1,2],[2,1,4,3],[4,3,2,2]])', 'false'))
ex('Saltos de caballo', 'una funcion saltosCaballo(n, desde, hasta) que diga el menor numero de saltos de caballo de ajedrez para ir de desde [fila, col] a hasta en un tablero de n x n',
   'Busqueda en anchura desde la casilla de salida con las 8 jugadas del caballo (1 y 2 en cada sentido), sin salir del tablero ni repetir casillas.',
   'function saltosCaballo(n,a,b){var v={},q=[[a[0],a[1],0]],h=0,J=[[1,2],[2,1],[-1,2],[-2,1],[1,-2],[2,-1],[-1,-2],[-2,-1]];v[a]=1;while(h<q.length){var p=q[h++];if(p[0]===b[0]&&p[1]===b[1])return p[2];J.forEach(function(j){var y=p[0]+j[0],x=p[1]+j[1];if(y>=0&&y<n&&x>=0&&x<n&&!v[[y,x]]){v[[y,x]]=1;q.push([y,x,p[2]+1])}})}return -1}',
   ('saltosCaballo(8,[0,0],[7,7])', '6'), ('saltosCaballo(8,[0,0],[0,0])', '0'), ('saltosCaballo(8,[0,0],[1,2])', '1'), ('saltosCaballo(2,[0,0],[1,1])', '-1'))

# --- Programacion dinamica ---
ex('Escalera con coste', 'una funcion costeEscalera(coste) en la que pisar el escalon i cuesta coste[i], se empieza en el escalon 0 o en el 1, se sube 1 o 2 escalones cada vez y hay que pasar del ultimo: devuelve el coste minimo',
   'm[i] = coste minimo para llegar a pisar i = coste[i] + min(m[i-1], m[i-2]). Para pasar del final vale min(m[n-1], m[n-2]).',
   'function costeEscalera(c){var a=c[0],b=c[1];for(var i=2;i<c.length;i++){var x=c[i]+Math.min(a,b);a=b;b=x}return Math.min(a,b)}',
   ('costeEscalera([10,15,20])', '15'), ('costeEscalera([1,100,1,1,1,100,1,1,100,1])', '6'), ('costeEscalera([0,0])', '0'))
ex('Sin coger vecinos', 'una funcion maxSinVecinos(lista) que devuelva la mayor suma de elementos sin coger nunca dos que esten seguidos',
   'Lleva dos valores: el mejor cogiendo el actual y el mejor sin cogerlo. Para cada x: coger = sinCoger_anterior + x; sinCoger = max de los dos anteriores.',
   'function maxSinVecinos(a){var con=0,sin=0;a.forEach(function(x){var c=sin+x;sin=Math.max(sin,con);con=c});return Math.max(con,sin)}',
   ('maxSinVecinos([2,7,9,3,1])', '12'), ('maxSinVecinos([])', '0'), ('maxSinVecinos([5])', '5'), ('maxSinVecinos([2,1,1,2])', '4'))
ex('Mochila con valores', 'una funcion mochila(pesos, valores, capacidad) que devuelva el mayor valor que cabe sin pasar de la capacidad, usando cada objeto como mucho una vez',
   'Lista m de capacidad+1 ceros. Para cada objeto, recorre la capacidad de mayor a menor (asi no se usa dos veces): m[c] = max(m[c], m[c - peso] + valor).',
   'function mochila(p,v,C){var m=[];for(var c=0;c<=C;c++)m[c]=0;for(var i=0;i<p.length;i++)for(var c2=C;c2>=p[i];c2--)m[c2]=Math.max(m[c2],m[c2-p[i]]+v[i]);return m[C]}',
   ('mochila([1,3,4,5],[1,4,5,7],7)', '9'), ('mochila([5],[10],4)', '0'), ('mochila([2,2],[3,4],4)', '7'))
ex('Subsecuencia comun', 'una funcion subsecuenciaComun(a, b) que diga el largo de la subsecuencia comun mas larga de dos textos (letras en el mismo orden, no hace falta que esten seguidas)',
   'Tabla L[i][j] para los i primeros de a y j primeros de b: si a[i-1] === b[j-1] vale L[i-1][j-1] + 1; si no, el mayor de L[i-1][j] y L[i][j-1].',
   'function subsecuenciaComun(a,b){var L=[];for(var i=0;i<=a.length;i++){L.push([]);for(var j=0;j<=b.length;j++)L[i][j]=!i||!j?0:a[i-1]===b[j-1]?L[i-1][j-1]+1:Math.max(L[i-1][j],L[i][j-1])}return L[a.length][b.length]}',
   ('subsecuenciaComun("abcde","ace")', '3'), ('subsecuenciaComun("abc","def")', '0'), ('subsecuenciaComun("","a")', '0'))
ex('Caminos en cuadricula', 'una funcion caminos(filas, columnas) que cuente los caminos de la esquina de arriba a la izquierda a la de abajo a la derecha moviendose solo a la derecha o hacia abajo',
   'A cada casilla se llega desde la de arriba o la de la izquierda: c[i][j] = c[i-1][j] + c[i][j-1], con la primera fila y la primera columna a 1.',
   'function caminos(m,n){var f=[];for(var j=0;j<n;j++)f[j]=1;for(var i=1;i<m;i++)for(var k=1;k<n;k++)f[k]+=f[k-1];return f[n-1]}',
   ('caminos(3,7)', '28'), ('caminos(1,1)', '1'), ('caminos(3,3)', '6'))
ex('Caminos con obstaculos', 'una funcion caminosObstaculos(m) igual que contar caminos a derecha y abajo, pero en una matriz donde 1 es un obstaculo que no se puede pisar',
   'Igual que sin obstaculos, pero una casilla con 1 tiene 0 caminos. La salida tiene 1 camino si no es obstaculo.',
   'function caminosObstaculos(m){var R=m.length,C=m[0].length,c=[];for(var i=0;i<R;i++){c.push([]);for(var j=0;j<C;j++)c[i][j]=m[i][j]?0:!i&&!j?1:(i?c[i-1][j]:0)+(j?c[i][j-1]:0)}return c[R-1][C-1]}',
   ('caminosObstaculos([[0,0,0],[0,1,0],[0,0,0]])', '2'), ('caminosObstaculos([[0,1],[0,0]])', '1'), ('caminosObstaculos([[1]])', '0'))
ex('Bajar por el triangulo', 'una funcion bajarTriangulo(t) que reciba un triangulo de numeros (fila i con i+1 numeros) y devuelva la menor suma bajando de arriba abajo, pasando cada vez a uno de los dos de debajo',
   'Empieza por la ultima fila y sube: cada numero pasa a valer el mismo mas el menor de sus dos de debajo. Arriba queda la respuesta.',
   'function bajarTriangulo(t){var f=t[t.length-1].slice();for(var i=t.length-2;i>=0;i--)for(var j=0;j<=i;j++)f[j]=t[i][j]+Math.min(f[j],f[j+1]);return f[0]}',
   ('bajarTriangulo([[2],[3,4],[6,5,7],[4,1,8,3]])', '11'), ('bajarTriangulo([[5]])', '5'))
ex('Partir en dos mitades iguales', 'una funcion partirIgual(lista) que diga si los numeros (positivos) se pueden repartir en dos grupos que sumen lo mismo',
   'Si la suma total es impar, no. Si no, busca si algun grupo suma la mitad: lista de sumas posibles s[0] = true y, para cada numero, de mayor a menor s[c] = s[c] || s[c - numero].',
   'function partirIgual(a){var t=0;a.forEach(function(x){t+=x});if(t%2)return false;t/=2;var s=[true];for(var c=1;c<=t;c++)s[c]=false;a.forEach(function(x){for(var c2=t;c2>=x;c2--)if(s[c2-x])s[c2]=true});return s[t]}',
   ('partirIgual([1,5,11,5])', 'true'), ('partirIgual([1,2,3,5])', 'false'), ('partirIgual([2,2])', 'true'))
ex('Formas de leer un numero', 'una funcion formasDeLeer(cifras) que cuente de cuantas formas se puede leer un texto de cifras como letras, con 1 = A ... 26 = Z ("12" puede ser AB o L; un 0 solo no vale)',
   'f[i] = formas para las i primeras cifras: si la cifra i-1 no es 0 suma f[i-1]; si las dos ultimas forman 10 a 26, suma f[i-2]. f[0] = 1.',
   'function formasDeLeer(s){var f=[1];for(var i=1;i<=s.length;i++){f[i]=s[i-1]!=="0"?f[i-1]:0;if(i>1){var d=Number(s.slice(i-2,i));if(s[i-2]!=="0"&&d>=10&&d<=26)f[i]+=f[i-2]}}return f[s.length]}',
   ('formasDeLeer("12")', '2'), ('formasDeLeer("226")', '3'), ('formasDeLeer("06")', '0'), ('formasDeLeer("10")', '1'))
ex('Separar en palabras', 'una funcion separable(texto, palabras) que diga si el texto, sin espacios, se puede partir en palabras de la lista (cada una se puede usar varias veces)',
   'p[i] dice si los i primeros caracteres se pueden partir: p[0] = true; p[i] es verdad si hay un j con p[j] verdad y texto.slice(j, i) en la lista.',
   'function separable(s,w){var p=[true];for(var i=1;i<=s.length;i++){p[i]=false;for(var j=0;j<i;j++)if(p[j]&&w.indexOf(s.slice(j,i))>=0){p[i]=true;break}}return p[s.length]}',
   ('separable("holamundo",["hola","mundo"])', 'true'), ('separable("holamund",["hola","mundo"])', 'false'), ('separable("aaaa",["a","aa"])', 'true'))

# --- Mas variados ---
ex('Contar islas de letras', 'una funcion gruposDeLetras(texto) que devuelva una lista [letra, veces] por cada grupo de letras iguales seguidas ("aabccc" da [["a",2],["b",1],["c",3]])',
   'Recorre el texto: si el caracter es igual al del ultimo grupo, suma 1; si no, empieza un grupo nuevo [caracter, 1].',
   'function gruposDeLetras(s){var r=[];for(var c of s){if(r.length&&r[r.length-1][0]===c)r[r.length-1][1]++;else r.push([c,1])}return r}',
   ('gruposDeLetras("aabccc")', '[["a",2],["b",1],["c",3]]'), ('gruposDeLetras("")', '[]'))
ex('Numero de islas en lista', 'una funcion tramosDeUnos(lista) que cuente cuantos tramos de unos seguidos hay en una lista de 0 y 1',
   'Cuenta un tramo nuevo cada vez que aparece un 1 que no tiene un 1 justo antes.',
   'function tramosDeUnos(a){var c=0;for(var i=0;i<a.length;i++)if(a[i]===1&&(i===0||a[i-1]!==1))c++;return c}',
   ('tramosDeUnos([1,1,0,1,0,0,1,1,1])', '3'), ('tramosDeUnos([0,0])', '0'), ('tramosDeUnos([])', '0'))
ex('Temperaturas mas calidas', 'una funcion diasHastaMasCalor(t) que diga para cada dia cuantos dias hay que esperar hasta una temperatura mayor (0 si no llega nunca)',
   'Usa una pila con posiciones de dias que esperan. Para cada dia i, mientras el de arriba de la pila tenga menos temperatura, sacalo y su respuesta es i - su posicion. Luego mete i.',
   'function diasHastaMasCalor(t){var r=t.map(function(){return 0}),p=[];for(var i=0;i<t.length;i++){while(p.length&&t[p[p.length-1]]<t[i]){var j=p.pop();r[j]=i-j}p.push(i)}return r}',
   ('diasHastaMasCalor([73,74,75,71,69,72,76,73])', '[1,1,4,2,1,1,0,0]'), ('diasHastaMasCalor([30,20,10])', '[0,0,0]'))
ex('Mejor dia para vender', 'una funcion mejorGanancia(precios) que devuelva la mayor ganancia comprando un dia y vendiendo otro posterior (0 si no se puede ganar)',
   'Recorre los precios guardando el minimo visto hasta ahora; la ganancia de vender hoy es precio - minimo; quedate con la mayor.',
   'function mejorGanancia(p){var m=Infinity,g=0;p.forEach(function(x){if(x<m)m=x;else if(x-m>g)g=x-m});return g}',
   ('mejorGanancia([7,1,5,3,6,4])', '5'), ('mejorGanancia([7,6,4,3,1])', '0'), ('mejorGanancia([])', '0'))
ex('Contenedor con mas agua', 'una funcion masAgua(alturas) que elija dos lineas que, con el suelo, formen el recipiente que mas agua guarda: devuelve (distancia entre ellas) * (la mas baja de las dos)',
   'Dos punteros en los extremos. Calcula el agua, guarda la mayor y mueve hacia dentro el puntero de la linea mas baja (la alta no puede mejorar si la baja se queda).',
   'function masAgua(h){var i=0,j=h.length-1,m=0;while(i<j){m=Math.max(m,(j-i)*Math.min(h[i],h[j]));if(h[i]<h[j])i++;else j--}return m}',
   ('masAgua([1,8,6,2,5,4,8,3,7])', '49'), ('masAgua([1,1])', '1'), ('masAgua([5])', '0'))
ex('Intervalos que se juntan', 'una funcion juntarIntervalos(lista) que reciba intervalos [inicio, fin] y una los que se tocan o se cruzan, devolviendolos ordenados por inicio',
   'Ordena por inicio. Recorre: si el intervalo empieza antes o justo donde acaba el ultimo guardado, alarga ese fin con el mayor de los dos; si no, guardalo como nuevo.',
   'function juntarIntervalos(a){var s=a.map(function(x){return x.slice()}).sort(function(x,y){return x[0]-y[0]}),r=[];s.forEach(function(x){if(r.length&&x[0]<=r[r.length-1][1])r[r.length-1][1]=Math.max(r[r.length-1][1],x[1]);else r.push(x)});return r}',
   ('juntarIntervalos([[1,3],[8,10],[2,6],[15,18]])', '[[1,6],[8,10],[15,18]]'), ('juntarIntervalos([[1,4],[4,5]])', '[[1,5]]'), ('juntarIntervalos([])', '[]'))
ex('Contar inversiones', 'una funcion inversiones(lista) que cuente las parejas de posiciones i menor que j con lista[i] mayor que lista[j]',
   'Dos bucles: para cada i, recorre los j posteriores y cuenta los que son menores. (Con mergesort se puede hacer mas rapido.)',
   'function inversiones(a){var c=0;for(var i=0;i<a.length;i++)for(var j=i+1;j<a.length;j++)if(a[i]>a[j])c++;return c}',
   ('inversiones([2,4,1,3,5])', '3'), ('inversiones([1,2,3])', '0'), ('inversiones([3,2,1])', '3'))
ex('Siguiente permutacion', 'una funcion siguientePermutacion(lista) que devuelva la siguiente ordenacion de los numeros en orden de diccionario (si es la ultima, la primera: ordenados de menor a mayor)',
   'Busca desde la derecha el primer i con lista[i] < lista[i+1]. Si existe, cambialo por el ultimo elemento de la derecha que sea mayor que el. Despues da la vuelta a todo lo que esta a la derecha de i.',
   'function siguientePermutacion(a){a=a.slice();var i=a.length-2;while(i>=0&&a[i]>=a[i+1])i--;if(i>=0){var j=a.length-1;while(a[j]<=a[i])j--;var t=a[i];a[i]=a[j];a[j]=t}var l=i+1,h=a.length-1;while(l<h){var u=a[l];a[l]=a[h];a[h]=u;l++;h--}return a}',
   ('siguientePermutacion([1,2,3])', '[1,3,2]'), ('siguientePermutacion([3,2,1])', '[1,2,3]'), ('siguientePermutacion([1,1,5])', '[1,5,1]'), ('siguientePermutacion([1,3,2])', '[2,1,3]'))
ex('Calcular expresion sencilla', 'una funcion calcular(texto) que calcule una expresion de enteros no negativos con + - * / y espacios, respetando que * y / van antes (la division entera hacia cero), sin usar eval',
   'Lee numero a numero con el operador que le precede. Una pila: con + mete el numero, con - mete su negativo, con * o / cambia el de arriba de la pila por el resultado. Al final suma la pila.',
   'function calcular(s){var p=[],n=0,op="+";s=s.split(" ").join("")+"+";for(var c of s){if(c>="0"&&c<="9"){n=n*10+Number(c);continue}if(op==="+")p.push(n);else if(op==="-")p.push(-n);else if(op==="*")p.push(p.pop()*n);else p.push(Math.trunc(p.pop()/n));op=c;n=0}var t=0;p.forEach(function(x){t+=x});return t}',
   ('calcular("3+2*2")', '7'), ('calcular(" 3/2 ")', '1'), ('calcular("14 - 3 * 2 / 4")', '13'), ('calcular("10")', '10'))
ex('Ultimas palabras', 'una funcion ultimaPalabraLargo(texto) que devuelva el largo de la ultima palabra (las palabras van separadas por espacios y puede haber espacios al final)',
   'Quita los espacios del final con trim(), parte por " " y mide el ultimo trozo (0 si no hay texto).',
   'function ultimaPalabraLargo(s){var p=s.trim().split(" ");return p[p.length-1].length}',
   ('ultimaPalabraLargo("hola mundo  ")', '5'), ('ultimaPalabraLargo("   ")', '0'), ('ultimaPalabraLargo("a")', '1'))

# --- Juegos ---
ex('Ganador de cuatro en raya', 'una funcion ganadorCuatro(tablero) que reciba filas de texto con "." vacio, "R" y "A", y devuelva "R" o "A" si tiene cuatro seguidas en horizontal, vertical o diagonal (null si nadie)',
   'Para cada casilla con ficha, mira las 4 direcciones (derecha, abajo, diagonal abajo-derecha y abajo-izquierda) y comprueba si las 3 siguientes en esa direccion tienen la misma ficha sin salirse del tablero.',
   'function ganadorCuatro(t){var D=[[0,1],[1,0],[1,1],[1,-1]];for(var r=0;r<t.length;r++)for(var c=0;c<t[r].length;c++){var f=t[r][c];if(f===".")continue;for(var d of D){var k=1;while(k<4){var y=r+d[0]*k,x=c+d[1]*k;if(y<0||y>=t.length||x<0||x>=t[y].length||t[y][x]!==f)break;k++}if(k===4)return f}}return null}',
   ('ganadorCuatro(["......","......","...R..","..RA..",".RAA..","RAAA.."])', '"R"'), ('ganadorCuatro(["AAAA","....","....","...."])', '"A"'), ('ganadorCuatro(["R...","R...","R...","A..."])', 'null'), ('ganadorCuatro([".A..",".A..",".A..",".A.."])', '"A"'))
ex('Movimientos de la torre', 'una funcion movimientosTorre(tablero, fila, col) que cuente a cuantas casillas vacias (".") puede moverse una torre en esa casilla, sabiendo que cualquier otra pieza la para',
   'Desde la torre avanza en cada una de las 4 direcciones (arriba, abajo, izquierda, derecha) contando casillas "." hasta salir del tablero o encontrar una pieza.',
   'function movimientosTorre(t,f,c){var n=0;[[1,0],[-1,0],[0,1],[0,-1]].forEach(function(d){var y=f+d[0],x=c+d[1];while(y>=0&&y<t.length&&x>=0&&x<t[y].length&&t[y][x]==="."){n++;y+=d[0];x+=d[1]}});return n}',
   ('movimientosTorre(["....","..P.","T...","...."],2,0)', '6'), ('movimientosTorre(["T"],0,0)', '0'), ('movimientosTorre(["...","PTP","..."],1,1)', '2'))
ex('Mano de poker', 'una funcion manoPoker(cartas) que reciba 5 cartas como "2C", "TD", "AS" (valor 2-9, T, J, Q, K, A y palo) y diga su jugada: "escalera de color", "poker", "full", "color", "escalera", "trio", "doble pareja", "pareja" o "carta alta" (el as vale solo 14)',
   'Pasa los valores a numeros y ordenalos; cuenta cuantas veces sale cada valor y ordena esas cuentas de mayor a menor. Color: los 5 palos iguales. Escalera: 5 valores distintos con mayor - menor = 4. Despues mira de la mejor jugada a la peor.',
   'function manoPoker(m){var V="23456789TJQKA",v=m.map(function(c){return V.indexOf(c[0])+2}).sort(function(a,b){return a-b}),cu={};v.forEach(function(x){cu[x]=(cu[x]||0)+1});var k=Object.keys(cu).map(function(x){return cu[x]}).sort(function(a,b){return b-a}).join("");var col=m.every(function(c){return c[1]===m[0][1]}),esc=k==="11111"&&v[4]-v[0]===4;if(col&&esc)return "escalera de color";if(k==="41")return "poker";if(k==="32")return "full";if(col)return "color";if(esc)return "escalera";if(k==="311")return "trio";if(k==="221")return "doble pareja";if(k==="2111")return "pareja";return "carta alta"}',
   ('manoPoker(["2C","2D","5H","5S","9C"])', '"doble pareja"'), ('manoPoker(["TH","JH","QH","KH","AH"])', '"escalera de color"'), ('manoPoker(["3C","3D","3H","9S","9C"])', '"full"'), ('manoPoker(["2C","3D","4H","5S","6C"])', '"escalera"'), ('manoPoker(["2C","7C","4C","KC","9C"])', '"color"'), ('manoPoker(["2C","7D","4H","KS","9C"])', '"carta alta"'), ('manoPoker(["8C","8D","8H","8S","2C"])', '"poker"'))
ex('Valor en blackjack', 'una funcion valorBlackjack(cartas) que sume una mano ("2"-"10", "J", "Q", "K" valen su numero o 10, y cada "A" vale 11 o 1, lo que mas convenga sin pasar de 21 si se puede)',
   'Suma los ases como 11 y cuentalos. Mientras la suma pase de 21 y quede algun as contado como 11, resta 10.',
   'function valorBlackjack(c){var s=0,a=0;c.forEach(function(x){if(x==="A"){s+=11;a++}else if(x==="J"||x==="Q"||x==="K")s+=10;else s+=Number(x)});while(s>21&&a){s-=10;a--}return s}',
   ('valorBlackjack(["A","K"])', '21'), ('valorBlackjack(["A","A","9"])', '21'), ('valorBlackjack(["K","Q","5"])', '25'), ('valorBlackjack(["A","A","A"])', '13'))
ex('Sumas con dos dados', 'una funcion formasDosDados(suma) que cuente de cuantas formas pueden sumar eso dos dados de 6 caras (el primero y el segundo se distinguen)',
   'Dos bucles de 1 a 6 y cuenta las parejas que dan la suma.',
   'function formasDosDados(s){var n=0;for(var a=1;a<=6;a++)for(var b=1;b<=6;b++)if(a+b===s)n++;return n}',
   ('formasDosDados(7)', '6'), ('formasDosDados(2)', '1'), ('formasDosDados(13)', '0'))
ex('Piedra papel o tijera', 'una funcion ganaPPT(a, b) que reciba "piedra", "papel" o "tijera" de cada jugador y devuelva "a", "b" o "empate"',
   'Un objeto dice a quien gana cada una (piedra gana a tijera, tijera a papel, papel a piedra). Si son iguales, empate; si a gana a b, "a"; si no, "b".',
   'function ganaPPT(a,b){var g={piedra:"tijera",tijera:"papel",papel:"piedra"};return a===b?"empate":g[a]===b?"a":"b"}',
   ('ganaPPT("piedra","tijera")', '"a"'), ('ganaPPT("piedra","papel")', '"b"'), ('ganaPPT("papel","papel")', '"empate"'))
ex('Palabra del ahorcado', 'una funcion ahorcado(palabra, letras) que muestre la palabra con "_" en las letras que aun no estan en la lista de letras dichas',
   'Recorre la palabra y pon cada letra si esta en la lista (indexOf >= 0) o "_" si no.',
   'function ahorcado(p,l){var r="";for(var c of p)r+=l.indexOf(c)>=0?c:"_";return r}',
   ('ahorcado("hola",["a","h"])', '"h__a"'), ('ahorcado("sol",[])', '"___"'), ('ahorcado("oso",["o","s"])', '"oso"'))
ex('Puntos de una palabra', 'una funcion puntosPalabra(p) que sume los puntos de las letras: a e i o u l n r s t valen 1, d g 2, b c m p 3, f h v w y 4, k 5, j x 8, q z 10 (sin distinguir mayusculas)',
   'Pon una tabla de texto por valor y busca en que texto esta cada letra; suma su valor.',
   'function puntosPalabra(p){var t={1:"aeioulnrst",2:"dg",3:"bcmp",4:"fhvwy",5:"k",8:"jx",10:"qz"},s=0;for(var c of p.toLowerCase())for(var k in t)if(t[k].indexOf(c)>=0)s+=Number(k);return s}',
   ('puntosPalabra("hola")', '7'), ('puntosPalabra("Quiz")', '22'), ('puntosPalabra("")', '0'))
ex('Fichas de domino seguidas', 'una funcion dominoSeguido(fichas) que diga si las fichas [a, b] puestas en ese orden encajan, sin girar ninguna: el segundo numero de cada una es el primero de la siguiente',
   'Recorre desde la segunda ficha y comprueba que su primer numero es igual al segundo de la anterior.',
   'function dominoSeguido(f){for(var i=1;i<f.length;i++)if(f[i][0]!==f[i-1][1])return false;return true}',
   ('dominoSeguido([[1,2],[2,6],[6,6],[6,0]])', 'true'), ('dominoSeguido([[1,2],[3,4]])', 'false'), ('dominoSeguido([])', 'true'))
ex('Casilla de ajedrez', 'una funcion casilla(nombre) que pase "e4" a [columna, fila] contando desde 0 ("a1" es [0,0] y "h8" es [7,7])',
   'La columna es el codigo de la letra menos el de "a" (charCodeAt). La fila es el numero menos 1.',
   'function casilla(s){return [s.charCodeAt(0)-97,Number(s[1])-1]}',
   ('casilla("e4")', '[4,3]'), ('casilla("a1")', '[0,0]'), ('casilla("h8")', '[7,7]'))
ex('Salto de caballo valido', 'una funcion esSaltoCaballo(de, a) que diga si un caballo de ajedrez puede ir de una casilla a otra ("b1" a "c3") en un salto',
   'Pasa las dos casillas a columna y fila; el salto es valido si las diferencias absolutas son 1 y 2 o 2 y 1.',
   'function esSaltoCaballo(a,b){var x=Math.abs(a.charCodeAt(0)-b.charCodeAt(0)),y=Math.abs(Number(a[1])-Number(b[1]));return x*y===2}',
   ('esSaltoCaballo("b1","c3")', 'true'), ('esSaltoCaballo("b1","b3")', 'false'), ('esSaltoCaballo("g1","e2")', 'true'), ('esSaltoCaballo("a1","a1")', 'false'))
ex('Hundir la flota', 'una funcion aciertosFlota(tablero, disparos) que cuente cuantos disparos [fila, col] caen en un barco "B" del tablero (filas de texto con "." agua); un disparo repetido solo cuenta una vez',
   'Guarda en un objeto las casillas ya disparadas para no contarlas dos veces; cuenta las que tienen "B".',
   'function aciertosFlota(t,d){var v={},n=0;d.forEach(function(p){var k=p[0]+","+p[1];if(v[k])return;v[k]=1;if(t[p[0]]&&t[p[0]][p[1]]==="B")n++});return n}',
   ('aciertosFlota(["BB..","...B"],[[0,0],[0,2],[1,3],[0,0]])', '2'), ('aciertosFlota(["...."],[[0,1]])', '0'))
ex('Jugada que gana en tres en raya', 'una funcion jugadaGanadora(tablero, jugador) que reciba 3 filas de texto con ".", "X" y "O" y devuelva la primera casilla [fila, col] (recorriendo por filas) donde el jugador gana poniendo ficha, o null',
   'Prueba cada casilla vacia por orden: pon la ficha en una copia del tablero y mira si hay tres en raya en alguna de las 8 lineas.',
   'function jugadaGanadora(t,j){var L=[[0,1,2],[3,4,5],[6,7,8],[0,3,6],[1,4,7],[2,5,8],[0,4,8],[2,4,6]],s=t.join("");for(var i=0;i<9;i++){if(s[i]!==".")continue;var c=s.slice(0,i)+j+s.slice(i+1);if(L.some(function(l){return c[l[0]]===j&&c[l[1]]===j&&c[l[2]]===j}))return [Math.floor(i/3),i%3]}return null}',
   ('jugadaGanadora(["XX.","OO.","..."],"X")', '[0,2]'), ('jugadaGanadora(["XX.","OO.","..."],"O")', '[1,2]'), ('jugadaGanadora(["X..","...","..."],"X")', 'null'), ('jugadaGanadora(["O..",".O.","..."],"O")', '[2,2]'))
ex('Robot que se mueve', 'una funcion posicionRobot(ordenes) que empiece en [0,0] y siga ordenes "N" (y+1), "S" (y-1), "E" (x+1), "O" (x-1); devuelve [x, y]',
   'Lleva x e y y cambia uno de los dos segun cada letra.',
   'function posicionRobot(o){var x=0,y=0;for(var c of o){if(c==="N")y++;else if(c==="S")y--;else if(c==="E")x++;else if(c==="O")x--}return [x,y]}',
   ('posicionRobot("NNEESO")', '[1,1]'), ('posicionRobot("")', '[0,0]'), ('posicionRobot("SSSO")', '[-1,-3]'))
ex('Puntos de una diana', 'una funcion puntosDiana(x, y) que de 10 puntos si el dardo cae a distancia del centro hasta 1, 5 si es hasta 5, 1 si es hasta 10 y 0 si cae fuera',
   'La distancia al centro es Math.sqrt(x*x + y*y) (o compara x*x + y*y con los radios al cuadrado); mira de dentro afuera.',
   'function puntosDiana(x,y){var d=x*x+y*y;return d<=1?10:d<=25?5:d<=100?1:0}',
   ('puntosDiana(0,0)', '10'), ('puntosDiana(3,4)', '5'), ('puntosDiana(6,8)', '1'), ('puntosDiana(-9,9)', '0'))

# --- Textos y formatos ---
ex('Contar frases', 'una funcion contarFrases(texto) que cuente las frases, que terminan en ".", "?" o "!" (varios seguidos cuentan como un final)',
   'Recorre el texto y cuenta un final cada vez que un caracter es ".", "?" o "!" y el siguiente no lo es.',
   'function contarFrases(s){var n=0,f=".?!";for(var i=0;i<s.length;i++)if(f.indexOf(s[i])>=0&&f.indexOf(s[i+1]||"x")<0)n++;return n}',
   ('contarFrases("Hola. Que tal? Bien!")', '3'), ('contarFrases("Ya!!! Si...")', '2'), ('contarFrases("sin final")', '0'))
ex('Titulo de libro', 'una funcion tituloLibro(texto) que ponga en mayuscula la primera letra de cada palabra, menos las palabras de, la, el, los, las, y, en, del (que van en minuscula salvo si son la primera)',
   'Parte en palabras, pasa cada una a minusculas y, si es la primera o no esta en la lista de palabras pequenas, pon su primera letra en mayuscula.',
   'function tituloLibro(s){var p=["de","la","el","los","las","y","en","del"];return s.split(" ").map(function(w,i){w=w.toLowerCase();return i===0||p.indexOf(w)<0?w.charAt(0).toUpperCase()+w.slice(1):w}).join(" ")}',
   ('tituloLibro("el senor de los anillos")', '"El Senor de los Anillos"'), ('tituloLibro("CIEN DIAS EN LA MAR")', '"Cien Dias en la Mar"'))
ex('Quitar etiquetas HTML', 'una funcion quitarEtiquetas(html) que quite todo lo que va entre "<" y ">" (incluidos ellos) y deje el resto del texto',
   'Recorre el texto con una marca de "dentro de etiqueta": "<" la enciende, ">" la apaga, y solo copias los caracteres de fuera.',
   'function quitarEtiquetas(s){var r="",d=false;for(var c of s){if(c==="<")d=true;else if(c===">")d=false;else if(!d)r+=c}return r}',
   ('quitarEtiquetas("<b>hola</b> <i>mundo</i>")', '"hola mundo"'), ('quitarEtiquetas("sin nada")', '"sin nada"'), ('quitarEtiquetas("<p class=\\"x\\">a</p>")', '"a"'))
ex('Texto para direccion web', 'una funcion slug(texto) que deje solo letras a-z y cifras en minuscula, con un guion entre cada grupo ("Hola Mundo, 2024!" da "hola-mundo-2024")',
   'Pasa a minusculas y recorre: las letras y cifras se juntan en la palabra actual; cualquier otro caracter cierra la palabra. Une las palabras no vacias con "-".',
   'function slug(s){var p=[],w="";for(var c of s.toLowerCase()){if((c>="a"&&c<="z")||(c>="0"&&c<="9"))w+=c;else{if(w)p.push(w);w=""}}if(w)p.push(w);return p.join("-")}',
   ('slug("Hola Mundo, 2024!")', '"hola-mundo-2024"'), ('slug("  --  ")', '""'), ('slug("ABC")', '"abc"'))
ex('Siglas', 'una funcion siglas(texto) que devuelva la primera letra de cada palabra en mayuscula ("rapido y facil" da "RYF")',
   'Parte por espacios, quita los trozos vacios y junta la primera letra de cada uno en mayuscula.',
   'function siglas(s){return s.split(" ").filter(function(w){return w}).map(function(w){return w[0].toUpperCase()}).join("")}',
   ('siglas("rapido y facil")', '"RYF"'), ('siglas("  hola  ")', '"H"'), ('siglas("")', '""'))
ex('Palabras mas cercanas', 'una funcion distanciaPalabras(texto, a, b) que diga la menor distancia (en numero de posiciones de palabra) entre una aparicion de a y una de b (-1 si falta alguna)',
   'Recorre las palabras guardando la ultima posicion de a y la de b; cada vez que ves una, si ya viste la otra calcula la distancia y guarda la menor.',
   'function distanciaPalabras(s,a,b){var w=s.split(" "),pa=-1,pb=-1,m=-1;w.forEach(function(x,i){if(x===a)pa=i;if(x===b)pb=i;if(pa>=0&&pb>=0){var d=Math.abs(pa-pb);if(m<0||d<m)m=d}});return m}',
   ('distanciaPalabras("a x y b a","a","b")', '1'), ('distanciaPalabras("a x b","a","c")', '-1'), ('distanciaPalabras("b c d a","a","b")', '3'))
ex('Censurar palabras', 'una funcion censurar(texto, prohibidas) que cambie por asteriscos (tantos como letras) las palabras enteras que esten en la lista',
   'Parte por espacios y cambia cada palabra que este en la lista por "*".repeat(su largo); vuelve a unir con espacios.',
   'function censurar(s,p){return s.split(" ").map(function(w){return p.indexOf(w)>=0?"*".repeat(w.length):w}).join(" ")}',
   ('censurar("que mal dia",["mal"])', '"que *** dia"'), ('censurar("malo mal",["mal"])', '"malo ***"'))
ex('Limpiar telefono', 'una funcion limpiarTelefono(texto) que deje solo las cifras y, si quedan 11 que empiezan por 34, quite ese 34 del principio',
   'Junta las cifras del texto; si el resultado tiene 11 cifras y empieza por "34", devuelve desde la posicion 2.',
   'function limpiarTelefono(s){var d="";for(var c of s)if(c>="0"&&c<="9")d+=c;return d.length===11&&d.slice(0,2)==="34"?d.slice(2):d}',
   ('limpiarTelefono("(+34) 600-12-34-56")', '"600123456"'), ('limpiarTelefono("600 12 34 56")', '"600123456"'), ('limpiarTelefono("91 555")', '"91555"'))
ex('Control de codigo de barras', 'una funcion controlEAN(doce) que calcule la cifra de control de un codigo EAN-13 a partir de sus 12 primeras cifras (texto)',
   'Suma las cifras: las de posicion 1, 3, 5... (contando desde 1) por 1 y las de posicion 2, 4, 6... por 3. La cifra de control es (10 - suma % 10) % 10.',
   'function controlEAN(s){var t=0;for(var i=0;i<12;i++)t+=Number(s[i])*(i%2?3:1);return (10-t%10)%10}',
   ('controlEAN("400638133393")', '1'), ('controlEAN("000000000000")', '0'), ('controlEAN("590123412345")', '7'))
ex('Matricula siguiente', 'una funcion siguienteMatricula(m) que de la matricula que va despues de otra como "1234BCD": el numero sube de 0000 a 9999 y al pasar de 9999 vuelve a 0000 y suben las letras, que son BCDFGHJKLMNPRSTVWXYZ (la ultima letra cambia primero)',
   'Si el numero es menor que 9999, sumale 1 y rellena con ceros a 4 cifras. Si no, numero 0000 y suma 1 a las letras como si fueran un numero en base 20 con esas letras: de derecha a izquierda, la que es Z pasa a B y se lleva 1.',
   'function siguienteMatricula(m){var L="BCDFGHJKLMNPRSTVWXYZ",n=Number(m.slice(0,4)),l=m.slice(4).split("");if(n<9999)return String(n+1).padStart(4,"0")+l.join("");for(var i=2;i>=0;i--){var k=L.indexOf(l[i]);if(k<L.length-1){l[i]=L[k+1];break}l[i]="B"}return "0000"+l.join("")}',
   ('siguienteMatricula("1234BCD")', '"1235BCD"'), ('siguienteMatricula("9999BCD")', '"0000BCF"'), ('siguienteMatricula("9999BBZ")', '"0000BCB"'), ('siguienteMatricula("0099BBB")', '"0100BBB"'))
ex('IBAN en grupos', 'una funcion ibanEnGrupos(iban) que quite los espacios y lo escriba en grupos de 4 separados por un espacio',
   'Quita los espacios con split(" ").join(""), y luego corta trozos de 4 con slice y unelos con " ".',
   'function ibanEnGrupos(s){s=s.split(" ").join("");var r=[];for(var i=0;i<s.length;i+=4)r.push(s.slice(i,i+4));return r.join(" ")}',
   ('ibanEnGrupos("ES9121000418450200051332")', '"ES91 2100 0418 4502 0005 1332"'), ('ibanEnGrupos("ES12 34 5")', '"ES12 345"'))
ex('Minutos entre horas', 'una funcion minutosEntre(a, b) que diga cuantos minutos van de la hora a a la hora b ("HH:MM"); si b es antes que a, es del dia siguiente',
   'Pasa cada hora a minutos (horas*60 + minutos); la diferencia b - a, y si sale negativa sumale 1440 (un dia).',
   'function minutosEntre(a,b){function m(s){var p=s.split(":");return Number(p[0])*60+Number(p[1])}var d=m(b)-m(a);return d<0?d+1440:d}',
   ('minutosEntre("09:30","11:15")', '105'), ('minutosEntre("23:50","00:10")', '20'), ('minutosEntre("12:00","12:00")', '0'))
ex('Fecha en palabras', 'una funcion fechaEnPalabras(fecha) que pase "2024-03-05" a "5 de marzo de 2024"',
   'Parte por "-", usa una lista con los nombres de los meses (enero en la posicion 0) y quita los ceros del dia con Number.',
   'function fechaEnPalabras(s){var p=s.split("-"),M=["enero","febrero","marzo","abril","mayo","junio","julio","agosto","septiembre","octubre","noviembre","diciembre"];return Number(p[2])+" de "+M[Number(p[1])-1]+" de "+p[0]}',
   ('fechaEnPalabras("2024-03-05")', '"5 de marzo de 2024"'), ('fechaEnPalabras("1999-12-31")', '"31 de diciembre de 1999"'))
ex('Color a numeros', 'una funcion colorANumeros(hex) que pase un color "#ff8800" o "#f80" (cada cifra se repite) a [rojo, verde, azul]',
   'Quita el "#"; si tiene 3 cifras, duplica cada una. Luego lee cada pareja con parseInt(pareja, 16).',
   'function colorANumeros(h){h=h.slice(1);if(h.length===3)h=h[0]+h[0]+h[1]+h[1]+h[2]+h[2];return [parseInt(h.slice(0,2),16),parseInt(h.slice(2,4),16),parseInt(h.slice(4,6),16)]}',
   ('colorANumeros("#ff8800")', '[255,136,0]'), ('colorANumeros("#fff")', '[255,255,255]'), ('colorANumeros("#000000")', '[0,0,0]'))
ex('Numeros a color', 'una funcion numerosAColor(r, g, b) que devuelva el color "#rrggbb" en minusculas, con dos cifras hexadecimales por numero',
   'Cada numero con toString(16) y, si sale una sola cifra, ponle un 0 delante.',
   'function numerosAColor(r,g,b){return "#"+[r,g,b].map(function(x){var h=x.toString(16);return h.length<2?"0"+h:h}).join("")}',
   ('numerosAColor(255,136,0)', '"#ff8800"'), ('numerosAColor(0,0,0)', '"#000000"'), ('numerosAColor(1,2,255)', '"#0102ff"'))
ex('Mezclar dos colores', 'una funcion mezclarColores(a, b) que reciba dos colores "#rrggbb" y devuelva el de en medio (media de cada componente, redondeada con Math.round)',
   'Lee las tres parejas de cada color con parseInt(..., 16), haz la media redondeada y vuelve a escribirla en hexadecimal con dos cifras.',
   'function mezclarColores(a,b){var r="#";for(var i=1;i<7;i+=2){var x=Math.round((parseInt(a.slice(i,i+2),16)+parseInt(b.slice(i,i+2),16))/2).toString(16);r+=x.length<2?"0"+x:x}return r}',
   ('mezclarColores("#ff0000","#0000ff")', '"#800080"'), ('mezclarColores("#ffffff","#ffffff")', '"#ffffff"'), ('mezclarColores("#000000","#020202")', '"#010101"'))
ex('Tamano legible', 'una funcion tamanoLegible(bytes) que escriba un tamano en B, KB, MB o GB (1 KB = 1024 B) con como mucho un decimal y sin ".0" ("1536" da "1.5 KB")',
   'Divide entre 1024 mientras el numero sea 1024 o mas y queden unidades; redondea a un decimal con Math.round(x*10)/10 y pega la unidad.',
   'function tamanoLegible(n){var u=["B","KB","MB","GB"],i=0;while(n>=1024&&i<u.length-1){n/=1024;i++}return Math.round(n*10)/10+" "+u[i]}',
   ('tamanoLegible(1536)', '"1.5 KB"'), ('tamanoLegible(500)', '"500 B"'), ('tamanoLegible(1048576)', '"1 MB"'), ('tamanoLegible(0)', '"0 B"'))
ex('Hace cuanto', 'una funcion haceCuanto(segundos) que diga "hace N segundos", "hace N minutos", "hace N horas" o "hace N dias" con la unidad mas grande que de al menos 1 (en singular si N es 1)',
   'Compara con 86400, 3600 y 60, de mayor a menor; divide con Math.floor y elige la palabra en singular o plural.',
   'function haceCuanto(s){var u=[[86400,"dia"],[3600,"hora"],[60,"minuto"],[1,"segundo"]];for(var x of u)if(s>=x[0]||x[0]===1){var n=Math.floor(s/x[0]);return "hace "+n+" "+x[1]+(n===1?"":"s")}}',
   ('haceCuanto(30)', '"hace 30 segundos"'), ('haceCuanto(120)', '"hace 2 minutos"'), ('haceCuanto(3600)', '"hace 1 hora"'), ('haceCuanto(259200)', '"hace 3 dias"'), ('haceCuanto(1)', '"hace 1 segundo"'))
ex('Hora valida', 'una funcion esHoraValida(texto) que diga si es una hora "HH:MM" con dos cifras en cada parte, horas de 00 a 23 y minutos de 00 a 59',
   'Comprueba el largo 5, el ":" en la posicion 2, que el resto sean cifras, y los limites de horas y minutos.',
   'function esHoraValida(s){if(s.length!==5||s[2]!==":")return false;for(var i of [0,1,3,4])if(s[i]<"0"||s[i]>"9")return false;return Number(s.slice(0,2))<24&&Number(s.slice(3))<60}',
   ('esHoraValida("23:59")', 'true'), ('esHoraValida("24:00")', 'false'), ('esHoraValida("9:30")', 'false'), ('esHoraValida("12:60")', 'false'), ('esHoraValida("ab:cd")', 'false'))
ex('Contrasena segura', 'una funcion esSegura(clave) que diga si tiene al menos 8 caracteres, alguna mayuscula, alguna minuscula y alguna cifra',
   'Recorre la clave con tres marcas (mayuscula, minuscula, cifra) y comprueba al final el largo y las tres marcas.',
   'function esSegura(s){var M=false,m=false,d=false;for(var c of s){if(c>="A"&&c<="Z")M=true;else if(c>="a"&&c<="z")m=true;else if(c>="0"&&c<="9")d=true}return s.length>=8&&M&&m&&d}',
   ('esSegura("Hola1234")', 'true'), ('esSegura("hola1234")', 'false'), ('esSegura("Ho1")', 'false'), ('esSegura("HOLAhola")', 'false'))

# --- Calculos ---
ex('Raiz por Newton', 'una funcion raizNewton(x) que calcule la raiz cuadrada de x (no negativo) sin Math.sqrt, repitiendo r = (r + x/r) / 2, redondeada a 4 decimales',
   'Empieza con r = x (o 1 si x es 0) y repite la formula unas 50 veces o hasta que no cambie; redondea con Math.round(r*10000)/10000.',
   'function raizNewton(x){if(x===0)return 0;var r=x;for(var i=0;i<60;i++)r=(r+x/r)/2;return Math.round(r*10000)/10000}',
   ('raizNewton(2)', '1.4142'), ('raizNewton(9)', '3'), ('raizNewton(0)', '0'), ('raizNewton(0.25)', '0.5'))
ex('Pi con una serie', 'una funcion piSerie(n) que sume los n primeros terminos de 4 - 4/3 + 4/5 - 4/7 + ... y devuelva el resultado redondeado a 4 decimales',
   'El termino k es 4 / (2k + 1) con signo + si k es par y - si es impar.',
   'function piSerie(n){var s=0;for(var k=0;k<n;k++)s+=(k%2?-4:4)/(2*k+1);return Math.round(s*10000)/10000}',
   ('piSerie(1)', '4'), ('piSerie(2)', '2.6667'), ('piSerie(1000)', '3.1406'))
ex('Numero e con una serie', 'una funcion numeroE(n) que sume 1/0! + 1/1! + ... + 1/n! y lo devuelva redondeado a 6 decimales',
   'Lleva el termino actual: empieza en 1 y para cada k lo divides entre k, asi no calculas factoriales enteros.',
   'function numeroE(n){var s=1,t=1;for(var k=1;k<=n;k++){t/=k;s+=t}return Math.round(s*1e6)/1e6}',
   ('numeroE(0)', '1'), ('numeroE(1)', '2'), ('numeroE(10)', '2.718282'))
ex('Numero combinatorio', 'una funcion combinatorio(n, k) que calcule de cuantas formas se eligen k cosas de n sin calcular factoriales grandes',
   'Multiplica y divide a la vez: r = 1 y para i de 1 a k, r = r * (n - k + i) / i. Cada paso da un entero.',
   'function combinatorio(n,k){if(k<0||k>n)return 0;var r=1;for(var i=1;i<=k;i++)r=r*(n-k+i)/i;return Math.round(r)}',
   ('combinatorio(5,2)', '10'), ('combinatorio(10,0)', '1'), ('combinatorio(20,10)', '184756'), ('combinatorio(3,5)', '0'))
ex('Numeros de Lucas', 'una funcion lucas(n) que devuelva el numero n de la serie 2, 1, 3, 4, 7, 11... (cada uno es la suma de los dos anteriores; lucas(0) es 2)',
   'Como Fibonacci pero empezando con a = 2 y b = 1; avanza n veces.',
   'function lucas(n){var a=2,b=1;for(var i=0;i<n;i++){var t=a+b;a=b;b=t}return a}',
   ('lucas(0)', '2'), ('lucas(1)', '1'), ('lucas(5)', '11'), ('lucas(10)', '123'))
ex('Tribonacci', 'una funcion tribonacci(n) de la serie 0, 0, 1, 1, 2, 4, 7, 13... donde cada numero es la suma de los tres anteriores (tribonacci(0) es 0)',
   'Guarda los tres ultimos y avanza: el nuevo es la suma de los tres.',
   'function tribonacci(n){var a=0,b=0,c=1;for(var i=0;i<n;i++){var t=a+b+c;a=b;b=c;c=t}return a}',
   ('tribonacci(0)', '0'), ('tribonacci(2)', '1'), ('tribonacci(7)', '13'), ('tribonacci(10)', '81'))
ex('Cuadrado perfecto', 'una funcion esCuadrado(n) que diga si n es el cuadrado de un entero, sin usar Math.sqrt',
   'Sube k desde 0 mientras k*k < n; es cuadrado si al parar k*k === n. (Mas rapido: buscar k por mitades.)',
   'function esCuadrado(n){if(n<0)return false;var k=0;while(k*k<n)k++;return k*k===n}',
   ('esCuadrado(16)', 'true'), ('esCuadrado(15)', 'false'), ('esCuadrado(0)', 'true'), ('esCuadrado(-4)', 'false'))
ex('Mayor potencia de dos', 'una funcion mayorPotenciaDeDos(n) que devuelva la mayor potencia de dos que no pasa de n (n mayor o igual que 1)',
   'Empieza en p = 1 y multiplica por 2 mientras p*2 no pase de n.',
   'function mayorPotenciaDeDos(n){var p=1;while(p*2<=n)p*=2;return p}',
   ('mayorPotenciaDeDos(10)', '8'), ('mayorPotenciaDeDos(1)', '1'), ('mayorPotenciaDeDos(64)', '64'))
ex('Recta por dos puntos', 'una funcion recta(a, b) que reciba dos puntos [x, y] y devuelva [pendiente, corte] de y = pendiente*x + corte (null si la recta es vertical)',
   'Si las x son iguales es vertical. Si no, pendiente = (y2 - y1) / (x2 - x1) y corte = y1 - pendiente * x1.',
   'function recta(a,b){if(a[0]===b[0])return null;var m=(b[1]-a[1])/(b[0]-a[0]);return [m,a[1]-m*a[0]]}',
   ('recta([0,1],[2,5])', '[2,1]'), ('recta([1,1],[1,5])', 'null'), ('recta([0,3],[3,0])', '[-1,3]'))
ex('Corte de dos rectas', 'una funcion corteRectas(m1, b1, m2, b2) que devuelva el punto [x, y] donde se cortan y = m1*x + b1 e y = m2*x + b2 (null si son paralelas)',
   'Igualando: x = (b2 - b1) / (m1 - m2) y despues y = m1*x + b1. Si m1 === m2 son paralelas.',
   'function corteRectas(m1,b1,m2,b2){if(m1===m2)return null;var x=(b2-b1)/(m1-m2);return [x,m1*x+b1]}',
   ('corteRectas(1,0,-1,2)', '[1,1]'), ('corteRectas(2,1,2,5)', 'null'), ('corteRectas(0,3,1,0)', '[3,3]'))
ex('Distancia por calles', 'una funcion distanciaCalles(a, b) que de la distancia entre dos puntos [x, y] andando solo en horizontal y vertical (suma de las diferencias absolutas)',
   'Math.abs de la diferencia de las x mas Math.abs de la diferencia de las y.',
   'function distanciaCalles(a,b){return Math.abs(a[0]-b[0])+Math.abs(a[1]-b[1])}',
   ('distanciaCalles([1,2],[4,6])', '7'), ('distanciaCalles([0,0],[0,0])', '0'), ('distanciaCalles([-1,-1],[1,1])', '4'))
ex('Media ponderada', 'una funcion mediaPonderada(notas) que reciba [[nota, peso], ...] y devuelva la suma de nota*peso dividida entre la suma de pesos, redondeada a 2 decimales',
   'Suma nota*peso y suma los pesos por separado; divide y redondea.',
   'function mediaPonderada(a){var s=0,p=0;a.forEach(function(x){s+=x[0]*x[1];p+=x[1]});return Math.round(s/p*100)/100}',
   ('mediaPonderada([[7,0.3],[5,0.7]])', '5.6'), ('mediaPonderada([[10,1]])', '10'), ('mediaPonderada([[4,1],[8,3]])', '7'))
ex('Nota en palabras', 'una funcion notaEnPalabras(n) que pase una nota de 0 a 10 a "suspenso" (menos de 5), "aprobado" (menos de 7), "notable" (menos de 9), "sobresaliente" (menos de 10) o "matricula" (10)',
   'Una cadena de if comparando de menor a mayor.',
   'function notaEnPalabras(n){return n<5?"suspenso":n<7?"aprobado":n<9?"notable":n<10?"sobresaliente":"matricula"}',
   ('notaEnPalabras(4.9)', '"suspenso"'), ('notaEnPalabras(5)', '"aprobado"'), ('notaEnPalabras(8.5)', '"notable"'), ('notaEnPalabras(9)', '"sobresaliente"'), ('notaEnPalabras(10)', '"matricula"'))
ex('Factura con impuesto', 'una funcion factura(lineas, impuesto) que reciba [[precio, cantidad], ...] y el tanto por ciento, y devuelva [base, impuesto, total] redondeados a centimos',
   'Base = suma de precio*cantidad. Impuesto = base * tanto / 100. Total = base + impuesto. Redondea cada uno con Math.round(x*100)/100.',
   'function factura(l,t){var b=0;l.forEach(function(x){b+=x[0]*x[1]});function r(x){return Math.round(x*100)/100}var i=b*t/100;return [r(b),r(i),r(b+i)]}',
   ('factura([[10,2],[5.5,1]],21)', '[25.5,5.36,30.86]'), ('factura([],21)', '[0,0,0]'), ('factura([[100,1]],0)', '[100,0,100]'))
ex('Cuota de un prestamo', 'una funcion cuotaPrestamo(capital, interesAnual, meses) que calcule la cuota mensual fija: con r = interesAnual / 1200, cuota = capital * r / (1 - (1 + r) elevado a -meses); si el interes es 0, capital / meses. Redondeada a centimos',
   'Calcula r, aplica la formula con Math.pow(1 + r, -meses) y redondea; trata aparte el interes 0 (la formula dividiria entre 0).',
   'function cuotaPrestamo(c,i,n){var r=i/1200,q=r?c*r/(1-Math.pow(1+r,-n)):c/n;return Math.round(q*100)/100}',
   ('cuotaPrestamo(10000,6,12)', '860.66'), ('cuotaPrestamo(1200,0,12)', '100'))
ex('Cambiar de unidad de longitud', 'una funcion cambiarUnidad(valor, de, a) que pase entre "mm", "cm", "m" y "km"',
   'Pasa primero a metros con una tabla (mm 0.001, cm 0.01, m 1, km 1000) y luego divide entre el factor de la unidad final. Redondea a 6 decimales para quitar errores de coma.',
   'function cambiarUnidad(v,a,b){var f={mm:0.001,cm:0.01,m:1,km:1000};return Math.round(v*f[a]/f[b]*1e6)/1e6}',
   ('cambiarUnidad(1,"km","m")', '1000'), ('cambiarUnidad(250,"cm","m")', '2.5'), ('cambiarUnidad(3,"m","mm")', '3000'))

# --- Listas y datos ---
ex('Mayores a la derecha', 'una funcion mayoresDerecha(lista) que diga para cada elemento cuantos de los que estan a su derecha son mayores que el',
   'Para cada posicion recorre las de la derecha y cuenta las mayores.',
   'function mayoresDerecha(a){return a.map(function(x,i){var n=0;for(var j=i+1;j<a.length;j++)if(a[j]>x)n++;return n})}',
   ('mayoresDerecha([5,2,6,1])', '[1,1,0,0]'), ('mayoresDerecha([])', '[]'), ('mayoresDerecha([1,2,3])', '[2,1,0]'))
ex('Lista en dientes de sierra', 'una funcion esSierra(lista) que diga si la lista sube y baja alternando en cada paso (sin dos iguales seguidos)',
   'Calcula el signo de cada diferencia entre vecinos; ninguna puede ser 0 y cada signo tiene que ser el contrario del anterior.',
   'function esSierra(a){for(var i=1;i<a.length;i++){var d=a[i]-a[i-1];if(d===0)return false;if(i>1&&(d>0)===(a[i-1]-a[i-2]>0))return false}return true}',
   ('esSierra([1,3,2,4,3])', 'true'), ('esSierra([1,2,3])', 'false'), ('esSierra([5])', 'true'), ('esSierra([2,2])', 'false'))
ex('Repetidos k veces', 'una funcion repetidosK(lista, k) que devuelva, en el orden en que aparecen por primera vez, los valores que salen exactamente k veces',
   'Cuenta con un objeto; despues recorre la lista y guarda cada valor con cuenta k que no hayas guardado ya.',
   'function repetidosK(a,k){var c={},r=[];a.forEach(function(x){c[x]=(c[x]||0)+1});a.forEach(function(x){if(c[x]===k&&r.indexOf(x)<0)r.push(x)});return r}',
   ('repetidosK([1,2,2,3,3,3],2)', '[2]'), ('repetidosK([4,1,4,1],2)', '[4,1]'), ('repetidosK([1],3)', '[]'))
ex('Iguales mas cercanos', 'una funcion igualesCercanos(lista) que diga la menor distancia entre las posiciones de dos valores iguales (-1 si no hay repetidos)',
   'Guarda en un objeto la ultima posicion de cada valor; al volver a verlo calcula la distancia con la anterior y quedate con la menor.',
   'function igualesCercanos(a){var u={},m=-1;a.forEach(function(x,i){if(x in u){var d=i-u[x];if(m<0||d<m)m=d}u[x]=i});return m}',
   ('igualesCercanos([1,2,3,1,2])', '3'), ('igualesCercanos([1,1])', '1'), ('igualesCercanos([1,2])', '-1'), ('igualesCercanos([7,1,7,2,7])', '2'))
ex('Mayor suma de k seguidos', 'una funcion mayorSumaK(lista, k) que devuelva la mayor suma de k elementos seguidos, moviendo una ventana sin volver a sumar todo cada vez',
   'Suma los k primeros. Despues, para cada paso, suma el que entra y resta el que sale, y guarda la mayor.',
   'function mayorSumaK(a,k){var s=0;for(var i=0;i<k;i++)s+=a[i];var m=s;for(var j=k;j<a.length;j++){s+=a[j]-a[j-k];if(s>m)m=s}return m}',
   ('mayorSumaK([1,4,2,10,23,3,1,0,20],4)', '39'), ('mayorSumaK([5],1)', '5'), ('mayorSumaK([-1,-2,-3],2)', '-3'))
ex('Rellenar huecos', 'una funcion rellenarHuecos(lista) que cambie cada null por el ultimo valor no null que hubo antes (los null del principio se quedan)',
   'Recorre guardando el ultimo valor visto que no es null; al encontrar null, pon ese valor (si ya hubo alguno).',
   'function rellenarHuecos(a){var u=null;return a.map(function(x){if(x!==null){u=x;return x}return u})}',
   ('rellenarHuecos([1,null,null,4,null])', '[1,1,1,4,4]'), ('rellenarHuecos([null,2])', '[null,2]'), ('rellenarHuecos([])', '[]'))
ex('Filas a columnas', 'una funcion aColumnas(filas) que reciba una lista de objetos con las mismas claves y devuelva un objeto con una lista por clave ({a:[...], b:[...]})',
   'Recorre los objetos y, para cada clave, anade el valor a r[clave] (creando la lista la primera vez).',
   'function aColumnas(a){var r={};a.forEach(function(o){for(var k in o)(r[k]||(r[k]=[])).push(o[k])});return r}',
   ('aColumnas([{a:1,b:2},{a:3,b:4}])', '{"a":[1,3],"b":[2,4]}'), ('aColumnas([])', '{}'))
ex('Tabla a objetos', 'una funcion aObjetos(tabla) que reciba una lista de filas donde la primera fila son los nombres de las columnas, y devuelva una lista de objetos',
   'Toma la cabecera tabla[0]; para cada fila siguiente crea un objeto poniendo o[cabecera[j]] = fila[j].',
   'function aObjetos(t){var h=t[0];return t.slice(1).map(function(f){var o={};h.forEach(function(k,j){o[k]=f[j]});return o})}',
   ('aObjetos([["n","e"],["Ana",30],["Luis",20]])', '[{"n":"Ana","e":30},{"n":"Luis","e":20}]'), ('aObjetos([["x"]])', '[]'))
ex('Insertar en lista ordenada', 'una funcion insertarOrdenado(lista, x) que devuelva una lista nueva con x en su sitio, manteniendo el orden, y sin meterlo si ya estaba',
   'Busca la primera posicion con un valor mayor o igual que x; si en ella esta x, devuelve una copia; si no, inserta con slice y concat.',
   'function insertarOrdenado(a,x){var i=0;while(i<a.length&&a[i]<x)i++;if(a[i]===x)return a.slice();return a.slice(0,i).concat([x],a.slice(i))}',
   ('insertarOrdenado([1,3,5],4)', '[1,3,4,5]'), ('insertarOrdenado([1,3,5],3)', '[1,3,5]'), ('insertarOrdenado([],2)', '[2]'), ('insertarOrdenado([1],0)', '[0,1]'))
ex('Cambios de signo', 'una funcion cambiosSigno(lista) que cuente cuantas veces se pasa de positivo a negativo o al reves, saltandose los ceros',
   'Quita los ceros y cuenta las parejas de vecinos con signos distintos (a * b < 0).',
   'function cambiosSigno(a){var b=a.filter(function(x){return x!==0}),n=0;for(var i=1;i<b.length;i++)if(b[i]*b[i-1]<0)n++;return n}',
   ('cambiosSigno([1,-2,3,4,-5])', '3'), ('cambiosSigno([1,0,-1])', '1'), ('cambiosSigno([])', '0'))

# --- Clases ---
ex('Clase Biblioteca', 'una clase Biblioteca con prestar(libro, persona) (false si ya esta prestado), devolver(libro) y prestados(persona) (sus libros ordenados alfabeticamente)',
   'Guarda un objeto libro -> persona. prestar mira si ya esta; devolver lo borra con delete; prestados filtra las claves cuya persona coincide y las ordena.',
   'class Biblioteca{constructor(){this.p={}}prestar(l,q){if(l in this.p)return false;this.p[l]=q;return true}devolver(l){delete this.p[l]}prestados(q){var p=this.p;return Object.keys(p).filter(function(l){return p[l]===q}).sort()}}',
   ('(function(){var b=new Biblioteca();var r=[b.prestar("Quijote","ana"),b.prestar("Quijote","luis"),b.prestar("Celestina","ana")];r.push(b.prestados("ana"));b.devolver("Quijote");r.push(b.prestar("Quijote","luis"),b.prestados("ana"));return r})()', '[true,false,true,["Celestina","Quijote"],true,["Celestina"]]'))
ex('Clase Marcador', 'una clase Marcador con punto(equipo) (equipo "local" o "visitante"), resultado() que da "L-V" y ganador() que da "local", "visitante" o "empate"',
   'Guarda dos contadores; punto suma al que toca; resultado une los dos con "-"; ganador los compara.',
   'class Marcador{constructor(){this.l=0;this.v=0}punto(e){if(e==="local")this.l++;else this.v++}resultado(){return this.l+"-"+this.v}ganador(){return this.l>this.v?"local":this.v>this.l?"visitante":"empate"}}',
   ('(function(){var m=new Marcador();var a=m.ganador();m.punto("local");m.punto("visitante");m.punto("local");return [a,m.resultado(),m.ganador()]})()', '["empate","2-1","local"]'))
ex('Clase Cronometro de vueltas', 'una clase Cronometro donde vuelta(t) apunta que en el momento t (segundos desde la salida, cada vez mayor) se termina una vuelta, vueltas() da la duracion de cada vuelta y mejor() la mas corta (null si no hay)',
   'Guarda el momento de la ultima vuelta (empieza en 0); cada vuelta dura t - ultimo. mejor es Math.min de las duraciones.',
   'class Cronometro{constructor(){this.u=0;this.v=[]}vuelta(t){this.v.push(t-this.u);this.u=t}vueltas(){return this.v.slice()}mejor(){return this.v.length?Math.min.apply(null,this.v):null}}',
   ('(function(){var c=new Cronometro();var a=c.mejor();c.vuelta(60);c.vuelta(115);c.vuelta(180);return [a,c.vueltas(),c.mejor()]})()', '[null,[60,55,65],55]'))
ex('Clase Lista de tareas', 'una clase Tareas con anadir(texto) que devuelve un numero (1, 2, 3...), hecha(numero) que la marca como hecha, y pendientes() con los textos aun sin hacer en orden',
   'Guarda una lista de objetos {id, texto, hecha}; el id es el largo de la lista + 1; pendientes filtra las no hechas y devuelve los textos.',
   'class Tareas{constructor(){this.t=[]}anadir(s){this.t.push({id:this.t.length+1,s:s,h:false});return this.t.length}hecha(i){this.t.forEach(function(x){if(x.id===i)x.h=true})}pendientes(){return this.t.filter(function(x){return !x.h}).map(function(x){return x.s})}}',
   ('(function(){var t=new Tareas();var a=t.anadir("pan"),b=t.anadir("leche");t.anadir("fruta");t.hecha(2);return [a,b,t.pendientes()]})()', '[1,2,["pan","fruta"]]'))
ex('Clase Votacion', 'una clase Votacion con votar(opcion), recuento() (objeto opcion -> votos) y ganador() (la opcion con mas votos; null si no hay votos o si hay empate en cabeza)',
   'Cuenta en un objeto. ganador busca el maximo y cuantas opciones lo tienen: si es una sola, esa; si no, null.',
   'class Votacion{constructor(){this.c={}}votar(o){this.c[o]=(this.c[o]||0)+1}recuento(){return Object.assign({},this.c)}ganador(){var c=this.c,m=0,g=null,n=0;for(var k in c){if(c[k]>m){m=c[k];g=k;n=1}else if(c[k]===m)n++}return n===1?g:null}}',
   ('(function(){var v=new Votacion();var a=v.ganador();v.votar("si");v.votar("no");var b=v.ganador();v.votar("si");return [a,b,v.ganador(),v.recuento()]})()', '[null,null,"si",{"si":2,"no":1}]'))
ex('Clase Ascensor', 'una clase Ascensor que empieza en el piso 0, con llamar(piso) que pone la llamada en cola (si no esta ya), mover() que va al siguiente piso de la cola y lo devuelve (null si no hay) y piso() con el piso actual',
   'Guarda una lista de llamadas pendientes; llamar mete el piso si no esta; mover saca el primero con shift y lo pone como piso actual.',
   'class Ascensor{constructor(){this.a=0;this.q=[]}llamar(p){if(this.q.indexOf(p)<0)this.q.push(p)}mover(){if(!this.q.length)return null;this.a=this.q.shift();return this.a}piso(){return this.a}}',
   ('(function(){var a=new Ascensor();a.llamar(3);a.llamar(1);a.llamar(3);return [a.mover(),a.piso(),a.mover(),a.mover(),a.piso()]})()', '[3,3,1,null,1]'))
ex('Estados de una puerta', 'una funcion estadoPuerta(eventos) para una puerta que empieza "cerrada": "abrir" la pasa de cerrada a abierta, "cerrar" de abierta a cerrada, "bloquear" de cerrada a bloqueada y "desbloquear" de bloqueada a cerrada; cualquier otro evento no cambia nada. Devuelve el estado final',
   'Una tabla de transiciones: para cada estado, que evento lleva a que estado. Para cada evento, si la tabla tiene esa pareja, cambia de estado.',
   'function estadoPuerta(e){var T={cerrada:{abrir:"abierta",bloquear:"bloqueada"},abierta:{cerrar:"cerrada"},bloqueada:{desbloquear:"cerrada"}},s="cerrada";e.forEach(function(x){if(T[s][x])s=T[s][x]});return s}',
   ('estadoPuerta(["abrir","cerrar","bloquear","abrir"])', '"bloqueada"'), ('estadoPuerta([])', '"cerrada"'), ('estadoPuerta(["bloquear","desbloquear","abrir"])', '"abierta"'))

# --- Algoritmos ---
ex('Ordenacion de Shell', 'una funcion ordenarShell(lista) que ordene de menor a mayor con el metodo de Shell: insercion con saltos que empiezan en la mitad del largo y se dividen entre 2 hasta 1 (sin usar sort)',
   'Para cada salto g: recorre desde g y mueve cada elemento hacia atras de g en g mientras el de g posiciones antes sea mayor (como insercion, pero con saltos).',
   'function ordenarShell(a){a=a.slice();for(var g=Math.floor(a.length/2);g>0;g=Math.floor(g/2))for(var i=g;i<a.length;i++){var x=a[i],j=i;while(j>=g&&a[j-g]>x){a[j]=a[j-g];j-=g}a[j]=x}return a}',
   ('ordenarShell([5,2,9,1,5,6])', '[1,2,5,5,6,9]'), ('ordenarShell([])', '[]'), ('ordenarShell([3,-1])', '[-1,3]'))
ex('Cifrado por columnas', 'una funcion cifrarColumnas(texto, n) que escriba el texto en filas de n letras y lo lea por columnas, de arriba abajo y de izquierda a derecha ("HOLAMUNDO" con 3 da "HANOMDLUO")',
   'La columna c tiene las letras de las posiciones c, c+n, c+2n... Junta las columnas de la 0 a la n-1.',
   'function cifrarColumnas(s,n){var r="";for(var c=0;c<n;c++)for(var i=c;i<s.length;i+=n)r+=s[i];return r}',
   ('cifrarColumnas("HOLAMUNDO",3)', '"HANOMDLUO"'), ('cifrarColumnas("ABCDE",2)', '"ACEBD"'), ('cifrarColumnas("AB",5)', '"AB"'))
ex('Bits de Huffman', 'una funcion bitsHuffman(texto) que diga cuantos bits ocupa el texto codificado con Huffman: se juntan una y otra vez las dos frecuencias mas pequenas, y el total es la suma de todas las juntas (0 si hay menos de dos letras distintas)',
   'Cuenta cuantas veces sale cada letra. Mientras haya mas de una frecuencia: ordena, saca las dos menores, suma su total al resultado y mete esa suma como nueva frecuencia.',
   'function bitsHuffman(s){var c={};for(var x of s)c[x]=(c[x]||0)+1;var f=Object.keys(c).map(function(k){return c[k]}),t=0;while(f.length>1){f.sort(function(a,b){return a-b});var m=f.shift()+f.shift();t+=m;f.push(m)}return t}',
   ('bitsHuffman("aaabbc")', '9'), ('bitsHuffman("aaaa")', '0'), ('bitsHuffman("abcd")', '8'))
ex('Archivos de un arbol de carpetas', 'una funcion rutasArchivos(arbol) que reciba un objeto donde cada carpeta es un objeto y cada archivo vale null, y devuelva las rutas de todos los archivos con "/" y ordenadas',
   'Funcion recursiva con la ruta hasta aqui: para cada clave, si vale null es archivo (guarda ruta + nombre); si no, entra en la carpeta con ruta + nombre + "/". Al final ordena.',
   'function rutasArchivos(t){var r=[];function f(o,p){for(var k in o){if(o[k]===null)r.push(p+k);else f(o[k],p+k+"/")}}f(t,"");return r.sort()}',
   ('rutasArchivos({doc:{"a.txt":null,fotos:{"b.png":null}},"c.txt":null})', '["c.txt","doc/a.txt","doc/fotos/b.png"]'), ('rutasArchivos({vacia:{}})', '[]'))
ex('Tamano de una carpeta', 'una funcion tamanoCarpeta(carpeta) que reciba un objeto donde cada archivo es un numero (su tamano) y cada carpeta otro objeto, y sume todos los tamanos de dentro',
   'Recursion: para cada clave, si es numero suma; si es objeto, suma lo que devuelva tamanoCarpeta de ese objeto.',
   'function tamanoCarpeta(o){var s=0;for(var k in o)s+=typeof o[k]==="number"?o[k]:tamanoCarpeta(o[k]);return s}',
   ('tamanoCarpeta({a:10,b:{c:5,d:{e:1}}})', '16'), ('tamanoCarpeta({})', '0'))
ex('Arbol con sangria', 'una funcion arbolConSangria(arbol) que reciba carpetas como objetos anidados y devuelva un texto con un nombre por linea, con dos espacios de sangria por cada nivel (las lineas separadas por un salto de linea)',
   'Recorre con una funcion recursiva que recibe el nivel: anade "  ".repeat(nivel) + nombre a la lista de lineas y entra en el objeto con nivel + 1. Une las lineas con "\\n".',
   'function arbolConSangria(t){var l=[];function f(o,n){for(var k in o){l.push("  ".repeat(n)+k);f(o[k],n+1)}}f(t,0);return l.join("\\n")}',
   ('arbolConSangria({a:{b:{},c:{d:{}}},e:{}})', '"a\\n  b\\n  c\\n    d\\ne"'), ('arbolConSangria({})', '""'))
ex('Semanas de un mes', 'una funcion semanasDelMes(anio, mes) que diga cuantas filas ocupa el mes en un calendario que empieza la semana en lunes (mes de 1 a 12)',
   'El dia de la semana del dia 1: new Date(Date.UTC(anio, mes-1, 1)).getUTCDay() da 0 el domingo; pasalo a 0 el lunes con (d + 6) % 7. Dias del mes: Date.UTC(anio, mes, 0). Filas = Math.ceil((hueco + dias) / 7).',
   'function semanasDelMes(a,m){var d=(new Date(Date.UTC(a,m-1,1)).getUTCDay()+6)%7,n=new Date(Date.UTC(a,m,0)).getUTCDate();return Math.ceil((d+n)/7)}',
   ('semanasDelMes(2021,2)', '4'), ('semanasDelMes(2024,3)', '5'), ('semanasDelMes(2025,6)', '6'))
ex('Dias laborables', 'una funcion laborables(desde, hasta) que cuente los dias de lunes a viernes entre dos fechas "AAAA-MM-DD", las dos incluidas',
   'Recorre dia a dia con Date.UTC sumando 86400000 milisegundos; cuenta los que tienen getUTCDay() entre 1 y 5.',
   'function laborables(a,b){function d(s){var p=s.split("-");return Date.UTC(Number(p[0]),Number(p[1])-1,Number(p[2]))}var n=0;for(var t=d(a);t<=d(b);t+=86400000){var w=new Date(t).getUTCDay();if(w>=1&&w<=5)n++}return n}',
   ('laborables("2024-03-04","2024-03-10")', '5'), ('laborables("2024-03-09","2024-03-10")', '0'), ('laborables("2024-03-01","2024-03-31")', '21'))

DROP = set("""Mediana de una lista|Descomprimir repeticiones|Escribir en Morse|Cifrado de Vigenere|Cifrado ROT13|Resumir en rangos|Rellenar plantilla|Partir en trozos|Saltos hasta el final|Suma de las dos diagonales|Clase Pila con minimo|Clase Cuenta con movimientos|Todos los subconjuntos|Combinaciones de k|Mochila con valores|Mejor dia para vender|Calcular expresion sencilla|Agua entre muros|Sin coger vecinos|Formas de pagar|Contenedor con mas agua|Temperaturas mas calidas|Intervalos que se juntan|Separar en palabras|Formas de leer un numero|Creciente mas larga|Juntar dos ordenadas|Paso de la vida de Conway|Girar matriz|Buscar en matriz ordenada|Siguiente primo|Numero alegre|Bits a uno|Monedas del cambio|Minutos a horas|Camel a guiones|Guiones a camel|Comparar versiones|Leer parametros de URL|Ordenar por dos campos|Cuadricula de cuatro valida|Contar islas de letras|Pareja que suma|Copia completa|Iguales por dentro|Rotar a la derecha|Aplanar a cualquier profundidad|Mover ceros al final|Clase Fraccion|Primera letra sin repetir|Picos de una lista|Bote de pintura|Primer mayor o igual""".split('|'))
# Topics coder already practised in levels 1-8 under another title (checked against their tasks): left out.
_seen = set()
for _f in ('ejercicios.txt',) + tuple(f'ejercicios{i}.txt' for i in range(2, 9)):
    _seen |= {l.split('\t')[0].lower() for l in (O / _f).read_text(encoding='utf-8').splitlines() if l}
E = [x for x in E if x[0] not in DROP and x[0].lower() not in _seen]

def check():
    bad = 0
    for title, task, test, sol in E:
        r = subprocess.run(['node', '-e', sol + '\n;' + test], capture_output=True, text=True)
        out = (r.stdout + r.stderr).strip()
        if out != 'OK': bad += 1; print('MAL:', title, '->', out[:300])
    return bad
if __name__ == '__main__':
    old = set()
    for f in ('ejercicios.txt', 'ejercicios2.txt', 'ejercicios3.txt', 'ejercicios4.txt', 'ejercicios5.txt', 'ejercicios6.txt', 'ejercicios7.txt', 'ejercicios8.txt', 'programas_c.txt', 'programas_qb.txt'):
        old |= {l.split('\t')[0].lower() for l in (O / f).read_text(encoding='utf-8').splitlines() if l}
    rep = [t for t, *_ in E if t.lower() in old]
    if rep: sys.exit(f'titulos repetidos de otros niveles: {rep}')
    if len({t for t, *_ in E}) != len(E): sys.exit('titulos repetidos dentro del nivel 9')
    bad = check()
    if bad: sys.exit(f'{bad} ejercicios con la prueba o la solucion mal')
    for t, task, test, _ in E:
        assert '\t' not in t + task + test and '\n' not in t + task + test and all(ord(c) < 128 for c in t + task + test)
    (O / 'ejercicios9.txt').write_text('\n'.join(f'{t}\t{task}\t{test}' for t, task, test, _ in E) + '\n', encoding='utf-8', newline='\n')
    print(len(E), 'ejercicios comprobados con Node.js ->', O / 'ejercicios9.txt')
