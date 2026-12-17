/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* QBASIC on the Lenovo, in a window: to try it before it goes to the HP. Usage: qbasic.exe programa.bas
 * The interpreter runs in its own thread; the window shows its picture (scaled), gives it the keys and plays its
 * tones with Beep. Esc closes the window when the program has ended; Ctrl+Pausa (or closing) stops it. */
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "../qb.h"

static uint8_t font16[4096];
static CRITICAL_SECTION cs;
static uint32_t *frame; static int fw, fh;
static HWND win;
static int keys[256], kh, kt;
static volatile int stop_now;
static char title[300];

static void *a_alloc(uint64_t n) { return calloc(1, n ? n : 1); }
static void a_free(void *p, uint64_t n) { (void)n; free(p); }
static uint64_t a_ms(void) { return GetTickCount64(); }
static int a_key(void) { int k = -1; EnterCriticalSection(&cs); if (kh != kt) { k = keys[kt]; kt = (kt + 1) & 255; } LeaveCriticalSection(&cs); return k; }
static void a_present(const uint32_t *rgb, int w, int h) {
	EnterCriticalSection(&cs);
	if (fw != w || fh != h) { free(frame); frame = malloc((size_t)w * h * 4); fw = w; fh = h; }
	memcpy(frame, rgb, (size_t)w * h * 4);
	LeaveCriticalSection(&cs);
	InvalidateRect(win, 0, FALSE);
}
/* tones: a queue a thread plays with Beep */
static uint32_t tq[512][2]; static int th, tt; static HANDLE tev;
static void a_tone(uint32_t hz, uint32_t ms) { EnterCriticalSection(&cs); if (((th + 1) & 511) != tt) { tq[th][0] = hz; tq[th][1] = ms; th = (th + 1) & 511; } LeaveCriticalSection(&cs); SetEvent(tev); }
static DWORD WINAPI tone_thread(LPVOID p) {
	(void)p;
	for (;;) {
		uint32_t hz = 0, ms = 0; int got = 0;
		EnterCriticalSection(&cs); if (th != tt) { hz = tq[tt][0]; ms = tq[tt][1]; tt = (tt + 1) & 511; got = 1; } LeaveCriticalSection(&cs);
		if (!got) { WaitForSingleObject(tev, 100); continue; }
		if (hz >= 37 && hz <= 32767) Beep(hz, ms); else Sleep(ms);
	}
	return 0;
}
static int a_load(const char *name, uint8_t **d, uint64_t *n) {
	FILE *f = fopen(name, "rb"); if (!f) return 0;
	fseek(f, 0, SEEK_END); long len = ftell(f); fseek(f, 0, SEEK_SET);
	*d = calloc(1, len + 1); fread(*d, 1, len, f); fclose(f); *n = (uint64_t)len; return 1;
}
static int a_save(const char *name, const uint8_t *d, uint64_t n) { FILE *f = fopen(name, "wb"); if (!f) return 0; fwrite(d, 1, n, f); fclose(f); return 1; }
static int a_kill(const char *name) { return remove(name) == 0; }
static int a_rename(const char *a, const char *b) { return rename(a, b) == 0; }
static int a_files(const char *pat, void (*one)(void *, const char *, uint64_t), void *ctx) {
	WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA(pat, &fd); if (h == INVALID_HANDLE_VALUE) return 0;
	do if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) one(ctx, fd.cFileName, fd.nFileSizeLow); while (FindNextFileA(h, &fd));
	FindClose(h); return 1;
}
static void a_clock(int *y, int *mo, int *d, int *h, int *mi, int *s) { time_t t = time(0); struct tm *m = localtime(&t); *y = m->tm_year + 1900; *mo = m->tm_mon + 1; *d = m->tm_mday; *h = m->tm_hour; *mi = m->tm_min; *s = m->tm_sec; }
static int a_stop(void) { int s = stop_now; stop_now = 0; return s; }
static int a_mods(void) { return (GetKeyState(VK_SHIFT) < 0) | (GetKeyState(VK_CONTROL) < 0) << 1 | (GetKeyState(VK_MENU) < 0) << 2; }
static void a_idle(void) { Sleep(5); }

static const char *file;
static DWORD WINAPI run_thread(LPVOID p) {
	(void)p;
	struct QbHost h = {0};
	h.alloc = a_alloc; h.free = a_free; h.ms = a_ms; h.key = a_key; h.present = a_present; h.tone = a_tone;
	h.load = a_load; h.save = a_save; h.kill = a_kill; h.rename = a_rename; h.files = a_files; h.clock = a_clock;
	h.stop = a_stop; h.idle = a_idle; h.font16 = font16; h.mods = a_mods;
	qb_ide(&h, file);
	PostMessageA(win, WM_CLOSE, 0, 0);
	return 0;
}
static void push_key(int k) { EnterCriticalSection(&cs); if (((kh + 1) & 255) != kt) { keys[kh] = k; kh = (kh + 1) & 255; } LeaveCriticalSection(&cs); }
static LRESULT CALLBACK wproc(HWND w, UINT m, WPARAM wp, LPARAM lp) {
	switch (m) {
	case WM_CHAR: if (wp < 256) { int c = (int)wp; if (c >= 0x80) { WCHAR wc = (WCHAR)wp; char o = 0; WideCharToMultiByte(437, 0, &wc, 1, &o, 1, 0, 0); c = (uint8_t)o; } push_key(c); } return 0;
	case WM_SYSCHAR: return 0;
	case WM_SYSKEYDOWN: { int sc = (lp >> 16) & 0xFF; if (wp == VK_F4) { DestroyWindow(w); return 0; } if (sc) push_key(0x100 | sc); return 0; }
	case WM_KEYDOWN: {
		int sc = (lp >> 16) & 0xFF, ext = (lp >> 24) & 1;
		if (wp == VK_CANCEL || (wp == VK_PAUSE && (GetKeyState(VK_CONTROL) & 0x8000))) { stop_now = 1; return 0; }
		if ((wp >= VK_F1 && wp <= VK_F12) || wp == VK_UP || wp == VK_DOWN || wp == VK_LEFT || wp == VK_RIGHT || wp == VK_HOME || wp == VK_END ||
		    wp == VK_PRIOR || wp == VK_NEXT || wp == VK_INSERT || wp == VK_DELETE) {
			if (GetKeyState(VK_CONTROL) < 0) { if (wp == VK_LEFT) sc = 0x73; else if (wp == VK_RIGHT) sc = 0x74; else if (wp == VK_HOME) sc = 0x77; else if (wp == VK_END) sc = 0x75; }
			if (GetKeyState(VK_SHIFT) < 0 && wp == VK_F5) sc = 0x58;
			if (wp == VK_F11) sc = 0x85; else if (wp == VK_F12) sc = 0x86;
			(void)ext; push_key(0x100 | sc);
		}
		return 0; }
	case WM_USER: SetWindowTextA(w, title); return 0;
	case WM_ERASEBKGND: return 1;
	case WM_PAINT: {
		PAINTSTRUCT ps; HDC dc = BeginPaint(w, &ps); RECT r; GetClientRect(w, &r);
		EnterCriticalSection(&cs);
		if (frame) {
			BITMAPINFO bi = {0}; bi.bmiHeader.biSize = sizeof bi.bmiHeader; bi.bmiHeader.biWidth = fw; bi.bmiHeader.biHeight = -fh;
			bi.bmiHeader.biPlanes = 1; bi.bmiHeader.biBitCount = 32;
			SetStretchBltMode(dc, COLORONCOLOR);
			StretchDIBits(dc, 0, 0, r.right, r.bottom, 0, 0, fw, fh, frame, &bi, DIB_RGB_COLORS, SRCCOPY);
		}
		LeaveCriticalSection(&cs);
		EndPaint(w, &ps); return 0; }
	case WM_DESTROY: stop_now = 1; PostQuitMessage(0); return 0;
	}
	return DefWindowProcA(w, m, wp, lp);
}
int main(int argc, char **argv) {
	{ char p[MAX_PATH]; GetModuleFileNameA(0, p, MAX_PATH); char *s = strrchr(p, '\\'); if (s) strcpy(s + 1, "fuente16.bin"); FILE *f = fopen(p, "rb"); if (f) { fread(font16, 1, 4096, f); fclose(f); } }
	if (argc > 1) { static char dir[MAX_PATH]; strcpy(dir, argv[1]); char *s = strrchr(dir, '\\'); if (!s) s = strrchr(dir, '/'); if (s) { *s = 0; SetCurrentDirectoryA(dir); file = s + 1; } else file = argv[1]; }
	InitializeCriticalSection(&cs); tev = CreateEventA(0, FALSE, FALSE, 0);
	WNDCLASSA wc = {0}; wc.lpfnWndProc = wproc; wc.hInstance = GetModuleHandleA(0); wc.lpszClassName = "QBASIC"; wc.hCursor = LoadCursor(0, IDC_ARROW);
	RegisterClassA(&wc);
	RECT r = {0, 0, 1280, 800}; AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
	win = CreateWindowA("QBASIC", "QBASIC", WS_OVERLAPPEDWINDOW | WS_VISIBLE, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, 0, 0, wc.hInstance, 0);
	CreateThread(0, 64 << 20, run_thread, 0, 0, 0);
	CreateThread(0, 0, tone_thread, 0, 0, 0);
	SetTimer(win, 1, 100, 0);
	MSG msg; while (GetMessageA(&msg, 0, 0, 0) > 0) { TranslateMessage(&msg); DispatchMessageA(&msg); }
	return 0;
}
