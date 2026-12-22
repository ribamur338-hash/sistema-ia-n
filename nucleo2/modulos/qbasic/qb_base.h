/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC: memory, strings, errors, numbers (printing and reading them as QBasic does) and the maths, with no library. */

static const struct QbHost *H;
char qb_message[160];

/* ---- Errors: QBasic's numbers; the run loop catches them (__builtin_longjmp, no library needed) ---- */
enum {
	E_NEXT_SIN_FOR = 1, E_SYNTAX = 2, E_RETURN = 3, E_DATA = 4, E_ILLEGAL = 5, E_OVERFLOW = 6, E_MEMORY = 7,
	E_LABEL = 8, E_SUBSCRIPT = 9, E_DUPDEF = 10, E_DIV0 = 11, E_TYPE = 13, E_STRSPACE = 14, E_STRCOMPLEX = 16,
	E_NORESUME = 19, E_RESUME = 20, E_STACK = 28, E_FOR_SIN_NEXT = 26, E_WEND = 30, E_WHILE = 29,
	E_BLOCK = 0x7f, E_BADFILENUM = 52, E_NOTFOUND = 53, E_BADMODE = 54, E_OPEN = 55, E_IOERR = 57, E_EXISTS = 58,
	E_PASTEND = 62, E_BADRECNUM = 63, E_BADNAME = 64, E_TOOMANY = 67, E_RENAME = 74, E_PATH = 76,
	E_ARGS = 0x7e, E_STOP = 0x7d, E_NOINPUT = 0x7c, E_END = 0x7b
};
static const struct { uint8_t n; const char *s; } MSGS[] = {
	{1, "NEXT sin FOR"}, {2, "error de sintaxis"}, {3, "RETURN sin GOSUB"}, {4, "no quedan datos (DATA)"},
	{5, "llamada a funcion no valida"}, {6, "desbordamiento"}, {7, "sin memoria"}, {8, "etiqueta no definida"},
	{9, "subindice fuera de rango"}, {10, "definicion duplicada"}, {11, "division entre cero"},
	{13, "tipos no coinciden"}, {14, "sin espacio para textos"}, {16, "expresion de texto demasiado compleja"},
	{19, "sin RESUME"}, {20, "RESUME sin error"}, {26, "FOR sin NEXT"}, {28, "sin espacio en la pila"},
	{29, "WHILE sin WEND"}, {30, "WEND sin WHILE"}, {52, "numero de archivo no valido"},
	{53, "archivo no encontrado"}, {54, "modo de archivo no valido"}, {55, "el archivo ya esta abierto"},
	{57, "error de entrada/salida"}, {58, "el archivo ya existe"}, {62, "lectura mas alla del final"},
	{63, "numero de registro no valido"}, {64, "nombre de archivo no valido"}, {67, "demasiados archivos"},
	{74, "cambio de nombre entre discos"}, {76, "ruta no encontrada"}, {0x7f, "bloque sin cerrar o mal anidado"},
	{0x7e, "numero de argumentos no valido"}, {0x7d, "programa detenido"}, {0x7c, "no quedan lineas de entrada para INPUT"},
};
/* Our own setjmp / longjmp (2026-12-13: __builtin_setjmp crashes on the Windows compiler). They keep the registers
 * a call must keep: System V in Sistema IA Ñ, Microsoft x64 (with xmm6-15) in the Windows tester. */
typedef uint64_t qjb[32];
__attribute__((naked, returns_twice, used)) static int qsetjmp(qjb b) {
#ifdef _WIN32
	__asm__("mov %rbx,0(%rcx)\n mov %rbp,8(%rcx)\n mov %r12,16(%rcx)\n mov %r13,24(%rcx)\n mov %r14,32(%rcx)\n mov %r15,40(%rcx)\n"
	        "lea 8(%rsp),%rdx\n mov %rdx,48(%rcx)\n mov (%rsp),%rdx\n mov %rdx,56(%rcx)\n mov %rdi,64(%rcx)\n mov %rsi,72(%rcx)\n"
	        "movdqu %xmm6,80(%rcx)\n movdqu %xmm7,96(%rcx)\n movdqu %xmm8,112(%rcx)\n movdqu %xmm9,128(%rcx)\n movdqu %xmm10,144(%rcx)\n"
	        "movdqu %xmm11,160(%rcx)\n movdqu %xmm12,176(%rcx)\n movdqu %xmm13,192(%rcx)\n movdqu %xmm14,208(%rcx)\n movdqu %xmm15,224(%rcx)\n"
	        "xor %eax,%eax\n ret\n");
#else
	__asm__("mov %rbx,0(%rdi)\n mov %rbp,8(%rdi)\n mov %r12,16(%rdi)\n mov %r13,24(%rdi)\n mov %r14,32(%rdi)\n mov %r15,40(%rdi)\n"
	        "lea 8(%rsp),%rdx\n mov %rdx,48(%rdi)\n mov (%rsp),%rdx\n mov %rdx,56(%rdi)\n xor %eax,%eax\n ret\n");
#endif
}
__attribute__((naked, noreturn, used)) static void qlongjmp(qjb b) {
#ifdef _WIN32
	__asm__("mov 0(%rcx),%rbx\n mov 8(%rcx),%rbp\n mov 16(%rcx),%r12\n mov 24(%rcx),%r13\n mov 32(%rcx),%r14\n mov 40(%rcx),%r15\n"
	        "mov 64(%rcx),%rdi\n mov 72(%rcx),%rsi\n"
	        "movdqu 80(%rcx),%xmm6\n movdqu 96(%rcx),%xmm7\n movdqu 112(%rcx),%xmm8\n movdqu 128(%rcx),%xmm9\n movdqu 144(%rcx),%xmm10\n"
	        "movdqu 160(%rcx),%xmm11\n movdqu 176(%rcx),%xmm12\n movdqu 192(%rcx),%xmm13\n movdqu 208(%rcx),%xmm14\n movdqu 224(%rcx),%xmm15\n"
	        "mov 48(%rcx),%rsp\n mov $1,%eax\n jmp *56(%rcx)\n");
#else
	__asm__("mov 0(%rdi),%rbx\n mov 8(%rdi),%rbp\n mov 16(%rdi),%r12\n mov 24(%rdi),%r13\n mov 32(%rdi),%r14\n mov 40(%rdi),%r15\n"
	        "mov 48(%rdi),%rsp\n mov $1,%eax\n jmp *56(%rdi)\n");
#endif
}
static qjb jb_cur;                      /* the innermost run loop's jump buffer */
static int err_code;
static void qerr(int code) { err_code = code; qlongjmp(jb_cur); }
static const char *err_text(int n) {
	for (uint32_t i = 0; i < sizeof MSGS / sizeof MSGS[0]; i++) if (MSGS[i].n == n) return MSGS[i].s;
	return "error sin nombre";
}

/* ---- Memory ---- */
static void *mset(void *d, int c, uint64_t n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
static void *mcpy(void *d, const void *s, uint64_t n) { uint8_t *p = d; const uint8_t *q = s; while (n--) *p++ = *q++; return d; }
static void *mmove(void *d, const void *s, uint64_t n) {
	uint8_t *p = d; const uint8_t *q = s;
	if (p < q) while (n--) *p++ = *q++; else { p += n; q += n; while (n--) *--p = *--q; }
	return d;
}
/* Blocks of 32..64 KiB in size classes out of 1 MiB arenas; bigger ones straight from the host. Every host block
 * is listed, so everything goes back when the program ends. */
#define NCLS 12
struct Chunk { struct Chunk *next; uint64_t bytes; };
static struct Chunk *chunks;
static void *freel[NCLS];
static uint8_t *arena; static uint64_t arena_left;
static uint64_t mem_used;
static void *host_block(uint64_t bytes) {
	bytes = (bytes + sizeof(struct Chunk) + 4095) & ~4095ull;
	struct Chunk *c = H->alloc(bytes);
	if (!c) return 0;
	c->bytes = bytes; c->next = chunks; chunks = c; mem_used += bytes;
	return c + 1;
}
static void host_unblock(void *p) {
	struct Chunk *c = (struct Chunk *)p - 1, **l = &chunks;
	while (*l && *l != c) l = &(*l)->next;
	if (*l) *l = c->next;
	mem_used -= c->bytes; H->free(c, c->bytes);
}
static void *qalloc(uint64_t n) {
	n += 16;
	uint32_t c = 0; uint64_t s = 32;
	while (s < n && c < NCLS) { s <<= 1; c++; }
	uint64_t *p;
	if (c >= NCLS) {
		p = host_block(n);
		if (!p) qerr(E_MEMORY);
		p[0] = 0xB16B16; p[1] = n;
		return p + 2;
	}
	if (freel[c]) { p = freel[c]; freel[c] = *(void **)p; }
	else {
		if (arena_left < s) { arena = host_block(1 << 20); if (!arena) qerr(E_MEMORY); arena_left = (1 << 20); }
		p = (uint64_t *)arena; arena += s; arena_left -= s;
	}
	mset(p, 0, s);
	p[0] = c; return p + 2;
}
static void qfree(void *q) {
	if (!q) return;
	uint64_t *p = (uint64_t *)q - 2;
	if (p[0] == 0xB16B16) { host_unblock(p); return; }
	uint32_t c = (uint32_t)p[0];
	*(void **)p = freel[c]; freel[c] = p;
}
static void mem_all_free(void) {
	while (chunks) { struct Chunk *c = chunks; chunks = c->next; H->free(c, c->bytes); }
	mset(freel, 0, sizeof freel); arena = 0; arena_left = 0; mem_used = 0;
}

/* ---- Strings: counted, owned by whoever holds them ---- */
typedef struct QS { int32_t len; char d[]; } QS;
#define QS_MAX 0x7f000000            /* 2026-12-20: were 32767; now what the memory gives */
static QS *qs_new(const char *s, int32_t n) {
	if (n < 0) n = 0;
	if (n > QS_MAX) qerr(E_STRSPACE);
	QS *r = qalloc(sizeof(QS) + (uint64_t)n + 1);
	r->len = n; if (s) mcpy(r->d, s, (uint64_t)n);
	r->d[n] = 0; return r;
}
static QS *qs_dup(const QS *s) { return s ? qs_new(s->d, s->len) : qs_new("", 0); }
static int32_t slen(const char *s) { int32_t n = 0; while (s[n]) n++; return n; }
static int scmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (uint8_t)*a - (uint8_t)*b; }
static int up(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }

/* ---- Maths on the x87: no library, enough digits for DOUBLE ---- */
typedef long double LD;
static double f_sqrt(double x) { double r; __asm__("sqrtsd %1,%0" : "=x"(r) : "x"(x)); return r; }
static LD x_sin(LD x) { __asm__("fsin" : "+t"(x)); return x; }
static LD x_cos(LD x) { __asm__("fcos" : "+t"(x)); return x; }
static LD x_atan2(LD y, LD x) { LD r; __asm__("fpatan" : "=t"(r) : "0"(x), "u"(y) : "st(1)"); return r; }
static LD x_log2(LD x) { LD r; __asm__("fld1\n\tfxch\n\tfyl2x" : "=t"(r) : "0"(x)); return r; }
static LD x_exp2(LD x) {        /* 2^x = 2^int * 2^frac */
	LD i, f, r;
	__asm__("frndint" : "=t"(i) : "0"(x));
	f = x - i;
	__asm__("f2xm1" : "=t"(r) : "0"(f)); r += 1;
	__asm__("fscale" : "=t"(r) : "0"(r), "u"(i));
	return r;
}
static const LD LN2 = 0.6931471805599453094172321L, LOG2E = 1.4426950408889634073599247L;
static LD x_log(LD x) { return x_log2(x) * LN2; }
static LD x_exp(LD x) { return x_exp2(x * LOG2E); }
static LD reduce(LD x) {        /* fsin and fcos want |x| < 2^63; bring it near 0 */
	static const LD TWO_PI = 6.283185307179586476925287L;
	if (x > 1e6L || x < -1e6L) { LD k; LD q = x / TWO_PI; __asm__("frndint" : "=t"(k) : "0"(q)); x -= k * TWO_PI; }
	return x;
}
static double f_floor(double x) {
	if (x >= 4503599627370496.0 || x <= -4503599627370496.0) return x;
	double t = (double)(int64_t)x;
	return t > x ? t - 1 : t;
}
static double f_trunc(double x) { if (x >= 4503599627370496.0 || x <= -4503599627370496.0) return x; return (double)(int64_t)x; }
/* Round half to even, as CINT and CLNG do (2.5 -> 2, 3.5 -> 4). */
static double f_rint(double x) {
	double f = f_floor(x), d = x - f;
	if (d > 0.5) return f + 1;
	if (d < 0.5) return f;
	return f_floor(f / 2) * 2 == f ? f : f + 1;
}
static LD p10(int e) {
	LD r = 1, b = 10; int n = e < 0 ? -e : e;
	while (n) { if (n & 1) r *= b; b *= b; n >>= 1; }
	return e < 0 ? 1 / r : r;
}

/* ---- Numbers to text, the way QBasic prints them ---- */
enum { T_INT = 1, T_LNG, T_SNG, T_DBL, T_STR, T_REC, T_FIX };   /* T_FIX: STRING * n */
static double to_sng(double v) { return (double)(float)v; }
/* The N significant digits of x > 0: x ~ 0.d1 d2 .. dN * 10^(e+1); returns how many after dropping trailing zeros. */
static int digits_of(double x, int N, char *dig, int *exp10) {
	int e = 0; LD v = x;
	{ LD l = x_log2(v) * 0.30102999566398119521L; LD f; __asm__("frndint" : "=t"(f) : "0"(l - 0.5L)); e = (int)f; }
	uint64_t lim = 1; for (int i = 0; i < N; i++) lim *= 10;
	uint64_t u = 0;
	for (int tries = 0; tries < 4; tries++) {
		LD s = v * p10(N - 1 - e);
		LD r; __asm__("frndint" : "=t"(r) : "0"(s));
		if (r >= (LD)lim) { e++; continue; }
		if (r < (LD)(lim / 10)) { e--; continue; }
		u = (uint64_t)r; break;
	}
	if (!u) u = lim / 10;
	for (int i = N - 1; i >= 0; i--) { dig[i] = (char)('0' + u % 10); u /= 10; }
	int n = N; while (n > 1 && dig[n - 1] == '0') n--;
	*exp10 = e; return n;
}
/* The number alone (no leading space, no trailing space): "-1.5", ".5", "1E+07", "1.234D-12". */
static int fmt_num(char *o, double v, int t) {
	int n = 0;
	if (v < 0) { o[n++] = '-'; v = -v; }
	if (t == T_INT || t == T_LNG) {
		char b[24]; int k = 0; uint64_t u = (uint64_t)v;
		do { b[k++] = (char)('0' + u % 10); u /= 10; } while (u);
		while (k) o[n++] = b[--k];
		o[n] = 0; return n;
	}
	if (t == T_SNG) v = to_sng(v);
	if (v == 0) { n = 0; o[n++] = '0'; o[n] = 0; return n; }
	int N = t == T_DBL ? 16 : 7, e; char d[20];
	int nd = digits_of(v, N, d, &e);
	if (e >= 0 && e < N) {
		for (int i = 0; i <= e; i++) o[n++] = i < nd ? d[i] : '0';
		if (nd > e + 1) { o[n++] = '.'; for (int i = e + 1; i < nd; i++) o[n++] = d[i]; }
	} else if (e < 0 && -e - 1 + nd <= N) {
		o[n++] = '.';
		for (int i = 0; i < -e - 1; i++) o[n++] = '0';
		for (int i = 0; i < nd; i++) o[n++] = d[i];
	} else {
		o[n++] = d[0];
		if (nd > 1) { o[n++] = '.'; for (int i = 1; i < nd; i++) o[n++] = d[i]; }
		o[n++] = t == T_DBL ? 'D' : 'E';
		o[n++] = e < 0 ? '-' : '+';
		int a = e < 0 ? -e : e;
		if (a >= 100) o[n++] = (char)('0' + a / 100);
		o[n++] = (char)('0' + a / 10 % 10); o[n++] = (char)('0' + a % 10);
	}
	o[n] = 0; return n;
}

/* ---- Text to numbers: VAL's rules (spaces anywhere are skipped, &H &O &B, E or D exponent) ---- */
static double parse_num(const char *s, int n, int *used, int *type) {
	int i = 0, neg = 0, t = 0;
	#define SKIP while (i < n && (s[i] == ' ' || s[i] == '\t' || s[i] == '\n' || s[i] == '\r')) i++
	SKIP;
	if (i < n && (s[i] == '-' || s[i] == '+')) { neg = s[i] == '-'; i++; SKIP; }
	if (i + 1 < n && s[i] == '&') {
		int base = 8, k = i + 1;
		if (up(s[k]) == 'H') { base = 16; k++; } else if (up(s[k]) == 'O') { k++; } else if (up(s[k]) == 'B') { base = 2; k++; }
		uint64_t u = 0; int any = 0;
		for (; k < n; k++) {
			int c = up(s[k]), d = c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : 99;
			if (d >= base) break;
			u = u * (uint64_t)base + (uint64_t)d; any = 1;
		}
		if (any) {
			i = k;
			if (i < n && s[i] == '&') { i++; if (type) *type = T_LNG; u &= 0xFFFFFFFF; if (used) *used = i; double r = (double)(int32_t)(uint32_t)u; return neg ? -r : r; }
			if (u <= 0xFFFF) { if (type) *type = T_INT; if (used) *used = i; double r = (double)(int16_t)(uint16_t)u; return neg ? -r : r; }
			if (type) *type = T_LNG; if (used) *used = i; double r = (double)(int32_t)(uint32_t)u; return neg ? -r : r;
		}
	}
	uint64_t m = 0; int sig = 0, adj = 0, any = 0, dot = 0, ndig = 0;
	for (; i < n; i++) {
		char c = s[i];
		if (c == ' ' || c == '\t') continue;
		if (c >= '0' && c <= '9') {
			any = 1;
			if (m || c != '0') ndig++;
			if (sig < 19) { m = m * 10 + (uint64_t)(c - '0'); if (m) sig++; if (dot) adj--; }
			else if (!dot) adj++;
		} else if (c == '.' && !dot) dot = 1;
		else break;
	}
	int e = 0;
	if (any && i < n && (up(s[i]) == 'E' || up(s[i]) == 'D')) {
		int k = i + 1, en = 0, any2 = 0;
		if (up(s[i]) == 'D') t = T_DBL;
		while (k < n && s[k] == ' ') k++;
		if (k < n && (s[k] == '-' || s[k] == '+')) { en = s[k] == '-'; k++; }
		while (k < n && (s[k] == ' ' || (s[k] >= '0' && s[k] <= '9'))) { if (s[k] != ' ') { if (e < 10000) e = e * 10 + s[k] - '0'; any2 = 1; } k++; }
		if (any2 || 1) { i = k; if (en) e = -e; if (!t) t = T_SNG; }
	}
	if (used) *used = any ? i : 0;
	LD v = (LD)m * p10(e + adj);
	if (!t) {
		if (dot) t = ndig > 7 ? T_DBL : T_SNG;
		else if (v <= 32767 || (neg && v <= 32768)) t = T_INT;
		else if (v <= 2147483647.0L || (neg && v <= 2147483648.0L)) t = T_LNG;
		else t = ndig > 7 ? T_DBL : T_SNG;
	} else if (t == T_SNG && ndig > 7) t = T_DBL;
	if (type) *type = t;
	double r = (double)v;
	return neg ? -r : r;
	#undef SKIP
}
