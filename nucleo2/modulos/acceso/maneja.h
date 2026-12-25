/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* MANEJA (2026-12-23, user: "hay un programa que saluda al usuario invidente y le pregunta que quiere hacer, encender
 * la ia, escribir un texto, calcular cosas, leer un libro... tanto el programa como la ia han de manejar el portatil,
 * abrir programas, leer, explicar, calcular, escribir, guardar"): what the voice mode does by itself, with no AI.
 * Only decisions are here; the hands (voice, disk, keys, opening) are the s_... functions of acceso.c, so all of
 * this is tried on the Lenovo with typed sentences (scratch host, 2026-12-23). Texts in UTF-8. */
#ifndef MANEJA_H
#define MANEJA_H
/* The hands. */
static void s_di(const char *t);                                /* says it; returns at once */
static void s_frase(const char *wav, const char *t);            /* the recorded one, or t with the voice */
static void s_calla(void);
static void s_repite(void);
static void s_tono(u32 hz);                                     /* a short beep: "done, go on" */
static void s_abre(const char *word, const char *args);         /* closes what is open first */
static void s_cierra(void);                                     /* back to Inicio */
static int s_dentro(void);                                      /* a program (or the lamas) has the screen */
static void s_teclas(const char *t);                            /* typed into the program that is open */
static void s_tecla(u32 code, u32 times);                       /* a PS/2 key, 0x100 = with E0 */
static u32 s_lista(char (*names)[96], u32 most, int solo_docs); /* files that can be read; names in UTF-8 */
static int s_existe(const char *name);
static int s_guarda(const char *name, const char *t, u32 n);
static int s_libro(u32 orden);                                  /* an order for the open book; 0 = none is open */
static int s_leyendo(void);
static void s_hora(void); static void s_fecha(void); static void s_volumen(int up);
static void s_apaga(void);
static int s_ia_puesta(void); static int s_ia_hay(void);
static void s_ia_enciende(void); static void s_ia_apaga(void);
static void s_pregunta(const char *t);                          /* for the AI: it is woken if it sleeps */
static u64 s_ms(void);

enum { M_NADA, M_TEXTO, M_NOMBRE, M_SUSTITUYE, M_SALE, M_BORRA, M_ELIGE, M_APAGA, M_IA };
static u32 modo, modo_boton;      /* modo_boton: one sentence per press of the button, as until now */
static u64 entendido; static u32 fallos;   /* the last thing understood; what was not, since then */
static u32 nombrado;              /* the AI was called by her name (lucia.h): what is no order is a question for her */
static u32 habla;                 /* who is speaking: 0 Tomás, 1 Lucía (lucia.h) */
static char pendiente[256];       /* the question that waits for "¿la enciendo?" */

static u32 m_len(const char *s) { u32 n = 0; while (s[n]) n++; return n; }
static u32 m_cat(char *o, u32 n, u32 cap, const char *s) { while (*s && n + 1 < cap) o[n++] = *s++; o[n] = 0; return n; }
static u32 m_num(char *o, u32 n, u32 cap, u32 v) { char b[12]; u32 k = 0; do b[k++] = (char)('0' + v % 10); while (v /= 10); while (k && n + 1 < cap) o[n++] = b[--k]; o[n] = 0; return n; }

/* ---- Words ---- */
static void plain(const char *s, char *o, u32 cap) {   /* UTF-8 to lower-case letters without accents, one space */
	u32 n = 0; int sp = 1;
	for (const u8 *u = (const u8 *)s; *u && n + 1 < cap; u++) {
		u8 c = *u;
		if (c == 0xc3 && u[1]) {
			u8 d = *++u; const char *m = "aaaaaaaceeeeiiiidnooooo/ouuuuyty";   /* 0x80..0x9f and 0xa0..0xbf the same */
			c = (u8)m[d & 31];
		} else if (c >= 0x80) { while ((u[1] & 0xc0) == 0x80) u++; c = ' '; }
		if (c >= 'A' && c <= 'Z') c = (u8)(c + 32);
		if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) c = ' ';
		if (c == ' ') { if (!sp) { o[n++] = ' '; sp = 1; } continue; }
		o[n++] = (char)c; sp = 0;
	}
	while (n && o[n - 1] == ' ') n--;
	o[n] = 0;
}
/* How alike two short texts are: 100 = the same, by the letters to change (Levenshtein). */
static u32 alike(const char *a, const char *b) {
	u32 la = m_len(a), lb = m_len(b); if (la > 63) la = 63; if (lb > 63) lb = 63;
	u32 row[64], prev;
	for (u32 j = 0; j <= lb; j++) row[j] = j;
	for (u32 i = 1; i <= la; i++) {
		prev = row[0]; row[0] = i;
		for (u32 j = 1; j <= lb; j++) {
			u32 t = row[j], c = prev + (a[i - 1] != b[j - 1]);
			if (row[j] + 1 < c) c = row[j] + 1;
			if (row[j - 1] + 1 < c) c = row[j - 1] + 1;
			row[j] = c; prev = t;
		}
	}
	u32 m = la > lb ? la : lb; return m ? 100 - row[lb] * 100 / m : 100;
}
static int has_words(const char *t, const char *w) {   /* w appears in t as whole words */
	u32 lw = m_len(w);
	for (const char *p = t; *p; p++) {
		if (p != t && p[-1] != ' ') continue;
		u32 i = 0; while (i < lw && p[i] == w[i]) i++;
		if (i == lw && (p[i] == 0 || p[i] == ' ')) return 1;
	}
	return 0;
}
static const char *after(const char *t, const char *w) {   /* t begins with the word(s) w: what follows, else 0 */
	while (*w && *t == *w) { t++; w++; } if (*w || (*t && *t != ' ')) return 0; while (*t == ' ') t++; return t;
}
static const char *no_article(const char *t) {
	static const char A[][6] = {"el", "la", "los", "las", "un", "una", "mi", "al", "del", "de"}; const char *q;
	for (u32 i = 0; i < sizeof A / sizeof A[0]; i++) if ((q = after(t, A[i])) && *q) return q;
	return t;
}

/* ---- The orders ---- */
enum { O_NADA, O_IA, O_IANO, O_AYUDA, O_PARA, O_REPITE, O_HORA, O_FECHA, O_SUBE, O_BAJA, O_APAGA, O_SI, O_NO, O_ADIOS,
	O_ESCRIBE, O_CALCULA, O_LEE, O_DOCS, O_CIERRA, O_PROGRAMAS, O_DONDE,
	/* a book */ O_SIGUE, O_ATRAS, O_ADELANTE, O_PATRAS, O_PADELANTE, O_LENTO, O_RAPIDO, O_VOZ, O_INICIO,
	/* dictating */ T_LEE, T_BORRA, T_TODO, T_PUNTO, T_GUARDA, T_FIN, T_AYUDA,
	/* the keys of a program */ K_INTRO, K_ARRIBA, K_ABAJO, K_IZQ, K_DER, K_TAB, K_ESPACIO, K_BORRA };
struct Orden { u32 o; const char *w; };
static const struct Orden GENERAL[] = {
	{O_IA, "enciende la inteligencia artificial"}, {O_IA, "encender la inteligencia artificial"}, {O_IA, "despierta a la inteligencia artificial"},
	{O_IA, "enciende la ia"}, {O_IA, "encender la ia"}, {O_IA, "despierta la ia"}, {O_IA, "llama a la inteligencia artificial"},
	{O_IA, "quiero hablar con la inteligencia artificial"}, {O_IA, "la inteligencia artificial"}, {O_IA, "inteligencia artificial"},
	{O_IA, "enciende a lucia"}, {O_IA, "despierta a lucia"}, {O_IA, "llama a lucia"}, {O_IA, "quiero hablar con lucia"}, {O_IANO, "apaga a lucia"}, {O_IANO, "apagate"},
	{O_IANO, "apaga la inteligencia artificial"}, {O_IANO, "apaga la ia"}, {O_IANO, "quita la inteligencia artificial"},
	{O_AYUDA, "ayuda"}, {O_AYUDA, "ayudame"}, {O_AYUDA, "que puedo decir"}, {O_AYUDA, "que puedo hacer"}, {O_AYUDA, "que sabes hacer"}, {O_AYUDA, "opciones"},
	{O_PARA, "para"}, {O_PARA, "pausa"}, {O_PARA, "calla"}, {O_PARA, "callate"}, {O_PARA, "silencio"}, {O_PARA, "basta"}, {O_PARA, "stop"}, {O_PARA, "para de leer"}, {O_PARA, "deja de leer"},
	{O_REPITE, "repite"}, {O_REPITE, "repitelo"}, {O_REPITE, "otra vez"}, {O_REPITE, "que has dicho"},
	{O_HORA, "que hora es"}, {O_HORA, "dime la hora"}, {O_HORA, "la hora"}, {O_HORA, "que horas son"},
	{O_FECHA, "que dia es hoy"}, {O_FECHA, "que dia es"}, {O_FECHA, "la fecha"}, {O_FECHA, "a que estamos hoy"},
	{O_SUBE, "sube el volumen"}, {O_SUBE, "sube volumen"}, {O_SUBE, "mas alto"}, {O_SUBE, "habla mas alto"},
	{O_BAJA, "baja el volumen"}, {O_BAJA, "baja volumen"}, {O_BAJA, "mas bajo"}, {O_BAJA, "habla mas bajo"},
	{O_APAGA, "apaga el ordenador"}, {O_APAGA, "apaga el portatil"}, {O_APAGA, "apaga el sistema"}, {O_APAGA, "apaga el equipo"}, {O_APAGA, "apagar"},
	{O_SI, "si"}, {O_SI, "vale"}, {O_SI, "claro"}, {O_SI, "si por favor"}, {O_SI, "de acuerdo"}, {O_NO, "no"}, {O_NO, "no gracias"}, {O_NO, "cancela"},
	{O_ADIOS, "adios"}, {O_ADIOS, "hasta luego"}, {O_ADIOS, "gracias"},
	{O_ESCRIBE, "escribir"}, {O_ESCRIBE, "escribir un texto"}, {O_ESCRIBE, "escribe un texto"}, {O_ESCRIBE, "quiero escribir"}, {O_ESCRIBE, "quiero escribir un texto"},
	{O_ESCRIBE, "escribir una carta"}, {O_ESCRIBE, "quiero escribir una carta"}, {O_ESCRIBE, "escribe una carta"}, {O_ESCRIBE, "dictar"}, {O_ESCRIBE, "quiero dictar"}, {O_ESCRIBE, "toma nota"}, {O_ESCRIBE, "un texto"},
	{O_CALCULA, "calcular"}, {O_CALCULA, "quiero calcular"}, {O_CALCULA, "calcular cosas"}, {O_CALCULA, "hacer cuentas"}, {O_CALCULA, "una cuenta"}, {O_CALCULA, "hacer una cuenta"},
	{O_LEE, "leer un libro"}, {O_LEE, "lee un libro"}, {O_LEE, "leeme un libro"}, {O_LEE, "quiero leer"}, {O_LEE, "quiero leer un libro"}, {O_LEE, "leer"}, {O_LEE, "que libros tengo"}, {O_LEE, "que libros hay"}, {O_LEE, "libros"}, {O_LEE, "un libro"},
	{O_DOCS, "que documentos tengo"}, {O_DOCS, "que textos tengo"}, {O_DOCS, "leer un documento"}, {O_DOCS, "lee un documento"}, {O_DOCS, "documentos"}, {O_DOCS, "mis documentos"}, {O_DOCS, "leer un texto"},
	{O_CIERRA, "cierra"}, {O_CIERRA, "cierralo"}, {O_CIERRA, "cierra el programa"}, {O_CIERRA, "cierra el libro"}, {O_CIERRA, "salir"}, {O_CIERRA, "sal del programa"}, {O_CIERRA, "vuelve al inicio"}, {O_CIERRA, "volver al inicio"},
	{O_PROGRAMAS, "que programas hay"}, {O_PROGRAMAS, "que programas tengo"}, {O_PROGRAMAS, "programas"}, {O_PROGRAMAS, "abrir un programa"}, {O_PROGRAMAS, "abre un programa"}, {O_PROGRAMAS, "un programa"},
	{O_DONDE, "donde estoy"}, {O_DONDE, "que hay abierto"}, {O_DONDE, "que programa hay abierto"}};
static const struct Orden LIBRO[] = {
	{O_SIGUE, "sigue"}, {O_SIGUE, "continua"}, {O_SIGUE, "sigue leyendo"}, {O_SIGUE, "continua leyendo"}, {O_SIGUE, "lee"}, {O_ATRAS, "atras"}, {O_ATRAS, "frase anterior"}, {O_ATRAS, "vuelve atras"},
	{O_ADELANTE, "adelante"}, {O_ADELANTE, "frase siguiente"}, {O_ADELANTE, "siguiente"}, {O_PATRAS, "parrafo anterior"}, {O_PADELANTE, "parrafo siguiente"}, {O_PADELANTE, "siguiente parrafo"},
	{O_LENTO, "mas despacio"}, {O_LENTO, "mas lento"}, {O_LENTO, "despacio"}, {O_RAPIDO, "mas deprisa"}, {O_RAPIDO, "mas rapido"}, {O_RAPIDO, "deprisa"}, {O_VOZ, "cambia la voz"}, {O_VOZ, "otra voz"},
	{O_INICIO, "desde el principio"}, {O_INICIO, "vuelve al principio"}, {O_INICIO, "empieza de nuevo"}};
static const struct Orden DICTADO[] = {
	{T_LEE, "lee"}, {T_LEE, "leelo"}, {T_LEE, "leemelo"}, {T_LEE, "lee el texto"}, {T_LEE, "leeme el texto"}, {T_BORRA, "borra"}, {T_BORRA, "borralo"}, {T_BORRA, "borra la ultima frase"}, {T_BORRA, "borra la frase"},
	{T_TODO, "borra todo"}, {T_TODO, "borralo todo"}, {T_PUNTO, "punto y aparte"}, {T_PUNTO, "nueva linea"}, {T_PUNTO, "nuevo parrafo"},
	{T_GUARDA, "guarda"}, {T_GUARDA, "guardar"}, {T_GUARDA, "guardalo"}, {T_GUARDA, "guarda el texto"}, {T_FIN, "termina"}, {T_FIN, "terminar"}, {T_FIN, "he terminado"}, {T_FIN, "salir"}, {T_AYUDA, "ayuda"}, {O_PARA, "para"}, {O_PARA, "calla"}};
static const struct Orden TECLA[] = {
	{K_INTRO, "intro"}, {K_INTRO, "aceptar"}, {K_INTRO, "acepta"}, {K_INTRO, "entra"}, {K_ARRIBA, "arriba"}, {K_ARRIBA, "sube"}, {K_ABAJO, "abajo"}, {K_ABAJO, "baja"}, {K_IZQ, "izquierda"}, {K_DER, "derecha"},
	{K_TAB, "tabulador"}, {K_TAB, "siguiente"}, {K_ESPACIO, "espacio"}, {K_BORRA, "borra"}, {K_BORRA, "borra una letra"}};
/* exact: the sentence itself must be the order (while dictating, "lee" inside a sentence is text). */
static u32 order_in(const char *t, const struct Orden *T, u32 many, int exact) {
	u32 best = O_NADA, score = 0, n = m_len(t);
	for (u32 i = 0; i < many; i++) {
		u32 s = alike(t, T[i].w), lw = m_len(T[i].w);
		u32 need = exact ? (lw <= 5 ? 100 : 85) : lw <= 4 ? 75 : lw <= 8 ? 80 : 74;
		if (!exact && lw >= 6 && n > lw && n <= lw + 14 && has_words(t, T[i].w)) s = 80 + lw / 4;   /* "por favor, que hora es" */
		if (s >= need && s > score) { score = s; best = T[i].o; }
	}
	return best;
}
#define ORDER(t, T, e) order_in(t, T, sizeof T / sizeof T[0], e)

/* ---- The programs, by the names people say ---- */
static const struct Prog { char n[20], word[10], args[42], dicho[28]; } PROG[] = {
	{"calculadora", "calc", "lama", "la calculadora"}, {"editor de texto", "editor", "lama", "el editor de texto"}, {"editor", "editor", "lama", "el editor de texto"},
	{"hoja de calculo", "hoja", "lama", "la hoja de cálculo"}, {"hoja", "hoja", "lama", "la hoja de cálculo"}, {"agenda", "agenda", "lama", "la agenda"}, {"lector de libros", "libro", "lama", "el lector de libros"},
	{"navegador", "linux", "wk5 https://html.duckduckgo.com/html/", "el navegador"}, {"internet", "linux", "wk5 https://html.duckduckgo.com/html/", "el navegador"},
	{"explorador", "archivos", "lama", "el explorador de archivos"}, {"archivos", "archivos", "lama", "el explorador de archivos"}, {"imagenes", "imagenes", "", "las imágenes"}, {"fotos", "imagenes", "", "las imágenes"},
	{"videos", "video", "lama", "los vídeos"}, {"video", "video", "lama", "los vídeos"}, {"musica", "audio", "lama", "la música"}, {"audio", "audio", "lama", "la música"}, {"sonido", "audio", "control", "los ajustes de sonido"},
	{"herramientas", "herram", "lama", "las herramientas"}, {"qbasic", "qbasic", "lama", "Cu Béisic"}, {"basic", "qbasic", "lama", "Cu Béisic"}, {"damas", "damas", "lama", "las damas"}, {"ajedrez", "ajedrez", "lama", "el ajedrez"},
	{"cuatro en raya", "cuatro", "lama", "el cuatro en raya"}, {"bloques", "bloques", "lama", "los bloques"}, {"tribus", "cartas", "lama", "las cartas"}, {"cartas", "cartas", "lama", "las cartas"},
	{"conexion wifi", "sistema", "wifi", "la wifi"}, {"wifi", "sistema", "wifi", "la wifi"}, {"configuracion", "sistema", "control", "la configuración"}, {"menu", "lamas", "", "el menú"}, {"lamas", "lamas", "", "el menú"}};
#define PROGS (sizeof PROG / sizeof PROG[0])
static int abierto = -1;           /* the program opened by voice */
static int program_of(const char *t) {   /* t = what comes after "abre", without its article */
	int best = -1; u32 score = 0;
	for (u32 i = 0; i < PROGS; i++) { u32 s = alike(t, PROG[i].n); if (m_len(t) > m_len(PROG[i].n) && has_words(t, PROG[i].n)) s = 90; if (s >= 72 && s > score) { score = s; best = (int)i; } }
	return best;
}
static const char *open_what(const char *p) {   /* "abre la calculadora", "quiero abrir el editor": the name, or 0 */
	static const char V[][16] = {"quiero abrir", "puedes abrir", "abre me", "abreme", "abre", "abrir", "abri", "abra", "pon", "ponme", "inicia", "ejecuta"}; const char *q;
	for (u32 i = 0; i < sizeof V / sizeof V[0]; i++) if ((q = after(p, V[i])) && *q) return no_article(q);
	return 0;
}
static void open_program(int i) {
	char t[120]; u32 n = m_cat(t, 0, sizeof t, "Abro "); n = m_cat(t, n, sizeof t, PROG[i].dicho); m_cat(t, n, sizeof t, habla ? ". Para salir, di: Lucía, cierra." : ". Para salir, di: Tomás, cierra.");
	s_di(t); abierto = i; s_abre(PROG[i].word, PROG[i].args);
}

/* ---- Books and documents ---- */
static char BOOK[256][96]; static u32 nbook, first, solo;
static void book_name(const char *f, char *o, u32 cap) {   /* "Libros/El_Quijote.epub" -> "El Quijote" */
	const char *b = f, *dot = 0; for (const char *p = f; *p; p++) if (*p == '/') b = p + 1;
	for (const char *p = b; *p; p++) if (*p == '.' && p != b) dot = p;
	u32 n = 0; for (; *b && b != dot && n + 1 < cap; b++) o[n++] = *b == '_' || *b == '-' ? ' ' : *b; o[n] = 0;
}
static void books_say(int docs) {
	solo = docs; nbook = s_lista(BOOK, 256, docs);
	if (first >= nbook) first = 0;
	static char t[1200]; u32 n = 0;
	if (!nbook) { modo = M_NADA; s_di(docs ? "No tienes ningún documento guardado. Si quieres escribir uno, di: Tomás, escribir un texto." : "No hay ningún libro en este ordenador."); return; }
	if (!first) { n = m_cat(t, n, sizeof t, "Tienes "); if (nbook == 1) n = m_cat(t, n, sizeof t, docs ? "un documento" : "un libro"); else { n = m_num(t, n, sizeof t, nbook); n = m_cat(t, n, sizeof t, docs ? " documentos" : " para leer"); } n = m_cat(t, n, sizeof t, ".\n"); }
	u32 to = first + 6 < nbook ? first + 6 : nbook;
	for (u32 i = first; i < to; i++) { char b[96]; book_name(BOOK[i], b, sizeof b); n = m_num(t, n, sizeof t, i + 1); n = m_cat(t, n, sizeof t, ": "); n = m_cat(t, n, sizeof t, b); n = m_cat(t, n, sizeof t, ".\n"); }
	n = m_cat(t, n, sizeof t, to < nbook ? "Dime el número o el nombre. O di: más, y sigo con la lista." : "Dime el número o el nombre.");
	modo = M_ELIGE; s_di(t);
}
static void book_open(u32 i) {
	char b[96], t[220]; book_name(BOOK[i], b, sizeof b);
	u32 n = m_cat(t, 0, sizeof t, "Abro "); n = m_cat(t, n, sizeof t, b); m_cat(t, n, sizeof t, ". Puedes decir: para, sigue, atrás, más despacio, o cierra.");
	char a[110]; m_cat(a, m_cat(a, 0, sizeof a, "leer "), sizeof a, BOOK[i]);
	modo = M_NADA; abierto = -1; s_di(t); s_abre("libro", a);
}
/* The file called like what was said; -1 if none is. */
static int book_find(const char *p) {
	int best = -1; u32 score = 0;
	for (u32 i = 0; i < nbook; i++) {
		char b[96], q[96]; book_name(BOOK[i], b, sizeof b); plain(b, q, sizeof q);
		u32 s = alike(p, q); if (m_len(p) >= 4 && has_words(q, p)) s = s > 88 ? s : 88; if (m_len(q) >= 4 && has_words(p, q)) s = s > 92 ? s : 92;
		if (s >= 70 && s > score) { score = s; best = (int)i; }
	}
	return best;
}
static u32 number_of(const char *p) {   /* "el dos", "numero 3", "el primero" */
	static const char O[][9] = {"primero", "segundo", "tercero", "cuarto", "quinto", "sexto", "septimo", "octavo", "noveno", "decimo"}; const char *q = no_article(p), *r; u32 v = 0;
	if ((r = after(q, "numero")) && *r) q = r;
	for (u32 i = 0; i < 10; i++) if (c_eq(q, O[i])) return i + 1;
	if (*q >= '0' && *q <= '9') { while (*q >= '0' && *q <= '9') v = v * 10 + (u32)(*q++ - '0'); return *q ? 0 : v; }
	c_split(q); if (cwn && cwn <= 3 && c_tokens() && cn == 1 && ct[0].t == C_NUM) return (u32)ct[0].v;
	return 0;
}
static int read_named(const char *p) {   /* "lee el quijote", "lee el documento carta"; 1 = it was that */
	static const char V[][14] = {"quiero leer", "leeme", "lee", "leer", "abre", "abrir"}; const char *q = 0; int read = 0, docs = 0;
	for (u32 i = 0; i < 6 && !q; i++) { q = after(p, V[i]); if (q && !*q) q = 0; if (q) read = i < 4; }
	if (!q) return 0;
	q = no_article(q); const char *r; int said = 0;
	if ((r = after(q, "libro"))) { q = r; said = 1; } else if ((r = after(q, "documento")) || (r = after(q, "texto"))) { q = r; said = docs = 1; }
	q = no_article(q);
	if (!read && !said) return 0;
	if (!*q) { first = 0; books_say(docs); return 1; }
	nbook = s_lista(BOOK, 256, docs); solo = docs; int i = book_find(q);
	if (i >= 0) { book_open((u32)i); return 1; }
	if (!said && (s_ia_puesta() || m_len(q) > 40)) return 0;        /* "léeme las noticias": the AI's */
	char t[256]; u32 n = m_cat(t, 0, sizeof t, "No encuentro nada que se llame "); n = m_cat(t, n, sizeof t, q); m_cat(t, n, sizeof t, ". Si quieres oír la lista, di: qué libros tengo, o qué documentos tengo."); s_di(t); return 1;
}

/* ---- Writing by dictation ---- */
#define TMAX 60000u
static char TEXTO[TMAX]; static u32 tn, tini[400], tk, tnuevo;   /* where each sentence begins; tnuevo = not saved */
static char tnombre[96]; static u32 tsale;                        /* tsale = leave once it is saved */
static void t_dice_nombre(const char *a, const char *b) { char t[220]; u32 n = m_cat(t, 0, sizeof t, a), k = 0; char c[96]; book_name(tnombre, c, sizeof c); (void)k; n = m_cat(t, n, sizeof t, c); m_cat(t, n, sizeof t, b); s_di(t); }
static void t_empieza(void) {
	modo = M_TEXTO; tn = tk = tnuevo = tsale = 0; TEXTO[0] = 0; tnombre[0] = 0;
	s_frase("escribir", "Vamos a escribir. Díctame frase a frase. Cuando oigas el pitido, ya está apuntada. Para oír el texto, di: lee. Para quitar la última frase, di: borra. Para guardarlo, di: guarda. Y para salir, di: termina.");
}
static void t_apunta(const char *t) {
	u32 l = m_len(t);
	if (tn + l + 2 >= TMAX) { s_di("El texto ya no puede ser más largo. Guárdalo, y sigue en otro."); return; }
	if (tk == 400) { for (u32 i = 1; i < 400; i++) tini[i - 1] = tini[i]; tk--; }
	tini[tk++] = tn;
	if (tn && TEXTO[tn - 1] != '\n') TEXTO[tn++] = ' ';
	for (u32 i = 0; i < l; i++) TEXTO[tn++] = t[i];
	TEXTO[tn] = 0; tnuevo = 1; s_tono(880);
}
static int t_guarda_ya(void) {
	if (!s_guarda(tnombre, TEXTO, tn)) { modo = M_TEXTO; tsale = 0; tnombre[0] = 0; s_di("No he podido guardarlo. El texto sigue aquí."); return 0; }
	tnuevo = 0;
	if (tsale) { modo = M_NADA; t_dice_nombre("Guardado con el nombre ", ". Ya he terminado. ¿Qué más quieres hacer?"); }
	else { modo = M_TEXTO; t_dice_nombre("Guardado con el nombre ", ". Puedes seguir dictando, o decir: termina."); }
	return 1;
}
static void t_guarda(void) {
	if (!tn) { s_di("Todavía no hay nada escrito."); return; }
	if (tnombre[0]) { t_guarda_ya(); return; }
	modo = M_NOMBRE; s_di("¿Con qué nombre lo guardo?");
}
/* "cambia casa por caza": the last place it is written. */
static int t_cambia(const char *raw) {
	char p[256]; plain(raw, p, sizeof p); const char *a = after(p, "cambia"); if (!a) return 0;
	const char *m = 0; for (const char *q = a; *q; q++) if (q[0] == ' ' && q[1] == 'p' && q[2] == 'o' && q[3] == 'r' && q[4] == ' ') m = q;
	if (!m || m == a) return 0;
	char x[96]; u32 lx = 0; for (const char *q = a; q < m && lx < 95; q++) x[lx++] = *q; x[lx] = 0;
	/* The new word as it was said, with its accents: what follows the last " por " of raw. */
	const char *y = 0; for (const char *q = raw; *q; q++) if (q[0] == ' ' && (q[1] | 32) == 'p' && (q[2] | 32) == 'o' && (q[3] | 32) == 'r' && q[4] == ' ') y = q + 5;
	if (!y) return 0;
	u32 ly = m_len(y); while (ly && (y[ly - 1] == '.' || y[ly - 1] == ' ')) ly--;
	/* x is looked for without accents or capitals, letter by letter. */
	u32 at = ~0u, end = 0;
	for (u32 i = 0; i < tn; i++) {
		if (i && ((u8)TEXTO[i] & 0xc0) == 0x80) continue;
		char before[4] = {0}; if (i) before[0] = TEXTO[i - 1];
		if ((before[0] | 32) >= 'a' && (before[0] | 32) <= 'z') continue;
		u32 j = i, k = 0;
		while (j < tn && k < lx) { char c[5] = {0}, d[5]; u32 w = 1; c[0] = TEXTO[j]; while (j + w < tn && ((u8)TEXTO[j + w] & 0xc0) == 0x80 && w < 4) { c[w] = TEXTO[j + w]; w++; } plain(c, d, sizeof d); if ((d[0] ? d[0] : ' ') != x[k]) break; k++; j += w; }
		if (k == lx && !((TEXTO[j] | 32) >= 'a' && (TEXTO[j] | 32) <= 'z')) { at = i; end = j; }
	}
	if (at == ~0u) { char t[180]; u32 n = m_cat(t, 0, sizeof t, "No encuentro "); n = m_cat(t, n, sizeof t, x); m_cat(t, n, sizeof t, " en el texto."); s_di(t); return 1; }
	u32 del = end - at; if (tn - del + ly + 1 >= TMAX) return 1;
	if (ly > del) for (u32 i = tn + 1; i-- > end;) TEXTO[i + ly - del] = TEXTO[i]; else for (u32 i = end; i <= tn; i++) TEXTO[i + ly - del] = TEXTO[i];
	/* A capital stays a capital. */
	char cap0 = TEXTO[at]; for (u32 i = 0; i < ly; i++) TEXTO[at + i] = y[i];
	if (cap0 >= 'A' && cap0 <= 'Z' && ly && TEXTO[at] >= 'a' && TEXTO[at] <= 'z') TEXTO[at] = (char)(TEXTO[at] - 32); else if (cap0 >= 'a' && cap0 <= 'z' && ly && TEXTO[at] >= 'A' && TEXTO[at] <= 'Z') TEXTO[at] = (char)(TEXTO[at] + 32);
	tn = tn - del + ly; TEXTO[tn] = 0; for (u32 i = 0; i < tk; i++) if (tini[i] > at) tini[i] = tini[i] - del + ly;
	tnuevo = 1; s_di("Cambiado."); return 1;
}
static void t_oye(const char *raw, const char *p) {
	switch (ORDER(p, DICTADO, 1)) {
	case T_LEE: s_di(tn ? TEXTO : "Todavía no hay nada escrito."); return;
	case T_BORRA: if (!tk) { s_di("No queda nada que borrar."); return; } tn = tini[--tk]; TEXTO[tn] = 0; tnuevo = tn != 0; s_di("Borrada la última frase."); return;
	case T_TODO: if (!tn) { s_di("Todavía no hay nada escrito."); return; } modo = M_BORRA; s_di("¿Seguro que borro todo el texto? Di sí, o no."); return;
	case T_PUNTO: if (tn && tn + 2 < TMAX) { TEXTO[tn++] = '\n'; TEXTO[tn] = 0; } s_tono(660); return;
	case T_GUARDA: tsale = 0; t_guarda(); return;
	case T_FIN: if (tn && tnuevo) { modo = M_SALE; s_di("El texto no está guardado. ¿Lo guardo? Di sí, o no."); } else { modo = M_NADA; s_di("He terminado de escribir. ¿Qué más quieres hacer?"); } return;
	case T_AYUDA: s_frase("escribir_ayuda", "Estás escribiendo un texto. Dicta, y lo apunto. También puedes decir: lee, borra, borra todo, punto y aparte, cambia una palabra por otra, guarda, o termina."); return;
	case O_PARA: s_calla(); return;
	}
	if (t_cambia(raw)) return;
	t_apunta(raw);
}
static void t_nombra(const char *raw, const char *p) {
	u32 o = ORDER(p, GENERAL, 1); if (o == O_NO) { modo = M_TEXTO; tsale = 0; s_di("De acuerdo, no lo guardo. El texto sigue aquí."); return; }
	/* Letters, digits and spaces of what was said; the rest is not good for a file's name. */
	u32 n = m_cat(tnombre, 0, sizeof tnombre, "Documentos/"), k = n;
	for (const u8 *u = (const u8 *)raw; *u && n < 70; u++) {
		u8 c = *u; if (c == 0xc2) { u++; continue; } if (c == 0xc3 && u[1]) { tnombre[n++] = (char)c; tnombre[n++] = (char)*++u; continue; } if (c >= 0x80) continue;
		if (c < ' ' || c == '/' || c == '\\' || c == ':' || c == '*' || c == '?' || c == '"' || c == '<' || c == '>' || c == '|' || c == '.' || c == ',' || c == '!') continue;
		if (c == ' ' && n == k) continue; tnombre[n++] = (char)c;
	}
	while (n > k && tnombre[n - 1] == ' ') n--;
	tnombre[n] = 0;
	if (n == k) { tnombre[0] = 0; s_di("No te he entendido el nombre. ¿Me lo repites?"); return; }
	m_cat(tnombre, n, sizeof tnombre, ".txt");
	if (s_existe(tnombre)) { modo = M_SUSTITUYE; t_dice_nombre("Ya hay un documento que se llama ", ". ¿Lo cambio por este? Di sí, o no."); return; }
	t_guarda_ya();
}

/* ---- What is said, and what is done ---- */
static void m_ayuda(void) {
	habla = 0;
	if (s_libro(0)) s_di("Estás en el lector de libros. Di para, o mi nombre, Tomás, y luego: sigue, atrás, adelante, párrafo siguiente, más despacio, más deprisa, cambia la voz, desde el principio, o cierra.");
	else if (s_dentro()) s_di("Hay un programa abierto. Di mi nombre, Tomás, y luego: arriba, abajo, izquierda, derecha, intro, tabulador, o escribe, y lo que quieras escribir. Para salir, di: Tomás, cierra.");
	else s_frase("ayuda4", "Di primero mi nombre, Tomás, y luego lo que quieras. Por ejemplo: enciende a Lucía, que es la inteligencia artificial y contesta preguntas. Escribir un texto. Calcular, o directamente la cuenta, como veinticinco por cuatro. Leer un libro. Qué documentos tengo. Abre, y el nombre de un programa. Qué programas hay. Qué hora es. Qué día es hoy. Sube el volumen. Baja el volumen. Repite. Y apaga el ordenador. Si hablo demasiado, di: para.");
}
static int m_calcula(const char *raw, int asked) {
	double v; int r = calcula(raw, asked, &v); if (!r) return 0;
	if (r == 2) { s_di("No se puede dividir entre cero."); return 1; }
	if (r == 3) { s_di("Un número negativo no tiene raíz cuadrada."); return 1; }
	char t[120]; u32 n = m_cat(t, 0, sizeof t, "Son "); n = c_say(t, n, v); m_cat(t, n, sizeof t, "."); s_di(t); return 1;
}
static int is_question(const char *p) {
	static const char Q[][12] = {"que", "quien", "quienes", "como", "cuando", "donde", "cual", "cuales", "cuanto", "cuantos", "cuanta", "cuantas", "por que", "explica", "explicame", "cuentame", "dime", "busca", "buscame", "describe", "resume", "traduce", "leeme", "hay", "va a", "puedes", "sabes"};
	for (u32 i = 0; i < sizeof Q / sizeof Q[0]; i++) if (after(p, Q[i])) return m_len(p) >= 9;
	return 0;
}
static void m_oye(const char *raw) {
	char p[512]; plain(raw, p, sizeof p); if (!p[0]) return;
	u64 now = s_ms(), prev = entendido; int talking_with = entendido && (long long)(now - entendido) < 40000;
	u32 o = ORDER(p, GENERAL, 0);
	/* An answer to what was just asked. */
	if (modo == M_TEXTO) { entendido = now; t_oye(raw, p); return; }
	if (modo == M_NOMBRE) { entendido = now; t_nombra(raw, p); return; }
	if (modo == M_SUSTITUYE || modo == M_SALE || modo == M_BORRA || modo == M_APAGA || modo == M_IA) {
		if (o != O_SI && o != O_NO) {
			if (modo == M_APAGA || modo == M_IA) { u32 was = modo; modo = M_NADA; if (was == M_APAGA && o == O_NADA) { s_frase("cancelado", "De acuerdo, no lo hago."); return; } }   /* something else: that is done instead */
			else { s_di("Di sí, o no."); return; }
		} else {
			u32 was = modo; int yes = o == O_SI; entendido = now; fallos = 0; modo = M_NADA;
			if (was == M_APAGA) { if (yes) s_apaga(); else s_frase("cancelado", "De acuerdo, no lo hago."); }
			else if (was == M_IA) { if (yes && !pendiente[0]) s_ia_enciende(); else if (yes) s_pregunta(pendiente); else s_frase("cancelado", "De acuerdo, no lo hago."); }
			else if (was == M_BORRA) { modo = M_TEXTO; if (yes) { tn = tk = tnuevo = 0; TEXTO[0] = 0; s_di("Borrado. Empieza de nuevo cuando quieras."); } else s_di("De acuerdo, no borro nada."); }
			else if (was == M_SUSTITUYE) { if (yes) t_guarda_ya(); else { modo = M_NOMBRE; tnombre[0] = 0; s_di("Entonces dime otro nombre."); } }
			else if (yes) { tsale = 1; t_guarda(); } else { tn = tk = tnuevo = 0; s_di("De acuerdo, no lo guardo. ¿Qué más quieres hacer?"); }
			return;
		}
	}
	if (modo == M_ELIGE) {
		entendido = now;
		if (c_eq(p, "mas") || c_eq(p, "sigue") || c_eq(p, "siguiente")) { if (first + 6 < nbook) first += 6; else first = 0; books_say((int)solo); return; }
		u32 v = number_of(p); if (v && v <= nbook) { book_open(v - 1); return; }
		if (v) { s_di("No hay tantos. Dime otro número."); return; }
		int i = o == O_NADA ? book_find(no_article(p)) : -1; if (i >= 0) { book_open((u32)i); return; }
		modo = M_NADA; if (o == O_NO) { s_frase("cancelado", "De acuerdo, no lo hago."); return; }
		if (o == O_NADA && !read_named(p)) { modo = M_ELIGE; s_di("Ese no lo encuentro. Dime el número, o el nombre."); return; }
		if (o == O_NADA) return;
	}
	entendido = now; u32 bad = fallos; fallos = 0;
	/* The book that is open. */
	if (s_libro(0)) {
		u32 b = ORDER(p, LIBRO, 0);
		static const u8 L[] = {LO_SIGUE, LO_ATRAS, LO_ADELANTE, LO_PARRAFO_ATRAS, LO_PARRAFO_ADELANTE, LO_LENTO, LO_RAPIDO, LO_VOZ, LO_INICIO};
		if (b && (o == O_NADA || o == O_DOCS || o == O_LEE)) { s_libro(L[b - O_SIGUE]); if (b != O_SIGUE && !s_leyendo()) s_libro(LO_SIGUE); return; }
		if (o == O_PARA) { s_libro(LO_PAUSA); return; }
	}
	int prog = -1; const char *w = open_what(p);
	if (w && (prog = program_of(w)) >= 0) { open_program(prog); return; }
	if (!w && o == O_NADA && s_dentro() == 0 && !after(p, "que") && (prog = program_of(no_article(p))) >= 0 && alike(no_article(p), PROG[prog].n) >= 85) { open_program(prog); return; }   /* "la calculadora" */
	switch (o) {
	case O_IA: s_ia_enciende(); return;
	case O_IANO: s_ia_apaga(); return;
	case O_AYUDA: m_ayuda(); return;
	case O_PARA: s_calla(); return;
	case O_REPITE: s_repite(); return;
	case O_HORA: s_hora(); return;
	case O_FECHA: s_fecha(); return;
	case O_SUBE: s_volumen(1); return;
	case O_BAJA: s_volumen(0); return;
	case O_APAGA: modo = M_APAGA; s_frase("apagar_seguro", "¿Quieres que apague el ordenador? Di sí, o no."); return;
	case O_ADIOS: s_frase("adios", "De acuerdo. Si me necesitas, aquí estoy."); return;
	case O_ESCRIBE: t_empieza(); return;
	case O_CALCULA: s_di("Dime la cuenta. Por ejemplo: veinticinco por cuatro."); return;
	case O_LEE: first = 0; books_say(0); return;
	case O_DOCS: first = 0; books_say(1); return;
	case O_CIERRA: if (s_dentro()) { abierto = -1; s_cierra(); s_di("Cerrado. ¿Qué quieres hacer?"); } else s_di("No hay ningún programa abierto."); return;
	case O_PROGRAMAS: habla = 0; s_di("Puedo abrir: la calculadora, el editor de texto, la hoja de cálculo, la agenda, el lector de libros, el navegador de internet, el explorador de archivos, las imágenes, los vídeos, la música, Cu Béisic, las herramientas, y los juegos: damas, ajedrez, cuatro en raya, bloques y cartas. Di: Tomás, abre, y el nombre."); return;
	case O_DONDE:
		if (s_libro(0)) s_di("Está abierto el lector de libros.");
		else if (!s_dentro()) s_di("Estás en la pantalla de inicio. No hay ningún programa abierto.");
		else if (abierto >= 0) { char t[100]; m_cat(t, m_cat(t, m_cat(t, 0, sizeof t, "Está abierto: "), sizeof t, PROG[abierto].dicho), sizeof t, "."); s_di(t); }
		else s_di("Hay un programa abierto."); return;
	}
	if (m_calcula(raw, 0)) return;
	if (read_named(p)) return;
	if (s_dentro()) {
		const char *t = after(p, "escribe");
		if (t && *t) {   /* with its accents: what follows the first word */
			const char *q = raw; while (*q == ' ') q++; while (*q && *q != ' ') q++; while (*q == ' ') q++;
			char b[256]; u32 n = m_cat(b, 0, sizeof b, q); while (n && b[n - 1] == '.') b[--n] = 0; s_teclas(b); s_tono(880); return;
		}
		char one[64]; u32 n = 0, many = 1; const char *q = p; while (*q && *q != ' ' && n < 63) one[n++] = *q++; one[n] = 0;
		if (*q == ' ') { u32 v = number_of(q + 1); const char *r = q + 1; if (v && v <= 50) many = v; else if (after(r, "veces")) many = 1; else n = 0; }
		u32 k = ORDER(n ? one : p, TECLA, 1);
		static const u16 C[] = {0x1c, 0x148, 0x150, 0x14b, 0x14d, 0x0f, 0x39, 0x0e};
		if (k) { s_tecla(C[k - K_INTRO], many); s_tono(880); return; }
	}
	if (o == O_SI || o == O_NO) { fallos = bad; if (talking_with) s_frase("no_entiendo", "No te he entendido bien. ¿Puedes repetirlo?"); return; }
	if (w) { char t[200]; u32 n = m_cat(t, 0, sizeof t, "No conozco ningún programa que se llame "); n = m_cat(t, n, sizeof t, w); m_cat(t, n, sizeof t, ". Di: Tomás, qué programas hay, y te los digo."); s_di(t); return; }
	/* The rest is for the AI. Pressing the button is asking, as until now. Listening always, much of what is heard is
	 * not for the system (people talking, the television): only within a conversation is it answered, and twice at most. */
	if (modo_boton || (s_ia_puesta() && (nombrado || talking_with))) { s_pregunta(raw); return; }
	fallos = bad + 1; if (!nombrado && (!talking_with || fallos > 2)) { entendido = prev; if (!talking_with) fallos = 0; return; }
	if (nombrado || is_question(p)) {
		if (!s_ia_hay()) { s_frase("no_hay_ia", "Para esa pregunta hace falta la inteligencia artificial, y en este ordenador no está instalada."); return; }
		m_cat(pendiente, 0, sizeof pendiente, raw); modo = M_IA; s_di("Eso se lo tengo que preguntar a Lucía, la inteligencia artificial. ¿La enciendo? Di sí, o no."); return;
	}
	s_frase("no_entiendo", "No te he entendido bien. ¿Puedes repetirlo?");
}
/* What the recogniser is told to expect: the short orders of this moment come out right much more often. */
static const char *m_pista(void) {
	if (modo == M_TEXTO || modo == M_NOMBRE) return " Lee. Borra. Punto y aparte. Guarda. Termina.";
	if (modo == M_SUSTITUYE || modo == M_SALE || modo == M_BORRA || modo == M_APAGA || modo == M_IA) return " ¿Qué? ¿Quieres que lo haga? Tomás, sí. Tomás, no.";   /* with " Sí. No." a cough was a "sí" (2026-12-24) */
	if (modo == M_ELIGE) return " El uno. El dos. El tres. Más. Cancela.";
	if (!modo_boton) {     /* orders begin with her name (lucia.h) */
		if (s_libro(0)) return " Para. Tomás, sigue. Tomás, atrás. Lucía. Tomás, más despacio. Tomás, cierra.";
		if (s_dentro()) return " Tomás, cierra. Tomás, arriba. Tomás, abajo. Lucía. Tomás, intro. Tomás, escribe. Para.";
		return " Tomás, ayuda. Lucía, cuéntame una historia. Tomás, abre la calculadora. Para. ¿Cuánto es 25 por 4? Tomás, ¿qué hora es?";
	}
	if (s_libro(0)) return " Para. Sigue. Atrás. Adelante. Más despacio. Más deprisa. Cierra.";
	if (s_dentro()) return " Cierra. Arriba. Abajo. Izquierda. Derecha. Intro. Tabulador. Escribe. Para. Ayuda.";
	return " Enciende la inteligencia artificial. Escribir un texto. ¿Cuánto es 25 por 4? Leer un libro. ¿Qué documentos tengo? Abre la calculadora. "
		"¿Qué hora es? Para. Repite. Ayuda. Sube el volumen. Cierra. Sí. No.";
}
#endif
