/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* CALCULA (2026-12-23, user: the program that greets must also "calcular"): a sum said in Spanish, with digits or in
 * words, worked out without the AI. "cuánto es veinticinco por cuatro", "el 21 por ciento de 80", "100 más el 10%",
 * "raíz cuadrada de 81", "3,5 entre 2", "cinco al cuadrado". Free of the kernel: tried on the Lenovo. */
#ifndef CALCULA_H
#define CALCULA_H
enum { C_FIN, C_NUM, C_MAS, C_MENOS, C_POR, C_ENTRE, C_ELEVA, C_RAIZ, C_PCT, C_DE, C_ABRE, C_CIERRA, C_CUAD, C_CUBO, C_MITAD, C_DOBLE, C_TRIPLE };
static struct { u8 t; double v; } ct[64]; static u32 cn, ci; static int cbad;
static double c_ultimo; static int c_hay;
static double c_sqrt(double x) { __asm__("sqrtsd %0, %0" : "+x"(x)); return x; }
static int c_eq(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return *a == *b; }
/* A word that is a number: its value and its kind (1 adds, 2 = "mil", 3 = "millón"); 0 if it is not one. */
static int c_word(const char *w, u32 *v) {
	static const struct { char w[13]; u16 v; } N[] = {{"cero",0},{"un",1},{"uno",1},{"una",1},{"dos",2},{"tres",3},{"cuatro",4},{"cinco",5},{"seis",6},{"siete",7},{"ocho",8},{"nueve",9},{"diez",10},
		{"once",11},{"doce",12},{"trece",13},{"catorce",14},{"quince",15},{"dieciseis",16},{"diecisiete",17},{"dieciocho",18},{"diecinueve",19},{"veinte",20},{"veintiuno",21},{"veintiun",21},{"veintiuna",21},
		{"veintidos",22},{"veintitres",23},{"veinticuatro",24},{"veinticinco",25},{"veintiseis",26},{"veintisiete",27},{"veintiocho",28},{"veintinueve",29},{"treinta",30},{"cuarenta",40},{"cincuenta",50},
		{"sesenta",60},{"setenta",70},{"ochenta",80},{"noventa",90},{"cien",100},{"ciento",100},{"doscientos",200},{"doscientas",200},{"trescientos",300},{"trescientas",300},{"cuatrocientos",400},{"cuatrocientas",400},
		{"quinientos",500},{"quinientas",500},{"seiscientos",600},{"seiscientas",600},{"setecientos",700},{"setecientas",700},{"ochocientos",800},{"ochocientas",800},{"novecientos",900},{"novecientas",900}};
	if (c_eq(w, "mil")) { *v = 1000; return 2; }
	if (c_eq(w, "millon") || c_eq(w, "millones")) { *v = 1000000; return 3; }
	for (u32 i = 0; i < sizeof N / sizeof N[0]; i++) if (c_eq(w, N[i].w)) { *v = N[i].v; return 1; }
	return 0;
}
/* The sentence in pieces: words without accents, numbers, and the signs one by one. */
static char cw[72][14]; static u32 cwn;
static void c_split(const char *s) {
	cwn = 0; u32 k = 0;
	for (const u8 *u = (const u8 *)s;; u++) {
		u8 c = *u; char sign = 0;
		if (c == 0xc3 && u[1]) { u8 d = *++u; if (d == 0x97) sign = '*'; else if (d == 0xb7) sign = '/'; else c = (u8)"aaaaaaaceeeeiiiidnooooo/ouuuuyty"[d & 31]; }
		else if (c >= 0x80) { if (c == 0xe2 && u[1] == 0x88 && u[2] == 0x9a) sign = 'R'; if (c == 0xe2 && u[1] == 0x88 && u[2] == 0x92) sign = '-'; if (c == 0xc2 && u[1] == 0xb2) sign = '2'; while ((u[1] & 0xc0) == 0x80) u++; if (!sign) c = ' '; }
		if (c >= 'A' && c <= 'Z') c = (u8)(c + 32);
		int dig = c >= '0' && c <= '9', let = c >= 'a' && c <= 'z', was = k && cw[cwn][0] >= '0' && cw[cwn][0] <= '9';
		if (sign) dig = let = 0;
		/* a point or a comma between two digits belongs to the number */
		if (!sign && (c == '.' || c == ',') && was && u[1] >= '0' && u[1] <= '9') dig = 1;
		if (k && (!(dig || let) || (was && let) || (!was && dig) || k == 13)) { cw[cwn][k] = 0; k = 0; if (++cwn >= 70) break; }
		if (dig || let) { cw[cwn][k++] = (char)c; continue; }
		if (!sign && (c == '+' || c == '-' || c == '*' || c == '/' || c == '%' || c == '^' || c == '(' || c == ')')) sign = (char)c;
		if (sign == '2') { cw[cwn][0] = '^'; cw[cwn][1] = 0; if (++cwn >= 70) break; }   /* 5² */
		if (sign) { cw[cwn][0] = sign; cw[cwn][1] = 0; if (++cwn >= 70) break; }
		if (!*u) break;
	}
}
static double c_digits(const char *w) {   /* 1.234 = a thousand and more; 3,5 and 3.5 = three and a half */
	u32 dots = 0, commas = 0, after = 0; for (const char *p = w; *p; p++) { if (*p == '.') { dots++; after = 0; } else if (*p == ',') { commas++; after = 0; } else after++; }
	int thousands = dots && (dots > 1 || commas || (after == 3 && w[0] != '0')); double v = 0, f = 0;
	for (; *w; w++) { if (*w == ',' || (*w == '.' && !thousands)) { f = 1; continue; } if (*w == '.') continue; if (f) { f /= 10; v += f * (*w - '0'); } else v = v * 10 + (*w - '0'); }
	return v;
}
static void c_put(u8 t, double v) { if (cn < 62) { ct[cn].t = t; ct[cn].v = v; cn++; } }
static int c_is(u32 i, const char *w) { return i < cwn && c_eq(cw[i], w); }
/* The pieces to numbers and operations; 0 if there is a word that is neither. */
static int c_tokens(void) {
	cn = 0;
	for (u32 i = 0; i < cwn;) {
		u32 v; const char *w = cw[i];
		if (w[0] >= '0' && w[0] <= '9') {
			double d = c_digits(w); i++;
			if (c_is(i, "mil")) { d *= 1000; i++; if (i < cwn && cw[i][0] >= '0' && cw[i][0] <= '9') d += c_digits(cw[i++]); }
			else if (c_is(i, "millon") || c_is(i, "millones")) { d *= 1000000; i++; if (c_is(i, "de")) i++; }
			else if (c_is(i, "coma") && i + 1 < cwn && cw[i + 1][0] >= '0' && cw[i + 1][0] <= '9') { double f = 1; for (const char *p = cw[i + 1]; *p; p++) if (*p >= '0') { f /= 10; d += f * (*p - '0'); } i += 2; }
			c_put(C_NUM, d); continue;
		}
		if (c_word(w, &v)) {
			double total = 0, group = 0; int k, any = 0;
			while (i < cwn) {
				if (any && c_is(i, "y") && i + 1 < cwn && c_word(cw[i + 1], &v) == 1 && v < 10) i++;
				if (!(k = c_word(cw[i], &v))) break;
				if (k == 1) group += v; else if (k == 2) { total += (group ? group : 1) * 1000; group = 0; } else { total = (total + (group ? group : 1)) * 1000000; group = 0; if (c_is(i + 1, "de")) i++; }
				any = 1; i++;
			}
			total += group;
			/* "tres coma cero cinco", "tres con veinticinco" */
			if ((c_is(i, "coma") || c_is(i, "con") || c_is(i, "punto")) && i + 1 < cwn && (c_word(cw[i + 1], &v) == 1 || (cw[i + 1][0] >= '0' && cw[i + 1][0] <= '9'))) {
				double f = 1; i++;
				while (c_is(i, "cero")) { f /= 10; i++; }
				if (i < cwn && cw[i][0] >= '0' && cw[i][0] <= '9') { for (const char *p = cw[i]; *p; p++) if (*p >= '0') { f /= 10; total += f * (*p - '0'); } i++; }
				else { u32 g = 0; while (i < cwn) { if (g && c_is(i, "y")) i++; if (c_word(cw[i], &v) != 1) break; g += v; i++; } for (u32 q = g; q; q /= 10) f /= 10; total += f * g; }
			}
			if (c_is(i, "y") && c_is(i + 1, "medio")) { total += 0.5; i += 2; }
			c_put(C_NUM, total); continue;
		}
		if (c_is(i, "mas") || c_is(i, "+")) { c_put(C_MAS, 0); i++; continue; }
		if (c_is(i, "menos") || c_is(i, "-")) { c_put(C_MENOS, 0); i++; continue; }
		if (c_is(i, "por") && (c_is(i + 1, "ciento") || c_is(i + 1, "cien"))) { c_put(C_PCT, 0); i += 2; continue; }
		if (c_is(i, "%") || c_is(i, "porciento")) { c_put(C_PCT, 0); i++; continue; }
		if (c_is(i, "por") || c_is(i, "x") || c_is(i, "*")) { c_put(C_POR, 0); i++; continue; }
		if (c_is(i, "multiplicado") || c_is(i, "multiplicada")) { c_put(C_POR, 0); i++; if (c_is(i, "por")) i++; continue; }
		if (c_is(i, "entre") || c_is(i, "/")) { c_put(C_ENTRE, 0); i++; continue; }
		if (c_is(i, "dividido") || c_is(i, "dividida") || c_is(i, "partido")) { c_put(C_ENTRE, 0); i++; if (c_is(i, "por") || c_is(i, "entre") || c_is(i, "para")) i++; continue; }
		if (c_is(i, "^")) { c_put(C_ELEVA, 0); i++; continue; }
		if (c_is(i, "elevado")) { c_put(C_ELEVA, 0); i++; if (c_is(i, "a") || c_is(i, "al")) i++; if (c_is(i, "la")) i++; if (c_is(i, "cuadrado")) { c_put(C_NUM, 2); i++; } else if (c_is(i, "cubo")) { c_put(C_NUM, 3); i++; } continue; }
		if (c_is(i, "al") && c_is(i + 1, "cuadrado")) { c_put(C_CUAD, 0); i += 2; continue; }
		if (c_is(i, "al") && c_is(i + 1, "cubo")) { c_put(C_CUBO, 0); i += 2; continue; }
		if (c_is(i, "raiz")) { c_put(C_RAIZ, 0); i++; if (c_is(i, "cuadrada")) i++; if (c_is(i, "de")) i++; continue; }
		if (c_is(i, "R")) { c_put(C_RAIZ, 0); i++; continue; }
		if (c_is(i, "mitad") || c_is(i, "doble") || c_is(i, "triple")) { c_put(w[0] == 'm' ? C_MITAD : w[0] == 'd' ? C_DOBLE : C_TRIPLE, 0); i++; if (c_is(i, "de")) i++; continue; }
		if (c_is(i, "de") || c_is(i, "del")) { c_put(C_DE, 0); i++; continue; }
		if (c_is(i, "(") || c_is(i, ")")) { c_put(w[0] == '(' ? C_ABRE : C_CIERRA, 0); i++; continue; }
		if (c_is(i, "el") || c_is(i, "la") || c_is(i, "los") || c_is(i, "las") || c_is(i, "a") || c_is(i, "euros") || c_is(i, "euro") || c_is(i, "y") || c_is(i, "favor")) { i++; continue; }
		return 0;
	}
	ct[cn].t = C_FIN; return cn > 0;
}
static double c_sum(void);
static double c_pow(double a, double b) {
	int n = (int)b; if ((double)n != b || n > 1000 || n < -1000) { if (b == 0.5) return c_sqrt(a); cbad = 1; return 0; }
	double r = 1; for (int i = 0; i < (n < 0 ? -n : n); i++) r *= a; if (n < 0) { if (r == 0) { cbad = 2; return 0; } r = 1 / r; } return r;
}
static double c_atom(void) {
	u32 t = ct[ci].t; double v = 0;
	if (t == C_NUM) v = ct[ci++].v;
	else if (t == C_MENOS) { ci++; return -c_atom(); }
	else if (t == C_RAIZ) { ci++; v = c_atom(); if (v < 0) { cbad = 3; return 0; } return c_sqrt(v); }
	else if (t == C_MITAD) { ci++; return c_atom() / 2; }
	else if (t == C_DOBLE) { ci++; return c_atom() * 2; }
	else if (t == C_TRIPLE) { ci++; return c_atom() * 3; }
	else if (t == C_ABRE) { ci++; v = c_sum(); if (ct[ci].t == C_CIERRA) ci++; else cbad = 1; }
	else { cbad = 1; return 0; }
	for (;;) {
		if (ct[ci].t == C_CUAD) { v *= v; ci++; } else if (ct[ci].t == C_CUBO) { v = v * v * v; ci++; }
		else if (ct[ci].t == C_ELEVA) { ci++; v = c_pow(v, c_atom()); }
		else if (ct[ci].t == C_PCT && ct[ci + 1].t == C_DE) { ci += 2; v = v / 100 * c_atom(); }
		else break;
	}
	return v;
}
static double c_mul(void) {
	double v = c_atom();
	while (!cbad && (ct[ci].t == C_POR || ct[ci].t == C_ENTRE)) { u32 t = ct[ci++].t; double b = c_atom(); if (t == C_POR) v *= b; else if (b == 0) { cbad = cbad ? cbad : 2; } else v /= b; }
	return v;
}
static double c_sum(void) {
	double v = c_mul();
	while (!cbad && (ct[ci].t == C_MAS || ct[ci].t == C_MENOS)) {
		int neg = ct[ci++].t == C_MENOS; double b = c_mul();
		if (ct[ci].t == C_PCT) { ci++; b = v * b / 100; }        /* "100 más el 21 por ciento" */
		v += neg ? -b : b;
	}
	if (ct[ci].t == C_PCT) { ci++; v /= 100; }
	return v;
}
/* 1 = worked out (*v), 0 = this is no sum, 2 = divided by zero, 3 = the root of a negative number.
 * asked: "cuánto es" was said, so a bare number is good too. "y por tres", "más cinco" go on from the last result. */
static int calcula(const char *s, int asked, double *v) {
	c_split(s);
	u32 skip = 0;
	/* What comes before the sum. */
	static const char PRE[][10] = {"cuanto", "cuantos", "es", "son", "hace", "da", "calcula", "calculame", "calcular", "dime", "suma", "resta", "me", "seria", "y", "eso", "resultado", "quiero", "por"};
	while (skip < cwn) {
		int hit = 0; for (u32 i = 0; i < sizeof PRE / sizeof PRE[0]; i++) if (c_eq(cw[skip], PRE[i])) hit = 1;
		if (!hit) break;
		if (c_eq(cw[skip], "por") && !c_is(skip + 1, "favor")) break;
		if (c_eq(cw[skip], "por")) skip++;
		if (skip < cwn && (c_eq(cw[skip], "cuanto") || c_eq(cw[skip], "calcula") || c_eq(cw[skip], "calculame"))) asked = 1;
		skip++;
	}
	if (skip) { for (u32 i = skip; i < cwn; i++) for (u32 k = 0; k < 14; k++) cw[i - skip][k] = cw[i][k]; cwn -= skip < cwn ? skip : cwn; }
	if (cwn >= 2 && c_is(cwn - 2, "por") && c_is(cwn - 1, "favor")) cwn -= 2;
	if (cwn && (c_is(cwn - 1, "igual"))) cwn--;
	if (!cwn || !c_tokens()) return 0;
	u32 ops = 0; for (u32 i = 0; i < cn; i++) if (ct[i].t != C_NUM && ct[i].t != C_DE) ops++;
	if (!ops && !(asked && cn == 1)) return 0;
	if (c_hay && (ct[0].t == C_MAS || ct[0].t == C_POR || ct[0].t == C_ENTRE || ct[0].t == C_ELEVA || ct[0].t == C_CUAD || ct[0].t == C_CUBO || (ct[0].t == C_MENOS && !asked))) {
		if (cn > 60) return 0;
		for (u32 i = cn + 1; i; i--) ct[i] = ct[i - 1];
		ct[0].t = C_NUM; ct[0].v = c_ultimo; cn++;
	}
	ci = 0; cbad = 0; double r = c_sum();
	if (cbad > 1) return cbad;
	if (cbad || ct[ci].t != C_FIN || r != r) return 0;
	c_ultimo = r; c_hay = 1; *v = r; return 1;
}
/* A number to be said: "1250", "3 coma 5", "menos 2 coma 0 5". VOZ stops at a comma, so it goes as a word. */
static u32 c_say(char *o, u32 n, double v) {
	if (v < 0) { const char *m = "menos "; while (*m) o[n++] = *m++; v = -v; }
	if (v >= 1e15) { const char *m = "un número demasiado grande para decirlo"; while (*m) o[n++] = *m++; o[n] = 0; return n; }
	u64 a = (u64)v; u32 f = (u32)((v - (double)a) * 10000 + 0.5); if (f >= 10000) { a++; f = 0; }
	char b[24]; u32 k = 0; do b[k++] = (char)('0' + a % 10); while (a /= 10); while (k) o[n++] = b[--k];
	if (f) {
		const char *m = " coma "; while (*m) o[n++] = *m++;
		char d[4]; for (int i = 3; i >= 0; i--) { d[i] = (char)('0' + f % 10); f /= 10; }
		u32 e = 4; while (e && d[e - 1] == '0') e--;
		u32 i = 0; while (d[i] == '0') { o[n++] = '0'; o[n++] = ' '; i++; }
		while (i < e) o[n++] = d[i++];
	}
	o[n] = 0; return n;
}
#endif
