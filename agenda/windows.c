/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AGENDA en Windows: para probarla en el Lenovo antes de pasarla a SYSTEM AI. La misma agenda.h y la misma letra
 * que la interfaz de SYSTEM AI (fuente82.h); las anotaciones en agenda.txt, junto al programa. */
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
struct Glyph82 { u32 offset; u16 w, h, advance; short dx, dy; };
#define GLYPH82_DEFINED
#include "../nucleo2/modulos/interfaz/fuente82.h"
#include "agenda.h"

static HWND win; static uint32_t *buf; static int bw, bh;
static char ruta[MAX_PATH];
static volatile int sonando;

static void *a_alloc(uint64_t n) { return calloc(1, n ? n : 1); }
static void a_free(void *p, uint64_t n) { (void)n; free(p); }
static void a_clock(int *y, int *mo, int *d, int *h, int *mi, int *s) { time_t t = time(0); struct tm *m = localtime(&t); *y = m->tm_year + 1900; *mo = m->tm_mon + 1; *d = m->tm_mday; *h = m->tm_hour; *mi = m->tm_min; *s = m->tm_sec; }
static int a_load(const char *name, char **d, uint64_t *n) {
	(void)name; FILE *f = fopen(ruta, "rb"); if (!f) return 0;
	fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
	*d = calloc(1, len + 1); fread(*d, 1, len, f); fclose(f); *n = (uint64_t)len; return 1;
}
static int a_save(const char *name, const char *d, uint64_t n) { (void)name; FILE *f = fopen(ruta, "wb"); if (!f) return 0; fwrite(d, 1, n, f); fclose(f); return 1; }
static void a_sound(int on) { sonando = on; }
static DWORD WINAPI hilo_sonido(LPVOID p) {
	(void)p;
	for (;;) { if (sonando) { Beep(880, 180); Beep(1175, 180); Beep(880, 180); Sleep(700); } else Sleep(100); }
	return 0;
}
static void pintar(void) { if (buf) { ag_draw(); InvalidateRect(win, 0, FALSE); } }
static LRESULT CALLBACK wproc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
	switch (m) {
	case WM_SIZE: {
		int nw = LOWORD(lp), nh = HIWORD(lp); if (nw < 200 || nh < 200) return 0;
		free(buf); buf = malloc((size_t)nw * nh * 4); bw = nw; bh = nh; ag_size(buf, bw, bh); pintar(); return 0; }
	case WM_GETMINMAXINFO: { MINMAXINFO *mm = (MINMAXINFO *)lp; mm->ptMinTrackSize.x = 1100; mm->ptMinTrackSize.y = 700; return 0; }
	case WM_CHAR: {
		int c = (int)wp;
		if (c == 9 && GetKeyState(VK_SHIFT) < 0) return 0;
		if (ag_key(c)) DestroyWindow(w); else pintar();
		return 0; }
	case WM_KEYDOWN: {
		int k = 0;
		switch (wp) { case VK_UP: k = K_ARRIBA; break; case VK_DOWN: k = K_ABAJO; break; case VK_LEFT: k = K_IZQ; break; case VK_RIGHT: k = K_DER; break;
		case VK_PRIOR: k = K_REPAG; break; case VK_NEXT: k = K_AVPAG; break; case VK_HOME: k = K_INICIO; break; case VK_END: k = K_FIN; break;
		case VK_DELETE: k = K_SUPR; break; case VK_F1: k = K_F1; break; case VK_TAB: if (GetKeyState(VK_SHIFT) < 0) k = K_TAB_ATRAS; break; }
		if (k) { ag_key(k); pintar(); }
		return 0; }
	case WM_LBUTTONDOWN: ag_click((short)LOWORD(lp), (short)HIWORD(lp)); pintar(); return 0;
	case WM_MOUSEWHEEL: ag_rueda((short)HIWORD(wp)); pintar(); return 0;
	case WM_TIMER: if (ag_tick()) { pintar(); if (sonando) { FlashWindow(w, TRUE); ShowWindow(w, SW_RESTORE); SetForegroundWindow(w); } } return 0;
	case WM_ERASEBKGND: return 1;
	case WM_PAINT: {
		PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps);
		if (buf) { BITMAPINFO bi = {0}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = bw; bi.bmiHeader.biHeight = -bh; bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
			SetDIBitsToDevice(dc, 0, 0, bw, bh, 0, 0, 0, bh, buf, &bi, DIB_RGB_COLORS); }
		EndPaint(w, &ps); return 0; }
	case WM_DESTROY: PostQuitMessage(0); return 0;
	}
	return DefWindowProcW(w, m, wp, lp);
}
int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
	(void)prev; (void)cmd; (void)show;
	GetModuleFileNameA(0, ruta, MAX_PATH); char *s = strrchr(ruta, '\\'); if (s) strcpy(s + 1, "agenda.txt");
	static struct AgHost h; h.alloc = a_alloc; h.free = a_free; h.clock = a_clock; h.load = a_load; h.save = a_save; h.sound = a_sound;
	h.glyph = &font82_glyph[0][0]; h.alpha = font82_alpha; h.file = "agenda.txt";
	ag_init(&h);
	if (cmd && !strncmp(cmd, "fotos", 5)) {          /* prueba: cada vista en fotoN.bmp, sin ventana */
		bw = 1280; bh = 800; buf = malloc((size_t)bw * bh * 4); ag_size(buf, bw, bh);
		for (int v = 0; v < 5; v++) {
			vista = v; ag_draw();
			char nm[32]; sprintf(nm, "foto%d.bmp", v); FILE *f = fopen(nm, "wb");
			uint8_t hd[54] = {'B', 'M'}; uint32_t size = 54 + bw * bh * 4; memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40;
			memcpy(hd + 18, &bw, 4); int nh = -bh; memcpy(hd + 22, &nh, 4); hd[26] = 1; hd[28] = 32;
			fwrite(hd, 1, 54, f); fwrite(buf, 4, (size_t)bw * bh, f); fclose(f);
		}
		if (cmd[5] == '2') { vista = V_DIA; abrir_anot(sel, 10, -1); ag_draw(); FILE *f = fopen("foto5.bmp", "wb");
			uint8_t hd[54] = {'B', 'M'}; uint32_t size = 54 + bw * bh * 4; memcpy(hd + 2, &size, 4); hd[10] = 54; hd[14] = 40;
			memcpy(hd + 18, &bw, 4); int nh = -bh; memcpy(hd + 22, &nh, 4); hd[26] = 1; hd[28] = 32;
			fwrite(hd, 1, 54, f); fwrite(buf, 4, (size_t)bw * bh, f); fclose(f); }
		return 0;
	}
	CreateThread(0, 0, hilo_sonido, 0, 0, 0);
	WNDCLASSW wc = {0}; wc.lpfnWndProc = wproc; wc.hInstance = inst; wc.lpszClassName = L"AgendaSAI"; wc.hCursor = LoadCursor(0, IDC_ARROW);
	wc.hIcon = LoadIcon(0, IDI_APPLICATION);
	RegisterClassW(&wc);
	RECT r = {0, 0, 1280, 800}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
	win = CreateWindowW(L"AgendaSAI", L"Agenda - SYSTEM AI", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, inst, 0);
	SetTimer(win, 1, 500, 0);
	MSG msg; while (GetMessageW(&msg, 0, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
	return 0;
}
