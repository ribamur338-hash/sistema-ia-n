/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Manejar el PC (2026-12-18, usuario: «opciones para manejar el pc completamente»): la IA ve la pantalla (una foto
 * JPEG reducida) y usa el ratón y el teclado, que entran como si vinieran de USB.MOD (igual que REMOTO.MOD).
 * Va en una tarea aparte: la pantalla sigue con su programa delante. F12 lo para siempre; F10, F11 y F12 no las puede
 * pulsar la IA: son las respuestas del usuario (no, sí, parar). Mientras maneja no puede cambiar los permisos, la clave
 * ni el límite de gasto (la marca "ia.maneja" los cierra en las ventanas de Claude y de Codex). */
extern const struct Kapi *foto_K;
int jpeg_rgb(const unsigned char *rgb, int w, int h, int quality, void (*out)(void *ctx, void *data, int n), void *ctx);
static char *foto; static u32 foto_n;            /* la última foto, en base64 */
#define FOTO_MAX 0x200000u
static u32 ow, oh;                               /* tamaño de la foto entera: en sus puntos da la IA las posiciones */
static u8 resto[3]; static u32 resto_n;
static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static void b64_tres(u32 n) {
	if (foto_n + 5 > FOTO_MAX) return;
	u32 v = (u32)resto[0] << 16 | (u32)(n > 1 ? resto[1] : 0) << 8 | (n > 2 ? resto[2] : 0);
	foto[foto_n++] = B64[v >> 18]; foto[foto_n++] = B64[v >> 12 & 63]; foto[foto_n++] = n > 1 ? B64[v >> 6 & 63] : '='; foto[foto_n++] = n > 2 ? B64[v & 63] : '=';
}
static void b64_pon(void *ctx, void *data, int n) { (void)ctx; const u8 *d = data; for (int i = 0; i < n; i++) { resto[resto_n++] = d[i]; if (resto_n == 3) { b64_tres(3); resto_n = 0; } } }
static void pantalla_mide(void) { ow = P.width; oh = P.height; if (ow > 1280) { oh = (u32)((u64)oh * 1280 / ow); ow = 1280; } if (oh > 1000) { ow = (u32)((u64)ow * 1000 / oh); oh = 1000; } }
/* La pantalla, o el trozo x0..x1, y0..y1 (en puntos de la pantalla), en una foto que cabe en ow x oh. */
static int fotografia(u32 x0, u32 y0, u32 x1, u32 y1) {
	foto_n = 0; resto_n = 0;
	if (x1 > P.width) x1 = P.width;
	if (y1 > P.height) y1 = P.height;
	if (x0 + 8 > x1 || y0 + 8 > y1) return 0;
	u32 sw = x1 - x0, sh = y1 - y0, w = ow, h = (u32)((u64)sh * ow / sw);
	if (h > oh) { h = oh; w = (u32)((u64)sw * oh / sh); }
	if (!w || !h) return 0;
	u64 bytes = (u64)w * h * 3; u8 *rgb = h_alloc(bytes); if (!rgb) return 0;
	for (u32 y = 0; y < h; y++) {
		u32 ya = y0 + (u32)((u64)y * sh / h), yb = y0 + (u32)((u64)(y + 1) * sh / h); if (yb <= ya) yb = ya + 1;
		for (u32 x = 0; x < w; x++) {
			u32 xa = x0 + (u32)((u64)x * sw / w), xb = x0 + (u32)((u64)(x + 1) * sw / w), r = 0, g = 0, b = 0, n = 0; if (xb <= xa) xb = xa + 1;
			for (u32 v = ya; v < yb; v++) for (u32 u = xa; u < xb; u++) { u32 c = P.fb[(u64)v * P.stride + u]; r += c >> 16 & 255; g += c >> 8 & 255; b += c & 255; n++; }
			u8 *o = rgb + ((u64)y * w + x) * 3; o[0] = (u8)(r / n); o[1] = (u8)(g / n); o[2] = (u8)(b / n);
		}
	}
	foto_K = K; jpeg_rgb(rgb, (int)w, (int)h, 80, b64_pon, 0); h_free(rgb, bytes);
	if (resto_n) b64_tres(resto_n);
	foto[foto_n] = 0; if (foto_n > 100 && foto_n + 8 < FOTO_MAX) return 1;
	foto_n = 0; return 0;
}

/* ---- Teclas y ratón ---- */
static u64 cierra(void) { u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory"); return f; }
static void abre(u64 f) { __asm__ volatile("pushq %0;popfq" :: "r"(f) : "memory", "cc"); }
static void byte_tecla(u8 code, int e0) {
	volatile struct Teclas *t = (volatile struct Teclas *)K->find("teclas"), *s = (volatile struct Teclas *)K->find("teclas.scan");
	u64 f = cierra();
	if (e0) { K->key_scan(0xe0); if (s) { s->ring[s->head & 63] = 0xe0; s->head = (s->head + 1) & 63; } }
	K->key_scan(code); if (s) { s->ring[s->head & 63] = code; s->head = (s->head + 1) & 63; }
	if (t && !(code & 0x80)) {
		u8 k = 0;
		if (!e0 && code >= 0x3b && code <= 0x43) k = (u8)(TK_F1 + code - 0x3b);
		else if (e0) k = code == 0x4d ? TK_RIGHT : code == 0x4b ? TK_LEFT : code == 0x50 ? TK_DOWN : code == 0x48 ? TK_UP : 0;
		if (k) { t->ring[t->head & 63] = k; t->head++; }
	}
	abre(f);
}
static void pulsa(u32 code) { int e = code >> 8 & 1; byte_tecla((u8)code, e); K->dormir(25); byte_tecla((u8)(code | 0x80), e); K->dormir(15); }
/* Una letra en el teclado español: 0x100 = con Mayús, 0x200 = con AltGr, 0x400 = tras el acento. */
static u32 tecla_de(u32 c) {
	static const char *const FIL[3] = {"qwertyuiop", "asdfghjkl", "zxcvbnm"}; static const u8 INI[3] = {0x10, 0x1e, 0x2c};
	static const struct { u8 c, k; } SOLO[] = {{' ', 0x39}, {'\n', 0x1c}, {'\t', 0x0f}, {'\'', 0x0c}, {0xa1, 0x0d}, {'+', 0x1b}, {0xf1, 0x27}, {0xba, 0x29}, {0xe7, 0x2b}, {',', 0x33}, {'.', 0x34}, {'-', 0x35}, {'<', 0x56}},
		MAY[] = {{'!', 2}, {'"', 3}, {0xb7, 4}, {'$', 5}, {'%', 6}, {'&', 7}, {'/', 8}, {'(', 9}, {')', 10}, {'=', 11}, {'?', 0x0c}, {0xbf, 0x0d}, {'*', 0x1b}, {0xd1, 0x27}, {0xaa, 0x29}, {0xc7, 0x2b}, {';', 0x33}, {':', 0x34}, {'_', 0x35}, {'>', 0x56}},
		ALT[] = {{'|', 2}, {'@', 3}, {'#', 4}, {'~', 5}, {'[', 0x1a}, {']', 0x1b}, {'{', 0x28}, {'}', 0x2b}, {'\\', 0x29}};
	static const u8 AC[] = {0xe1, 'a', 0xe9, 'e', 0xed, 'i', 0xf3, 'o', 0xfa, 'u', 0xc1, 'A', 0xc9, 'E', 0xcd, 'I', 0xd3, 'O', 0xda, 'U'};
	for (u32 i = 0; i < sizeof(AC); i += 2) if (c == AC[i]) return tecla_de(AC[i + 1]) | 0x400;
	if (c >= '1' && c <= '9') return c - '1' + 2;
	if (c == '0') return 0x0b;
	u32 may = c >= 'A' && c <= 'Z' ? 0x100 : 0, l = may ? c + 32 : c;
	for (u32 r = 0; r < 3; r++) for (u32 i = 0; FIL[r][i]; i++) if ((u32)(u8)FIL[r][i] == l) return (INI[r] + i) | may;
	for (u32 i = 0; i < sizeof(SOLO) / 2; i++) if (SOLO[i].c == c) return SOLO[i].k;
	for (u32 i = 0; i < sizeof(MAY) / 2; i++) if (MAY[i].c == c) return MAY[i].k | 0x100;
	for (u32 i = 0; i < sizeof(ALT) / 2; i++) if (ALT[i].c == c) return ALT[i].k | 0x200;
	return 0;
}
static int escribe(const char *utf) {
	u32 n = slen(utf);
	for (u32 i = 0; i < n;) {
		u32 cp = utf8_next((const u8 *)utf, n, &i); if (cp == '\r') continue;
		if (cp >= 0x100) { cp = (u8)uni_437(cp); if (cp >= 0x80) continue; }
		if (cp == '`' || cp == '^' || cp == 0xfc) {    /* con las teclas muertas */
			if (cp != '`') byte_tecla(0x2a, 0);
			pulsa(cp == 0xfc ? 0x28 : 0x1a);
			if (cp != '`') byte_tecla(0xaa, 0);
			pulsa(cp == 0xfc ? 0x16 : 0x39); continue;
		}
		u32 t = tecla_de(cp); if (!t) continue;
		if (t & 0x400) pulsa(0x28);
		if (t & 0x100) byte_tecla(0x2a, 0);
		if (t & 0x200) byte_tecla(0x38, 1);
		pulsa(t & 0xff);
		if (t & 0x100) byte_tecla(0xaa, 0);
		if (t & 0x200) byte_tecla(0xb8, 1);
		if (parado()) return 0;
	}
	return 1;
}
/* El nombre de una tecla (los de xdotool y los de OpenAI), sin mirar mayúsculas: su código, 0x100 = con E0; 0 = no. */
static u32 nombre_tecla(const char *s) {
	static const struct { char n[12]; u16 k; } T[] = {{"return", 0x1c}, {"enter", 0x1c}, {"kp_enter", 0x1c}, {"escape", 1}, {"esc", 1}, {"tab", 0x0f}, {"backspace", 0x0e}, {"space", 0x39}, {"delete", 0x153}, {"del", 0x153},
		{"up", 0x148}, {"arrowup", 0x148}, {"down", 0x150}, {"arrowdown", 0x150}, {"left", 0x14b}, {"arrowleft", 0x14b}, {"right", 0x14d}, {"arrowright", 0x14d}, {"home", 0x147}, {"end", 0x14f}, {"page_up", 0x149}, {"pageup", 0x149}, {"prior", 0x149},
		{"page_down", 0x151}, {"pagedown", 0x151}, {"next", 0x151}, {"insert", 0x152}, {"ctrl", 0x1d}, {"control", 0x1d}, {"control_l", 0x1d}, {"shift", 0x2a}, {"shift_l", 0x2a}, {"alt", 0x38}, {"alt_l", 0x38}, {"altgr", 0x138}, {"alt_r", 0x138},
		{"f1", 0x3b}, {"f2", 0x3c}, {"f3", 0x3d}, {"f4", 0x3e}, {"f5", 0x3f}, {"f6", 0x40}, {"f7", 0x41}, {"f8", 0x42}, {"f9", 0x43}, {"minus", 0x35}, {"plus", 0x1b}, {"period", 0x34}, {"comma", 0x33}};
	char b[16]; u32 k = 0; for (; s[k] && k < 15; k++) b[k] = s[k] >= 'A' && s[k] <= 'Z' ? (char)(s[k] + 32) : s[k]; b[k] = 0;
	if (k == 1) return tecla_de((u8)b[0]) & 0xff;
	for (u32 i = 0; i < sizeof(T) / sizeof(T[0]); i++) if (same(T[i].n, b)) return T[i].k;
	return 0;
}
/* "ctrl+shift+s": sus teclas en orden; cuántas, 0 si alguna no existe. */
static u32 combo(const char *s, u32 *t) {
	u32 n = 0;
	while (*s && n < 5) { char b[16]; u32 k = 0; while (*s && (*s != '+' || !k) && k < 15) b[k++] = *s++; b[k] = 0; if (*s == '+') s++; if (!(t[n] = nombre_tecla(b))) return 0; n++; }
	return n;
}
static void aprieta(const u32 *t, u32 n) { for (u32 i = 0; i < n; i++) { byte_tecla((u8)t[i], t[i] >> 8 & 1); K->dormir(20); } }
static void suelta(const u32 *t, u32 n) { while (n--) { byte_tecla((u8)(t[n] | 0x80), t[n] >> 8 & 1); K->dormir(15); } }
static u32 rbot;
static void mueve(u32 x, u32 y) { u64 f = cierra(); raton->x = (int)(x < P.width ? x : P.width - 1); raton->y = (int)(y < P.height ? y : P.height - 1); raton->buttons = rbot; raton->ready = 1; raton->packets++; abre(f); K->dormir(60); }
static void botones(u32 b) { rbot = b; u64 f = cierra(); raton->buttons = b; raton->packets++; abre(f); K->dormir(80); }
static void rueda(int n) { for (int i = 0; i < (n < 0 ? -n : n) && i < 40; i++) { u64 f = cierra(); raton->pad += n > 0 ? 1u : (u32)-1; raton->packets++; abre(f); K->dormir(60); } }

/* ---- El letrero: arriba, en medio; se quita antes de cada foto ---- */
static u32 *let_bajo; static u32 let_x, let_w, let_h; static char let_t[160]; static int let_on;
static u32 let_color(u32 x, u32 y) {       /* del letrero, en puntos de la pantalla */
	u32 k = P.width >= 1600 ? 2 : 1, c = x / k, r = y / k; if (r < 4 || r >= 20 || c < 8) return 0x7c2d12; c -= 8;
	if (c / 8 >= slen(let_t)) return 0x7c2d12;
	return ((const volatile u8 *)0xB000)[(u32)(u8)let_t[c / 8] * 16 + r - 4] & (0x80 >> (c & 7)) ? 0xffffff : 0x7c2d12;
}
static void letrero_quita(void) { if (!let_on) return; let_on = 0; for (u32 y = 0; y < let_h; y++) for (u32 x = 0; x < let_w; x++) if (px_get(let_x + x, y) == let_color(x, y)) px_set(let_x + x, y, let_bajo[y * let_w + x]); }
static void letrero(const char *t) {
	letrero_quita(); u32 k = P.width >= 1600 ? 2 : 1, m = P.width / (8 * k) - 3; if (m > sizeof(let_t)) m = sizeof(let_t);
	add(let_t, 0, m, t);
	if (!let_bajo) { let_bajo = K->alloc(((u64)P.width * 24 * k * 4 + 4095) / 4096); if (!let_bajo) return; }
	let_w = (slen(let_t) + 2) * 8 * k; let_h = 24 * k; let_x = (P.width - let_w) / 2;
	for (u32 y = 0; y < let_h; y++) for (u32 x = 0; x < let_w; x++) { let_bajo[y * let_w + x] = px_get(let_x + x, y); px_set(let_x + x, y, let_color(x, y)); }
	let_on = 1;
}

/* ---- Lo que pide la IA. Devuelve 0 = hecho, 1 = mal (dicho en C->out) ---- */
static u32 saca_foto(void) { letrero_quita(); int ok = fotografia(0, 0, P.width, P.height); if (modo == 2) letrero(LETRERO); return (u32)ok; }
static u32 ent(const u8 *b, u32 n, u32 i) { return i < n && b[i] >= '0' && b[i] <= '9' ? (u32)js_num(b, n, i) : 0; }
static int punto_de(const u8 *b, u32 n, u32 arr, u32 *x, u32 *y) {
	u32 at = 0, a = arr < n ? js_next(b, n, arr, &at) : n; if (a >= n) return 0;
	u32 c = js_next(b, n, arr, &at); if (c >= n) return 0;
	*x = (u32)((u64)ent(b, n, a) * P.width / ow); *y = (u32)((u64)ent(b, n, c) * P.height / oh); return 1;
}
static void clics(u32 boton, u32 veces) { for (u32 i = 0; i < veces; i++) { botones(boton); botones(0); } }
static void espera(u32 decimas) { for (u32 i = 0; i < decimas && !parado(); i++) K->dormir(100); }
static u32 ordenador(const u8 *b, u32 n, u32 name, u32 in, u32 *len) {
	char *o = C->out; u32 x, y, t[5], nt = 0; static char tt[0x4000];
#define MAL(s) do { *len = add(o, 0, OUT_BYTES, s); return 1; } while (0)
#define ES(s) js_is(b, n, name, s)
	*len = add(o, 0, OUT_BYTES, "OK");
	if (modo != 2) MAL("Ahora no manejas el PC: solo cuando el usuario pulsa el boton Manejar el PC.");
	u32 tn = js_str(b, n, js_key(b, n, in, "text"), tt, sizeof(tt)), co = js_key(b, n, in, "coordinate"), du = js_key(b, n, in, "duration");
	if (ES("screenshot")) { if (!saca_foto()) MAL("No se pudo fotografiar la pantalla."); *len = 0; return 0; }
	if (ES("zoom")) {
		u32 v[4], at = 0, q = 0, re = js_key(b, n, in, "region"); if (re < n) for (u32 e; q < 4 && (e = js_next(b, n, re, &at)) < n;) v[q++] = ent(b, n, e);
		if (q < 4) MAL("Falta la zona.");
		letrero_quita();
		int ok = fotografia((u32)((u64)v[0] * P.width / ow), (u32)((u64)v[1] * P.height / oh), (u32)((u64)v[2] * P.width / ow), (u32)((u64)v[3] * P.height / oh)); letrero(LETRERO);
		if (!ok) MAL("Zona no valida.");
		*len = 0; return 0;
	}
	if (ES("type")) { if (!escribe(tt)) MAL("El usuario lo ha parado."); return 0; }
	if (ES("key") || ES("hold_key")) {
		if (!(nt = combo(tt, t))) MAL("Tecla desconocida (F10, F11 y F12 son del usuario).");
		if (ES("hold_key")) { u32 s = ent(b, n, du); aprieta(t, nt); espera(s > 60 ? 600 : s * 10); suelta(t, nt); return 0; }
		u32 r = ent(b, n, js_key(b, n, in, "repeat")); if (!r) r = 1;
		for (u32 i = 0; i < r && i < 100 && !parado(); i++) { aprieta(t, nt); suelta(t, nt); }
		return 0;
	}
	if (ES("wait")) { u32 s = ent(b, n, du); espera(!s ? 10 : s > 300 ? 3000 : s * 10); return 0; }
	if (ES("cursor_position")) { u32 k = add_num(o, 0, OUT_BYTES, (u64)(u32)raton->x * ow / P.width); k = add(o, k, OUT_BYTES, ","); *len = add_num(o, k, OUT_BYTES, (u64)(u32)raton->y * oh / P.height); return 0; }
	if (ES("left_mouse_down")) { botones(1); return 0; }
	if (ES("left_mouse_up")) { botones(0); return 0; }
	if (ES("left_click_drag")) {
		if (!punto_de(b, n, js_key(b, n, in, "start_coordinate"), &x, &y)) MAL("Falta el punto de salida.");
		mueve(x, y); botones(1); if (!punto_de(b, n, co, &x, &y)) { botones(0); MAL("Falta el punto de llegada."); }
		mueve(x, y); botones(0); return 0;
	}
	if (co < n && punto_de(b, n, co, &x, &y)) mueve(x, y);
	if (ES("mouse_move")) return 0;
	if (ES("scroll")) {
		int c = (int)ent(b, n, js_key(b, n, in, "scroll_amount")); u32 d = js_key(b, n, in, "scroll_direction");
		if (js_is(b, n, d, "left") || js_is(b, n, d, "right")) MAL("Este raton no tiene rueda de lado.");
		rueda(js_is(b, n, d, "up") ? c : -c); return 0;
	}
	if (tn && !(nt = combo(tt, t))) MAL("Tecla desconocida.");
	u32 bt = ES("right_click") ? 2 : ES("middle_click") ? 4 : 1, vz = ES("left_click") || bt != 1 ? 1 : ES("double_click") ? 2 : ES("triple_click") ? 3 : 0;
	if (!vz) MAL("Accion desconocida.");
	aprieta(t, nt); clics(bt, vz); suelta(t, nt); return 0;
#undef ES
}
#ifdef CODEX
/* Las acciones de OpenAI (computer_call): una lista en "actions". */
static u32 px_de(const u8 *b, u32 n, u32 a) { return (u32)((u64)ent(b, n, js_key(b, n, a, "x")) * P.width / ow); }
static u32 py_de(const u8 *b, u32 n, u32 a) { return (u32)((u64)ent(b, n, js_key(b, n, a, "y")) * P.height / oh); }
static void codex_accion(const u8 *b, u32 n, u32 a) {
	u32 ty = js_key(b, n, a, "type"), t[5], nt = 0, ks = js_key(b, n, a, "keys"), at = 0; static char tt[0x4000]; char kn[24];
	if (ks < n && b[ks] == '[') for (u32 e; nt < 5 && (e = js_next(b, n, ks, &at)) < n;) { js_str(b, n, e, kn, sizeof(kn)); u32 k = nombre_tecla(kn); if (k) t[nt++] = k; }
	if (js_is(b, n, ty, "type")) { js_str(b, n, js_key(b, n, a, "text"), tt, sizeof(tt)); escribe(tt); }
	else if (js_is(b, n, ty, "keypress")) { aprieta(t, nt); suelta(t, nt); }
	else if (js_is(b, n, ty, "wait")) espera(20);
	else if (js_is(b, n, ty, "move")) mueve(px_de(b, n, a), py_de(b, n, a));
	else if (js_is(b, n, ty, "click") || js_is(b, n, ty, "double_click")) {
		u32 bt = js_key(b, n, a, "button"); mueve(px_de(b, n, a), py_de(b, n, a)); aprieta(t, nt);
		clics(js_is(b, n, bt, "right") ? 2 : js_is(b, n, bt, "wheel") ? 4 : 1, js_is(b, n, ty, "double_click") ? 2 : 1); suelta(t, nt);
	} else if (js_is(b, n, ty, "scroll")) {
		mueve(px_de(b, n, a), py_de(b, n, a)); u32 s = js_key(b, n, a, "scroll_y"); int neg = s < n && b[s] == '-';
		u32 v = ent(b, n, neg ? s + 1 : s), c = (v + 60) / 120; if (v && !c) c = 1; rueda(neg ? (int)c : -(int)c);
	} else if (js_is(b, n, ty, "drag")) {
		u32 pa = js_key(b, n, a, "path"), pr = 1; at = 0;
		if (pa < n) for (u32 e; (e = js_next(b, n, pa, &at)) < n;) { mueve(px_de(b, n, e), py_de(b, n, e)); if (pr) { botones(1); pr = 0; } }
		if (!pr) botones(0);
	}
}
#endif
