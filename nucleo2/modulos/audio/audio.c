/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* AUDIO.MOD: sound for the whole system (2026-11-21). Started once ("audio"), it stays in memory and publishes
 * "audio" (include/audio.h): the Intel HD Audio controller with its codec, a ring the card plays by itself, PCM
 * from any program, WAV files played in their own task. Console: audio [prueba | tocar NOMBRE | parar | volumen N].
 * The controller: CORB/RIRB for the codec's verbs, output stream 0 with a 16-entry BDL over a 256 KiB ring.
 * The codec: every output pin that is connected (line out, speaker, headphones) is joined to a DAC through its
 * connection list, everything on the way powered and unmuted; all those DACs take stream 1. */
#include "../../include/kapi.h"
#include "../../include/pci.h"
#include "../../include/disco.h"
#include "../../include/audio.h"
#include "../../include/micint.h"
#include "../../include/paquete.h"
#include "../../include/video.h"

const char mod_ayuda[] = "audio [prueba | tocar NOMBRE.wav | parar | volumen N | micro N | control | oir | grabar NOMBRE.wav S]  El sonido del sistema";

static const struct Kapi *K;
static struct Audio A;
static volatile u8 *HD;
static u32 bdf, iss;
static volatile u32 *corb; static volatile u64 *rirb; static u32 rirb_rp;
static u8 *ring; static volatile u64 *bdl; static u32 sd;     /* the stream's registers */
#define RING 262144u
#define RATE 48000u
static volatile u64 abs_read, abs_write, abs_zero; static u32 last_lpib;
static u32 dacs[8], ndac, out_steps[8];

static void zero(void *p, u64 n) { u8 *d = p; while (n--) *d++ = 0; }
static void text_to(char *o, u32 cap, const char *s) { u32 n = 0; while (s[n] && n + 1 < cap) { o[n] = s[n]; n++; } o[n] = 0; }
static u32 append(char *o, u32 n, u32 cap, const char *s) { while (*s && n + 1 < cap) o[n++] = *s++; o[n] = 0; return n; }
static u32 append_hex(char *o, u32 n, u32 cap, u32 v, int digits) { for (int i = digits - 1; i >= 0 && n + 1 < cap; i--) o[n++] = "0123456789abcdef"[(v >> (i * 4)) & 15]; o[n] = 0; return n; }
static u32 append_dec(char *o, u32 n, u32 cap, u32 v) { char b[12]; u32 k = 0; do { b[k++] = (char)('0' + v % 10); v /= 10; } while (v); while (k && n + 1 < cap) o[n++] = b[--k]; o[n] = 0; return n; }
static void fail(const char *s) { text_to(A.error, sizeof A.error, s); }
static u32 cfg(u32 b, u32 off) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | (b << 8) | off), "d"((u16)0xcf8)); u32 v; __asm__ volatile("inl %1,%0" : "=a"(v) : "d"((u16)0xcfc)); return v; }
static void cfg_w16(u32 b, u32 off, u16 v) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | (b << 8) | (off & ~3u)), "d"((u16)0xcf8)); __asm__ volatile("outw %0,%1" :: "a"(v), "d"((u16)(0xcfc + (off & 2)))); }
static void cfg_w8(u32 b, u32 off, u8 v) { __asm__ volatile("outl %0,%1" :: "a"(0x80000000u | (b << 8) | (off & ~3u)), "d"((u16)0xcf8)); __asm__ volatile("outb %0,%1" :: "a"(v), "d"((u16)(0xcfc + (off & 3)))); }
static void flush(volatile void *p) { __asm__ volatile("clflush (%0)" :: "r"(p) : "memory"); }
static u32 answers;
static u8 r8(u32 r) { return *(volatile u8 *)(HD + r); }
static u16 r16(u32 r) { return *(volatile u16 *)(HD + r); }
static u32 r32(u32 r) { return *(volatile u32 *)(HD + r); }
static void w8(u32 r, u8 v) { *(volatile u8 *)(HD + r) = v; }
static void w16(u32 r, u16 v) { *(volatile u16 *)(HD + r) = v; }
static void w32(u32 r, u32 v) { *(volatile u32 *)(HD + r) = v; }
static void wait_ms(u64 ms) { u64 t = K->ticks(); while (K->ticks() - t < ms) { if (KAPI_HAS(K, dormir)) K->dormir(1); else __asm__ volatile("pause"); } }
static int until(u32 r, u32 mask, u32 want, u32 bytes) { u64 t = K->ticks(); for (;;) { u32 v = bytes == 1 ? r8(r) : bytes == 2 ? r16(r) : r32(r); if ((v & mask) == want) return 1; if (K->ticks() - t > 100) return 0; __asm__ volatile("pause"); } }

/* ---- The codec's verbs through CORB/RIRB ---- */
static u32 verb(u32 cad, u32 nid, u32 v, u32 payload) {
	u32 cmd = cad << 28 | nid << 20 | (v >= 0x100 ? v << 8 | (payload & 0xff) : v << 16 | (payload & 0xffff));
	u32 wp = (r16(0x48) + 1) & 0xff;
	corb[wp] = cmd; flush(&corb[wp]); __asm__ volatile("mfence" ::: "memory");
	w16(0x48, (u16)wp);
	u64 t = K->ticks();
	while ((r16(0x58) & 0xff) == rirb_rp) { if (K->ticks() - t > 50) return 0xffffffffu; __asm__ volatile("pause"); }
	rirb_rp = (rirb_rp + 1) & 0xff;
	flush(&rirb[rirb_rp]); __asm__ volatile("mfence" ::: "memory");
	u32 res = (u32)rirb[rirb_rp]; answers++;
	w8(0x5d, 5);                               /* answer and overrun flags off: the ring goes on */
	return res;
}
static u32 param(u32 cad, u32 nid, u32 p) { return verb(cad, nid, 0xf00, p); }

static int controller_start(u32 nth) {
	u32 id = 0;
	/* The NTH HD Audio controller (2026-11-22: the HP has two, the processor's HDMI one first, then the chipset's). */
	for (u32 s = 0, seen = 0; s < 256 * 8 && !id; s++) { u32 c = cfg(s, 8); if ((c >> 16) == 0x0403 && cfg(s, 0) != 0xffffffffu && seen++ == nth) id = s + 1; }
	if (!id) { u32 b = pci_clase(0x040300, 0xffff00, nth); if (b < PCI_END) id = b + 1; }   /* 2026-12-18: on any bus */
	if (!id) { fail("No hay tarjeta de sonido Intel HDA"); return 0; }
	bdf = id - 1;
	u32 bar = cfg(bdf, 0x10); u64 base = bar & ~0xfu;
	if ((bar & 6) == 4) base |= (u64)cfg(bdf, 0x14) << 32;
	if (!base || (bar & 1)) { fail("La tarjeta de sonido no da sus registros"); return 0; }
	if (!(base = KAPI_HAS(K, mapear) ? K->mapear(base, 0x4000) : K->map_uncached(base, 0x4000) ? base : 0)) { fail("No se pueden usar los registros de la tarjeta de sonido"); return 0; }
	HD = (volatile u8 *)base;
	cfg_w16(bdf, 4, (u16)((cfg(bdf, 4) & 0xffff) | 6));
	/* Intel: the controller must look through the processor's cache (snoop), as Linux sets it: TCSEL 0 and the
	 * no-snoop bit of DEVC off (2026-11-21: on the HP the codec's answers never arrived). */
	if ((cfg(bdf, 0) & 0xffff) == 0x8086) { cfg_w8(bdf, 0x44, (u8)(cfg(bdf, 0x44) & 0xf8)); u32 dv = cfg(bdf, 0x78); cfg_w16(bdf, 0x78, (u16)((dv & 0xffff) & ~0x800u)); }
	/* Reset: CRST off, then on; the codecs say they are there in STATESTS. */
	w32(0x08, r32(0x08) & ~1u); if (!until(0x08, 1, 0, 4)) { fail("La tarjeta de sonido no se reinicia"); return 0; }
	wait_ms(1);
	w32(0x08, r32(0x08) | 1); if (!until(0x08, 1, 1, 4)) { fail("La tarjeta de sonido no arranca"); return 0; }
	wait_ms(20);
	iss = (r16(0x00) >> 8) & 15;
	/* CORB (256 commands) and RIRB (256 answers), below 4 GiB. */
	u8 *page = K->alloc(1);
	if (!page || (u64)page >= 0x100000000ull) { fail("Sin memoria para la tarjeta de sonido"); return 0; }
	corb = (volatile u32 *)page; rirb = (volatile u64 *)(page + 2048);
	w8(0x4c, 0); until(0x4c, 2, 0, 1);
	w32(0x40, (u32)(u64)corb); w32(0x44, 0);
	if (r8(0x4e) & 0x40) w8(0x4e, 2);
	w16(0x4a, 0x8000); until(0x4a, 0x8000, 0x8000, 2); w16(0x4a, 0); until(0x4a, 0x8000, 0, 2);
	w16(0x48, 0);
	w8(0x4c, 2);
	w8(0x5c, 0); until(0x5c, 2, 0, 1);
	w32(0x50, (u32)(u64)rirb); w32(0x54, 0);
	if (r8(0x5e) & 0x40) w8(0x5e, 2);
	w16(0x58, 0x8000); rirb_rp = 0;
	w16(0x5a, 0xff);
	w8(0x5c, 2);
	wait_ms(1);
	return 1;
}

/* ---- The codec: output pins joined to DACs ---- */
static u32 conns(u32 cad, u32 nid, u32 *out, u32 cap) {
	u32 len = param(cad, nid, 0x0e); if (len == 0xffffffffu) return 0;
	u32 n = len & 0x7f, lng = len & 0x80, k = 0;
	for (u32 i = 0; i < n && k < cap; i += lng ? 2 : 4) {
		u32 v = verb(cad, nid, 0xf02, i);
		for (u32 j = 0; j < (lng ? 2u : 4u) && i + j < n && k < cap; j++) out[k++] = lng ? (v >> (j * 16)) & 0x7fff : (v >> (j * 8)) & 0x7f;
	}
	return k;
}
static u32 wtype(u32 cad, u32 nid) { return (param(cad, nid, 0x09) >> 20) & 15; }
static void unmute_out(u32 cad, u32 nid) {
	u32 caps = param(cad, nid, 0x09);
	if (caps & 4) { u32 ac = param(cad, nid, 0x12); if (!ac || ac == 0xffffffffu) ac = param(cad, 1, 0x12); verb(cad, nid, 0x3, 0xb000 | (ac & 0x7f)); }
}
/* Depth-first from NID towards a DAC (type 0); what is on the way gets selected, powered and unmuted. */
static int path_to_dac(u32 cad, u32 nid, u32 depth, u32 stream) {
	u32 t = wtype(cad, nid);
	verb(cad, nid, 0x705, 0);
	if (t == 0) {
		verb(cad, nid, 0x706, stream << 4);
		verb(cad, nid, 0x2, 0x0011);                  /* 48 kHz, 16 bits, 2 channels */
		unmute_out(cad, nid);
		u32 seen = 0; for (u32 i = 0; i < ndac; i++) if (dacs[i] == nid) seen = 1;
		if (!seen && ndac < 8) { u32 ac = param(cad, nid, 0x12); out_steps[ndac] = (ac >> 8) & 0x7f; dacs[ndac++] = nid; }
		return 1;
	}
	if (depth > 5) return 0;
	u32 c[32]; u32 n = conns(cad, nid, c, 32);
	for (u32 i = 0; i < n; i++) {
		if (path_to_dac(cad, c[i], depth + 1, stream)) {
			if (t == 2) { u32 caps = param(cad, nid, 0x09); if (caps & 2) verb(cad, nid, 0x3, 0x7000 | i << 8); }   /* mixer: that input on */
			else if (n > 1) verb(cad, nid, 0x701, i);
			unmute_out(cad, nid);
			return 1;
		}
	}
	return 0;
}
static u32 n_fg, n_w, n_pin, n_outpin, n_dc;
static int digital_ok;
/* ---- The input (2026-12-21): the best mic or line-in pin, and an ADC whose connections reach it ---- */
static u32 in_cad, in_pin, in_adc, in_score, in_pc;
static void unmute_in(u32 cad, u32 nid, u32 idx, u32 boost) {
	u32 caps = param(cad, nid, 0x09);
	if (!(caps & 2)) return;
	u32 ac = param(cad, nid, 0x0d); if (!ac || ac == 0xffffffffu || !(caps & 8)) ac = param(cad, 1, 0x0d);
	u32 off = ac & 0x7f, steps = (ac >> 8) & 0x7f, g = boost ? off + (steps - off) / 2 : off;
	verb(cad, nid, 0x3, 0x7000 | idx << 8 | (g & 0x7f));
}
/* From an ADC (or what lies between) towards the pin: what is on the way is selected, powered and unmuted. */
static int path_to_pin(u32 cad, u32 nid, u32 pin, u32 depth) {
	if (nid == pin) return 1;
	if (depth > 4) return 0;
	u32 c[32]; u32 n = conns(cad, nid, c, 32), t = wtype(cad, nid);
	for (u32 i = 0; i < n; i++) {
		if (!path_to_pin(cad, c[i], pin, depth + 1)) continue;
		verb(cad, nid, 0x705, 0);
		if (t != 2 && n > 1) verb(cad, nid, 0x701, i);   /* a selector or the ADC itself: that input */
		unmute_in(cad, nid, t == 2 ? i : 0, 0);
		if (t != 2 && n > 1) unmute_in(cad, nid, i, 0);
		return 1;
	}
	return 0;
}
static void find_input(u32 cad, u32 w0, u32 we) {
	for (u32 w = w0; w < we; w++) {
		if (wtype(cad, w) != 4) continue;
		u32 pc = param(cad, w, 0x0c); if (!(pc & 0x20)) continue;   /* input capable */
		u32 dc = verb(cad, w, 0xf1c, 0), conn = (dc >> 30) & 3, dev = (dc >> 20) & 15;
		if (conn == 1) continue;
		/* A mic jack first, then a built-in mic, then the line in. */
		u32 score = dev == 0xa ? (conn == 0 ? 4 : 3) : dev == 8 ? 2 : 0;
		if (score <= in_score) continue;
		for (u32 a = w0; a < we; a++) {
			if (wtype(cad, a) != 1) continue;
			if (!path_to_pin(cad, a, w, 0)) continue;
			in_cad = cad; in_pin = w; in_adc = a; in_score = score; in_pc = pc;
			break;
		}
	}
}
static void input_start(void) {
	if (!in_score) return;
	u32 cad = in_cad, w = in_pin, a = in_adc;
	path_to_pin(cad, a, w, 0);                                     /* the winner's way again: a later try may have changed it */
	verb(cad, w, 0x705, 0); verb(cad, a, 0x705, 0);
	u32 vref = in_score >= 3 ? (in_pc & 0x1000 ? 4 : in_pc & 0x200 ? 1 : 0) : 0;   /* mics are fed: 80 % or 50 % */
	verb(cad, w, 0x707, 0x20 | vref);
	unmute_in(cad, w, 0, in_score >= 3);                           /* the mic's own boost, half way */
	verb(cad, a, 0x706, 2 << 4);                                   /* stream 2, channel 0 */
	verb(cad, a, 0x2, 0x0011);                                     /* 48 kHz, 16 bits, 2 channels */
	char *o = A.micro; u32 n = 0;
	n = append(o, n, 48, in_score >= 3 ? "microfono " : "entrada de linea "); n = append(o, n, 48, "0x"); append_hex(o, n, 48, w, 2);
	A.entrada = 1;
}
static int codec_start(void) {
	n_fg = n_w = n_pin = n_outpin = n_dc = 0; ndac = 0; in_score = 0; A.entrada = 0;
	u32 present = r16(0x0e), outs = 0; char *o = A.tarjeta; u32 on = 0;
	on = append(o, on, 64, "Intel HDA "); on = append_hex(o, on, 64, cfg(bdf, 0) & 0xffff, 4); on = append(o, on, 64, ":"); on = append_hex(o, on, 64, cfg(bdf, 0) >> 16, 4);
	for (u32 cad = 0; cad < 15; cad++) {
		if (!(present & (1u << cad))) continue;
		u32 vid = param(cad, 0, 0x00); if (vid == 0xffffffffu) continue;
		u32 sub = param(cad, 0, 0x04);
		for (u32 fg = (sub >> 16) & 0xff, fe = fg + (sub & 0xff); fg < fe; fg++) {
			if ((param(cad, fg, 0x05) & 0xff) != 1) continue;   /* the audio function group */
			n_fg++;
			verb(cad, fg, 0x705, 0); wait_ms(10);
			u32 ws = param(cad, fg, 0x04);
			for (u32 w = (ws >> 16) & 0xff, we = w + (ws & 0xff); w < we; w++) {
				n_w++; if (wtype(cad, w) != 4) continue;
				n_pin++; u32 pc = param(cad, w, 0x0c); if (!(pc & 0x10)) continue;
				u32 dc = verb(cad, w, 0xf1c, 0), conn = (dc >> 30) & 3, dev = (dc >> 20) & 15; n_outpin++; n_dc = dc;
				if (conn == 1 || (dev > 2 && !(digital_ok && (dev == 4 || dev == 5)))) continue;   /* HDMI / S-PDIF only as a last resort */
				if (!path_to_dac(cad, w, 0, 1)) continue;
				verb(cad, w, 0x707, dev == 2 ? 0xc0 : 0x40);
				if (pc & 0x10000) verb(cad, w, 0x70c, 2);
				unmute_out(cad, w);
				outs++;
			}
			find_input(cad, (ws >> 16) & 0xff, ((ws >> 16) & 0xff) + (ws & 0xff));
		}
		on = append(o, on, 64, ", codec "); on = append_hex(o, on, 64, vid >> 16, 4); on = append(o, on, 64, ":"); on = append_hex(o, on, 64, vid & 0xffff, 4);
	}
	on = append(o, on, 64, ", salidas "); on = append_dec(o, on, 64, outs);
	if (!outs) { char m[96]; u32 q = 0; q = append(m, q, 96, "Sin salidas: codecs "); q = append_hex(m, q, 96, present, 4); q = append(m, q, 96, " grupos "); q = append_dec(m, q, 96, n_fg); q = append(m, q, 96, " piezas "); q = append_dec(m, q, 96, n_w); q = append(m, q, 96, " patas "); q = append_dec(m, q, 96, n_pin); q = append(m, q, 96, "/"); q = append_dec(m, q, 96, n_outpin); q = append(m, q, 96, " cfg "); q = append_hex(m, q, 96, n_dc, 8); q = append(m, q, 96, " resp "); q = append_dec(m, q, 96, answers); fail(m); return 0; }
	return 1;
}

/* ---- The output stream: the ring, played round and round ---- */
static int stream_start(void) {
	ring = K->alloc(RING / 4096); bdl = K->alloc(1);
	if (!ring || !bdl || (u64)ring + RING > 0x100000000ull || (u64)bdl >= 0x100000000ull) { fail("Sin memoria baja para el sonido"); return 0; }
	for (u32 i = 0; i < 16; i++) { bdl[i * 2] = (u64)ring + i * (RING / 16); bdl[i * 2 + 1] = RING / 16; }
	sd = 0x80 + iss * 0x20;
	w8(sd, r8(sd) | 1); until(sd, 1, 1, 1); wait_ms(1); w8(sd, r8(sd) & ~1); until(sd, 1, 0, 1);
	w32(sd + 0x08, RING); w16(sd + 0x0c, 15); w16(sd + 0x12, 0x0011);
	w32(sd + 0x18, (u32)(u64)bdl); w32(sd + 0x1c, 0);
	w8(sd + 2, (u8)(1 << 4));                  /* stream tag 1 */
	w8(sd, r8(sd) | 2);                        /* run */
	last_lpib = 0; abs_read = abs_write = abs_zero = 0;
	return 1;
}
/* ---- The input stream (2026-12-21): the first input stream descriptor, tag 2, over its own ring ---- */
#define RING_IN 131072u
#define CAP (16000u * 32)
static u8 *ring_in; static volatile u64 *bdl_in; static u32 sd_in, last_in, listening;
static short *cap, *cap_o; static volatile u64 cap_w, cap_r;
static short played[4096]; static u32 pl_w, pl_r;   /* what was played, 16 kHz mono, waiting for the mic samples of its time */
static int next_played(void) { if (pl_w - pl_r > 1600) pl_r = pl_w - 320; return pl_r != pl_w ? played[pl_r++ & 4095] : 0; }
static int acc, acc_n, peak, peak_n;
/* The laptop's own microphone (MICAMD.MOD, 2026-12-22), used unless something is plugged in the jack. */
static struct MicInt *MI; static u32 jack, mi_last, mi_skip; static int mi_dc;
static void mi_name(void) { u32 n = append(A.micro, 0, 48, "microfono interno"); (void)n; }
static int cap_ready(void) { if (!cap) { cap = K->alloc(CAP * 4 / 4096 + 1); cap_o = cap + CAP; } return cap != 0; }
static int a_escuchar(u32 on) {
	if (!A.listo || !A.entrada) return 0;
	if (!on && listening == 2) { listening = 0; MI->encender(0); return 1; }
	if (on && !listening && MI && !(jack && (in_pc & 4) && verb(in_cad, in_pin, 0xf09, 0) >> 31)) {
		if (!cap_ready()) { fail("Sin memoria para el microfono"); return 0; }
		if (!MI->encender(1)) { fail("El microfono interno no arranca"); return 0; }
		mi_name(); A.enchufado = 1; mi_last = 0; mi_skip = 12800; acc = acc_n = peak = peak_n = 0; listening = 2; return 1;
	}
	if (!jack) return 0;
	if (!on) { if (listening) { w8(sd_in, r8(sd_in) & ~2); listening = 0; } return 1; }
	if (listening) return 1;
	if (!ring_in) {
		ring_in = K->alloc(RING_IN / 4096); bdl_in = K->alloc(1); cap_ready();
		if (!ring_in || !bdl_in || !cap || (u64)ring_in + RING_IN > 0x100000000ull || (u64)bdl_in >= 0x100000000ull) { fail("Sin memoria baja para el microfono"); ring_in = 0; return 0; }
		for (u32 i = 0; i < 8; i++) { bdl_in[i * 2] = (u64)ring_in + i * (RING_IN / 8); bdl_in[i * 2 + 1] = RING_IN / 8; }
	}
	/* The jack's presence, when the pin can tell (bit 2 of its caps). */
	A.enchufado = in_pc & 4 ? verb(in_cad, in_pin, 0xf09, 0) >> 31 : 2;
	sd_in = 0x80;                                  /* input streams come first */
	w8(sd_in, r8(sd_in) | 1); until(sd_in, 1, 1, 1); wait_ms(1); w8(sd_in, r8(sd_in) & ~1); until(sd_in, 1, 0, 1);
	w32(sd_in + 0x08, RING_IN); w16(sd_in + 0x0c, 7); w16(sd_in + 0x12, 0x0011);
	w32(sd_in + 0x18, (u32)(u64)bdl_in); w32(sd_in + 0x1c, 0);
	w8(sd_in + 2, (u8)(2 << 4));                   /* stream tag 2, as the ADC was told */
	last_in = 0; acc = acc_n = peak = peak_n = 0;
	w8(sd_in, r8(sd_in) | 2);                      /* run */
	listening = 1;
	return 1;
}
/* 48 kHz stereo to 16 kHz mono: both channels and three samples averaged (speech has nothing above 8 kHz to fold). */
static void hear(int v) {
	v = v * (int)(A.vol_mic * A.vol_mic * 256 / 2500) / 256; if (v > 32767) v = 32767; if (v < -32767) v = -32767;
	cap[cap_w % CAP] = (short)v; cap_o[cap_w % CAP] = (short)next_played(); cap_w++;
	int a = v < 0 ? -v : v; if (a > peak) peak = a;
	if (++peak_n == 1600) { A.nivel = (u32)peak; peak = peak_n = 0; }
}
/* The laptop's: its first 0.8 s are the microphones waking up; then their constant offset out, and 8 times louder. */
static void mi_tick(void) {
	u32 p = MI->pos() & ~7u; if (p - mi_last > MI->bytes) mi_last = p - MI->bytes / 2;
	while (mi_last != p) {
		const volatile int *s = MI->anillo + mi_last % MI->bytes / 4; mi_last += 8;
		acc += (s[0] >> 14) + (s[1] >> 14);
		if (++acc_n < 3) continue;
		int v = acc / 6; acc = acc_n = 0;            /* 4 times the 16-bit sample */
		if (mi_skip) { mi_skip--; mi_dc = v * 256; continue; }
		mi_dc += (v * 256 - mi_dc) / 24; v = (v - mi_dc / 256) * 2;   /* and the fan's rumble, under 100 Hz */
		hear(v > 32767 ? 32767 : v < -32767 ? -32767 : v);
	}
}
static void input_tick(void) {
	if (listening == 2) { mi_tick(); return; }
	u32 p = r32(sd_in + 4) % RING_IN; p &= ~3u;
	while (last_in != p) {
		const short *s = (const short *)(ring_in + last_in);
		acc += s[0] + s[1]; acc_n++;
		last_in = (last_in + 4) % RING_IN;
		if (acc_n == 3) {
			int v = acc / 6; acc = acc_n = 0;
			hear(v);
		}
	}
}
static u32 a_oir2(short *pcm, short *loud, u32 max) {
	if (!cap) return 0;
	u64 w = cap_w;
	if (w - cap_r > CAP - 1600) cap_r = w - (CAP - 1600);
	u32 n = 0;
	while (cap_r < w && n < max) { if (loud) loud[n] = cap_o[cap_r % CAP]; pcm[n++] = cap[cap_r++ % CAP]; }
	return n;
}
static u32 a_oir(short *pcm, u32 max) { return a_oir2(pcm, 0, max); }
/* From the clock, every 2 ms: how far the card has played; what it played becomes silence. */
static void tick(void) {
	if (!A.listo) return;
	if (listening) input_tick();
	u32 p = r32(sd + 4) % RING;
	u32 d = (p + RING - last_lpib) % RING; last_lpib = p; abs_read += d;
	if (listening) {
		static int sum; static u32 three;
		for (u64 a = abs_zero & ~3ull; a + 4 <= (abs_read & ~3ull); a += 4) { const short *s = (const short *)(ring + (u32)(a % RING)); sum += s[0] + s[1]; if (++three == 3) { played[pl_w++ & 4095] = (short)(sum / 6); sum = 0; three = 0; } }
	}
	while (abs_zero < abs_read) { u32 at = (u32)(abs_zero % RING); u32 k = RING - at; if (k > abs_read - abs_zero) k = (u32)(abs_read - abs_zero); zero(ring + at, k); abs_zero += k; }
}

/* ---- PCM in: to 48 kHz stereo, into the ring ahead of the card ---- */
static u32 rs_frac; static short rs_last[2];
static u32 a_escribir(const short *pcm, u32 frames, u32 rate, u32 ch) {
	if (!A.listo || !pcm || !rate || ch < 1 || ch > 2) return 0;
	u64 lead = RATE / 100 * 4;                 /* 10 ms ahead when it had run dry */
	if (abs_write < abs_read + lead) abs_write = abs_read + lead;
	if (abs_write - abs_read >= RING - 8192) return 0;
	u32 vol = A.vol, used = 0; u64 at = abs_write;
	while (used < frames && at + 4 <= abs_read + RING - 8192) {
		/* linear: the output sample between input used-1 and used */
		short l, r; const short *s = pcm + used * ch;
		u32 f = rs_frac;
		short sl = s[0], sr = ch == 2 ? s[1] : s[0];
		l = (short)(rs_last[0] + ((int)(sl - rs_last[0]) * (int)f >> 16));
		r = (short)(rs_last[1] + ((int)(sr - rs_last[1]) * (int)f >> 16));
		int L = l * (int)vol / 100, Rr = r * (int)vol / 100;
		u32 o = (u32)(at % RING); *(short *)(ring + o) = (short)L; *(short *)(ring + o + 2) = (short)Rr; at += 4;
		rs_frac += (u32)(((u64)rate << 16) / RATE);
		while (rs_frac >= 65536 && used < frames) { rs_frac -= 65536; rs_last[0] = sl; rs_last[1] = sr; used++; if (used < frames) { s = pcm + used * ch; sl = s[0]; sr = ch == 2 ? s[1] : s[0]; } }
	}
	abs_write = at;
	return used;
}
static u32 a_en_cola(void) { return abs_write > abs_read ? (u32)((abs_write - abs_read) / 4 * 1000 / RATE) : 0; }
static void a_vaciar(void) { abs_write = abs_read; }
static void a_volumen(u32 pct) { A.vol = pct > 100 ? 100 : pct; }
static struct Disco *disco(void);
static void a_volumen_mic(u32 pct) { A.vol_mic = pct > 100 ? 100 : pct; }
u32 a_escuchando(void) { return listening; }
#define AJUSTES "Sistema/sonido.txt"      /* altavoces=N and microfono=N, 0..100 */
static int a_guardar(void) {
	char t[64]; u32 n = append(t, 0, 64, "altavoces="); n = append_dec(t, n, 64, A.vol); n = append(t, n, 64, "\nmicrofono="); n = append_dec(t, n, 64, A.vol_mic); n = append(t, n, 64, "\n");
	struct Disco *d = disco(); if (!d || !d->abrir()) return 0; int ok = d->escribir(AJUSTES, (const u8 *)t, n); d->cerrar(); return ok;
}
static void ajustes_leer(void) {
	struct Disco *d = disco(); if (!d || !d->abrir()) return;
	static u8 t[512]; u32 e = d->buscar(AJUSTES), n = e == DISCO_NADA || d->dir[e].bytes > 500 || !d->leer(d->dir[e].lba, t, 1) ? 0 : (u32)d->dir[e].bytes; d->cerrar();
	for (u32 i = 0; i + 10 < n; i++) if (!i || t[i - 1] == '\n') { u32 j = i, v = 0; while (j < n && t[j] != '=') j++; if (++j >= n || t[j] < '0' || t[j] > '9') continue;
		while (j < n && t[j] >= '0' && t[j] <= '9' && v < 1000) v = v * 10 + t[j++] - '0'; if (t[i] == 'a') a_volumen(v); else if (t[i] == 'm') a_volumen_mic(v); }
	/* 2026-12-23, user: "el micro y sonido han de estar encendido siempre por defecto": silence lasts until the machine
	 * is switched off, not longer (a blind person could not put the sound back). */
	if (A.vol < 10) A.vol = 80;
	if (A.vol_mic < 10) A.vol_mic = 50;
}

/* ---- WAV files in their own task ---- */
static struct Disco *D;
static volatile u32 play_stop, playing; static char play_name[96];
static struct Disco *disco(void) { struct Disco *d = (struct Disco *)K->find("disco"); if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); } return d && d->magic == DISCO_MAGIC ? d : 0; }
static u32 le32(const u8 *p) { return (u32)p[0] | (u32)p[1] << 8 | (u32)p[2] << 16 | (u32)p[3] << 24; }
static u16 le16(const u8 *p) { return (u16)(p[0] | p[1] << 8); }
static void play_task(void *arg) {
	(void)arg;
	u8 *file = 0; u64 pages = 0;
	D = disco();
	if (!D || !D->abrir()) { fail("No se abre el disco de datos"); playing = 0; return; }
	int e = -1; for (u32 i = 0; i < D->total; i++) { if (!D->dir[i].used) continue; const char *a = D->dir[i].name, *b = play_name; while (*a && *a == *b) { a++; b++; } if (*a == *b) { e = (int)i; break; } }
	if (e < 0) { fail("No existe ese archivo de sonido"); D->cerrar(); playing = 0; return; }
	u64 bytes = D->dir[e].bytes, lba = D->dir[e].lba; pages = (bytes + 4095) / 4096 + 1;
	file = K->alloc(pages);
	if (!file) { fail("El archivo de sonido no cabe en la memoria"); D->cerrar(); playing = 0; return; }
	u64 sec = (bytes + 511) / 512;
	for (u64 s = 0; s < sec && !play_stop; s += 128) { u32 c = sec - s > 128 ? 128 : (u32)(sec - s); if (!D->leer(lba + s, file + s * 512, c)) { fail("Error de lectura del archivo de sonido"); bytes = 0; break; } }
	D->cerrar();
	/* RIFF/WAVE: fmt (PCM, channels, rate, bits) and data. */
	u32 ch = 0, rate = 0, bits = 0; const u8 *data = 0; u64 dlen = 0;
	if (bytes >= 44 && le32(file) == 0x46464952 && le32(file + 8) == 0x45564157) {
		for (u64 at = 12; at + 8 <= bytes;) {
			u32 id = le32(file + at), n = le32(file + at + 4);
			if (id == 0x20746d66 && n >= 16) { if (le16(file + at + 8) == 1) { ch = le16(file + at + 10); rate = le32(file + at + 12); bits = le16(file + at + 22); } }
			else if (id == 0x61746164) { data = file + at + 8; dlen = n; if (at + 8 + dlen > bytes) dlen = bytes - at - 8; break; }
			at += 8 + n + (n & 1);
		}
	}
	if (!data || !rate || (ch != 1 && ch != 2) || (bits != 8 && bits != 16)) { fail("No es un WAV de 8 o 16 bits que se pueda tocar"); K->free(file, pages); playing = 0; return; }
	u32 fb = ch * bits / 8; u64 frames = dlen / fb, done = 0;
	A.total_ms = (u32)(frames * 1000 / rate); A.pos_ms = 0;
	static short tmp[4096];
	while (done < frames && !play_stop) {
		u32 n = frames - done > 2048 / ch ? 2048 / ch : (u32)(frames - done);
		if (bits == 16) { const short *s = (const short *)(data + done * fb); for (u32 i = 0; i < n * ch; i++) tmp[i] = s[i]; }
		else { const u8 *s = data + done * fb; for (u32 i = 0; i < n * ch; i++) tmp[i] = (short)(((int)s[i] - 128) << 8); }
		u32 off = 0;
		while (off < n && !play_stop) { u32 k = a_escribir(tmp + off * ch, n - off, rate, ch); off += k; if (k < n - off || !k) K->dormir(20); }
		done += off; A.pos_ms = (u32)(done * 1000 / rate);
	}
	while (!play_stop && a_en_cola()) K->dormir(20);
	if (play_stop) a_vaciar();
	K->free(file, pages);
	playing = 0; A.pos_ms = 0;
}
/* MP3, OGG, FLAC, AAC/M4A, Opus...: VIDEO.MOD's FFmpeg decodes them and sends the sound back here (2026-11-22;
 * one decoder for the whole system). */
static struct Video *VS; static u32 via_video;
static int is_wav(const char *n) { u32 k = 0; while (n[k]) k++; return k > 4 && n[k - 4] == '.' && (n[k - 3] | 32) == 'w' && (n[k - 2] | 32) == 'a' && (n[k - 1] | 32) == 'v'; }
static int a_tocar(const char *nombre) {
	if (!A.listo) return 0;
	if (via_video && VS) { VS->parar(); via_video = 0; }
	if (!is_wav(nombre)) {
		if (playing) { play_stop = 1; while (playing) K->dormir(5); }
		VS = (struct Video *)K->find("video"); if (!VS) { K->run("video", ""); VS = (struct Video *)K->find("video"); }
		if (!VS || VS->magic != VIDEO_MAGIC) { fail("Para este formato hace falta VIDEO.MOD"); return 0; }
		A.error[0] = 0; A.pos_ms = A.total_ms = 0;
		if (!VS->tocar(nombre, 0, 0, 0, 0)) { text_to(A.error, sizeof A.error, VS->error); return 0; }
		via_video = 1; return 1;
	}
	if (playing) { play_stop = 1; while (playing) K->dormir(5); }
	text_to(play_name, sizeof play_name, nombre); play_stop = 0; playing = 1; A.error[0] = 0;
	if (K->tarea(play_task, 0, 16) < 0) { playing = 0; fail("No hay sitio para otra tarea"); return 0; }
	return 1;
}
static void a_parar(void) { if (via_video && VS) { VS->parar(); via_video = 0; } if (playing) { play_stop = 1; while (playing) K->dormir(5); } a_vaciar(); }
static u32 a_sonando(void) {
	if (via_video && VS) { u32 s = VS->sonando(); A.pos_ms = VS->pos_ms; A.total_ms = VS->total_ms; if (!s) { via_video = 0; if (VS->error[0]) text_to(A.error, sizeof A.error, VS->error); } return s; }
	return playing;
}

/* A test tone: 440 Hz for 2 seconds, through the same door as everybody. */
static void tone(struct Audio *a) {
	static short t[960 * 2]; u32 ph = 0;
	for (u32 blk = 0; blk < 100; blk++) {
		for (u32 i = 0; i < 960; i++) { u32 p = ph % 109; int v = p < 55 ? (int)p * 600 - 16000 : (int)(109 - p) * 600 - 16000; t[i * 2] = t[i * 2 + 1] = (short)(v / 2); ph++; }
		u32 off = 0; while (off < 960) { off += a->escribir(t + off * 2, 960 - off, RATE, 2); if (off < 960) K->dormir(5); }
	}
}

static int start(void) {
	if (A.magic == AUDIO_MAGIC) return A.listo;
	zero(&A, sizeof A); A.magic = AUDIO_MAGIC; A.version = 4; A.oir2 = a_oir2; A.vol = 80; A.vol_mic = 50; A.volumen_mic = a_volumen_mic; A.guardar = a_guardar; ajustes_leer();
	A.escuchar = a_escuchar; A.oir = a_oir;
	A.escribir = a_escribir; A.en_cola = a_en_cola; A.vaciar = a_vaciar; A.volumen = a_volumen; A.tocar = a_tocar; A.parar = a_parar; A.sonando = a_sonando;
	/* The speakers and headphones first, on any controller; HDMI only if there is nothing else. */
	for (digital_ok = 0; digital_ok < 2 && !A.listo; digital_ok++)
		for (u32 nth = 0; nth < 4 && !A.listo; nth++) {
			if (!controller_start(nth)) break;
			if (codec_start() && stream_start()) { A.listo = 1; A.error[0] = 0; input_start(); K->timer_add(tick, 2); }
		}
	jack = A.entrada;
	if (A.listo && en_paquete(K, "MICAMD.MOD")) { K->run("micamd", "auto"); MI = (struct MicInt *)K->find("micro.interno"); if (MI && MI->magic != MICINT_MAGIC) MI = 0; if (MI) { A.entrada = 1; mi_name(); } }
	K->publish("audio", (u64)&A);
	K->keep();
	return A.listo;
}
/* The microphone from the console (2026-12-21): what it found and how loud it hears for 5 s. */
static void say(const char *t, u32 v) { char m[96]; u32 n = append(m, 0, 96, t); n = append_dec(m, n, 96, v); append(m, n, 96, "\n"); K->print(m); }
static u64 oir_prueba(struct Audio *a) {
	if (!a->entrada) { K->print("Microfono: no hay entrada en la tarjeta de sonido\n"); return 0; }
	K->print("Microfono: "); K->print(a->micro); K->print("\n");
	if (!a->escuchar(1)) { K->print("Microfono: "); K->print(a->error); K->print("\n"); return 0; }
	say(a->enchufado == 2 ? "Enchufado: no se sabe " : "Enchufado: ", a->enchufado);
	static short b[16000]; u32 total = 0;
	for (u32 i = 0; i < 10; i++) { K->dormir(500); u32 n; while ((n = a->oir(b, 16000))) total += n; say("Nivel: ", a->nivel); }
	a->escuchar(0); say("Muestras a 16 kHz en 5 s: ", total);
	return 0;
}
/* S seconds from the microphone to a WAV of the data disk (16 kHz, mono). */
static u64 grabar(struct Audio *a, const char *s) {
	char name[96]; u32 n = 0; while (*s && *s != ' ' && n < 95) name[n++] = *s++; name[n] = 0; while (*s == ' ') s++;
	u32 secs = 0; while (*s >= '0' && *s <= '9') secs = secs * 10 + (u32)(*s++ - '0');
	if (!n || !secs || secs > 60) { K->print("Uso: audio grabar NOMBRE.wav SEGUNDOS (hasta 60)\n"); return 0; }
	if (!a->entrada || !a->escuchar(1)) { K->print("Microfono: no disponible\n"); return 0; }
	u32 want = secs * 16000, got = 0; u64 pages = (44 + want * 2) / 4096 + 1; u8 *f = K->alloc(pages);
	if (!f) { a->escuchar(0); K->print("Sin memoria\n"); return 0; }
	short *pcm = (short *)(f + 44); a->oir(pcm, want); got = 0;   /* what was heard before, out */
	K->print("Grabando...\n");
	while (got < want) { K->dormir(50); got += a->oir(pcm + got, want - got); }
	a->escuchar(0);
	static const u8 h[44] = {'R','I','F','F',0,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,1,0,1,0,0x80,0x3e,0,0,0,0x7d,0,0,2,0,16,0,'d','a','t','a'};
	for (u32 i = 0; i < 44; i++) f[i] = h[i];
	u32 d = want * 2; f[40] = (u8)d; f[41] = (u8)(d >> 8); f[42] = (u8)(d >> 16); f[43] = (u8)(d >> 24);
	d += 36; f[4] = (u8)d; f[5] = (u8)(d >> 8); f[6] = (u8)(d >> 16); f[7] = (u8)(d >> 24);
	struct Disco *dk = disco(); int ok = dk && dk->abrir() && dk->escribir(name, f, 44 + (u64)want * 2); if (dk) dk->cerrar();
	K->free(f, pages); K->print(ok ? "Grabado\n" : "No se pudo escribir en el disco\n");
	return 0;
}
u64 reproductor(const struct Kapi *k); u64 control_sonido(const struct Kapi *k);
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }

u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	if (!KAPI_HAS(k, tarea_fin)) { k->print("AUDIO necesita el nucleo con tareas.\n"); return 1; }
	struct Audio *a = (struct Audio *)k->find("audio");
	if (!a) { start(); a = &A; }
	const char *s = args ? args : ""; while (*s == ' ') s++;
	if (word(&s, "lama")) return reproductor(k);
	if (word(&s, "control")) return control_sonido(k);
	if (word(&s, "callado")) return 0;   /* started by another module over its own screen: no words */
	if (!*s) { k->print(a->listo ? "Sonido: " : "Sonido: no disponible: "); k->print(a->listo ? a->tarjeta : a->error); k->print("\n"); return 0; }
	if (!a->listo) { k->print("Sonido: no disponible: "); k->print(a->error); k->print("\n"); return 0; }
	if (word(&s, "prueba")) { k->print("Sonido: tono de 440 Hz durante 2 s\n"); tone(a); return 0; }
	if (word(&s, "tocar")) { if (!*s) { k->print("Uso: audio tocar NOMBRE.wav\n"); return 0; } if (a->tocar(s)) k->print("Sonando (audio parar lo detiene)\n"); else { k->print("Sonido: "); k->print(a->error); k->print("\n"); } return 0; }
	if (word(&s, "parar")) { a->parar(); return 0; }
	if (word(&s, "volumen")) { u32 v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (u32)(*s++ - '0'); a->volumen(v); if (a->version >= 3) a->guardar(); return 0; }
	if (word(&s, "micro")) { if (*s < '0' || *s > '9') { say("Volumen del microfono: ", a->vol_mic); return 0; } u32 v = 0; while (*s >= '0' && *s <= '9') v = v * 10 + (u32)(*s++ - '0'); a->volumen_mic(v); a->guardar(); return 0; }
	if (word(&s, "oir")) return oir_prueba(a);
	if (word(&s, "grabar")) return grabar(a, s);
	k->print("Uso: audio [prueba | tocar NOMBRE.wav | parar | volumen N | micro N | control | oir | grabar NOMBRE.wav S]\n");
	return 0;
}
