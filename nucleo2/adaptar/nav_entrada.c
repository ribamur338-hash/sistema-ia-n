/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* ---------------- nucleo2: NAV.MOD's entry (adaptar/nav.py appends it) ----------------
 * The lamas call it ("nav lama"). The first time it asks for its region (128 MiB, the old shared region) and its
 * data pages; F1 or "-" leave them kept ("nav.estado") so the next call finds the browser as it was. Every call
 * puts the engine in place again, as JSCARGA.BIN did at every opening: code and fresh variables from the pack
 * entry MOTOR (navegador/motor.py), its relocations, and JsInfo (clock, real time, ready). */
__attribute__((used)) const char mod_ayuda[] = "Navegador (lamas: Internet > Navegar); F1 vuelve a las lamas";
struct N2Kept {u64 magic, region, data, arena;};
#define N2_KEPT_MAGIC 0x3150454b5f56414eull /* "NAV_KEP1" */
static u64 n2_tsc(void) { u32 a, d; __asm__ volatile("lfence;rdtsc" : "=a"(a), "=d"(d) :: "memory"); return ((u64)d << 32) | a; }
static const u8 *n2_pack(const char *name, u32 *bytes) {
	const struct BootInfo *b = K->boot_info();
	if (!b->pack || !b->pack_bytes) return 0;
	const u8 *p = (const u8 *)b->pack; u32 count = *(const u32 *)(p + 16);
	for (u32 i = 0; i < count; i++) {
		const char *n = (const char *)(p + 64 + i * 20); u32 k = 0;
		while (name[k] && n[k] == name[k]) k++;
		if (!name[k] && (k == 12 || !n[k])) { *bytes = *(const u32 *)(p + 64 + i * 20 + 16); return p + *(const u32 *)(p + 64 + i * 20 + 12); }
	}
	return 0;
}
/* Days from 1970-01-01 to y-m-d (proleptic Gregorian). */
static u64 n2_days(u32 y, u32 m, u32 d) { y -= m <= 2; u32 era = y / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy; return (u64)era * 146097 + doe - 719468; }
static int n2_engine(void) {
	u32 bytes = 0; const u8 *m = n2_pack("MOTOR", &bytes);
	if (!m || bytes < 64 || *(const u64 *)m != 0x31544f4d324e534aull) { K->print("NAV: falta el motor (MOTOR) en el paquete\n"); return 0; }
	u32 code = *(const u32 *)(m + 8), data = *(const u32 *)(m + 12), bss = *(const u32 *)(m + 16), nrel = *(const u32 *)(m + 20);
	if (64ull + code + data + nrel * 4ull > bytes || code > 0x200000 || data + bss > 0x100000) { K->print("NAV: motor danado\n"); return 0; }
	u8 *R = (u8 *)n2_region, *c = R + 0x7600000, *dv = R + 0x7400000;
	for (u32 i = 0; i < code; i++) c[i] = m[64 + i];
	for (u32 i = 0; i < data; i++) dv[i] = m[64 + code + i];
	for (u32 i = 0; i < bss; i++) dv[data + i] = 0;
	const u32 *rel = (const u32 *)(m + 64 + code + data);
	for (u32 i = 0; i < nrel; i++) { u32 off = rel[i]; if ((off >= 0x7400000 && off + 8 <= 0x7400000 + data) || (off >= 0x7600000 && off + 8 <= 0x7600000 + code)) *(u64 *)(R + off) += n2_region; }
	/* JsInfo, as JSCARGA.BIN: the processor's clock rate (measured), the real time (the PC's clock, for the
	 * certificates), and ready last. */
	volatile struct JsInfo *in = (volatile struct JsInfo *)JS_UVA(JS_INFO_OFF);
	in->ready = 0; in->error = 0; in->loads++;
	u64 t = K->ticks(); while (K->ticks() == t) {}
	u64 a = n2_tsc(), t0 = K->ticks(); while (K->ticks() - t0 < 50) {}
	in->tsc_hz = (n2_tsc() - a) * 20;
	u8 rtc[6]; K->rtc(rtc);
	in->unix_ms = (n2_days(2000 + rtc[2], rtc[1], rtc[0]) * 86400ull + rtc[3] * 3600ull + rtc[4] * 60ull + rtc[5]) * 1000ull;
	in->tsc0 = n2_tsc();
	__asm__ volatile("" ::: "memory");
	in->ready = JS_READY;
	return 1;
}
/* The cookies outlive the power going off (user, 2026-11-13: "el navegador ha de aceptar cookies"; 2026-11-14:
 * "cookies"): the engine's jar (js/red/cookies.c, 128 records of 1 KiB) comes from Navegador/cookies.bin on the
 * data disk when the browser is first opened and is written back when it is left, if it changed. Same file and
 * format as JSCARGA.BIN: the jar's magic first, its second word the checksum of the rest. Through DISCO.MOD. */
#define N2_JAR ((u8 *)(n2_region + NET_JAR_OFF))
#define N2_JAR_BYTES (128u * 1024u)
#define N2_JAR_MAGIC 0x5241414au
static const char N2_JAR_FILE[] = "Navegador/cookies.bin";
static u32 n2_fnv(const u8 *p, u64 n) { u32 v = 2166136261u; for (u64 i = 0; i < n; i++) { v ^= p[i]; v *= 16777619u; } return v; }
static struct Disco *n2_disco(void) {
	struct Disco *d = (struct Disco *)K->find("disco");
	if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	return d && d->magic == DISCO_MAGIC ? d : 0;
}
static void n2_cookies_load(void) {
	struct Disco *d = n2_disco(); volatile u32 *w = (volatile u32 *)N2_JAR;
	if (!d || !d->abrir()) return;
	for (u32 i = 0; i < MAX_FILES; i++) {
		const struct Entry *e = &d->dir[i]; u32 k = 0;
		if (!e->used) continue;
		while (N2_JAR_FILE[k] && e->name[k] == N2_JAR_FILE[k]) k++;
		if (N2_JAR_FILE[k] || e->name[k] || e->bytes != N2_JAR_BYTES) continue;
		if (!d->leer(e->lba, N2_JAR, N2_JAR_BYTES / 512) || w[0] != N2_JAR_MAGIC || w[1] != n2_fnv(N2_JAR + 8, N2_JAR_BYTES - 8)) for (u32 j = 0; j < N2_JAR_BYTES; j++) N2_JAR[j] = 0;
		break;
	}
	d->cerrar();
}
static void n2_cookies_save(void) {
	volatile u32 *w = (volatile u32 *)N2_JAR;
	if (w[0] != N2_JAR_MAGIC) return;
	u32 v = n2_fnv(N2_JAR + 8, N2_JAR_BYTES - 8);
	if (w[1] == v) return;
	struct Disco *d = n2_disco();
	if (!d || !d->abrir()) return;
	w[1] = v;
	if (!d->escribir(N2_JAR_FILE, N2_JAR, N2_JAR_BYTES)) w[1] = 0;
	d->cerrar();
}
u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args;
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("NAV necesita una tabla de enlaces mas nueva.\n"); return 1; }
	const struct BootInfo *b = k->boot_info();
	if (!b->framebuffer || b->bpp != 32) { k->print("NAV: sin pantalla grafica de 32 bits.\n"); return 1; }
	n2_fb = (volatile u32 *)b->framebuffer; n2_w = b->width; n2_h = b->height; n2_stride = b->pitch / 4;
	n2_m = (volatile struct Raton *)k->find("raton");
	n2_t = (volatile struct Teclas *)k->find("teclas");
	n2_ttail = n2_t ? n2_t->head : 0;
	struct Red *red = (struct Red *)k->find("red");
	if (!red) { k->run("red", ""); red = (struct Red *)k->find("red"); }
	struct N2Kept *kept = (struct N2Kept *)k->find("nav.estado");
	n2_resumed = kept && kept->magic == N2_KEPT_MAGIC;
	if (!n2_resumed) {
		kept = k->alloc(1);
		u64 region = (u64)k->alloc(BIG_BYTES / 4096), data = (u64)k->alloc(4);
		if (!kept || !region || !data) { k->print("NAV: sin memoria para el navegador (128 MiB)\n"); return 1; }
		kept->magic = N2_KEPT_MAGIC; kept->region = region; kept->data = data;
	}
	n2_region = kept->region; n2_d = (struct BrowserData *)kept->data;
	/* The 8x16 font where the old shared region had it. */
	for (u32 i = 0; i < 4096; i++) ((u8 *)(n2_region + BIG_FONT))[i] = ((const u8 *)0xB000)[i];
	if (!n2_engine()) return 1;
	if (!n2_resumed) n2_cookies_load();
	*(struct Red **)JS_UVA(N2_RED_SLOT_OFF) = red && red->magic == RED_MAGIC ? red : 0;
	while (k->trykey() >= 0) {}
	n2_keep = 0;
	if (!n2_setjmp(n2_jmp)) n2_run();
	/* Back from F1, "-", the X or a close. */
	/* Its open connections go back to the "red" service, which the AI shares (2026-11-14): kept, they left the AI
	 * or the next opening without any. The engine's op 4 (js/red/red.c) closes them all. */
	{ static struct {u32 magic, op, token, pad; u8 rest[2032];} job; job.magic = 0x3154454eu; job.op = 4;
	  ((u32 (*)(void *))(n2_region + 0x7600000ull + 32))(&job); }
	n2_cookies_save();
	if (n2_keep) { kept->arena = n2_d->arena; k->publish("nav.estado", (u64)kept); }
	else {
		k->publish("nav.estado", 0);
		k->free((void *)kept->region, BIG_BYTES / 4096); k->free((void *)kept->data, 4); k->free(kept, 1);
	}
	while (k->trykey() >= 0) {}
	return 0;
}
