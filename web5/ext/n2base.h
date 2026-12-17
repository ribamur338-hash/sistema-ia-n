/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* nucleo2 (the new kernel): the browser's shared region has no fixed address. Built with -DNUCLEO2 (NAV.MOD) or
 * -DNUCLEO2_MOTOR (the engine), BIG_UVA/BIG_KVA and JS_UVA/JS_KVA become the region's address at run time:
 *  - the engine finds it from where it was loaded: its first byte (js_entries, also called js_n2_base) sits at JS_CODE_OFF;
 *  - NAV.MOD asked for the region and keeps it in n2_region.
 * Without either, nothing here applies and the old system builds exactly as before. */
#ifndef SYSAI_N2BASE_H
#define SYSAI_N2BASE_H
#if defined(NUCLEO2_MOTOR)
extern char js_n2_base[] __attribute__((visibility("hidden")));   /* = js_entries (sistema/entrada.c) */
#define N2_BASE ((unsigned long long)js_n2_base - 0x7600000ull)
#elif defined(NUCLEO2)
extern unsigned long long n2_region;
#define N2_BASE n2_region
#endif
/* nucleo2: NAV.MOD leaves here, for the engine, the "red" service (include/red.h of nucleo2). */
#define N2_RED_SLOT_OFF 0x7500800ull
#endif
