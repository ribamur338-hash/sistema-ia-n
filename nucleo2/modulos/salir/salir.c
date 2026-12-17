/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SALIR.MOD: "salir reiniciar" and "salir apagar", from the lama Salir. The old SALIR.MOD (web5/salir/salir.c)
 * moved to nucleo2, with the same rules:
 *  - the screen is covered first with one line, so nothing shows while the machine goes;
 *  - the network card is stopped first (its state survived restarts and even a power off with the plug in, and the
 *    next boot found it broken: NIC state 4, error 9), now through the "tarjeta" service;
 *  - restart is the chipset's full reset (0xCF9: 0x02 then 0x0E), the keyboard controller only if that does nothing;
 *  - power off follows ACPI: RSDP (EBDA or 0xE0000), RSDT, FADT, the _S5_ package of the DSDT, then PM1 control.
 * Disk writes are already flushed one by one: nothing to save. On nucleo2 every address below 4 GiB is mapped, so
 * the ACPI tables are read where they are (the old one borrowed a page-table slot). */
#include "../../include/kapi.h"
#include "../../include/tarjeta.h"
__attribute__((used)) const char mod_ayuda[] = "Reiniciar o apagar: salir reiniciar | salir apagar (lama Salir)";
typedef unsigned short u16;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

static const struct Kapi *K;
static void out8(u16 p, u8 v) { __asm__ volatile("outb %0,%1" :: "a"(v), "Nd"(p)); }
static void out16(u16 p, u16 v) { __asm__ volatile("outw %0,%1" :: "a"(v), "Nd"(p)); }
static u16 in16(u16 p) { u16 v; __asm__ volatile("inw %1,%0" : "=a"(v) : "Nd"(p)); return v; }
static void pause_ms(u32 ms) { u64 t = K->ticks(); while (K->ticks() - t < ms) __asm__ volatile("pause"); }
static u8 rd8(u64 pa) { return *(volatile u8 *)pa; }
static u32 rd32(u64 pa) { u32 v = 0; for (u32 i = 0; i < 4; i++) v |= (u32)rd8(pa + i) << (i * 8); return v; }
static int is(u64 pa, const char *t, u32 n) { for (u32 i = 0; i < n; i++) if (rd8(pa + i) != (u8)t[i]) return 0; return 1; }
static int sum_ok(u64 pa, u32 n) { u8 s = 0; for (u32 i = 0; i < n; i++) s = (u8)(s + rd8(pa + i)); return !s; }
static u64 rsdp_in(u64 from, u64 to) { for (u64 p = from; p + 20 <= to; p += 16) if (is(p, "RSD PTR ", 8) && sum_ok(p, 20)) return p; return 0; }
static u32 element(u64 *p) { u8 b = rd8(*p); if (b == 0x0a) { u8 v = rd8(*p + 1); *p += 2; return v; } *p += 1; return b; }
struct Sleep {u32 cnt_a, cnt_b, smi; u8 enable, typ_a, typ_b;};
static const char *acpi_find(struct Sleep *s) {
	u64 ebda = (u64)rd8(0x40e) | ((u64)rd8(0x40f) << 8); ebda <<= 4;
	u64 rsdp = ebda >= 0x80000 && ebda < 0xa0000 ? rsdp_in(ebda, ebda + 1024) : 0;
	if (!rsdp) rsdp = rsdp_in(0xe0000, 0x100000);
	if (!rsdp) return "no hay tablas ACPI";
	u64 rsdt = rd32(rsdp + 16);
	if (!rsdt || !is(rsdt, "RSDT", 4)) return "no hay tabla RSDT";
	u32 len = rd32(rsdt + 4);
	if (len < 36 || len > 65536) return "tabla RSDT no valida";
	u64 fadt = 0;
	for (u32 i = 36; i + 4 <= len; i += 4) { u64 t = rd32(rsdt + i); if (t && is(t, "FACP", 4)) { fadt = t; break; } }
	if (!fadt) return "no hay tabla FADT";
	u64 dsdt = rd32(fadt + 40); s->smi = rd32(fadt + 48); s->enable = rd8(fadt + 52); s->cnt_a = rd32(fadt + 64); s->cnt_b = rd32(fadt + 68);
	if (!s->cnt_a || s->cnt_a > 0xffff || s->cnt_b > 0xffff) return "sin registro de apagado";
	if (!dsdt || !is(dsdt, "DSDT", 4)) return "no hay tabla DSDT";
	u32 dl = rd32(dsdt + 4);
	if (dl < 40 || dl > 0x1000000) return "tabla DSDT no valida";
	for (u64 p = dsdt + 36; p + 12 < dsdt + dl; p++) {
		if (rd8(p) != '_' || !is(p, "_S5_", 4)) continue;
		u64 q = p + 4; if (rd8(q) != 0x12) continue; q++;
		q += (u32)(rd8(q) >> 6) + 1; q++;
		s->typ_a = (u8)element(&q); s->typ_b = (u8)element(&q); return 0;
	}
	return "el sistema no declara el apagado (_S5_)";
}
/* The whole screen in the lamas' dark blue, with one centred line in the BIOS 8x16 font, doubled. */
static void cover(const char *t) {
	const struct BootInfo *b = K->boot_info();
	if (!b->framebuffer || b->bpp != 32) return;
	volatile u32 *fb = (volatile u32 *)b->framebuffer; u32 st = b->pitch / 4, w = b->width, h = b->height;
	for (u32 y = 0; y < h; y++) for (u32 x = 0; x < w; x++) fb[(u64)y * st + x] = 0x07101b;
	u32 n = 0; while (t[n]) n++;
	u32 x0 = w > n * 16 ? (w - n * 16) / 2 : 0, y0 = h > 32 ? (h - 32) / 2 : 0;
	for (u32 i = 0; i < n; i++) for (u32 r = 0; r < 16; r++) {
		u8 bits = *(const volatile u8 *)(0xb000ull + (u32)(u8)t[i] * 16 + r);
		for (u32 c = 0; c < 8; c++) if (bits & (128 >> c)) for (u32 dy = 0; dy < 2; dy++) for (u32 dx = 0; dx < 2; dx++) fb[(u64)(y0 + r * 2 + dy) * st + x0 + i * 16 + c * 2 + dx] = 0xd2f4ff;
	}
}
static void nic_stop(void) { struct Tarjeta *t = (struct Tarjeta *)K->find("tarjeta"); if (t && t->magic == TARJETA_MAGIC && t->parar) t->parar(); }
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }

u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	const char *a = args;
	word(&a, "lama");
	if (word(&a, "reiniciar")) {
		cover("Reiniciando...");
		nic_stop();
		__asm__ volatile("wbinvd");
		out8(0xcf9, 0x02); pause_ms(10); out8(0xcf9, 0x0e); pause_ms(2000);
		out8(0x64, 0xfe); pause_ms(2000);
		k->print("Reiniciar: el equipo no ha respondido. Apagalo con el boton\n");
		return 1;
	}
	if (word(&a, "apagar")) {
		struct Sleep s = {0};
		const char *err = acpi_find(&s);
		if (err) { k->print("Apagar: "); k->print(err); k->print(". Manten pulsado el boton de encendido\n"); return 1; }
		cover("Apagando...");
		nic_stop();
		if (!(in16((u16)s.cnt_a) & 1) && s.smi && s.enable) { out8((u16)s.smi, s.enable); for (u32 i = 0; i < 300 && !(in16((u16)s.cnt_a) & 1); i++) pause_ms(10); }
		__asm__ volatile("wbinvd");
		out16((u16)s.cnt_a, (u16)((u16)s.typ_a << 10 | 1u << 13));
		if (s.cnt_b) out16((u16)s.cnt_b, (u16)((u16)s.typ_b << 10 | 1u << 13));
		pause_ms(5000);
		k->print("Apagar: el equipo no ha respondido. Manten pulsado el boton de encendido\n");
		return 1;
	}
	k->print("Uso: salir reiniciar | salir apagar\n");
	return 0;
}
