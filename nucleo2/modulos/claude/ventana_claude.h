/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* La ventana de Claude y la de Codex (2026-12-18, usuario: «haz una ventana para introducir los datos y los pagos»,
 * «esa ventana ha de estar en la lama ia», «haz otra para codex», «tambien tiene que tener una ventana para conversar
 * contigo y opciones para manejar el pc completamente»): claude ventana, codex ventana. Tres páginas: conversación,
 * datos (clave de la API, modelo, permisos) y gasto y pagos (lo gastado este mes, el límite, y la página de la empresa
 * donde se paga, con un QR para el móvil). Los datos de la tarjeta no se piden ni pasan por aquí: se ponen en su web.
 * Las teclas, por trykey; las flechas, del anillo "teclas". */
#include "qr.h"
#ifdef CODEX
#define URL_PAGOS "https://platform.openai.com/settings/organization/billing"
#define URL_PRUEBA "https://api.openai.com/v1/responses/input_tokens"
static const char *const MODS[3] = {"gpt-6.2-sol", "gpt-6.3-astra", "gpt-6-luna"};
static const char *const MODT[3] = {"GPT-6.2 Sol   2 / 10 $", "GPT-6.3 Astra 8 / 40 $", "GPT-6 Luna 0,10 / 0,50 $"};
#else
#define URL_PAGOS "https://platform.claude.com/spending/billing"
#define URL_PRUEBA "https://api.anthropic.com/v1/messages/count_tokens"
static const char *const MODS[3] = {"claude-opus-5-5", "claude-sonnet-5-5", "claude-haiku-5-5"};
static const char *const MODT[3] = {"Opus 5.5    4 / 20 $", "Sonnet 5.5  2 / 10 $", "Haiku 5.5  0,10 / 0,50 $"};
#endif
static u32 k_, wx, wy, ww, wh; static u32 *atras; static u64 atras_pages;
static u32 *lienzo; static u32 lw, lh;               /* la ventana se dibuja aquí y se copia de una vez */
#define PW 12u
#define PH 18u
static u32 pxx, pyy, pon, pund[PW * PH], pbut, prue;
static struct { u32 id, x, y, w, h; } HT[40]; static u32 NH;
static u32 pagina, ver; static char campo[256]; static u32 campo_n; static char aviso[200]; static u32 aviso_c;
static char escrito[900]; static u32 escrito_n;      /* lo que el usuario escribe en la conversación */
static u32 pensando, desp, seguro_pc;                /* desp: líneas que se ha subido en la conversación */
#define FILAS 19u
#define COLS 88u

static void punto(u32 x, u32 y, u32 c) { if (x < lw && y < lh) lienzo[(u64)y * lw + x] = c; }
static void rect(u32 x0, u32 y0, u32 w, u32 h, u32 c) { for (u32 j = 0; j < h; j++) for (u32 i = 0; i < w; i++) punto(x0 + i, y0 + j, c); }
/* x, y en unidades de la ventana (760 x 530); se multiplican por k_. txt0 no traduce (lo escrito por alguien). */
static void txt0(u32 x, u32 y, const char *t, u32 c) {
	x *= k_; y *= k_;
	while (*t) { u16 rows[16]; u32 w = idioma_letra16(K, &t, rows);
		for (u32 r = 0; r < 16; r++) for (u32 i = 0; i < w; i++) if (rows[r] & (0x8000u >> i)) rect(x + i * k_, y + r * k_, k_, k_, c);
		x += w * k_; }
}
static void txt(u32 x, u32 y, const char *t, u32 c) { txt0(x, y, idioma_tr(K, t), c); }
static void caja(u32 x, u32 y, u32 w, u32 h, u32 c) { rect(x * k_, y * k_, w * k_, h * k_, c); }
static void zona(u32 id, u32 x, u32 y, u32 w, u32 h) { if (NH < 40) { HT[NH].id = id; HT[NH].x = wx + x * k_; HT[NH].y = wy + y * k_; HT[NH].w = w * k_; HT[NH].h = h * k_; NH++; } }
/* 0 claro, 1 oscuro (el principal), 2 rojo, 3 elegido */
static void boton(u32 id, u32 x, u32 y, u32 w, const char *t, u32 tipo) {
	static const u32 bg[4] = {0xe2e8f0, 0x1e293b, 0xdc2626, 0x0f766e}, fg[4] = {0x1b2333, 0xffffff, 0xffffff, 0xffffff};
	caja(x, y, w, 28, bg[tipo]); caja(x, y + 27, w, 1, tipo ? 0x22d3ee : 0x94a3b8);
	u32 tw = idioma_celdas(K, t) * 8; txt(x + (w > tw ? (w - tw) / 2 : 0), y + 6, t, fg[tipo]); zona(id, x, y, w, 28);
}
static void qr(const u64 *q, u32 x, u32 y, u32 m) {
	u32 n = (u32)q[0]; caja(x, y, (n + 8) * m, (n + 8) * m, 0xffffff);
	for (u32 r = 0; r < n; r++) for (u32 c = 0; c < n; c++) if (q[1 + r] >> (n - 1 - c) & 1) caja(x + (c + 4) * m, y + (r + 4) * m, m, m, 0);
}
static u32 forma(u32 x, u32 y) { if (y < 12) return x > y ? 0 : (x == 0 || x == y || y == 11) ? 1 : 2; if (y < PH && x >= 3 && x <= 6) return (x == 3 || x == 6 || y == PH - 1) ? 1 : 2; return 0; }
static void ptr_quita(void) { if (!pon) return; for (u32 j = 0; j < PH; j++) for (u32 i = 0; i < PW; i++) if (forma(i, j)) px_set(pxx + i, pyy + j, pund[j * PW + i]); pon = 0; }
static void ptr_pon(void) { if (pon) return; for (u32 j = 0; j < PH; j++) for (u32 i = 0; i < PW; i++) { u32 s = forma(i, j); if (s) { pund[j * PW + i] = px_get(pxx + i, pyy + j); px_set(pxx + i, pyy + j, s == 1 ? 0 : 0xffffff); } } pon = 1; }
static void ensenar(void) { ptr_quita(); for (u32 j = 0; j < lh; j++) { volatile u32 *d = P.fb + (u64)(wy + j) * P.stride + wx; const u32 *s = lienzo + (u64)j * lw; for (u32 i = 0; i < lw; i++) d[i] = s[i]; } ptr_pon(); }

static int abrir(void) {
	k_ = P.width >= 1600 && P.height >= 1068 ? 2 : 1; ww = 760 * k_; wh = 530 * k_; if (P.width < ww || P.height < wh) return 0;
	wx = (P.width - ww) / 2; wy = (P.height - wh) / 2; lw = ww; lh = wh;
	atras_pages = ((u64)lw * lh * 4 + 4095) / 4096; atras = K->alloc(atras_pages); lienzo = K->alloc(atras_pages);
	if (!atras || !lienzo) { if (atras) K->free(atras, atras_pages); if (lienzo) K->free(lienzo, atras_pages); atras = lienzo = 0; return 0; }
	for (u32 j = 0; j < lh; j++) for (u32 i = 0; i < lw; i++) atras[(u64)j * lw + i] = px_get(wx + i, wy + j);
	pxx = (u32)raton->x; pyy = (u32)raton->y; pbut = raton->buttons; prue = raton->pad; pon = 0;
	while (K->trykey() >= 0) {}
	tecla_f_vacia();
	return 1;
}
static void cerrar(void) {
	if (!atras) return;
	ptr_quita(); for (u32 j = 0; j < lh; j++) for (u32 i = 0; i < lw; i++) px_set(wx + i, wy + j, atras[(u64)j * lw + i]);
	K->free(atras, atras_pages); K->free(lienzo, atras_pages); atras = lienzo = 0; while (K->trykey() >= 0) {} teclas_vaciar();
}
static void pon_aviso(const char *t, u32 c) { u32 k = 0; while (t[k] && k + 1 < sizeof(aviso)) { aviso[k] = t[k]; k++; } aviso[k] = 0; aviso_c = c; }
#define VERDE 0x15803d
#define ROJO 0xb91c1c
#define GRIS 0x475569
#define TINTA 0x1b2333

/* Las líneas de la conversación, partidas por palabras: dibuja de la línea "de" a la "de" + FILAS (si dibuja) y las cuenta. */
static u32 lineas(u32 de, int dibuja) {
	u32 n = 0, i = 0, col = TINTA; char l[COLS + 2];
	while (i < charla_n) {
		u32 k = 0, corte = 0, corte_i = 0, c0 = 0;
		for (;;) {
			if (i >= charla_n) break;
			u8 c = (u8)charla[i];
			if (c >= 14 && c <= 16) { u32 nc = c == 14 ? 0x1d4ed8 : c == 15 ? TINTA : GRIS; if (!k) col = nc; else c0 = nc; i++; continue; }
			if (c == '\n') { i++; break; }
			if (k == COLS) { if (c != ' ' && corte) { k = corte; i = corte_i; } break; }
			l[k++] = (char)c; i++; if (c == ' ') { corte = k; corte_i = i; }
		}
		l[k] = 0; if (dibuja && n >= de && n < de + FILAS) txt0(22, 82 + (n - de) * 17, l, col);
		if (c0) col = c0;
		n++;
	}
	return n;
}
static void pinta_charla(void) {
	caja(16, 78, 728, FILAS * 17 + 6, 0xffffff); caja(16, 78, 728, 1, 0xcbd5e1);
	if (!charla_n) {
		txt(22, 84, "Escribe abajo y pulsa Intro para hablar con " NOMBRE ".", GRIS);
		txt(22, 118, "Puede leer, escribir y borrar archivos y ejecutar \242rdenes: se elige en Datos.", GRIS);
#ifdef CODEX
		txt(22, 135, "Tambi\202n hace im\240genes: p\241desela y queda en la carpeta Imagenes.", GRIS);
#endif
		txt(22, 169, "Con Manejar el PC hace \202l lo que le escribas: ve toda la pantalla y usa el rat\242n y", GRIS);
		txt(22, 186, "el teclado, mientras t\243 miras. F12 lo para en cualquier momento.", GRIS);
		txt(22, 220, "Lo que hables, lo que lea y esas fotos de la pantalla se env\241an a " EMPRESA ".", GRIS);
	}
	u32 n = lineas(0, 0), top = n > FILAS ? n - FILAS : 0; if (desp > top) desp = top;
	lineas(top - desp, 1);
	if (desp) { caja(560, 78, 184, 18, 0xe2e8f0); txt(566, 79, "M\240s abajo hay m\240s", GRIS); }
	/* la caja de escribir, o la pregunta de un permiso, o que está pensando */
	if (pide[0]) {
		caja(16, 410, 728, 70, 0xfef3c7); char a[COLS + 1]; u32 k = 0; for (; pide[k] && k < COLS; k++) a[k] = pide[k]; a[k] = 0; txt0(22, 414, a, TINTA);
		if (pide[k]) { u32 j = 0; for (; pide[k + j] && j < COLS; j++) a[j] = pide[k + j]; a[j] = 0; txt0(22, 431, a, TINTA); }
		boton(70, 22, 449, 120, "S\241", 3); boton(71, 152, 449, 120, "No", 2); return;
	}
	if (pensando) {
		caja(16, 410, 728, 70, 0xecfeff); char t[60]; u32 k = add(t, 0, sizeof(t), NOMBRE " est\240 pensando"); u32 p = (u32)(K->ticks() / 500 % 4); while (p--) k = add(t, k, sizeof(t), ".");
		txt0(22, 420, t, TINTA); boton(72, 22, 446, 120, "Parar", 2); return;
	}
	caja(16, 410, 728, 70, 0x94a3b8); caja(17, 411, 726, 68, 0xffffff);
	u32 fila = escrito_n / COLS, de = fila > 2 ? fila - 2 : 0;
	for (u32 f = de; f <= fila; f++) { char a[COLS + 2]; u32 k = 0; for (; k < COLS && f * COLS + k < escrito_n; k++) a[k] = escrito[f * COLS + k]; if (f == fila) a[k++] = '_'; a[k] = 0; txt0(22, 413 + (f - de) * 17, a, TINTA); }
	if (aviso[0]) txt(22, 463, aviso, aviso_c);
}
static void pinta_datos(void) {
	txt(20, 84, "Clave de la API de " EMPRESA, TINTA);
	caja(20, 104, 720, 26, 0x94a3b8); caja(21, 105, 718, 24, 0xffffff);
	char t[96]; u32 k = 0, from = campo_n > 86 ? campo_n - 86 : 0;
	for (u32 i = from; i < campo_n; i++) t[k++] = ver ? campo[i] : '*';
	t[k++] = '_'; t[k] = 0;
	if (campo_n) txt0(26, 109, t, TINTA);
	else if (C->key[0]) { k = add(t, 0, sizeof(t), "Guardada; termina en "); k = add(t, k, sizeof(t), C->key + slen(C->key) - 4); add(t, k, sizeof(t), ". Escribe aqu\241 otra para cambiarla."); txt(26, 109, t, VERDE); }
#ifdef CODEX
	else txt(26, 109, "Sin poner. Escr\241bela aqu\241 (empieza por sk-).", GRIS);
#else
	else txt(26, 109, "Sin poner. Escr\241bela aqu\241 (empieza por sk-ant-).", GRIS);
#endif
	boton(10, 20, 138, 110, "Guardar", campo_n ? 1 : 0); boton(11, 140, 138, 110, "Probar", 0); boton(12, 260, 138, 110, ver ? "Ocultar" : "Ver", 0);
	boton(13, 380, 138, 110, "Pegar", 0); boton(14, 590, 138, 150, "Borrar la clave", 0);
	if (aviso[0]) txt(20, 172, aviso, aviso_c);
	txt(20, 200, "Modelo (d\242lares por mill\242n de tokens de entrada / de salida)", TINTA);
	for (u32 i = 0; i < 3; i++) boton(20 + i, 20 + i * 245, 220, 230, MODT[i], same(model_id(), MODS[i]) ? 3 : 0);
	txt(20, 262, "Escribir y borrar archivos y ejecutar \242rdenes (hasta apagar el equipo)", TINTA);
	boton(30, 20, 282, 230, "Preguntar siempre", C->perm == 0 ? 3 : 0); boton(31, 265, 282, 230, "Hacerlo sin preguntar", C->perm == 1 ? 2 : 0); boton(32, 510, 282, 230, "No dejarle", C->perm == 2 ? 3 : 0);
	txt(20, 330, "Si no tienes clave:", TINTA);
#ifdef CODEX
	txt(20, 352, "1. Abre este c\242digo con el m\242vil y entra en la web de OpenAI para", GRIS);
	txt(20, 370, "   programadores (su saldo va aparte del de ChatGPT).", GRIS);
	txt(20, 432, "   en Codex/clave.txt. No se la des a nadie.", GRIS);
#else
	txt(20, 352, "1. Abre este c\242digo con el m\242vil y entra en la Consola de Claude", GRIS);
	txt(20, 370, "   (su cuenta va aparte de la de claude.ai).", GRIS);
	txt(20, 432, "   en Claude/clave.txt. No se la des a nadie.", GRIS);
#endif
	txt(20, 392, "2. Crea una clave de API y c\242piala: solo se ense\244a una vez.", GRIS);
	txt(20, 414, "3. Escr\241bela arriba y pulsa Guardar. Queda solo en este disco,", GRIS);
	qr(QR_CLAVES, 592, 326, 4);
}
static void pinta_pagos(void) {
	char t[160]; u32 k;
	mes_al_dia();
	k = add(t, 0, sizeof(t), "Gastado este mes: "); k = add_usd(t, k, sizeof(t), C->mes_gasto); if (C->limite) { k = add(t, k, sizeof(t), " de "); k = add_usd(t, k, sizeof(t), (u64)C->limite * USD); } txt(20, 84, t, TINTA);
	caja(20, 106, 720, 12, 0xe2e8f0);
	if (C->limite) { u64 w = C->mes_gasto * 720 / ((u64)C->limite * USD); caja(20, 106, w > 720 ? 720 : (u32)w, 12, w >= 720 ? 0xdc2626 : w >= 576 ? 0xd97706 : 0x0f766e); }
	k = add(t, 0, sizeof(t), "Desde el principio: "); k = add_usd(t, k, sizeof(t), C->total_gasto); k = add(t, k, sizeof(t), "    Desde que se encendi\242: "); add_usd(t, k, sizeof(t), C->sesion_gasto); txt(20, 126, t, GRIS);
	txt(20, 144, "Es un c\240lculo con los precios de " EMPRESA "; la cuenta exacta la lleva su web.", GRIS);
	k = add(t, 0, sizeof(t), "L\241mite al mes: "); if (C->limite) add_usd(t, k, sizeof(t), (u64)C->limite * USD); else add(t, k, sizeof(t), "sin l\241mite"); txt(20, 176, t, TINTA);
	boton(40, 280, 170, 80, "- 1 $", 0); boton(41, 370, 170, 80, "+ 1 $", 0); boton(42, 460, 170, 80, "+ 10 $", 0); boton(43, 590, 170, 150, "Sin l\241mite", C->limite ? 0 : 2);
	txt(20, 206, "Al llegar al l\241mite, " NOMBRE " no contesta hasta que lo subas o cambie el mes.", GRIS);
	txt(20, 244, "Pagar", TINTA);
	if (C->sin_saldo) txt(80, 244, EMPRESA " dice que no queda saldo: hay que recargar.", ROJO);
#ifdef CODEX
	txt(20, 268, "Se paga en la web de OpenAI para programadores, con tu cuenta.", GRIS);
#else
	txt(20, 268, "Se paga en la web de Anthropic, con tu cuenta de la Consola.", GRIS);
#endif
	txt(20, 286, "Abre este c\242digo con el m\242vil: es la p\240gina de facturaci\242n, donde", GRIS);
	txt(20, 304, "se pone la tarjeta, se compra saldo y se ve el que queda.", GRIS);
	txt(20, 332, "La tarjeta se escribe solo all\241: este sistema no la pide ni la", TINTA);
	txt(20, 350, "guarda.", TINTA);
#ifdef CODEX
	txt(20, 378, "Cada imagen cuesta bastante m\240s que una respuesta de texto.", GRIS);
	qr(QR_PAGOS, 576, 244, 4); txt(512, 412, "platform.openai.com", GRIS); txt(512, 428, "/settings/organization/billing", GRIS);
#else
	txt(20, 378, "Los planes Max, Ultra y Team de claude.ai ya traen saldo de API", GRIS);
	txt(20, 396, "cada mes: se pide en claude.ai, Settings > Billing > API credits.", GRIS);
	txt(20, 414, "El plan Pro y el gratuito no lo traen.", GRIS);
	qr(QR_PAGOS, 592, 250, 4); txt(592, 402, "platform.claude.com", GRIS); txt(592, 418, "/spending/billing", GRIS);
#endif
	if (aviso[0]) txt(20, 452, aviso, aviso_c);
}
static void pinta(void) {
	if (!lienzo) return;
	NH = 0; rect(0, 0, lw, lh, 0xf8fafc); caja(0, 0, 760, 34, 0x0f172a); caja(0, 34, 760, 1, 0x22d3ee);
	txt0(14, 9, NOMBRE, 0xffffff); 
	caja(716, 0, 44, 34, 0xc42b1c); txt(734, 9, "X", 0xffffff); zona(1, 716, 0, 44, 34);
	if (ventana_puede()) { caja(672, 0, 44, 34, 0x334155); caja(687, 17, 14, 2, 0xffffff); zona(60, 672, 0, 44, 34); }   /* include/minimo.h */
	boton(2, 20, 44, 200, "Conversaci\242n", pagina == 0 ? 1 : 0); boton(3, 230, 44, 200, "Datos", pagina == 1 ? 1 : 0); boton(4, 440, 44, 200, "Gasto y pagos", pagina == 2 ? 1 : 0);
	if (pagina == 0) pinta_charla(); else if (pagina == 1) pinta_datos(); else pinta_pagos();
	if (pagina) caja(0, 482, 760, 1, 0xcbd5e1);
	if (pagina == 0) {
		boton(50, 20, 492, 140, "Enviar", 1); boton(53, 170, 492, 200, seguro_pc ? "S\241, que lo maneje (F9)" : "Manejar el PC (F9)", seguro_pc ? 2 : 0); boton(51, 380, 492, 180, "Conversaci\242n nueva", 0);
#ifdef CODEX
		if (imagen[0]) boton(54, 570, 492, 170, "Ver la imagen", 3);
#endif
	} else if (pagina == 2) boton(52, 520, 492, 220, "Abrir la p\240gina aqu\241", 0);
	ensenar();
}
/* Sin esperar: una tecla (su código), 0x1000 + la zona pulsada, 0x2000 + la flecha, 0x3000 / 0x3001 la rueda; 0 = nada. */
static u32 mira(void) {
	long c = K->trykey(); if (c > 0) return (u32)c & 0xfff;
	u32 f = tecla_f(); if (f == TK_UP || f == TK_DOWN) return 0x2000 + f;
	if (f == TK_F9 && !pagina) return 0x1035;
	u32 nx = (u32)raton->x, ny = (u32)raton->y, b = raton->buttons, ap = b & ~pbut & 1, r = raton->pad; pbut = b;
	if (nx != pxx || ny != pyy) { ptr_quita(); pxx = nx; pyy = ny; ptr_pon(); }
	if (r != prue) { int d = (int)(r - prue); prue = r; return d > 0 ? 0x3000 : 0x3001; }
	if (ap) for (u32 i = NH; i-- > 0;) if (pxx >= HT[i].x && pxx < HT[i].x + HT[i].w && pyy >= HT[i].y && pyy < HT[i].y + HT[i].h) {
		if (HT[i].id == 60) { ptr_quita(); ventana_minimizar(); while (K->trykey() >= 0) {} tecla_f_vacia(); ptr_pon(); return 0; }
		return 0x1000 + HT[i].id;
	}
	return 0;
}
static u32 suceso(void) { u64 t0 = K->ticks(); for (;;) { u32 e = mira(); if (e) return e; if (K->ticks() - t0 >= 250) return 0; K->dormir(5); } }
static int sube_baja(u32 e) {
	if (e == 0x2000 + TK_UP || e == 0x3000) desp += 3; else if (e == 0x2000 + TK_DOWN || e == 0x3001) desp = desp > 3 ? desp - 3 : 0; else return 0;
	return 1;
}
/* Mientras se espera a la API con la ventana abierta: 1 = el usuario quiere parar. */
static int vivo(void) {
	static u64 t0; if (!lienzo) return K->trykey() == 27;
	u32 e = mira(); if (e == 27 || e == 0x1048 || e == 0x1001) return 1;
	if (sube_baja(e) || K->ticks() - t0 >= 500) { t0 = K->ticks(); if (!callado) pinta(); }
	return 0;
}
/* Contar los tokens no cuesta nada y dice si la clave vale. */
static void probar(void) {
	if (campo_n) { pon_aviso("Guarda primero la clave que has escrito.", ROJO); return; }
	if (!C->key[0]) { pon_aviso("No hay ninguna clave guardada.", ROJO); return; }
	pon_aviso("Probando la clave con " EMPRESA "... (Esc lo para)", 0xb45309); pinta();
	callado = 1; dicho_n = 0; dicho[0] = 0; C->parar = 0;
	static char head[400]; char b[160];
#ifdef CODEX
	u32 h = add(head, 0, sizeof(head), "Authorization: Bearer "); h = add(head, h, sizeof(head), C->key); add(head, h, sizeof(head), "\r\n");
	u32 n = add(b, 0, sizeof(b), "{\"model\":\""); n = add(b, n, sizeof(b), model_id()); n = add(b, n, sizeof(b), "\",\"input\":\"hola\"}");
#else
	u32 h = add(head, 0, sizeof(head), "x-api-key: "); h = add(head, h, sizeof(head), C->key); add(head, h, sizeof(head), "\r\nanthropic-version: 2023-06-01\r\n");
	u32 n = add(b, 0, sizeof(b), "{\"model\":\""); n = add(b, n, sizeof(b), model_id()); n = add(b, n, sizeof(b), "\",\"messages\":[{\"role\":\"user\",\"content\":\"hola\"}]}");
#endif
	const u8 *a; u32 an, st; int r = engine() ? post(C->url[0] ? C->url : URL_PRUEBA, head, b, n, &a, &an, &st) : 0;
	callado = 0;
	if (r <= 0) { char *d = dicho; while (*d == '\n' || *d == '.') d++; for (u32 i = 0; d[i]; i++) if (d[i] == '\n') { d[i] = 0; break; } d[88] = 0; pon_aviso(d[0] ? d : "No se ha podido probar.", ROJO); }
	else if (st == 200) pon_aviso("La clave vale. (Esta prueba no gasta; si hay saldo se ve al preguntar.)", VERDE);
	else if (st == 401) pon_aviso(EMPRESA " no reconoce esa clave: rev\241sala o crea otra.", ROJO);
	else { char t[80]; u32 k = add(t, 0, sizeof(t), EMPRESA " contesta con el error "); add_num(t, k, sizeof(t), st); pon_aviso(t, ROJO); }
}
static void pegar(void) {
	u8 *d = 0; u64 n = 0; if (!h_load("Portapapeles.txt", &d, &n)) { pon_aviso("No hay nada copiado (Portapapeles.txt).", ROJO); return; }
	u32 k = 0; for (u64 i = 0; i < n && k + 1 < sizeof(campo); i++) if (d[i] > ' ' && d[i] < 127) campo[k++] = (char)d[i];
	h_free(d, n + 513);
	if (k < 20 || campo[0] != 's' || campo[1] != 'k' || campo[2] != '-') { campo_n = 0; pon_aviso("Lo copiado no parece una clave (empiezan por sk-).", ROJO); return; }
	campo_n = k; aviso[0] = 0;
}
/* Lo escrito pasa a la conversación, en azul. */
static void dicho_por_mi(const char *antes) { escrito[escrito_n] = 0; if (charla_n) charla_c('\n'); charla_c(14); charla_c('>'); charla_c(' '); while (*antes) charla_c(*antes++); for (u32 i = 0; i < escrito_n; i++) charla_c(escrito[i]); charla_c('\n'); desp = 0; }
static void enviar(void) {
	if (!escrito_n) { pon_aviso("Escribe primero algo.", ROJO); return; }
	dicho_por_mi(""); static char l[sizeof(escrito)]; memcpy(l, escrito, escrito_n + 1); escrito_n = 0; aviso[0] = 0;
	pensando = 1; pinta(); pregunta(l); pensando = 0; desp = 0;
	while (K->trykey() >= 0) {}
}
/* La tarea que maneja el PC. Acaba sola, con F12, con el límite de gasto o con un error; lo dicho queda en la conversación. */
static char encargo[sizeof(escrito)];
static void maneja_tarea(void *x) {
	(void)x; modo = 2; rbot = 0; tecla_f_vacia(); K->dormir(700); letrero(LETRERO);
	int ok = pregunta(encargo);
	if (rbot) botones(0);
	if (C->parar) dice("[Parado por el usuario]\n");
	letrero(C->parar ? NOMBRE ": parado." : ok ? NOMBRE " ha terminado: la respuesta, en la lama IA, " NOMBRE "." : NOMBRE " no ha podido seguir: mira la lama IA, " NOMBRE ".");
	K->dormir(5000); letrero_quita(); modo = 0; C->ocupado = 0; C->parar = 0; K->publish("ia.maneja", 0);
}
static int manejar(void) {
	if (!escrito_n) { pon_aviso("Escribe primero qu\202 quieres que haga y pulsa Manejar el PC.", ROJO); return 0; }
	if (C->perm == 2) { pon_aviso("En Datos has puesto No dejarle: c\240mbialo para que pueda manejar el PC.", ROJO); return 0; }
	if (!seguro_pc) { seguro_pc = 1; pon_aviso("Ver\240 toda la pantalla (las fotos van a " EMPRESA ") y usar\240 rat\242n y teclado. F12 lo para.", ROJO); return 0; }
	seguro_pc = 0; dicho_por_mi("(manejando el PC) "); memcpy(encargo, escrito, escrito_n + 1); escrito_n = 0; aviso[0] = 0;
	C->parar = 0; C->ocupado = 1; K->publish("ia.maneja", 1); cerrar();
	if (K->tarea(maneja_tarea, 0, 64) >= 0) return 1;
	C->ocupado = 0; K->publish("ia.maneja", 0); abrir(); pon_aviso("No hay sitio para otra tarea.", ROJO); return 0;
}
static u64 ventana(void) {
	load_key(); pagina = C->key[0] ? 0 : 1; ver = 0; campo_n = 0; aviso[0] = 0; pensando = 0; desp = 0; seguro_pc = 0; modo = 1;
	if (!abrir()) { modo = 0; K->print(NOMBRE ": la pantalla es demasiado pequena para la ventana.\n"); return 1; }
	for (int fin = 0; !fin;) {
		pinta(); u32 e; while (!(e = suceso())) {}
		if (sube_baja(e)) continue;
		if (e != 0x1035 && seguro_pc) { seguro_pc = 0; aviso[0] = 0; }
		if (e != 0x100e) borrar_seguro = 0;
		switch (e) {
		case 5: K->publish("lamas.f1", 1); fin = 1; break;
		case 27: case 0x1001: fin = 1; break;
		case 9: pagina = (pagina + 1) % 3; aviso[0] = 0; break;
		case 0x1002: case 0x1003: case 0x1004: pagina = e - 0x1002; aviso[0] = 0; break;
		case 8: if (pagina == 1 && campo_n) campo_n--; else if (!pagina && escrito_n) escrito_n--; break;
		case 10: case 13: if (pagina == 2 || (pagina == 1 && !campo_n)) break;
			if (!pagina) goto habla;
			/* fallthrough */
		case 0x100a:
			campo[campo_n] = 0;
			if (!campo_n) pon_aviso("Escribe primero la clave.", ROJO);
			else if (campo_n < 20) pon_aviso("Esa clave es demasiado corta.", ROJO);
			else { memcpy(C->key, campo, campo_n + 1); if (h_save(CLAVE_TXT, (const u8 *)campo, campo_n)) pon_aviso("Clave guardada. Pulsa Probar para ver si vale.", VERDE); else pon_aviso("No se pudo guardar en el disco: solo vale hasta apagar.", ROJO); memset(campo, 0, sizeof(campo)); campo_n = 0; ver = 0; C->sin_saldo = 0; }
			break;
		case 0x100b: probar(); break;
		case 0x100c: ver ^= 1; break;
		case 0x100d: pegar(); break;
		case 0x100e:
			if (!C->key[0]) { pon_aviso("No hay ninguna clave guardada.", ROJO); break; }
			if (!borrar_seguro) { borrar_seguro = 1; pon_aviso("Pulsa otra vez para borrarla del disco.", ROJO); break; }
			borrar_seguro = 0; memset(C->key, 0, sizeof(C->key)); pon_aviso(h_save(CLAVE_TXT, (const u8 *)" ", 1) ? "Clave borrada." : "No se pudo borrar del disco.", GRIS); break;
		case 0x1014: C->model[0] = 0; ajustes_guarda(); break;
		case 0x1015: case 0x1016: add(C->model, 0, sizeof(C->model), MODS[e - 0x1014]); ajustes_guarda(); break;
		case 0x101e: C->perm = 0; break; case 0x101f: C->perm = 1; break; case 0x1020: C->perm = 2; break;
		case 0x1028: if (C->limite > 1) C->limite--; ajustes_guarda(); break;
		case 0x1029: C->limite++; ajustes_guarda(); break;
		case 0x102a: C->limite += 10; ajustes_guarda(); break;
		case 0x102b: C->limite = 0; ajustes_guarda(); break;
		case 0x1033: orden_nueva(); charla_n = 0; pon_aviso("Conversaci\242n nueva: " NOMBRE " empieza de cero.", VERDE); break;
		case 0x1032: habla: if (!C->key[0]) { pagina = 1; pon_aviso("Para hablar con " NOMBRE " hace falta la clave.", ROJO); } else enviar(); break;
		case 0x1035: if (!C->key[0]) { pagina = 1; pon_aviso("Para hablar con " NOMBRE " hace falta la clave.", ROJO); } else if (manejar()) return 0; break;
		case 0x1034: cerrar(); K->run("linux", "wk3 " URL_PAGOS); if (!abrir()) { modo = 0; return 1; } break;
#ifdef CODEX
		case 0x1036: cerrar(); K->run("imagenes", imagen); if (!abrir()) { modo = 0; return 1; } break;
#endif
		default:
			if (pagina == 1 && e > 32 && e < 127 && campo_n + 1 < sizeof(campo)) { campo[campo_n++] = (char)e; aviso[0] = 0; }
			else if (!pagina && e >= 32 && e < 256 && e != 127 && escrito_n + 1 < sizeof(escrito)) { escrito[escrito_n++] = (char)e; aviso[0] = 0; }
		}
	}
	memset(campo, 0, sizeof(campo)); cerrar(); modo = 0;
	return 0;
}
