/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* LUCIA (2026-12-24, user: "que solo interactue cuando se habla con ella, quizas la regla es que la ia tenga un nombre
 * y solo conteste cuando se ponga por delante su nombre"; the name: Lucía). What is heard counts only if
 * it begins with her name; "para" needs none. Tried on the Lenovo with the same recogniser (oido/oido_nombre.c): it writes
 * "¿Qué?" for any cough or bang, and never the name. Only decisions, as maneja.h.
 * The same day, with no AI too (user: "que este atento pero sin decir nada hasta que se le diga algo"): it heard its own
 * greeting ("puedes encender la inteligencia artificial" is an order) and answered "no te he entendido" to every noise. */
#ifndef LUCIA_H
#define LUCIA_H
/* Two of them (2026-12-24, user: "lucia es la ia y el programa se puede llamar de otra manera ... hay que ponerle nombre y
 * genero"): Tomás, a man, is this program, the orders; Lucía, a woman, is the AI. Tried with the recogniser: Tomás 6 of 6. */
#define TOMAS 1
#define LUCIA 2
static int es_lucia(const char *w) {
	static const char L[][8] = {"lucia", "luzia", "lusia", "lucias", "luchia", "luthia", "lucya", "lucie", "luzya"};
	for (u32 i = 0; i < sizeof L / sizeof L[0]; i++) if (c_eq(w, L[i])) return 1;
	return 0;
}
static int es_tomas(const char *w) { return c_eq(w, "tomas") || c_eq(w, "tomaz") || c_eq(w, "thomas"); }
static int es_nombre(const char *w) { return es_tomas(w) ? TOMAS : es_lucia(w) ? LUCIA : 0; }
static int es_saludo(const char *w) {
	static const char L[][8] = {"oye", "hola", "eh", "ey", "hey", "a", "ver", "y", "vale", "bueno", "buenos", "buenas", "dias", "tardes", "noches"};
	for (u32 i = 0; i < sizeof L / sizeof L[0]; i++) if (c_eq(w, L[i])) return 1;
	return 0;
}
/* The next word of a UTF-8 text at s, plain, in w; where it ends. 0 = no more. */
static const char *palabra_de(const char *s, char *w, u32 cap) {
	char one[64];
	for (;;) {
		while (*s == ' ') s++;
		if (!*s) return 0;
		u32 n = 0; while (*s && *s != ' ') { if (n < sizeof one - 1) one[n++] = *s; s++; if (s[-1] == ',' || s[-1] == '.') break; }
		one[n] = 0; plain(one, w, cap); if (w[0]) return s;
	}
}
/* One is called, q: what is said to them (in UTF-8, "" if only the name), or 0. The name is the first word or the second
 * ("Oye, Lucía" comes sometimes as "¿Dónde Lucía"), or comes after a greeting. */
static const char *a_quien(const char *raw, int *q) {
	char w[64]; const char *s = raw; int greet = 1; *q = 0;
	for (u32 i = 0; i < 5 && (s = palabra_de(s, w, sizeof w)); i++) {
		int e = es_nombre(w);
		if (e == TOMAS && !(i == 0 && (s[-1] == ',' || s[-1] == '.' || !*s))) {   /* "¿Qué tomas?" is the verb: the name has its accent */
			const char *b = s; while (b > raw && b[-1] == ' ') b--; while (b > raw && b[-1] != ' ') b--;
			int acc = w[1] == 'h' || i == 0; for (; b < s; b++) if ((u8)b[0] == 0xc3 && (u8)b[1] == 0xa1) acc = 1;
			if (!acc) e = 0;
		}
		if (e && (i < 2 || greet)) {
			*q = e;
			while (*s == ' ' || *s == ',' || *s == '.' || *s == ':' || *s == '!' || *s == '?') s++;
			const char *r = palabra_de(s, w, sizeof w);   /* "Lucía, Lucía" */
			return !r || (alike(w, e == TOMAS ? "tomas" : "lucia") >= 60 && !palabra_de(r, w, sizeof w)) ? "" : s;
		}
		if (!es_saludo(w)) greet = 0;
	}
	return 0;
}
/* "Para", "para, Lucía", "Lucía, para". A short word is heard badly ("Tara Lucía", "¿Pana?"): with her name, or while
 * she speaks or writes (busy), one that is nearly "para" counts. */
static int es_para(const char *raw, int busy) {
	char w[64], p[160]; u32 n = 0, words = 0; int named = 0; p[0] = 0;
	for (const char *s = raw; (s = palabra_de(s, w, sizeof w));) { if (es_nombre(w)) { named = 1; continue; } if (++words > 4) return 0; n = m_cat(p, m_cat(p, n, sizeof p, n ? " " : ""), sizeof p, w); }
	if (!words) return 0;
	if (ORDER(p, GENERAL, 0) == O_PARA) return 1;
	return words == 1 && (named || busy) && (m_len(p) == 4 || (named && m_len(p) == 5)) && alike(p, "para") >= 75;
}
/* Not called by her name: it still counts if she has just asked something and this is an answer to it. The rest, nothing. */
static int es_respuesta(const char *raw) {
	char p[256]; plain(raw, p, sizeof p); if (!p[0]) return 0;
	u32 o = ORDER(p, GENERAL, 1);
	if (modo == M_TEXTO || modo == M_NOMBRE) return !(c_eq(p, "que") || c_eq(p, "eh") || c_eq(p, "ah") || c_eq(p, "de") || c_eq(p, "mm") || c_eq(p, "mmm") || c_eq(p, "oh"));
	if (modo == M_ELIGE) return o == O_NO || o == O_ADIOS || number_of(p) || c_eq(p, "mas") || c_eq(p, "sigue") || c_eq(p, "siguiente") || (m_len(p) >= 4 && book_find(no_article(p)) >= 0);
	return modo != M_NADA && (o == O_SI || o == O_NO);
}
/* Her own voice, come back through the microphone: three words or more of what she says, or her name when she says it. */
static int es_eco(const char *raw, const char *said) {
	static char a[1024], b[512]; plain(said, a, sizeof a); plain(raw, b, sizeof b); u32 w = 1; for (const char *s = b; *s; s++) w += *s == ' ';
	return b[0] && (w >= 3 || es_nombre(b)) && has_words(a, b);
}
/* "Sí, Lucía", "No, Lucía": the answer, not a call. */
static const char *si_o_no(const char *raw) {
	char w[64], v[64]; const char *s = palabra_de(raw, w, sizeof w); if (!s || !palabra_de(s, v, sizeof v) || !es_nombre(v)) return 0;
	return c_eq(w, "si") ? "sí" : c_eq(w, "no") ? "no" : 0;
}
#endif
