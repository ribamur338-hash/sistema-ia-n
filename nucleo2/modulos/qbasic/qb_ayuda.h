/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: help, in Spanish: every keyword with its form and what it does (F1 on a word; Ayuda > Indice). */

static const char *const AYUDA[][2] = {
{"+=", "variable += valor     (tambien -= *= /= \\= ^=)\nOpera y guarda en la misma variable: x += 3 es x = x + 3."},
{"ABS", "ABS(n)\nValor absoluto de n.\nEjemplo: PRINT ABS(-5)   ' 5"},
{"ACOS", "ACOS(n)\nArcocoseno de n (-1 a 1), en radianes."},
{"ANDALSO", "a ANDALSO b\nComo AND, pero si a es falso no mira b.\nEjemplo: IF x <> 0 ANDALSO 10 / x > 2 THEN PRINT x"},
{"ASC", "ASC(texto$)\nCodigo (0-255) de la primera letra del texto.\nEjemplo: PRINT ASC(\"A\")   ' 65"},
{"ASIN", "ASIN(n)\nArcoseno de n (-1 a 1), en radianes."},
{"ATAN2", "ATAN2(y, x)\nAngulo del punto (x, y), en radianes, con su cuadrante."},
{"ATN", "ATN(n)\nArcotangente de n, en radianes."},
{"AVG", "AVG(a())\nMedia de los numeros de una lista."},
{"BEEP", "BEEP\nHace sonar un pitido corto."},
{"BIN$", "BIN$(n [, cifras])\nn en binario, con ceros delante hasta esas cifras.\nEjemplo: PRINT BIN$(5, 8)   ' 00000101"},
{"CALL", "CALL nombre [(argumentos)]\nLlama a un procedimiento SUB. Tambien vale: nombre argumentos\nLas variables se pasan por referencia: el SUB puede cambiarlas."},
{"CASE", "Ver SELECT CASE."},
{"CDBL", "CDBL(n)\nConvierte n a doble precision."},
{"CEIL", "CEIL(n)\nEl entero de arriba: CEIL(1.2) es 2."},
{"CHAIN", "CHAIN \"OTRO\"\nEjecuta el programa OTRO.BAS en lugar de este\n(igual que RUN \"OTRO\")."},
{"CHR$", "CHR$(codigo)\nLa letra de ese codigo (0-255).\nEjemplo: PRINT CHR$(65)   ' A"},
{"CINT", "CINT(n)\nRedondea n a entero (-32768 a 32767). 2.5 da 2 y 3.5 da 4."},
{"CIRCLE", "CIRCLE [STEP](x, y), radio [, color [, inicio [, fin [, aspecto]]]]\nDibuja un circulo, un arco (inicio y fin en radianes; negativos\nunen con el centro) o una elipse (aspecto)."},
{"CLAMP", "CLAMP(n, minimo, maximo)\nn sin salirse de los dos limites: CLAMP(15, 1, 10) es 10."},
{"CLEAR", "CLEAR\nBorra todas las variables y cierra los archivos."},
{"CLNG", "CLNG(n)\nRedondea n a entero largo (LONG)."},
{"CLOSE", "CLOSE [[#]n [, [#]n]...]\nCierra los archivos indicados, o todos si no se dice ninguno."},
{"CLS", "CLS [0 | 1 | 2]\nBorra la pantalla. 0 todo, 1 la zona grafica (VIEW), 2 la de texto\n(VIEW PRINT)."},
{"COLOR", "COLOR [primer plano] [, fondo]\nTexto: COLOR 14, 1 (amarillo sobre azul). 0-15 colores, +16 parpadea.\nSCREEN 1: COLOR fondo, paleta. SCREEN 12 y 13: COLOR color."},
{"COMMON", "COMMON [SHARED] variable [, variable]...\nVariables comunes; con SHARED las ven todos los SUB y FUNCTION."},
{"CONST", "CONST nombre = valor [, nombre = valor]...\nDefine constantes. Ejemplo: CONST PI = 3.14159"},
{"CONTINUE", "CONTINUE FOR | CONTINUE DO | CONTINUE WHILE\nDeja esta vuelta del bucle y pasa a la siguiente."},
{"COS", "COS(angulo)\nCoseno de un angulo en radianes."},
{"COUNT", "COUNT(texto$, busca$)\nCuantas veces esta busca$ en el texto."},
{"CSNG", "CSNG(n)\nConvierte n a precision simple."},
{"CSRLIN", "CSRLIN\nFila en la que esta el cursor."},
{"CSTR$", "CSTR$(n)\nNumero a texto, sin el espacio que pone STR$."},
{"CVI", "CVI(t$) CVL(t$) CVS(t$) CVD(t$)\nConvierten texto de 2, 4, 4 u 8 bytes en numero (archivos RANDOM).\nVer MKI$."},
{"DATA", "DATA valor [, valor]...\nValores para READ. Ejemplo: DATA 10, 20, \"hola\""},
{"DATE$", "DATE$\nLa fecha, como \"mm-dd-aaaa\"."},
{"DATEISO$", "DATEISO$\nLa fecha de hoy como 2026-12-20 (asi se puede ordenar)."},
{"DECLARE", "DECLARE SUB nombre (parametros)\nDECLARE FUNCTION nombre (parametros)\nAnuncia un procedimiento (opcional en este QBASIC)."},
{"DEF", "DEF FNnombre[(parametros)] = expresion\nDefine una funcion de una linea. Tambien en varias lineas,\nterminando en END DEF. Ejemplo: DEF FNdoble(x) = x * 2"},
{"DEFINT", "DEFINT letras  (DEFLNG DEFSNG DEFDBL DEFSTR)\nTipo por defecto de las variables que empiezan por esas letras.\nEjemplo: DEFINT A-Z"},
{"DEG", "DEG(radianes)\nRadianes a grados: DEG(PI) es 180."},
{"DICCOUNT", "DICCOUNT(dic$)\nCuantas claves tiene el diccionario. Ver DICSET."},
{"DICDEL", "DICDEL dic$ [, clave$]\nQuita una clave del diccionario, o todas."},
{"DICGET", "DICGET(dic$, clave$ [, si_no])\nDICGET$(dic$, clave$ [, si_no$])\nEl valor de la clave, como numero o como texto. Si no esta: si_no,\no 0, o un texto vacio."},
{"DICHAS", "DICHAS(dic$, clave$)\n-1 si la clave esta en el diccionario, 0 si no."},
{"DICKEYS", "DICKEYS(dic$, a$())\nPone las claves en a$(1), a$(2)... y devuelve cuantas hay."},
{"DICSET", "DICSET dic$, clave$, valor\nGuarda un valor (numero o texto) con su clave en un diccionario.\nEjemplo: DICSET \"edad\", \"Ana\", 30: PRINT DICGET(\"edad\", \"Ana\")"},
{"DIM", "DIM [SHARED] variable[(tamano)] [AS tipo] [, ...]\nCrea variables y tablas. Tipos: INTEGER LONG SINGLE DOUBLE STRING\nSTRING * n o un TYPE. Ejemplo: DIM nombres$(1 TO 50)"},
{"DO", "DO [{WHILE | UNTIL} condicion]\n  instrucciones\nLOOP [{WHILE | UNTIL} condicion]\nRepite mientras (WHILE) o hasta que (UNTIL) se cumpla la condicion.\nEXIT DO sale del bucle."},
{"DRAW", "DRAW texto$\nDibuja con ordenes: U D L R E F G H n (mover), M x,y, B (sin pintar),\nN (volver), C color, S escala, A angulo, TA grados, P relleno,borde.\nEjemplo: DRAW \"C14 R50 D50 L50 U50\""},
{"ELSE", "Ver IF."},
{"ELSEIF", "Ver IF."},
{"END", "END\nTermina el programa. Tambien cierra bloques: END IF, END SUB,\nEND FUNCTION, END SELECT, END TYPE, END DEF."},
{"ENDSWITH", "ENDSWITH(texto$, final$)\n-1 si el texto acaba asi, 0 si no."},
{"EOF", "EOF(n)\nVerdadero (-1) si se ha llegado al final del archivo n."},
{"ERASE", "ERASE tabla [, tabla]...\nVacia una tabla (o libera una tabla dinamica)."},
{"ERL", "ERL\nNumero de linea donde ocurrio el ultimo error."},
{"ERR", "ERR\nCodigo del ultimo error. Ver ON ERROR."},
{"ERROR", "ERROR codigo\nProvoca un error a proposito."},
{"EXIT", "EXIT {DO | FOR | SUB | FUNCTION | DEF}\nSale del bucle o procedimiento."},
{"EXP", "EXP(n)\ne elevado a n."},
{"FIELD", "FIELD #n, ancho AS var$ [, ancho AS var$]...\nReparte el registro de un archivo RANDOM en campos. Usar con LSET,\nRSET, GET y PUT."},
{"FILEEXISTS", "FILEEXISTS(nombre$)\n-1 si el archivo existe, 0 si no."},
{"FILES", "FILES [\"patron\"]\nMuestra los archivos del disco. Ejemplo: FILES \"*.BAS\""},
{"FIX", "FIX(n)\nParte entera de n, sin redondear. FIX(-2.5) da -2."},
{"FLOOR", "FLOOR(n)\nEl entero de abajo: FLOOR(-1.2) es -2."},
{"FOR", "FOR variable = inicio TO fin [STEP paso]\n  instrucciones\nNEXT [variable]\nRepite contando. EXIT FOR sale antes.\nEjemplo: FOR i = 1 TO 10: PRINT i: NEXT i"},
{"FOR EACH", "FOR EACH variable IN lista()\n  instrucciones\nNEXT\nLa variable toma cada valor de la lista, del primero al ultimo."},
{"FORMAT$", "FORMAT$(valor, formato$)\nEl texto que escribiria PRINT USING.\nEjemplo: a$ = FORMAT$(1234.5, \"#,###.##\")   ' 1,234.50"},
{"FREEFILE", "FREEFILE\nEl primer numero de archivo libre."},
{"FUNCTION", "FUNCTION nombre [(parametros)] [STATIC]\n  ...\n  nombre = resultado\nEND FUNCTION\nDefine una funcion que devuelve un valor."},
{"GCD", "GCD(a, b)\nMaximo comun divisor: GCD(12, 18) es 6."},
{"GET", "GET [#]n [, registro] [, variable]\nLee un registro de un archivo RANDOM o BINARY.\nGET (x1,y1)-(x2,y2), tabla : guarda un trozo de la pantalla grafica."},
{"GOSUB", "GOSUB etiqueta\nSalta a una subrutina; RETURN vuelve."},
{"GOTO", "GOTO etiqueta\nSalta a otra linea."},
{"HEX$", "HEX$(n)\nEl numero en hexadecimal. HEX$(255) da \"FF\"."},
{"HYPOT", "HYPOT(x, y)\nRaiz de x^2 + y^2 (distancia): HYPOT(3, 4) es 5."},
{"IF", "IF condicion THEN instrucciones [ELSE instrucciones]\nIF condicion THEN\n  ...\n[ELSEIF condicion THEN\n  ...]\n[ELSE\n  ...]\nEND IF"},
{"IIF", "IIF(condicion, a, b)\na si se cumple, b si no. Con numeros o textos; solo calcula el que da."},
{"INDEXOF", "INDEXOF(lista(), valor)\nEn que sitio de la lista esta el valor. Si no esta, uno menos que\nel primer indice (0 en una lista que empieza en 1)."},
{"INKEY$", "INKEY$\nLa tecla pulsada, o \"\" si no hay ninguna. No espera.\nLas flechas y teclas F dan CHR$(0) + codigo."},
{"INPUT", "INPUT [;] [\"pregunta\" {; | ,}] variable [, variable]...\nPide datos por teclado. Con ; tras la pregunta se anade \"? \".\nINPUT #n, variables lee de un archivo."},
{"INPUT$", "INPUT$(n [, [#]archivo])\nLee n letras del teclado (sin mostrarlas) o de un archivo."},
{"INSTR", "INSTR([inicio,] texto$, buscado$)\nPosicion de buscado$ dentro de texto$, o 0."},
{"INSTRREV", "INSTRREV(texto$, busca$)\nPosicion del ultimo busca$ (0 = no esta)."},
{"INT", "INT(n)\nEl mayor entero que no pasa de n. INT(-2.5) da -3."},
{"ISNUMERIC", "ISNUMERIC(texto$)\n-1 si el texto es un numero, 0 si no."},
{"JOIN$", "JOIN$(lista() [, separador$])\nUne los valores de la lista en un texto. Lo contrario de SPLIT."},
{"KEY", "KEY(n) ON | OFF | STOP\nActiva la captura de una tecla para ON KEY(n) GOSUB.\nn: 1-10 F1-F10, 11 arriba, 12 izquierda, 13 derecha, 14 abajo."},
{"KILL", "KILL \"archivo\"\nBorra un archivo del disco."},
{"LANZAR", "LANZAR \"OTRO\"   (propio de Sistema IA \245)\nAbre OTRO.BAS en una ventana nueva de QBASIC y\neste programa sigue a la vez.\nCtrl+Tab pasa de una ventana a otra."},
{"LBOUND", "LBOUND(tabla [, dimension])\nPrimer indice de una tabla. Ver UBOUND."},
{"LCASE$", "LCASE$(texto$)\nEl texto en minusculas."},
{"LCM", "LCM(a, b)\nMinimo comun multiplo: LCM(4, 6) es 12."},
{"LEFT$", "LEFT$(texto$, n)\nLas n primeras letras."},
{"LEN", "LEN(texto$)  o  LEN(variable)\nLongitud del texto, o bytes que ocupa la variable."},
{"LET", "[LET] variable = expresion\nAsigna un valor (LET se puede omitir)."},
{"LINE", "LINE [[STEP](x1,y1)]-[STEP](x2,y2) [, [color] [, [B | BF] [, estilo]]]\nDibuja una linea; B un rectangulo, BF un rectangulo relleno.\nLINE INPUT [\"pregunta\";] var$ lee una linea entera."},
{"LOC", "LOC(n)\nPosicion actual en el archivo n."},
{"LOCATE", "LOCATE [fila] [, columna]\nColoca el cursor. Filas 1-25, columnas 1-80."},
{"LOF", "LOF(n)\nTamano en bytes del archivo n."},
{"LOG", "LOG(n)\nLogaritmo natural de n (n > 0)."},
{"LOG10", "LOG10(n)\nLogaritmo decimal de n."},
{"LOG2", "LOG2(n)\nLogaritmo en base 2 de n."},
{"LOOP", "Ver DO."},
{"LPAD$", "LPAD$(texto, n [, relleno$])\nAlarga el texto hasta n letras por la izquierda.\nEjemplo: PRINT LPAD$(7, 3, \"0\")   ' 007"},
{"LSET", "LSET var$ = texto$\nCopia el texto a la izquierda, rellenando con espacios. Ver RSET."},
{"LTRIM$", "LTRIM$(texto$)\nQuita los espacios de la izquierda."},
{"MAX", "MAX(a, b [, c]...)   MAX(lista())\nEl mayor."},
{"MID$", "MID$(texto$, inicio [, n])\nUn trozo del texto. Como instruccion, MID$(v$, inicio, n) = t$\ncambia ese trozo."},
{"MILLIS", "MILLIS\nMilisegundos: restando dos se mide cuanto tarda algo."},
{"MIN", "MIN(a, b [, c]...)   MIN(lista())\nEl menor."},
{"MKI$", "MKI$(n) MKL$(n) MKS$(n) MKD$(n)\nConvierten un numero en texto de 2, 4, 4 u 8 bytes. Ver CVI."},
{"MOD", "a MOD b\nResto de la division entera."},
{"NAME", "NAME \"viejo\" AS \"nuevo\"\nCambia el nombre de un archivo."},
{"NEXT", "Ver FOR."},
{"OCT$", "OCT$(n)\nEl numero en octal."},
{"ON", "ON ERROR GOTO etiqueta : rutina para los errores (RESUME vuelve).\nON n GOTO | GOSUB e1, e2... : salta segun el valor de n.\nON TIMER(segundos) GOSUB etiqueta : cada tantos segundos (TIMER ON).\nON KEY(n) GOSUB etiqueta : al pulsar una tecla (KEY(n) ON)."},
{"OPEN", "OPEN \"archivo\" FOR {INPUT|OUTPUT|APPEND|RANDOM|BINARY} AS #n [LEN=l]\nAbre un archivo. INPUT lee, OUTPUT crea, APPEND anade al final,\nRANDOM por registros, BINARY por bytes."},
{"OPTION", "OPTION BASE {0 | 1}\nPrimer indice de las tablas."},
{"ORELSE", "a ORELSE b\nComo OR, pero si a es verdadero no mira b."},
{"PAINT", "PAINT [STEP](x, y) [, color [, borde]]\nRellena una zona hasta el color del borde."},
{"PALETTE", "PALETTE [atributo, color]\nCambia el color real de un numero de color. Sin nada, los repone.\nSCREEN 12 y 13: color = azul*65536 + verde*256 + rojo (0-63)."},
{"PCOPY", "PCOPY origen, destino\nCopia una pagina de pantalla en otra (SCREEN 7, 8, 9)."},
{"PI", "PI\n3.141592653589793"},
{"PLAY", "PLAY texto$\nToca musica: notas A-G (# o + sube, - baja), O octava, < >,\nL duracion, T tempo, P pausa, MB de fondo, MF espera.\nEjemplo: PLAY \"T120 O3 C D E F G\""},
{"POINT", "POINT(x, y)\nColor del punto. POINT(n) da la posicion grafica actual."},
{"POS", "POS(0)\nColumna en la que esta el cursor."},
{"PRESET", "PRESET [STEP](x, y) [, color]\nComo PSET, pero de color de fondo si no se da color."},
{"PRINT", "PRINT [expresiones] [; | ,]\nEscribe en pantalla. ; junta, , salta a la siguiente columna de 14.\nPRINT USING formato$; valores  (# digitos, . decimales, $$ ** ^^^^)\nPRINT #n, ... escribe en un archivo. ? es lo mismo que PRINT."},
{"PSET", "PSET [STEP](x, y) [, color]\nPinta un punto."},
{"PUT", "PUT [#]n [, registro] [, variable] : escribe en un archivo.\nPUT (x, y), tabla [, PSET|PRESET|AND|OR|XOR] : pone en pantalla lo\nguardado con GET."},
{"RAD", "RAD(grados)\nGrados a radianes: SIN(RAD(90)) es 1."},
{"RANDINT", "RANDINT(a, b)\nEntero al azar entre a y b, los dos incluidos (ver RANDOMIZE)."},
{"RANDOMIZE", "RANDOMIZE [semilla]  (RANDOMIZE TIMER)\nCambia la serie de numeros de RND."},
{"READ", "READ variable [, variable]...\nLee valores de las lineas DATA. Ver RESTORE."},
{"READFILE$", "READFILE$(nombre$)\nEl contenido entero de un archivo."},
{"READLINES", "READLINES(nombre$, a$())\nPone cada linea del archivo en a$(1), a$(2)... y devuelve cuantas hay."},
{"REDIM", "REDIM [SHARED] tabla(tamano) [AS tipo]\nCambia el tamano de una tabla (se borra su contenido)."},
{"REM", "REM comentario   o   ' comentario\nTexto que no se ejecuta."},
{"REPEAT$", "REPEAT$(texto$, n)\nEl texto repetido n veces."},
{"REPLACE$", "REPLACE$(texto$, busca$, pone$)\nCambia todos los busca$ por pone$."},
{"RESTORE", "RESTORE [etiqueta]\nREAD vuelve a empezar desde el primer DATA (o desde la etiqueta)."},
{"RESUME", "RESUME [NEXT | etiqueta]\nTras un error: repite la instruccion, sigue con la siguiente (NEXT)\no salta a la etiqueta."},
{"RETURN", "RETURN\nVuelve de un GOSUB."},
{"REVERSE$", "REVERSE$(texto$)\nEl texto al reves."},
{"RIGHT$", "RIGHT$(texto$, n)\nLas n ultimas letras."},
{"RND", "RND\nNumero al azar entre 0 y 1. Dado: INT(RND * 6) + 1"},
{"ROUND", "ROUND(n [, decimales])\nRedondea; las mitades hacia fuera: ROUND(2.5) es 3."},
{"RPAD$", "RPAD$(texto, n [, relleno$])\nAlarga el texto hasta n letras por la derecha."},
{"RSET", "RSET var$ = texto$\nCopia el texto a la derecha, rellenando con espacios."},
{"RTRIM$", "RTRIM$(texto$)\nQuita los espacios de la derecha."},
{"RUN", "RUN\nEmpieza el programa de nuevo.\n\nRUN \"OTRO\"\nEjecuta el programa OTRO.BAS (en lugar de este)."},
{"SCREEN", "SCREEN modo\nModo de pantalla: 0 texto; 1 320x200 4 colores; 2 640x200 2;\n7 320x200 16; 8 640x200 16; 9 640x350 16; 11 640x480 2;\n12 640x480 16; 13 320x200 256 colores.\nSCREEN(fila, columna) da la letra que hay en ese sitio."},
{"SEEK", "SEEK #n, posicion\nPone la posicion del archivo. SEEK(n) la devuelve."},
{"SELECT", "SELECT CASE expresion\nCASE valor [, valor]  |  CASE a TO b  |  CASE IS > n\n  ...\nCASE ELSE\n  ...\nEND SELECT"},
{"SGN", "SGN(n)\n1 si n es positivo, -1 si es negativo, 0 si es cero."},
{"SHARED", "SHARED variable [, variable]...\nDentro de un SUB o FUNCTION, usa la variable del programa principal."},
{"SHELL", "SHELL \"OTRO\"\nEjecuta el programa OTRO.BAS y, cuando acaba,\nsigue con este (como llamar a otro programa).\n\nCHAIN \"OTRO\" hace lo mismo que RUN \"OTRO\"."},
{"SHUFFLE", "SHUFFLE lista()\nMezcla la lista al azar (ver RANDOMIZE)."},
{"SIN", "SIN(angulo)\nSeno de un angulo en radianes."},
{"SLEEP", "SLEEP [segundos]\nEspera esos segundos o hasta que se pulse una tecla."},
{"SORT", "SORT lista() [, otra()]... [, DESC]\nOrdena de menor a mayor (DESC: de mayor a menor). Las otras listas\nse mueven igual que la primera."},
{"SOUND", "SOUND frecuencia, duracion\nUn sonido. La duracion va en pulsos de reloj (18,2 por segundo)."},
{"SPACE$", "SPACE$(n)\nUn texto de n espacios."},
{"SPC", "SPC(n)\nEn PRINT, escribe n espacios."},
{"SPLIT", "SPLIT(texto$, separador$, a$())\nParte el texto en a$(1), a$(2)... y devuelve cuantas partes hay.\nCon separador vacio, letra a letra."},
{"SQR", "SQR(n)\nRaiz cuadrada."},
{"STARTSWITH", "STARTSWITH(texto$, principio$)\n-1 si el texto empieza asi, 0 si no."},
{"STATIC", "STATIC variable [, variable]...\nVariables de un SUB o FUNCTION que conservan su valor entre llamadas."},
{"STEP", "Ver FOR, y en graficos: coordenadas relativas al ultimo punto."},
{"STOP", "STOP\nDetiene el programa."},
{"STR$", "STR$(n)\nEl numero como texto (con un espacio delante si es positivo)."},
{"STRING$", "STRING$(n, letra)\nUn texto con n veces esa letra. STRING$(5, \"*\") da \"*****\"."},
{"SUB", "SUB nombre [(parametros)] [STATIC]\n  ...\nEND SUB\nDefine un procedimiento. Se llama con: nombre argumentos."},
{"SUM", "SUM(lista())\nSuma de los numeros de una lista."},
{"SWAP", "SWAP a, b\nIntercambia el valor de dos variables."},
{"SYSTEM", "SYSTEM\nTermina el programa."},
{"TAB", "TAB(columna)\nEn PRINT, salta a esa columna."},
{"TAN", "TAN(angulo)\nTangente de un angulo en radianes."},
{"TIME$", "TIME$\nLa hora, como \"hh:mm:ss\"."},
{"TIMER", "TIMER\nSegundos desde medianoche. Ver ON TIMER."},
{"TRIM$", "TRIM$(texto$)\nQuita los espacios de los dos lados."},
{"TRUE", "TRUE, FALSE\nValen -1 y 0."},
{"TYPE", "TYPE nombre\n  campo AS tipo\n  ...\nEND TYPE\nDefine un registro. Ejemplo: DIM p AS Persona : p.edad = 30"},
{"UBOUND", "UBOUND(tabla [, dimension])\nUltimo indice de una tabla."},
{"UCASE$", "UCASE$(texto$)\nEl texto en mayusculas."},
{"VAL", "VAL(texto$)\nEl numero que hay al principio del texto. VAL(\"12abc\") da 12."},
{"VIEW", "VIEW [[SCREEN] (x1,y1)-(x2,y2) [, color [, borde]]]\nLimita el dibujo a un rectangulo.\nVIEW PRINT fila1 TO fila2 limita el texto a esas filas."},
{"WEND", "Ver WHILE."},
{"WHILE", "WHILE condicion\n  instrucciones\nWEND\nRepite mientras se cumpla la condicion."},
{"WIDTH", "WIDTH columnas [, filas]\nAnchura de la pantalla de texto (40 u 80; 25, 43 o 50 filas)."},
{"WINDOW", "WINDOW [[SCREEN] (x1,y1)-(x2,y2)]\nCoordenadas propias para los graficos (sin SCREEN, y crece hacia arriba)."},
{"WRITE", "WRITE [#n,] expresiones\nEscribe separando con comas y los textos entre comillas."},
{"WRITEFILE", "WRITEFILE nombre$, texto$\nEscribe el archivo entero; si existia, lo cambia."},
{0, 0}};
static const char *help_for(const char *w) {
	for (int i = 0; AYUDA[i][0]; i++) if (scmp(AYUDA[i][0], w) == 0) return AYUDA[i][1];
	/* families that share one page */
	if (!scmp(w, "CVL") || !scmp(w, "CVS") || !scmp(w, "CVD")) return help_for("CVI");
	if (!scmp(w, "MKL$") || !scmp(w, "MKS$") || !scmp(w, "MKD$")) return help_for("MKI$");
	if (!scmp(w, "DEFLNG") || !scmp(w, "DEFSNG") || !scmp(w, "DEFDBL") || !scmp(w, "DEFSTR")) return help_for("DEFINT");
	if (!scmp(w, "THEN")) return help_for("IF");
	if (!scmp(w, "TO") || !scmp(w, "STEP")) return help_for("FOR");
	if (!scmp(w, "UNTIL")) return help_for("DO");
	if (!scmp(w, "DICGET$")) return help_for("DICGET");
	if (!scmp(w, "FALSE")) return help_for("TRUE");
	if (!scmp(w, "EACH") || !scmp(w, "IN")) return help_for("FOR EACH");
	if (!scmp(w, "USING")) return help_for("PRINT");
	return 0;
}
static void help_index(void) {
	int n = 0; while (AYUDA[n][0]) n++;
	int sel = 0;
	for (;;) {
		frame(2, 2, 76, 21, A_BOX, "Ayuda: \xa1ndice de palabras");
		int per = 5, rows = 16, first = (sel / (per * rows)) * per * rows;
		for (int i = 0; i < per * rows && first + i < n; i++) {
			int idx = first + i, x = 4 + (i / rows) * 14, y = 4 + i % rows;
			puts_at(x, y, AYUDA[idx][0], idx == sel ? 0x07 : A_BOX);
		}
		puts_at(4, 21, "Flechas = elegir   Intro = ver   Esc = volver", A_BOX);
		ide_show();
		int k = ide_key();
		if (k == QM_CLICK) {      /* a word: chosen, or shown if it already was; out of the box: back */
			if (!in_box(2, 2, 76, 21) || ms_cy == 21) return;
			int c = (ms_cx - 4) / 14, r = ms_cy - 4, idx = first + c * rows + r;
			if (ms_cx < 4 || c >= per || r < 0 || r >= rows || idx >= n) continue;
			if (idx != sel) { sel = idx; continue; }
			k = 13;
		}
		if (k == QM_WUP) k = 0x148; else if (k == QM_WDOWN) k = 0x150;
		if (k == 27) return;
		if (k == 0x148 && sel > 0) sel--; else if (k == 0x150 && sel + 1 < n) sel++;
		else if (k == 0x14B && sel >= 16) sel -= 16; else if (k == 0x14D && sel + 16 < n) sel += 16;
		else if (k == 13) {
			const char *h = AYUDA[sel][1];
			frame(4, 3, 72, 19, A_BOX, AYUDA[sel][0]);
			int row = 0, col = 0;
			for (const char *p = h; *p && row < 15; p++) { if (*p == '\n') { row++; col = 0; continue; } if (col < 66) put(7 + col, 5 + row, (uint8_t)*p, A_BOX); col++; }
			puts_at(7, 20, "Esc = volver al \xa1ndice", A_BOX);
			ide_show();
			for (;;) { int q = ide_key(); if (q == 27 || q == 13 || q == QM_CLICK) break; }
		}
		else if (k >= 'A' && k <= 'z') { for (int i = 0; i < n; i++) if (up(AYUDA[i][0][0]) == up(k)) { sel = i; break; } }
	}
}

/* ---- The guide (2026-12-13): IA/Programacion/qbasic_guia.txt, UTF-8, its chapters on lines starting "# ".
 * First the list of chapters, then the text with arrows, pages, the wheel or the mouse. ---- */
static int utf8_437(const uint8_t **p) {
	const uint8_t *s = *p; uint32_t c = *s++;
	if (c >= 0xC0 && (*s & 0xC0) == 0x80) {
		if (c < 0xE0) { c = (c & 31) << 6 | (*s++ & 63); }
		else if (c < 0xF0 && (s[1] & 0xC0) == 0x80) { c = (c & 15) << 12 | (s[0] & 63) << 6 | (s[1] & 63); s += 2; }
		else { while ((*s & 0xC0) == 0x80) s++; c = '?'; }
	}
	*p = s;
	if (c < 128) return (int)c;
	static const uint16_t from[] = {0xE1, 0xE9, 0xED, 0xF3, 0xFA, 0xF1, 0xD1, 0xFC, 0xDC, 0xBF, 0xA1, 0xAB, 0xBB, 0xC9, 0xC7, 0xE7, 0xE0, 0xE8, 0xBA, 0xAA, 0xC1, 0xCD, 0xD3, 0xDA, 0x2014, 0x2013, 0x2026, 0x201C, 0x201D};
	static const uint8_t to[] = {0xA0, 0x82, 0xA1, 0xA2, 0xA3, 0xA4, 0xA5, 0x81, 0x9A, 0xA8, 0xAD, 0xAE, 0xAF, 0x90, 0x80, 0x87, 0x85, 0x8A, 0xA7, 0xA6, 'A', 'I', 'O', 'U', '-', '-', '.', '"', '"'};
	for (unsigned i = 0; i < sizeof to; i++) if (from[i] == c) return to[i];
	return '?';
}
static void guide_view(void) {
	uint8_t *raw = 0; uint64_t rn = 0;
	if (!IH->load || !IH->load("IA/Programacion/qbasic_guia.txt", &raw, &rn)) { msg_box("Gu\xa1" "a de QBASIC", "No encuentro IA/Programacion/qbasic_guia.txt", 0); return; }
	{	/* 2026-12-20: its second part (the new functions) after it */
		uint8_t *r2 = 0; uint64_t n2 = 0;
		if (IH->load("IA/Programacion/qbasic_guia2.txt", &r2, &n2)) {
			uint8_t *b = ide_alloc(rn + n2 + 2);
			if (b) { mcpy(b, raw, rn); b[rn] = '\n'; mcpy(b + rn + 1, r2, n2); ide_free(raw, rn + 1); raw = b; rn += n2 + 1; }
			ide_free(r2, n2 + 1);
		}
	}
	/* lines of at most 76 letters, CP437 */
	int cap = (int)(rn / 20) + 64, n = 0; int32_t *ls = ide_alloc((uint64_t)cap * 4); char *t = ide_alloc(rn + (uint64_t)cap + 16);
	int ch[64], nch = 0; uint64_t tn = 0;
	if (!ls || !t) { ide_free(raw, rn + 1); ide_free(ls, (uint64_t)cap * 4); ide_free(t, rn + (uint64_t)cap + 16); return; }
	const uint8_t *p = raw, *e = raw + rn;
	while (p < e && n < cap) {
		ls[n] = (int32_t)tn; int col = 0;
		while (p < e && *p != '\n') { if (*p == '\r') { p++; continue; } if (col == 76) break; t[tn++] = (char)utf8_437(&p); col++; }
		if (p < e && *p == '\n') p++;
		t[tn++] = 0;
		if (t[ls[n]] == '#' && t[ls[n] + 1] == ' ' && nch < 64) ch[nch++] = n;
		n++;
	}
	ide_free(raw, rn + 1);
	int sel = 0, cf = 0, top = -1;      /* top < 0: the list of chapters */
	ms_hover = 1;
	for (;;) {
		if (top < 0) {
			frame(2, 1, 76, 23, A_BOX, "Gu\xa1" "a de QBASIC: cap\xa1tulos");
			if (sel < cf) cf = sel; if (sel > cf + 18) cf = sel - 18;      /* the first one shown: more than fit (2026-12-20) */
			for (int i = cf; i < nch && i < cf + 19; i++) { fill(4, 3 + i - cf, 72, 1, ' ', i == sel ? 0x07 : A_BOX); puts_at(5, 3 + i - cf, t + ls[ch[i]] + 2, i == sel ? 0x07 : A_BOX); }
			puts_at(5, 22, "Clic o Intro = leer    Esc = volver", A_BOX);
		} else {
			frame(0, 1, 80, 23, A_BOX, "Gu\xa1" "a de QBASIC");
			for (int r = 0; r < 20 && top + r < n; r++) { const char *l = t + ls[top + r]; int a = l[0] == '#' ? 0x0F | (A_BOX & 0xF0) : A_BOX; puts_at(2, 2 + r, l[0] == '#' ? l + 2 : l, a); }
			puts_at(2, 23, " Flechas, RePag, AvPag, rueda    Esc = cap\xa1tulos ", A_BOX);
		}
		ide_show();
		int k = ide_key();
		if (top < 0) {
			if (k == 27) break;
			if (k == QM_MOVE || k == QM_CLICK) { int i = ms_cy - 3 + cf; if (ms_cx >= 4 && ms_cx < 76 && ms_cy >= 3 && i < nch && ms_cy < 22) { sel = i; if (k == QM_CLICK) top = ch[sel]; } else if (k == QM_CLICK && !in_box(2, 1, 76, 23)) break; continue; }
			if (k == 0x148 && sel > 0) sel--; else if (k == 0x150 && sel + 1 < nch) sel++;
			else if (k == QM_WUP && sel > 0) sel--; else if (k == QM_WDOWN && sel + 1 < nch) sel++;
			else if (k == 13 && nch) top = ch[sel];
		} else {
			int last = n > 20 ? n - 20 : 0;
			if (k == 27 || (k == QM_CLICK && !in_box(0, 1, 80, 23))) { top = -1; continue; }
			if (k == 0x148 || k == QM_WUP) top -= k == QM_WUP ? 3 : 1; else if (k == 0x150 || k == QM_WDOWN) top += k == QM_WDOWN ? 3 : 1;
			else if (k == 0x149) top -= 19; else if (k == 0x151 || k == ' ') top += 19; else if (k == 0x147) top = 0; else if (k == 0x14F) top = last;
			if (top > last) top = last; if (top < 0) top = 0;
			for (int i = 0; i < nch; i++) if (ch[i] <= top) sel = i;
		}
	}
	ms_hover = 0;
	ide_free(ls, (uint64_t)cap * 4); ide_free(t, rn + (uint64_t)cap + 16);
}
