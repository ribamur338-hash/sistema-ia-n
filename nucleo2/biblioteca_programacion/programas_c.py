# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""C programs for coder, run with tcc on the HP (2026-12-13, user: "ponerle un laboratorio de c en el hp"). Each:
title ("Programa C: ..."), task (Spanish, after "Escribe un programa en C que "), the text its output must hold, and a
reference solution. Checked twice: here with clang for Windows (same standard C), and in QEMU with the HP's own tcc
(trabajo_fuentes/linux, tcc_disco) through `python programas_c.py qemu`. Only ASCII.
  programas_c.py         -> salida/programas_c.txt (title<TAB>task<TAB>text)
  programas_c.py qemu    -> also runs every reference with tcc in QEMU"""
import subprocess, sys, tempfile
from pathlib import Path
O = Path(__file__).resolve().parent / 'salida'
CC = Path(r'C:\Users\User\herramientas_systemai\clang\llvm-mingw-20261006-ucrt-x86_64\bin\clang.exe')
E = []
def ex(title, task, want, sol): E.append(('Programa C: ' + title, task, want, sol))

ex('Hola', 'escriba en una linea "Hola desde C"', 'Hola desde C',
   '#include <stdio.h>\nint main(void){printf("Hola desde C\\n");return 0;}\n')
ex('Tabla del 7', 'escriba la tabla de multiplicar del 7 del 1 al 10, una linea por numero con la forma "7 x 3 = 21"', '7 x 1 = 7\n7 x 2 = 14\n7 x 3 = 21\n7 x 4 = 28\n7 x 5 = 35\n7 x 6 = 42\n7 x 7 = 49\n7 x 8 = 56\n7 x 9 = 63\n7 x 10 = 70',
   '#include <stdio.h>\nint main(void){for(int i=1;i<=10;i++)printf("7 x %d = %d\\n",i,7*i);return 0;}\n')
ex('Suma de pares', 'sume los numeros pares del 1 al 1000 y escriba "Suma: " y el resultado', 'Suma: 250500',
   '#include <stdio.h>\nint main(void){long s=0;for(int i=2;i<=1000;i+=2)s+=i;printf("Suma: %ld\\n",s);return 0;}\n')
ex('Factorial con long long', 'calcule el factorial de 20 con unsigned long long y escriba "20! = " y el resultado', '20! = 2432902008176640000',
   '#include <stdio.h>\nint main(void){unsigned long long f=1;for(int i=2;i<=20;i++)f*=i;printf("20! = %llu\\n",f);return 0;}\n')
ex('Primos con criba', 'use la criba de Eratostenes para escribir en una linea, separados por un espacio, los primos menores que 60', '2 3 5 7 11 13 17 19 23 29 31 37 41 43 47 53 59',
   '#include <stdio.h>\nint main(void){char c[60]={0};int first=1;for(int i=2;i<60;i++){if(c[i])continue;printf(first?"%d":" %d",i);first=0;for(int j=i*i;j<60;j+=i)c[j]=1;}printf("\\n");return 0;}\n')
ex('Invertir cadena', 'invierta en el sitio (sin otra cadena) el texto "SYSTEM AI" guardado en un char[] y lo escriba', 'IA METSYS',
   '#include <stdio.h>\n#include <string.h>\nint main(void){char s[]="SYSTEM AI";size_t n=strlen(s);for(size_t i=0;i<n/2;i++){char t=s[i];s[i]=s[n-1-i];s[n-1-i]=t;}printf("%s\\n",s);return 0;}\n')
ex('Contar vocales', 'cuente las vocales (sin importar mayusculas) del texto "Programar en C es Divertido" y escriba "Vocales: " y el numero', 'Vocales: 9',
   '#include <stdio.h>\n#include <ctype.h>\nint main(void){const char *s="Programar en C es Divertido";int n=0;for(;*s;s++){int c=tolower((unsigned char)*s);if(c==\'a\'||c==\'e\'||c==\'i\'||c==\'o\'||c==\'u\')n++;}printf("Vocales: %d\\n",n);return 0;}\n')
ex('Ordenar con qsort', 'ordene con qsort de stdlib.h la lista {42, 7, 19, 3, 88, 21, 5} de menor a mayor y la escriba en una linea separada por espacios', '3 5 7 19 21 42 88',
   '#include <stdio.h>\n#include <stdlib.h>\nstatic int cmp(const void *a,const void *b){int x=*(const int*)a,y=*(const int*)b;return (x>y)-(x<y);}\nint main(void){int v[]={42,7,19,3,88,21,5};int n=sizeof v/sizeof v[0];qsort(v,n,sizeof v[0],cmp);for(int i=0;i<n;i++)printf(i?" %d":"%d",v[i]);printf("\\n");return 0;}\n')
ex('Burbuja', 'ordene con el metodo de la burbuja, escrito por ti, la lista {9, 4, 7, 1, 8, 2} de mayor a menor y la escriba en una linea separada por espacios', '9 8 7 4 2 1',
   '#include <stdio.h>\nint main(void){int v[]={9,4,7,1,8,2},n=6;for(int i=0;i<n;i++)for(int j=0;j+1<n-i;j++)if(v[j]<v[j+1]){int t=v[j];v[j]=v[j+1];v[j+1]=t;}for(int i=0;i<n;i++)printf(i?" %d":"%d",v[i]);printf("\\n");return 0;}\n')
ex('Estructura de alumnos', 'defina una struct con nombre y nota, guarde Ana 7.5, Luis 9.25 y Marta 8 en un array y escriba "Mejor: " con el nombre de la nota mas alta y su nota con dos decimales', 'Mejor: Luis 9.25',
   '#include <stdio.h>\nstruct A{const char *n;double nota;};\nint main(void){struct A a[]={{"Ana",7.5},{"Luis",9.25},{"Marta",8}};int b=0;for(int i=1;i<3;i++)if(a[i].nota>a[b].nota)b=i;printf("Mejor: %s %.2f\\n",a[b].n,a[b].nota);return 0;}\n')
ex('Lista enlazada', 'cree con malloc una lista enlazada con los numeros del 1 al 5 metiendo cada uno al principio, la recorra escribiendo los numeros en una linea separados por espacios y libere todos los nodos', '5 4 3 2 1',
   '#include <stdio.h>\n#include <stdlib.h>\nstruct N{int v;struct N *sig;};\nint main(void){struct N *l=0;for(int i=1;i<=5;i++){struct N *n=malloc(sizeof *n);n->v=i;n->sig=l;l=n;}for(struct N *p=l;p;p=p->sig)printf(p==l?"%d":" %d",p->v);printf("\\n");while(l){struct N *s=l->sig;free(l);l=s;}return 0;}\n')
ex('Matriz por matriz', 'multiplique la matriz 2x3 {{1,2,3},{4,5,6}} por la 3x2 {{7,8},{9,10},{11,12}} y escriba el resultado 2x2, una fila por linea con los numeros separados por un espacio', '58 64\n139 154',
   '#include <stdio.h>\nint main(void){int a[2][3]={{1,2,3},{4,5,6}},b[3][2]={{7,8},{9,10},{11,12}};for(int i=0;i<2;i++){for(int j=0;j<2;j++){int s=0;for(int k=0;k<3;k++)s+=a[i][k]*b[k][j];printf(j?" %d":"%d",s);}printf("\\n");}return 0;}\n')
ex('Fibonacci con memoria dinamica', 'reserve con malloc un array de 50 unsigned long long, lo llene con la serie de Fibonacci (0, 1, 1, 2...) y escriba "F(49) = " y el ultimo, y luego libere la memoria', 'F(49) = 7778742049',
   '#include <stdio.h>\n#include <stdlib.h>\nint main(void){unsigned long long *f=malloc(50*sizeof *f);if(!f)return 1;f[0]=0;f[1]=1;for(int i=2;i<50;i++)f[i]=f[i-1]+f[i-2];printf("F(49) = %llu\\n",f[49]);free(f);return 0;}\n')
ex('Palindromo', 'diga si "Anita lava la tina" es palindromo sin contar espacios ni mayusculas, escribiendo "si es palindromo" o "no es palindromo"', 'si es palindromo',
   '#include <stdio.h>\n#include <ctype.h>\n#include <string.h>\nint main(void){const char *s="Anita lava la tina";int i=0,j=(int)strlen(s)-1,ok=1;while(i<j){if(s[i]==\' \'){i++;continue;}if(s[j]==\' \'){j--;continue;}if(tolower((unsigned char)s[i])!=tolower((unsigned char)s[j])){ok=0;break;}i++;j--;}printf(ok?"si es palindromo\\n":"no es palindromo\\n");return 0;}\n')
ex('Maximo comun divisor', 'escriba una funcion mcd recursiva con el algoritmo de Euclides y escriba "mcd(1071, 462) = " y el resultado', 'mcd(1071, 462) = 21',
   '#include <stdio.h>\nstatic int mcd(int a,int b){return b?mcd(b,a%b):a;}\nint main(void){printf("mcd(1071, 462) = %d\\n",mcd(1071,462));return 0;}\n')
ex('Binario', 'escriba el numero 2025 en binario, sin ceros a la izquierda, usando operaciones de bits', '11111101001',
   '#include <stdio.h>\nint main(void){unsigned v=2025;int b=31;while(b>0&&!((v>>b)&1))b--;for(;b>=0;b--)putchar(((v>>b)&1)?\'1\':\'0\');putchar(\'\\n\');return 0;}\n')
ex('Contar palabras', 'cuente las palabras del texto "  el  sistema   escribe   en C  " (las separan uno o mas espacios) y escriba "Palabras: " y el numero', 'Palabras: 5',
   '#include <stdio.h>\nint main(void){const char *s="  el  sistema   escribe   en C  ";int n=0,in=0;for(;*s;s++){if(*s==\' \')in=0;else if(!in){in=1;n++;}}printf("Palabras: %d\\n",n);return 0;}\n')
ex('Raiz cuadrada por Newton', 'calcule la raiz cuadrada de 2 con el metodo de Newton (sin math.h), 20 iteraciones empezando en 1, y escriba "raiz(2) = " con 6 decimales', 'raiz(2) = 1.414214',
   '#include <stdio.h>\nint main(void){double x=1;for(int i=0;i<20;i++)x=(x+2/x)/2;printf("raiz(2) = %.6f\\n",x);return 0;}\n')
ex('Puntero a funcion', 'tenga dos funciones suma y resta de dos int, las guarde en un array de punteros a funcion y escriba en dos lineas "suma: " y "resta: " con el resultado de aplicarlas a 12 y 5', 'suma: 17\nresta: 7',
   '#include <stdio.h>\nstatic int suma(int a,int b){return a+b;}\nstatic int resta(int a,int b){return a-b;}\nint main(void){int (*f[2])(int,int)={suma,resta};const char *n[2]={"suma","resta"};for(int i=0;i<2;i++)printf("%s: %d\\n",n[i],f[i](12,5));return 0;}\n')
ex('Escribir y leer archivo', 'escriba en el archivo "prueba_c.txt" tres lineas "linea 1", "linea 2" y "linea 3" con fopen y fprintf, lo cierre, lo vuelva a abrir para leer, cuente las lineas con fgets y escriba "Leidas: " y el numero', 'Leidas: 3',
   '#include <stdio.h>\nint main(void){FILE *f=fopen("prueba_c.txt","w");if(!f)return 1;for(int i=1;i<=3;i++)fprintf(f,"linea %d\\n",i);fclose(f);f=fopen("prueba_c.txt","r");if(!f)return 1;char b[64];int n=0;while(fgets(b,sizeof b,f))n++;fclose(f);printf("Leidas: %d\\n",n);return 0;}\n')
ex('Pila con array', 'implemente una pila de int con un array y las funciones meter y sacar, meta 10, 20 y 30, saque dos y escriba en una linea lo sacado separado por un espacio', '30 20',
   '#include <stdio.h>\nstatic int p[16],n;\nstatic void meter(int v){p[n++]=v;}\nstatic int sacar(void){return p[--n];}\nint main(void){meter(10);meter(20);meter(30);int a=sacar(),b=sacar();printf("%d %d\\n",a,b);return 0;}\n')
ex('Busqueda binaria', 'busque con busqueda binaria escrita por ti el 37 en el array ordenado {2, 5, 8, 12, 16, 23, 37, 56, 72, 91} y escriba "Posicion: " y su posicion empezando en 0', 'Posicion: 6',
   '#include <stdio.h>\nint main(void){int v[]={2,5,8,12,16,23,37,56,72,91},a=0,b=9,r=-1;while(a<=b){int m=(a+b)/2;if(v[m]==37){r=m;break;}if(v[m]<37)a=m+1;else b=m-1;}printf("Posicion: %d\\n",r);return 0;}\n')
ex('Cifrado Cesar en C', 'cifre el texto "Hola Mundo" desplazando cada letra 3 posiciones (la z vuelve a la a, respetando mayusculas y dejando igual lo que no es letra) y lo escriba', 'Krod Pxqgr',
   '#include <stdio.h>\nint main(void){char s[]="Hola Mundo";for(char *p=s;*p;p++){if(*p>=\'a\'&&*p<=\'z\')*p=(char)(\'a\'+(*p-\'a\'+3)%26);else if(*p>=\'A\'&&*p<=\'Z\')*p=(char)(\'A\'+(*p-\'A\'+3)%26);}printf("%s\\n",s);return 0;}\n')
ex('Frecuencia de letras', 'cuente cuantas veces sale cada letra minuscula en "abracadabra" y escriba solo las que salen, en orden alfabetico, como "a:5 b:2 c:1 d:1 r:2"', 'a:5 b:2 c:1 d:1 r:2',
   '#include <stdio.h>\nint main(void){const char *s="abracadabra";int c[26]={0};for(;*s;s++)c[*s-\'a\']++;int f=1;for(int i=0;i<26;i++)if(c[i]){printf(f?"%c:%d":" %c:%d",\'a\'+i,c[i]);f=0;}printf("\\n");return 0;}\n')
ex('Cadena con sprintf', 'forme con snprintf en un char[64] el texto "Coder tiene 3 anios y 2 meses" a partir de una cadena "Coder" y los enteros 3 y 2, y lo escriba con puts', 'Coder tiene 3 anios y 2 meses',
   '#include <stdio.h>\nint main(void){char b[64];snprintf(b,sizeof b,"%s tiene %d anios y %d meses","Coder",3,2);puts(b);return 0;}\n')
ex('Torres de Hanoi en C', 'resuelva con una funcion recursiva las Torres de Hanoi con 3 discos de la torre A a la C (usando B), escriba cada movimiento como "A -> C" en su linea y al final "Movimientos: " y cuantos', 'A -> C\nA -> B\nC -> B\nA -> C\nB -> A\nB -> C\nA -> C\nMovimientos: 7',
   '#include <stdio.h>\nstatic int n;\nstatic void h(int d,char a,char b,char c){if(!d)return;h(d-1,a,c,b);printf("%c -> %c\\n",a,c);n++;h(d-1,b,a,c);}\nint main(void){h(3,\'A\',\'B\',\'C\');printf("Movimientos: %d\\n",n);return 0;}\n')
ex('Union y bits', 'use una union de un unsigned int y un array de 4 unsigned char para escribir en hexadecimal (dos cifras minusculas, separados por un espacio) los 4 bytes de 0x12345678 tal como estan en memoria (x86 es little endian)', '78 56 34 12',
   '#include <stdio.h>\nunion U{unsigned int v;unsigned char b[4];};\nint main(void){union U u;u.v=0x12345678u;printf("%02x %02x %02x %02x\\n",u.b[0],u.b[1],u.b[2],u.b[3]);return 0;}\n')
ex('Ocho reinas en C', 'cuente con vuelta atras cuantas soluciones tiene el problema de las 8 reinas y escriba "Soluciones: " y el numero', 'Soluciones: 92',
   '#include <stdio.h>\nstatic int col[8],n;\nstatic int ok(int f,int c){for(int i=0;i<f;i++){int d=col[i]-c;if(!d||d==f-i||d==i-f)return 0;}return 1;}\nstatic void r(int f){if(f==8){n++;return;}for(int c=0;c<8;c++)if(ok(f,c)){col[f]=c;r(f+1);}}\nint main(void){r(0);printf("Soluciones: %d\\n",n);return 0;}\n')
ex('Media y desviacion', 'calcule con math.h la media y la desviacion tipica (dividiendo entre n) de {2, 4, 4, 4, 5, 5, 7, 9} y escriba "media=5.00 desviacion=2.00" con dos decimales', 'media=5.00 desviacion=2.00',
   '#include <stdio.h>\n#include <math.h>\nint main(void){double v[]={2,4,4,4,5,5,7,9},s=0,q=0;int n=8;for(int i=0;i<n;i++)s+=v[i];double m=s/n;for(int i=0;i<n;i++)q+=(v[i]-m)*(v[i]-m);printf("media=%.2f desviacion=%.2f\\n",m,sqrt(q/n));return 0;}\n')
ex('Tabla hash', 'implemente una tabla hash de 16 cubetas con listas enlazadas (clave texto, valor int, malloc y strcmp), guarde uno=1, dos=2, tres=3 y cuatro=4, busque "tres" y "cinco" y escriba "tres=3" y "cinco no esta" en dos lineas, liberando la memoria al final', 'tres=3\ncinco no esta',
   '#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\nstruct E{char *k;int v;struct E *sig;};\nstatic struct E *t[16];\nstatic unsigned h(const char *s){unsigned x=5381;while(*s)x=x*33+(unsigned char)*s++;return x%16;}\nstatic void poner(const char *k,int v){struct E *e=malloc(sizeof *e);e->k=malloc(strlen(k)+1);strcpy(e->k,k);e->v=v;e->sig=t[h(k)];t[h(k)]=e;}\nstatic struct E *buscar(const char *k){for(struct E *e=t[h(k)];e;e=e->sig)if(!strcmp(e->k,k))return e;return 0;}\nint main(void){poner("uno",1);poner("dos",2);poner("tres",3);poner("cuatro",4);struct E *e=buscar("tres");if(e)printf("tres=%d\\n",e->v);if(!buscar("cinco"))printf("cinco no esta\\n");for(int i=0;i<16;i++)while(t[i]){struct E *s=t[i]->sig;free(t[i]->k);free(t[i]);t[i]=s;}return 0;}\n')

def check_windows():
    bad = 0; d = Path(tempfile.mkdtemp())
    for i, (t, task, want, sol) in enumerate(E):
        c = d / f'p{i}.c'; x = d / f'p{i}.exe'; c.write_text(sol, newline='\n')
        r = subprocess.run([str(CC), '-w', '-O1', str(c), '-o', str(x)], capture_output=True, text=True)
        if r.returncode: bad += 1; print('NO COMPILA:', t, r.stderr[:300]); continue
        o = subprocess.run([str(x)], capture_output=True, text=True, cwd=d).stdout.replace('\r\n', '\n')
        if want not in o: bad += 1; print('MAL:', t, repr(o[:200]))
    return bad
def check_qemu():
    """Every reference through tcc in QEMU (the HP's tcc and LINUX.MOD), output files read back by a cat in C. In
    batches of 8: the test prints only the last 3000 characters of the console."""
    L = Path(r'C:\Users\User\Desktop\imagen systemai\trabajo_fuentes\linux')
    Q = Path(r'C:\Users\User\AppData\Local\Temp\claude\s\594307962898\scratchpad')
    bad = 0
    for j in range(0, len(E), 8):
        d = Path(tempfile.mkdtemp()); part = range(j, min(j + 8, len(E)))
        for i in part: (d / f'r{i}.c').write_text(E[i][3], newline='\n')
        (d / 'cat.c').write_text((Q / 'tccp' / 'cat.c').read_text(), newline='\n')
        lines = '|'.join(f'linux >o{i}.txt tcc/tcc -run r{i}.c' for i in part) + '|linux tcc/tcc -run cat.c ' + ' '.join(f'o{i}.txt' for i in part)   # the console keeps 127 characters a line
        files = [f'tcc_disco/{f}={f}' for f in (L / 'tcc_disco.txt').read_text().split()] + [f'{d / n}={n}' for n in [f'r{i}.c' for i in part] + ['cat.c']]
        files.append(r'C:\Users\User\herramientas_systemai\musl\sysroot\lib\libc.so=lib/ld-musl-x86_64.so.1')
        r = subprocess.run([sys.executable, str(Q / 'prueba_linux.py'), lines, *files, '--s', '70', '--mod',
                            r'LINUX.MOD=C:\Users\User\Desktop\imagen systemai\trabajo_fuentes\nucleo2\out\LINUX.MOD'], capture_output=True, text=True, cwd=str(L))
        out = r.stdout
        for i in part:
            t, task, want, sol = E[i]
            a = out.find(f'<<o{i}.txt:'); b = out.find('>>', a)
            got = out[a:b] if a >= 0 else ''
            if want not in got or '[programa terminado, codigo 0]' not in got: bad += 1; print('MAL en QEMU:', t, repr(got[:300]))
    print('QEMU:', len(E) - bad, 'de', len(E), 'bien con tcc')
    return bad
if __name__ == '__main__':
    if len({t for t, *_ in E}) != len(E): sys.exit('titulos repetidos')
    for t, task, want, sol in E:
        assert '\t' not in t + task + want and '\n' not in t + task and all(ord(c) < 128 for c in t + task + want + sol)
    bad = check_windows()
    if bad: sys.exit(f'{bad} mal con clang')
    print(len(E), 'bien con clang')
    if 'qemu' in sys.argv and check_qemu(): sys.exit('mal en QEMU')
    # One exercise a line: a newline in the wanted text is kept as the two characters \\n (want_text in programa.h
    # turns them back).
    (O / 'programas_c.txt').write_text('\n'.join(f'{t}\t{task}\t{want.replace(chr(10), chr(92) + "n")}' for t, task, want, _ in E) + '\n', encoding='utf-8', newline='\n')
    print('->', O / 'programas_c.txt')
