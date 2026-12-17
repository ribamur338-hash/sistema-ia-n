/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* "procesos cpu" (2026-12-13, user: "mira si hay opcion de overclock para ganar velocidad" -> "tenemos que saber donde
 * ganar"). Only READS: the processor, its real speed under load, what the BIOS left for Turbo Boost and speed steps,
 * the power limits, the power it draws and its temperature. Changes nothing. Console: procesos cpu (no room in the pack for a module of its own). Leaves the same text
 * in cpu.txt on the data disk, to read it by the service.
 * The model-specific registers are read only on Intel family 6 models that have them all (Haswell and later of
 * the desktop line, listed below): elsewhere (QEMU) a missing one would fault. */
#include "../../include/disco.h"


static char cpu_out[4096]; static u32 cpu_on;
static void cpu_put(const char *s) { while (*s && cpu_on < sizeof cpu_out - 1) cpu_out[cpu_on++] = *s++; }
static void cpu_num(u64 v) { char b[24]; u32 n = 0; do { b[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n && cpu_on < sizeof cpu_out - 1) cpu_out[cpu_on++] = b[--n]; }
static void cpu_dec1(u64 tenths) { cpu_num(tenths / 10); cpu_put(","); cpu_num(tenths % 10); }
static void cpu_hex(u64 v) { cpu_put("0x"); for (int i = 60; i >= 0; i -= 4) { u32 d = (v >> i) & 15; if (cpu_on < sizeof cpu_out - 1) cpu_out[cpu_on++] = (char)(d < 10 ? '0' + d : 'A' + d - 10); } }
static u64 cpu_rdmsr(u32 m) { u32 lo, hi; __asm__ volatile("rdmsr" : "=a"(lo), "=d"(hi) : "c"(m)); return (u64)hi << 32 | lo; }
static u64 cpu_rdtsc(void) { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return (u64)hi << 32 | lo; }
static void cpu_cpuid(u32 a, u32 c, u32 r[4]) { __asm__ volatile("cpuid" : "=a"(r[0]), "=b"(r[1]), "=c"(r[2]), "=d"(r[3]) : "a"(a), "c"(c)); }

static u64 cpu_info(const struct Kapi *k) {
	cpu_on = 0;
	u32 r[4]; char brand[49]; brand[0] = 0;
	cpu_cpuid(0x80000000, 0, r);
	if (r[0] >= 0x80000004) { for (u32 i = 0; i < 3; i++) { cpu_cpuid(0x80000002 + i, 0, r); for (u32 j = 0; j < 4; j++) for (u32 b = 0; b < 4; b++) brand[i * 16 + j * 4 + b] = (char)(r[j] >> (8 * b)); } brand[48] = 0; }
	const char *bp = brand; while (*bp == ' ') bp++;
	cpu_put("Procesador: "); cpu_put(*bp ? bp : "(sin nombre)"); cpu_put("\n");
	cpu_cpuid(0, 0, r); int intel = r[1] == 0x756e6547 && r[3] == 0x49656e69 && r[2] == 0x6c65746e;
	cpu_cpuid(1, 0, r); u32 fam = (r[0] >> 8) & 15, model = ((r[0] >> 4) & 15) | (((r[0] >> 16) & 15) << 4);
	cpu_put("Familia "); cpu_num(fam); cpu_put(", modelo "); cpu_hex(model); cpu_put("\n");
	cpu_cpuid(6, 0, r); cpu_put("Turbo Boost en el procesador (CPUID): "); cpu_put(r[0] & 2 ? "si" : "no o apagado en la BIOS"); cpu_put("; HWP: "); cpu_put(r[0] & 128 ? "si" : "no"); cpu_put("\n");
	/* The TSC against the kernel's clock: its fixed rate (on these, the nominal speed). */
	u64 t0 = k->ticks(); while (k->ticks() == t0) {}
	u64 a = cpu_rdtsc(), t1 = k->ticks(); while (k->ticks() - t1 < 500) {} u64 b = cpu_rdtsc(), t2 = k->ticks();
	u64 tsc_mhz = (b - a) / ((t2 - t1) * 1000);
	cpu_put("Reloj TSC: "); cpu_num(tsc_mhz); cpu_put(" MHz\n");
	static const u8 known[] = {0x3C, 0x3F, 0x45, 0x46, 0x47, 0x3D, 0x4F, 0x56, 0x4E, 0x5E, 0x8E, 0x9E, 0xA5, 0xA6};
	int ok = 0; for (u32 i = 0; i < sizeof known; i++) if (intel && fam == 6 && model == known[i]) ok = 1;
	if (!ok) { cpu_put("Registros del procesador: no leidos (no es un Intel de la lista conocida).\n"); goto done; }
	{
		u64 pi = cpu_rdmsr(0xCE), misc = cpu_rdmsr(0x1A0), tr = cpu_rdmsr(0x1AD), st = cpu_rdmsr(0x198), ctl = cpu_rdmsr(0x199);
		u32 base = (pi >> 8) & 255, minr = (pi >> 40) & 255;
		cpu_put("Multiplicador: base x"); cpu_num(base); cpu_put(" ("); cpu_num(base * 100); cpu_put(" MHz), minimo x"); cpu_num(minr); cpu_put(" ("); cpu_num(minr * 100); cpu_put(" MHz)\n");
		cpu_put("Turbo por nucleos activos (1/2/3/4): x"); cpu_num(tr & 255); cpu_put(" / x"); cpu_num((tr >> 8) & 255); cpu_put(" / x"); cpu_num((tr >> 16) & 255); cpu_put(" / x"); cpu_num((tr >> 24) & 255); cpu_put("\n");
		cpu_put("BIOS: SpeedStep "); cpu_put(misc & (1ull << 16) ? "encendido" : "APAGADO"); cpu_put(", Turbo "); cpu_put(misc & (1ull << 38) ? "APAGADO" : "permitido"); cpu_put("\n");
		cpu_put("Pedido al procesador (PERF_CTL): x"); cpu_num((ctl >> 8) & 255); cpu_put(ctl & (1ull << 32) ? " con turbo desactivado (IDA)" : ""); cpu_put("; estado actual (PERF_STATUS): x"); cpu_num((st >> 8) & 255); cpu_put("\n");
		/* Real speed while this core works: APERF/MPERF over half a second of busy loop. */
		u64 m0 = cpu_rdmsr(0xE7), p0 = cpu_rdmsr(0xE8), e0 = cpu_rdmsr(0x611), s = k->ticks(); volatile u64 spin = 0;
		while (k->ticks() - s < 500) spin++;
		u64 m1 = cpu_rdmsr(0xE7), p1 = cpu_rdmsr(0xE8), e1 = cpu_rdmsr(0x611), s2 = k->ticks();
		u64 dm = m1 - m0, dp = p1 - p0;
		if (dm) { cpu_put("Frecuencia real trabajando (este nucleo): "); cpu_num(base * 100 * dp / dm); cpu_put(" MHz\n"); }
		u64 units = cpu_rdmsr(0x606), pl = cpu_rdmsr(0x610); u32 pu = units & 15, eu = (units >> 8) & 31;
		u64 pl1 = (pl & 0x7FFF) * 10 >> pu, pl2 = ((pl >> 32) & 0x7FFF) * 10 >> pu;
		cpu_put("Limite de potencia: PL1 "); cpu_dec1(pl1); cpu_put(" W"); cpu_put(pl & (1ull << 15) ? "" : " (inactivo)"); cpu_put(", PL2 "); cpu_dec1(pl2); cpu_put(" W"); cpu_put(pl & (1ull << 47) ? "" : " (inactivo)"); cpu_put(pl & (1ull << 63) ? ", bloqueado por la BIOS" : ""); cpu_put("\n");
		u64 de = (u32)(e1 - e0), ms = s2 - s; if (ms) { u64 mw = de * 1000 * 1000 / ((1ull << eu) * ms); cpu_put("Consumo del procesador durante la medida: "); cpu_dec1(mw / 100); cpu_put(" W\n"); }
		u64 th = cpu_rdmsr(0x19C), tt = cpu_rdmsr(0x1A2); u32 tj = (tt >> 16) & 255;
		if (th & (1ull << 31)) { cpu_put("Temperatura: "); cpu_num(tj - ((th >> 16) & 127)); cpu_put(" C (limite "); cpu_num(tj); cpu_put(" C)"); cpu_put(th & 1 ? ", FRENANDO POR CALOR" : ""); cpu_put(th & 2 ? ", ha frenado por calor desde el arranque" : ""); cpu_put("\n"); }
	}
done:
	k->print(cpu_out);
	{
		struct Disco *d = (struct Disco *)k->find("disco"); if (!d) { k->run("disco", ""); d = (struct Disco *)k->find("disco"); }
		if (d && d->magic == DISCO_MAGIC && d->abrir()) { d->escribir("cpu.txt", (const u8 *)cpu_out, cpu_on); d->cerrar(); k->print("(guardado en cpu.txt)\n"); }
	}
	return 0;
}
