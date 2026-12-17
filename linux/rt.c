/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* What the compiler calls for 128-bit division (compiler-rt's builtins, which llvm-mingw has only for Windows). */
typedef unsigned __int128 u128;
typedef __int128 i128;
static u128 udivmod(u128 n, u128 d, u128 *rem) {
	if (d == 0) { if (rem) *rem = 0; return 0; }
	if (d > n) { if (rem) *rem = n; return 0; }
	u128 q = 0, r = 0;
	for (int i = 127; i >= 0; i--) {
		r = (r << 1) | ((n >> i) & 1);
		if (r >= d) { r -= d; q |= (u128)1 << i; }
	}
	if (rem) *rem = r;
	return q;
}
u128 __udivti3(u128 n, u128 d) { return udivmod(n, d, 0); }
u128 __umodti3(u128 n, u128 d) { u128 r; udivmod(n, d, &r); return r; }
i128 __divti3(i128 a, i128 b) { int s = (a < 0) ^ (b < 0); u128 q = udivmod(a < 0 ? -(u128)a : (u128)a, b < 0 ? -(u128)b : (u128)b, 0); return s ? -(i128)q : (i128)q; }
i128 __modti3(i128 a, i128 b) { u128 r; udivmod(a < 0 ? -(u128)a : (u128)a, b < 0 ? -(u128)b : (u128)b, &r); return a < 0 ? -(i128)r : (i128)r; }
