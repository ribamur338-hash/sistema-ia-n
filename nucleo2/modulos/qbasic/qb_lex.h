/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: the program as tokens. Keywords, names (with their type letter), numbers, texts, labels and DATA. */

#define KEYWORDS \
 X(ABS,"ABS") X(ACCESS,"ACCESS") X(ALIAS,"ALIAS") X(AND,"AND") X(ANY,"ANY") X(APPEND,"APPEND") X(AS,"AS") \
 X(ASC,"ASC") X(ATN,"ATN") X(BASE,"BASE") X(BEEP,"BEEP") X(BINARY,"BINARY") X(BLOAD,"BLOAD") X(BSAVE,"BSAVE") \
 X(BYVAL,"BYVAL") X(CALL,"CALL") X(CALLS,"CALLS") X(CASE,"CASE") X(CDBL,"CDBL") X(CDECL,"CDECL") X(CHAIN,"CHAIN") \
 X(CHDIR,"CHDIR") X(CHRS,"CHR$") X(CINT,"CINT") X(CIRCLE,"CIRCLE") X(CLEAR,"CLEAR") X(CLNG,"CLNG") X(CLOSE,"CLOSE") \
 X(CLS,"CLS") X(COLOR,"COLOR") X(COM,"COM") X(COMMAND,"COMMAND$") X(COMMON,"COMMON") X(CONST,"CONST") X(COS,"COS") \
 X(CSNG,"CSNG") X(CSRLIN,"CSRLIN") X(CVD,"CVD") X(CVDMBF,"CVDMBF") X(CVI,"CVI") X(CVL,"CVL") X(CVS,"CVS") \
 X(CVSMBF,"CVSMBF") X(DATA,"DATA") X(DATES,"DATE$") X(DECLARE,"DECLARE") X(DEF,"DEF") X(DEFDBL,"DEFDBL") \
 X(DEFINT,"DEFINT") X(DEFLNG,"DEFLNG") X(DEFSNG,"DEFSNG") X(DEFSTR,"DEFSTR") X(DIM,"DIM") X(DO,"DO") \
 X(DOUBLE,"DOUBLE") X(DRAW,"DRAW") X(ELSE,"ELSE") X(ELSEIF,"ELSEIF") X(END,"END") X(ENVIRON,"ENVIRON") \
 X(ENVIRONS,"ENVIRON$") X(EOF,"EOF") X(EQV,"EQV") X(ERASE,"ERASE") X(ERDEV,"ERDEV") X(ERDEVS,"ERDEV$") X(ERL,"ERL") \
 X(ERR,"ERR") X(ERROR,"ERROR") X(EXIT,"EXIT") X(EXP,"EXP") X(FIELD,"FIELD") X(FILEATTR,"FILEATTR") X(FILES,"FILES") \
 X(FIX,"FIX") X(FN,"FN") X(FOR,"FOR") X(FRE,"FRE") X(FREEFILE,"FREEFILE") X(FUNCTION,"FUNCTION") X(GET,"GET") \
 X(GOSUB,"GOSUB") X(GOTO,"GOTO") X(HEXS,"HEX$") X(IF,"IF") X(IMP,"IMP") X(INKEYS,"INKEY$") X(INP,"INP") \
 X(INPUT,"INPUT") X(INPUTS,"INPUT$") X(INSTR,"INSTR") X(INT,"INT") X(INTEGER,"INTEGER") X(IOCTL,"IOCTL") \
 X(IOCTLS,"IOCTL$") X(IS,"IS") X(KEY,"KEY") X(KILL,"KILL") X(LANZAR,"LANZAR") X(LBOUND,"LBOUND") X(LCASES,"LCASE$") X(LEFTS,"LEFT$") \
 X(LEN,"LEN") X(LET,"LET") X(LINE,"LINE") X(LIST,"LIST") X(LOC,"LOC") X(LOCATE,"LOCATE") X(LOCK,"LOCK") X(LOF,"LOF") \
 X(LOG,"LOG") X(LONG,"LONG") X(LOOP,"LOOP") X(LPOS,"LPOS") X(LPRINT,"LPRINT") X(LSET,"LSET") X(LTRIMS,"LTRIM$") \
 X(MIDS,"MID$") X(MKDS,"MKD$") X(MKDIR,"MKDIR") X(MKDMBFS,"MKDMBF$") X(MKIS,"MKI$") X(MKLS,"MKL$") X(MKSS,"MKS$") \
 X(MKSMBFS,"MKSMBF$") X(MOD,"MOD") X(NAME,"NAME") X(NEXT,"NEXT") X(NOT,"NOT") X(OCTS,"OCT$") X(OFF,"OFF") X(ON,"ON") \
 X(OPEN,"OPEN") X(OPTION,"OPTION") X(OR,"OR") X(OUT,"OUT") X(OUTPUT,"OUTPUT") X(PAINT,"PAINT") X(PALETTE,"PALETTE") \
 X(PCOPY,"PCOPY") X(PEEK,"PEEK") X(PEN,"PEN") X(PLAY,"PLAY") X(PMAP,"PMAP") X(POINT,"POINT") X(POKE,"POKE") \
 X(POS,"POS") X(PRESET,"PRESET") X(PRINT,"PRINT") X(PSET,"PSET") X(PUT,"PUT") X(RANDOM,"RANDOM") \
 X(RANDOMIZE,"RANDOMIZE") X(READ,"READ") X(REDIM,"REDIM") X(REM,"REM") X(RESET,"RESET") X(RESTORE,"RESTORE") \
 X(RESUME,"RESUME") X(RETURN,"RETURN") X(RIGHTS,"RIGHT$") X(RMDIR,"RMDIR") X(RND,"RND") X(RSET,"RSET") \
 X(RTRIMS,"RTRIM$") X(RUN,"RUN") X(SADD,"SADD") X(SCREEN,"SCREEN") X(SEEK,"SEEK") X(SEG,"SEG") X(SELECT,"SELECT") \
 X(SETMEM,"SETMEM") X(SGN,"SGN") X(SHARED,"SHARED") X(SHELL,"SHELL") X(SIGNAL,"SIGNAL") X(SIN,"SIN") \
 X(SINGLE,"SINGLE") X(SLEEP,"SLEEP") X(SOUND,"SOUND") X(SPACES,"SPACE$") X(SPC,"SPC") X(SQR,"SQR") X(STATIC,"STATIC") \
 X(STEP,"STEP") X(STICK,"STICK") X(STOP,"STOP") X(STRS,"STR$") X(STRIG,"STRIG") X(STRING,"STRING") \
 X(STRINGS,"STRING$") X(SUB,"SUB") X(SWAP,"SWAP") X(SYSTEM,"SYSTEM") X(TAB,"TAB") X(TAN,"TAN") X(THEN,"THEN") \
 X(TIMES,"TIME$") X(TIMER,"TIMER") X(TO,"TO") X(TROFF,"TROFF") X(TRON,"TRON") X(TYPE,"TYPE") X(UBOUND,"UBOUND") \
 X(UCASES,"UCASE$") X(UEVENT,"UEVENT") X(UNLOCK,"UNLOCK") X(UNTIL,"UNTIL") X(USING,"USING") X(VAL,"VAL") \
 X(VARPTR,"VARPTR") X(VARPTRS,"VARPTR$") X(VARSEG,"VARSEG") X(VIEW,"VIEW") X(WAIT,"WAIT") X(WEND,"WEND") \
 X(WHILE,"WHILE") X(WIDTH,"WIDTH") X(WINDOW,"WINDOW") X(WRITE,"WRITE") X(XOR,"XOR")

enum { TK_ID = 200, TK_NUM, TK_STR, TK_EOL, TK_END, TK_NE, TK_LE, TK_GE,
#define X(a, b) K_##a,
	K_FIRST = 256, KEYWORDS
#undef X
	K_LAST };
static const char *const KW[] = {
#define X(a, b) b,
	KEYWORDS
#undef X
};
#define NKW (K_LAST - K_FIRST - 1)

typedef struct Tok { uint16_t k; uint8_t t; uint8_t f; int32_t v, b, line; double d; } Tok;
/* k: the kind; t: a number's type, a name's type letter (T_INT.. or 0); v: a name's id (with its type letter, once
 * resolved), a text's index, a DATA statement's first item; b: a name's id without its type letter (labels,
 * fields, CONST); f: 1 when a name is followed straight by "(" (array or call). */

static Tok *T; static int32_t nt, tcap;
static QS **strs; static int32_t nstrs, cstrs;          /* texts in the program */
static QS **datas; static int32_t ndata, cdata;          /* DATA items, in order */
static uint8_t *dataq;                                    /* 1 = the item was in quotes */

/* Names: interned, one id per (name, type letter). */
struct Name { char s[42]; uint8_t suf; int32_t next; };
static struct Name *names; static int32_t nnames, cnames;
static int32_t nhash[4096];
static uint32_t hname(const char *s, int suf) { uint32_t h = 2166136261u ^ (uint32_t)suf; while (*s) h = (h ^ (uint8_t)up(*s++)) * 16777619u; return h & 4095; }
static int32_t name_find(const char *s, int suf) {
	uint32_t h = hname(s, suf);
	for (int32_t i = nhash[h]; i >= 0; i = names[i].next) {
		const char *a = names[i].s, *b = s;
		while (*a && up(*a) == up(*b)) { a++; b++; }
		if (!*a && !*b && names[i].suf == suf) return i;
	}
	return -1;
}
static int32_t intern(const char *s, int suf) {
	uint32_t h = hname(s, suf);
	{ int32_t f = name_find(s, suf); if (f >= 0) return f; }
	if (nnames == cnames) {
		int32_t c = cnames ? cnames * 2 : 256;
		struct Name *n = qalloc(sizeof(struct Name) * (uint64_t)c);
		if (names) { mcpy(n, names, sizeof(struct Name) * (uint64_t)nnames); qfree(names); }
		names = n; cnames = c;
	}
	struct Name *n = &names[nnames];
	int i = 0; while (s[i] && i < 41) { n->s[i] = (char)up(s[i]); i++; } n->s[i] = 0;
	n->suf = (uint8_t)suf; n->next = nhash[h]; nhash[h] = nnames;
	return nnames++;
}
static const char SUFCH[] = {0, '%', '&', '!', '#', '$'};

/* Labels: line numbers and names, to the token where their line starts. */
struct Label { int32_t id; int32_t tok; };
static struct Label *labels; static int32_t nlabels, clabels;
static void add_label(int32_t id, int32_t tok) {
	if (nlabels == clabels) {
		int32_t c = clabels ? clabels * 2 : 64;
		struct Label *l = qalloc(sizeof(struct Label) * (uint64_t)c);
		if (labels) { mcpy(l, labels, sizeof(struct Label) * (uint64_t)nlabels); qfree(labels); }
		labels = l; clabels = c;
	}
	labels[nlabels].id = id; labels[nlabels].tok = tok; nlabels++;
}
static int32_t find_label(int32_t id) { for (int32_t i = 0; i < nlabels; i++) if (labels[i].id == id) return labels[i].tok; return -1; }

static Tok *emit(int k, int line) {
	if (nt + 2 >= tcap) {
		int32_t c = tcap ? tcap * 2 : 4096;
		Tok *t = qalloc(sizeof(Tok) * (uint64_t)c);
		if (T) { mcpy(t, T, sizeof(Tok) * (uint64_t)nt); qfree(T); }
		T = t; tcap = c;
	}
	Tok *t = &T[nt++]; mset(t, 0, sizeof *t); t->k = (uint16_t)k; t->line = line; return t;
}
static int32_t add_str(QS ***arr, int32_t *n, int32_t *cap, QS *s) {
	if (*n == *cap) {
		int32_t c = *cap ? *cap * 2 : 64;
		QS **a = qalloc(sizeof(QS *) * (uint64_t)c);
		if (*arr) { mcpy(a, *arr, sizeof(QS *) * (uint64_t)*n); qfree(*arr); }
		*arr = a; *cap = c;
	}
	(*arr)[*n] = s; return (*n)++;
}
static void add_data(const char *s, int n, int quoted) {
	int32_t old = cdata;
	int32_t i = add_str(&datas, &ndata, &cdata, qs_new(s, n));
	if (cdata != old) { uint8_t *q = qalloc((uint64_t)cdata); if (dataq) { mcpy(q, dataq, (uint64_t)old); qfree(dataq); } dataq = q; }
	dataq[i] = (uint8_t)quoted;
}
static int kw_find(const char *w, int n) {
	for (int i = 0; i < NKW; i++) {
		const char *k = KW[i]; int j = 0;
		while (j < n && k[j] && k[j] == up(w[j])) j++;
		if (j == n && !k[j]) return K_FIRST + 1 + i;
	}
	return 0;
}
static int is_alpha(int c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
static int is_digit(int c) { return c >= '0' && c <= '9'; }
static int is_alnum(int c) { return is_alpha(c) || is_digit(c) || c == '_'; }

/* Names with points in them (2026-12-20: "SUB room3.1", "start.flag"), as QBasic has them: a point joins two words
 * unless the first is a record ("DIM p AS Persona": p.x is its field). */
static int32_t *recs; static int32_t nrecs, crecs;
static void find_records(const char *s, uint32_t n) {
	recs = 0; nrecs = crecs = 0;
	uint32_t ws = 0, we = 0; int as = 0, depth = 0;      /* the last word before AS, at no depth */
	for (uint32_t i = 0; i < n; ) {
		char c = s[i];
		if (c == '"') { i++; while (i < n && s[i] != '"' && s[i] != '\n') i++; if (i < n && s[i] == '"') i++; as = 0; we = ws; continue; }
		if (c == '\'') { while (i < n && s[i] != '\n') i++; continue; }
		if (c == '\n') { as = 0; we = ws; depth = 0; i++; continue; }
		if (!is_alpha(c)) {
			if (c == '(') depth++; else if (c == ')') { if (depth) depth--; }
			else if (c != ' ' && c != '\t' && !depth) { as = 0; we = ws; }
			i++; continue;
		}
		uint32_t j = i; while (j < n && is_alnum(s[j])) j++;
		int k = kw_find(s + i, (int)(j - i));
		if (k == K_REM) { while (i < n && s[i] != '\n') i++; continue; }
		if (k == K_AS) { as = we > ws; i = j; continue; }
		if (as && !k) {
			char b[42]; int m = 0; for (uint32_t q = ws; q < we && m < 41; q++) b[m++] = s[q]; b[m] = 0;
			if (nrecs == crecs) { int32_t z = crecs ? crecs * 2 : 64; int32_t *t = qalloc(4 * (uint64_t)z); if (recs) { mcpy(t, recs, 4 * (uint64_t)nrecs); qfree(recs); } recs = t; crecs = z; }
			recs[nrecs++] = intern(b, 0);
		}
		as = 0;
		if (!depth || (j < n && s[j] != ')')) { ws = i; we = j; }   /* a parameter (p AS Persona) counts too */
		i = j;
	}
}
/* The end of the name that starts at i and whose first word ends at j, with its points */
static uint32_t pointed(const char *s, uint32_t n, uint32_t i, uint32_t j) {
	if (j >= n || s[j] != '.' || (i && s[i - 1] == '.')) return j;
	if (j + 1 >= n || !is_alnum(s[j + 1])) return j;
	if (kw_find(s + i, (int)(j - i)) && !is_alpha(s[j + 1])) return j;      /* PRINT.5 */
	char b[42]; int m = 0; for (uint32_t q = i; q < j && m < 41; q++) b[m++] = s[q]; b[m] = 0;
	int32_t id = name_find(b, 0); for (int32_t q = 0; id >= 0 && q < nrecs; q++) if (recs[q] == id) return j;
	while (j + 1 < n && s[j] == '.' && is_alnum(s[j + 1])) { j++; while (j < n && is_alnum(s[j])) j++; }
	return j;
}

static int32_t lex_line;
static void lex(const char *s, uint32_t n) {
	uint32_t i = 0; int line = 1, at_start = 1;
	find_records(s, n);
	while (i <= n) {
		if (i == n) { emit(TK_EOL, line); break; }
		char c = s[i];
		if (c == '\r') { i++; continue; }
		if (c == '\n') { emit(TK_EOL, line); line++; i++; at_start = 1; continue; }
		if (c == ' ' || c == '\t') { i++; continue; }
		if (at_start) {
			at_start = 0;
			if (is_digit(c)) {          /* a line number */
				char b[16]; int k = 0;
				while (i < n && is_digit(s[i]) && k < 15) b[k++] = s[i++];
				b[k] = 0; add_label(intern(b, 0), nt);
				continue;
			}
			if (is_alpha(c)) {          /* "name:" alone is a label */
				uint32_t j = i; while (j < n && is_alnum(s[j])) j++;
				j = pointed(s, n, i, j);
				uint32_t k = j; while (k < n && (s[k] == ' ' || s[k] == '\t')) k++;
				if (k < n && s[k] == ':' && !kw_find(s + i, (int)(j - i))) {
					char b[42]; int m = 0; for (uint32_t q = i; q < j && m < 41; q++) b[m++] = s[q]; b[m] = 0;
					add_label(intern(b, 0), nt); i = k + 1; continue;
				}
			}
		}
		if (c == '\'') { while (i < n && s[i] != '\n') i++; continue; }
		if (c == '_') {                      /* "_" at the end: the statement goes on in the next line (2026-12-20) */
			uint32_t j = i + 1; while (j < n && (s[j] == ' ' || s[j] == '\t' || s[j] == '\r')) j++;
			if (j < n && s[j] == '\n') { line++; i = j + 1; continue; }
		}
		if (c == '"') {
			uint32_t j = i + 1; while (j < n && s[j] != '"' && s[j] != '\n') j++;
			Tok *t = emit(TK_STR, line); t->v = add_str(&strs, &nstrs, &cstrs, qs_new(s + i + 1, (int32_t)(j - i - 1)));
			i = j < n && s[j] == '"' ? j + 1 : j; continue;
		}
		if (is_digit(c) || (c == '.' && i + 1 < n && is_digit(s[i + 1])) || (c == '&' && i + 1 < n && (up(s[i + 1]) == 'H' || up(s[i + 1]) == 'O' || up(s[i + 1]) == 'B' || is_digit(s[i + 1])))) {
			/* a number: digits, point, exponent; no spaces inside here */
			uint32_t j = i;
			if (c == '&') { j += 2; while (j < n && (is_digit(s[j]) || (up(s[j]) >= 'A' && up(s[j]) <= 'F'))) j++; if (j < n && s[j] == '&') j++; }
			else {
				while (j < n && (is_digit(s[j]) || s[j] == '.')) j++;
				if (j < n && (up(s[j]) == 'E' || up(s[j]) == 'D')) {
					uint32_t k = j + 1; if (k < n && (s[k] == '+' || s[k] == '-')) k++;
					if (k < n && is_digit(s[k])) { j = k; while (j < n && is_digit(s[j])) j++; }
				}
			}
			int ty; double v = parse_num(s + i, (int)(j - i), 0, &ty);
			if (j < n && (s[j] == '%' || s[j] == '&' || s[j] == '!' || s[j] == '#')) {
				ty = s[j] == '%' ? T_INT : s[j] == '&' ? T_LNG : s[j] == '!' ? T_SNG : T_DBL; j++;
			}
			Tok *t = emit(TK_NUM, line); t->d = v; t->t = (uint8_t)ty;
			i = j; continue;
		}
		if (is_alpha(c)) {
			uint32_t j = i; while (j < n && is_alnum(s[j])) j++;
			uint32_t j0 = j; j = pointed(s, n, i, j);
			int len = (int)(j - i), k = 0;
			if (j < n && s[j] == '$') k = kw_find(s + i, len + 1);
			if (k) j++;
			else if (j == j0 && !(j < n && s[j] == '$')) k = kw_find(s + i, len);   /* line$, name$: variables (2026-12-20) */
			if (k == K_REM) { while (i < n && s[i] != '\n') i++; continue; }
			if (k == K_DATA) {
				Tok *t = emit(K_DATA, line); t->v = ndata; i = j;
				for (;;) {        /* items up to the end of the line or a ':' outside quotes */
					while (i < n && (s[i] == ' ' || s[i] == '\t')) i++;
					if (i < n && s[i] == '"') {
						uint32_t q = i + 1; while (q < n && s[q] != '"' && s[q] != '\n') q++;
						add_data(s + i + 1, (int)(q - i - 1), 1);
						i = q < n && s[q] == '"' ? q + 1 : q;
						while (i < n && s[i] != ',' && s[i] != '\n' && s[i] != ':') i++;
					} else {
						uint32_t q = i; while (q < n && s[q] != ',' && s[q] != '\n' && s[q] != ':' && s[q] != '\r') q++;
						uint32_t e = q; while (e > i && (s[e - 1] == ' ' || s[e - 1] == '\t')) e--;
						add_data(s + i, (int)(e - i), 0); i = q;
					}
					if (i < n && s[i] == ',') { i++; continue; }
					break;
				}
				continue;
			}
			if (k) { emit(k, line); i = j; continue; }
			int suf = 0;
			if (j < n) { char d = s[j]; suf = d == '%' ? T_INT : d == '&' ? T_LNG : d == '!' ? T_SNG : d == '#' ? T_DBL : d == '$' ? T_STR : 0; if (suf) j++; }
			char b[42]; int m = 0; for (uint32_t q = i; q < i + (uint32_t)len && m < 41; q++) b[m++] = s[q]; b[m] = 0;
			Tok *t = emit(TK_ID, line); t->t = (uint8_t)suf; t->v = intern(b, suf); t->b = intern(b, 0);
			uint32_t q = j; while (q < n && (s[q] == ' ' || s[q] == '\t')) q++;
			t->f = q < n && s[q] == '(';
			i = j; continue;
		}
		if (c == '<' && i + 1 < n && s[i + 1] == '>') { emit(TK_NE, line); i += 2; continue; }
		if (c == '<' && i + 1 < n && s[i + 1] == '=') { emit(TK_LE, line); i += 2; continue; }
		if (c == '>' && i + 1 < n && s[i + 1] == '=') { emit(TK_GE, line); i += 2; continue; }
		if (c == '=' && i + 1 < n && s[i + 1] == '<') { emit(TK_LE, line); i += 2; continue; }
		if (c == '=' && i + 1 < n && s[i + 1] == '>') { emit(TK_GE, line); i += 2; continue; }
		if (c == '?') { emit(K_PRINT, line); i++; continue; }
		emit((uint8_t)c, line); i++;
	}
	emit(TK_END, line);
	lex_line = line;
}

/* Names without a type letter take the one their DEFtype gives, unless they are declared AS something, are
 * constants, fields (after '.') or labels; so x and x! are the same variable, as in QBasic. */
static uint8_t deftype[26];
static void resolve_names(void) {
	uint8_t *keep = qalloc((uint64_t)nnames + 1);     /* base names that keep no letter */
	for (int32_t i = 0; i + 1 < nt; i++) {
		if (T[i].k != TK_ID || T[i].t) continue;
		int32_t j = i + 1;
		if (T[j].k == '(') { int d = 0; for (; j < nt && T[j].k != TK_EOL; j++) { if (T[j].k == '(') d++; else if (T[j].k == ')' && !--d) { j++; break; } } }
		if (T[j].k == K_AS) keep[T[i].b] = 1;
		if (i && T[i - 1].k == K_CONST) keep[T[i].b] = 1;
		if (i && T[i - 1].k == ',' ) {     /* CONST a = 1, b = 2 */
			for (int32_t k = i - 1; k >= 0 && T[k].k != TK_EOL && T[k].k != ':'; k--) if (T[k].k == K_CONST) { keep[T[i].b] = 1; break; }
		}
	}
	/* "rol(a, 1)" is the FUNCTION rol& (2026-12-20: it was taken for an array), unless there is an array rol() */
	int32_t inb = -1; int intp = 0;       /* inside FUNCTION f$, "f = ..." is f$ */
	uint8_t *fnt = qalloc((uint64_t)nnames + 1);
	for (int32_t i = 0; i + 1 < nt; i++) if (T[i].k == K_FUNCTION && T[i + 1].k == TK_ID && T[i + 1].t) fnt[T[i + 1].b] = T[i + 1].t;
	for (int32_t i = 0; i < nt; i++) if (T[i].k == K_DIM || T[i].k == K_REDIM || T[i].k == K_SHARED || T[i].k == K_COMMON || T[i].k == K_STATIC)
		for (; T[i].k != TK_EOL; i++) if (T[i].k == TK_ID && T[i].f) fnt[T[i].b] = 0;
	for (int i = 0; i < 26; i++) deftype[i] = T_SNG;
	for (int32_t i = 0; i < nt; i++) {
		Tok *t = &T[i];
		if (t->k >= K_DEFDBL && t->k <= K_DEFSTR && (i == 0 || T[i - 1].k == TK_EOL || T[i - 1].k == ':')) {
			int ty = t->k == K_DEFINT ? T_INT : t->k == K_DEFLNG ? T_LNG : t->k == K_DEFSNG ? T_SNG : t->k == K_DEFDBL ? T_DBL : T_STR;
			for (int32_t j = i + 1; j < nt && T[j].k != TK_EOL && T[j].k != ':'; j++) {
				if (T[j].k != TK_ID) continue;
				int a = up(names[T[j].b].s[0]) - 'A', b = a;
				if (T[j + 1].k == '-' && T[j + 2].k == TK_ID) { b = up(names[T[j + 2].b].s[0]) - 'A'; j += 2; }
				for (int c = a; c <= b && c < 26; c++) if (c >= 0) deftype[c] = (uint8_t)ty;
			}
			continue;
		}
		if (t->k == K_FUNCTION && (i == 0 || T[i - 1].k == TK_EOL) && T[i + 1].k == TK_ID && T[i + 1].t) { inb = T[i + 1].b; intp = T[i + 1].t; }
		if (t->k == K_FUNCTION && i && T[i - 1].k == K_END) inb = -1;
		if (t->k != TK_ID || t->t) continue;
		if (i && T[i - 1].k == '.') continue;
		if (i && (T[i - 1].k == K_GOTO || T[i - 1].k == K_GOSUB || T[i - 1].k == K_RESTORE || T[i - 1].k == K_RESUME)) continue;
		if (keep[t->b]) continue;
		char nm[42]; mcpy(nm, names[t->b].s, 42);     /* intern may move names */
		int c = up(nm[0]) - 'A';
		t->t = t->b == inb ? intp : t->f && fnt[t->b] ? fnt[t->b] : deftype[c >= 0 && c < 26 ? c : 18];
		t->v = intern(nm, t->t);
	}
	qfree(keep); qfree(fnt);
}
