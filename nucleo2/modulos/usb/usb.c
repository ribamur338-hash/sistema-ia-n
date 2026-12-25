/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* USB.MOD: xHCI root-port HID boot keyboard and mouse, the old kernel's driver (web5/frame/src/usb_hid_native.h,
 * proven on the HP: its keyboard and mouse are USB) moved out of the kernel. Kept as it was: the controller
 * search, the BIOS hand-off, the Intel 7/8/9-series EHCI->xHCI port routing (uroute), the one-time attempt per
 * connection, the reports. What changed, and only that:
 *  - pages from the link table (alloc/free; identity mapped, so the address is the DMA address);
 *  - waits by the kernel's millisecond clock instead of latching the PIT;
 *  - registers through map_uncached instead of the old page-directory entry 224 (flags 0x9b);
 *  - keys go to the kernel as PS/2 set-1 bytes (key_scan): the same Spanish layout as PS/2;
 *  - the mouse is published as "raton" (struct Raton, include/raton.h); clicks and moves go there;
 *  - reports are taken from the clock (timer_add, every 4 ms); a new connection is looked for by "usb.buscar",
 *    which the interface calls about once a second (enumerating waits, so it never runs in the interrupt).
 *  - 2026-12-22 (the AMD laptop): every xHCI controller of the PC is driven, not only the first (HC[]; on the HP there is
 *    one); if no USB keyboard is there at start, the laptop's own one (PS/2 controller) is switched on and read from
 *    the clock; and with neither keyboard nor mouse the screen says why for half a minute.
 * Run once: "usb". It stays resident (keep). Messages on screen say what failed, with the old error codes. */
#include "../../include/kapi.h"
#include "../../include/pci.h"
__attribute__((used)) const char mod_ayuda[] = "Teclado y rat\242n USB (lo arranca la interfaz)";
#include "../../include/raton.h"
#include "../../include/teclas.h"
typedef unsigned short uint16_t;
typedef signed char int8_t;
typedef int int32_t;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static void zero(volatile void *p, u64 n) { volatile u8 *q = p; while (n--) *q++ = 0; }

#define UH_MAX 6u
struct UhTrb {u64 p; u32 s, c;};
struct UhDev {u64 input, output, ring, control; u32 hc, port, slot, speed, dci, protocol, iface, mps, interval, producer, cycle, ep0producer, ep0cycle, pending, bytes, error; u64 pending_pa, packets; u8 previous[8];
	/* A memory stick (2026-11-19): bulk-only, its two bulk rings, a 64 KiB transfer buffer that never crosses
	 * a 64 KiB line (one TRB each), and a page for the command and status blocks. */
	u32 storage, in_dci, out_dci, in_ep, out_ep, in_prod, in_cyc, out_prod, out_cyc, tag, ready, in_mps, out_mps; u64 in_ring, out_ring, dma, dma_base, cmdbuf;
	/* A mouse in report protocol (2026-11-22, the wheel): its report ID and where each field is, in bits. */
	u32 hid, rid, bsz, boff, xoff, xsz, yoff, ysz, woff, wsz;
	/* A vendor-class device (2026-11-23, the Wi-Fi adapter): its identity, bulk IN ring and up to 4 bulk OUT rings. */
	u32 vid, pid, vendor, v_nout, v_in_dci, v_in_ep, v_in_mps, v_in_prod, v_in_cyc;
	u32 v_out_dci[4], v_out_ep[4], v_out_mps[4], v_out_prod[4], v_out_cyc[4];
	u64 v_in_ring, v_out_ring[4], v_rx_base, v_tx_base;};
struct UhPort {u32 before, after, stage, error, slot, identity, attempts, connected;};
struct Uh {u64 aperture, mmio, op, rt, db, dcbaa, command, event; u32 ready, error, bdf, original_command, ports, ctx, producer, cycle, consumer, event_cycle, devices, mouse, keyboard, idx; u64 packets; struct UhDev dev[UH_MAX]; u32 scratch_required, scratch_allocated; struct UhPort port[64]; u32 pci_id, route_state;
	u32 last_s, storages;};
#include "../../include/usbdisco.h"
static struct UsbDisco U;
#include "../../include/usbvendor.h"
static struct UsbVendor V;
/* The vendor device's buffers: receive (state 0 free, 1 posted, 2 filled, 3 taken by the caller) and transmit
 * (0 free, 1 in flight). Both 64 KiB aligned, so no buffer crosses a 64 KiB line (one TRB each). */
static struct { u64 pa, trb; volatile u32 state, len; } VRX[USBVENDOR_RX_N];
static struct { u64 pa, trb; volatile u32 state; } VTX[USBVENDOR_TX_N];
static u64 VTX0[USBVENDOR_TX_N];   /* the data TRB of a transfer that ends with a zero-length packet */
static volatile u32 vrx_head, vrx_next, vstarted, vhalt;

static const struct Kapi *K;
#define UC_MAX 8u
static volatile struct Uh *HC, *H;   /* the controllers; H: the one the memory stick in use is on (ustick) */
static u32 NC, REP_KEY, WAIT_MS;     /* controllers; the held key; a longer wait for the callers of uenter */
static volatile u32 BUSY;            /* one caller at a time, over all the controllers */
static u64 REP_AT;
static volatile struct Uh *hof(volatile struct UhDev *d) { return &HC[d->hc]; }
static u32 total_kb(void) { u32 n = 0; for (u32 i = 0; i < NC; i++) n += HC[i].keyboard; return n; }
static u32 total_mouse(void) { u32 n = 0; for (u32 i = 0; i < NC; i++) n += HC[i].mouse; return n; }
static u32 total_sticks(void) { u32 n = 0; for (u32 i = 0; i < NC; i++) n += HC[i].storages; return n; }
static volatile struct Raton *M;
static volatile struct Teclas *T, *S;   /* special keys; raw set-1 bytes as the old ring (head 0..63) */
static u32 SW, SH;

static u32 ur(u64 a) { return *(volatile u32 *)a; }
static void uw(u64 a, u32 v) { *(volatile u32 *)a = v; __asm__ volatile("mfence" ::: "memory"); }
static void uq(u64 a, u64 v) { uw(a, (u32)v); uw(a + 4, (u32)(v >> 32)); }
static u32 upci(u32 bdf, u32 off) {
	u32 value, selector = 0x80000000u | (bdf << 8) | (off & 252);
	__asm__ volatile("outl %0,%w1" :: "a"(selector), "d"(0xcf8)); __asm__ volatile("inl %w1,%0" : "=a"(value) : "d"(0xcfc)); return value;
}
static void upci_write(u32 bdf, u32 off, u32 value) {
	u32 selector = 0x80000000u | (bdf << 8) | (off & 252);
	__asm__ volatile("outl %0,%w1" :: "a"(selector), "d"(0xcf8)); __asm__ volatile("outl %0,%w1" :: "a"(value), "d"(0xcfc));
}
/* Intel 7/8/9-series shared EHCI/xHCI ports (the HP's Q87 is 8C31), exactly as the old driver. */
static int uroute(volatile struct Uh *h) {
	u32 id = h->pci_id, device = id >> 16;
	if ((id & 65535) != 0x8086 || (device != 0x1e31 && device != 0x8c31 && device != 0x8cb1 && device != 0x9c31 && device != 0x9cb1)) return 1;
	if (upci(h->bdf, 44) == 0x90a8104d) { h->route_state = 4; return 1; }
	u32 companion = 0;
	for (u32 i = 0; i < 256; i++) if ((upci(i, 0) & 65535) == 0x8086 && (upci(i, 8) >> 8) == 0x0c0320) { companion = 1; break; }
	h->route_state = 1;
	if (!companion) return 1;
	u32 m2 = upci(h->bdf, 0xd4), m3 = upci(h->bdf, 0xdc);
	if ((m2 & ~(device == 0x8c31 ? 0x7fffu : 0x3fffu)) || (m3 & ~0x3fu)) { h->route_state = 5; h->error = 0x225; return 0; }
	u32 b2 = upci(h->bdf, 0xd0), b3 = upci(h->bdf, 0xd8);
	if (m3) upci_write(h->bdf, 0xd8, b3 | m3);
	if (m2) upci_write(h->bdf, 0xd0, b2 | m2);
	if (upci(h->bdf, 0xd0) != (b2 | m2) || upci(h->bdf, 0xd8) != (b3 | m3)) {
		if (m2) upci_write(h->bdf, 0xd0, b2);
		if (m3) upci_write(h->bdf, 0xd8, b3);
		h->route_state = 6; h->error = 0x226; return 0;
	}
	h->route_state = (m2 || m3) ? 3 : 2; return 1;
}
static int uwait(u64 a, u32 mask, u32 expected) { for (u32 i = 0; i < 4000000; i++) { if ((ur(a) & mask) == expected) return 1; __asm__ volatile("pause"); } return 0; }
static void udelay(u32 ms) { u64 t = K->ticks(); while (K->ticks() - t < ms) __asm__ volatile("pause"); }
static int uportwait(u64 reg, u32 mask, u32 value, u32 ms) { u64 t = K->ticks(); while (K->ticks() - t < ms) { if ((ur(reg) & mask) == value) return 1; __asm__ volatile("pause"); } return (ur(reg) & mask) == value; }
static u32 uneutral(u32 ps) { return ps & ((15u << 5) | (1u << 9) | (3u << 14) | (7u << 25)); }
static u64 upage(void) { return (u64)K->alloc(1); }
static void ukey(u8 code) { K->key_scan(code); if (S) { S->ring[S->head & 63] = code; __asm__ volatile("" ::: "memory"); S->head = (S->head + 1) & 63; } }
static u8 uscan(u8 key) {
	static const u8 letters[26] = {0x1e,0x30,0x2e,0x20,0x12,0x21,0x22,0x23,0x17,0x24,0x25,0x26,0x32,0x31,0x18,0x19,0x10,0x13,0x1f,0x14,0x16,0x2f,0x11,0x2d,0x15,0x2c};
	if (key >= 4 && key <= 29) return letters[key - 4];
	if (key >= 30 && key <= 38) return key - 28;
	if (key == 39) return 0x0b;
	if (key >= 58 && key <= 67) return key - 58 + 0x3b;
	if (key == 68) return 0x57;
	if (key == 69) return 0x58;
	switch (key) {
	case 40: return 0x1c; case 41: return 1; case 42: return 0x0e; case 43: return 0x0f; case 44: return 0x39; case 45: return 0x0c; case 46: return 0x0d;
	case 47: return 0x1a; case 48: return 0x1b; case 49: return 0x2b; case 50: return 0x2b; case 51: return 0x27; case 52: return 0x28; case 53: return 0x29;
	case 54: return 0x33; case 55: return 0x34; case 56: return 0x35; case 57: return 0x3a; case 100: return 0x56;
	case 79: return 0x4d; case 80: return 0x4b; case 81: return 0x50; case 82: return 0x48;
	/* 2026-11-27: Insert, Home, Page Up, Delete, End, Page Down (the editor uses them; they were lost). */
	case 70: return 0x37;   /* Print Screen (E0 37), for Herramientas > Captura de pantalla */
	case 73: return 0x52; case 74: return 0x47; case 75: return 0x49; case 76: return 0x53; case 77: return 0x4f; case 78: return 0x51;
	/* 2026-12-23: the numeric keypad (it was lost): Num Lock, / * - + Enter, 1-9, 0 and the point. */
	case 83: return 0x45; case 84: return 0x35; case 85: return 0x37; case 86: return 0x4a; case 87: return 0x4e; case 88: return 0x1c;
	case 89: return 0x4f; case 90: return 0x50; case 91: return 0x51; case 92: return 0x4b; case 93: return 0x4c; case 94: return 0x4d;
	case 95: return 0x47; case 96: return 0x48; case 97: return 0x49; case 98: return 0x52; case 99: return 0x53;
	default: return 0;
	}
}
/* The keys that go with 0xE0 before them. */
static int ue0(u8 k) { return (k >= 73 && k <= 82) || k == 70 || k == 84 || k == 88; }
/* F1-F12 and the arrows also go to the "teclas" ring (include/teclas.h). */
static void tspecial(u8 k) {
	u8 code = k >= 58 && k <= 69 ? (u8)(TK_F1 + k - 58) : k == 79 ? TK_RIGHT : k == 80 ? TK_LEFT : k == 81 ? TK_DOWN : k == 82 ? TK_UP : 0;
	if (!code || !T) return;
	T->ring[T->head & 63] = code; __asm__ volatile("" ::: "memory"); T->head++;
}
static int uhas(const volatile u8 *r, u8 key) { for (u32 i = 2; i < 8; i++) if (r[i] == key) return 1; return 0; }
/* SZ bits at bit OFF of a report (little-endian), signed if asked; 0 when it is not there. */
static int32_t hid_bits(const volatile u8 *b, u32 n, u32 off, u32 sz, int sign) {
	if (!sz || sz > 32 || off + sz > n * 8) return 0;
	u32 v = 0; for (u32 i = 0; i < sz; i++) if (b[(off + i) >> 3] & (1u << ((off + i) & 7))) v |= 1u << i;
	if (sign && sz < 32 && (v & (1u << (sz - 1)))) v |= ~0u << sz;
	return (int32_t)v;
}
/* The mouse's HID report descriptor (2026-11-22): where its buttons, X, Y and wheel are, so it can run in report
 * protocol (only there does the wheel come). 1 when X and Y were found. */
static int hid_mouse(volatile struct UhDev *d, const volatile u8 *r, u32 n) {
	u32 page = 0, rsize = 0, rcount = 0, rid = 0, us[16], nu = 0, umin = 0, umax = 0, found = 0;
	u32 ids[16], pos[16], nids = 1; ids[0] = 0; pos[0] = 0; u32 cur = 0;
	d->bsz = d->xsz = d->ysz = d->wsz = 0;
	for (u32 i = 0; i < n;) {
		u8 p = r[i++]; if (p == 0xfe) { if (i + 1 >= n) break; i += 2 + r[i]; continue; }
		u32 sz = p & 3; if (sz == 3) sz = 4; if (i + sz > n) break;
		u32 v = 0; for (u32 k = 0; k < sz; k++) v |= (u32)r[i + k] << (8 * k); i += sz;
		u32 type = (p >> 2) & 3, tag = p >> 4;
		if (type == 1) {
			if (tag == 0) page = v; else if (tag == 7) rsize = v; else if (tag == 9) rcount = v;
			else if (tag == 8) { rid = v; cur = nids; for (u32 k = 0; k < nids; k++) if (ids[k] == rid) cur = k; if (cur == nids && nids < 16) { ids[nids] = rid; pos[nids] = 0; nids++; } if (cur >= 16) return 0; }
		} else if (type == 2) {
			if (tag == 0 && nu < 16) us[nu++] = sz == 4 ? v : (page << 16) | v; else if (tag == 1) umin = (sz == 4 ? 0 : page << 16) | v; else if (tag == 2) umax = (sz == 4 ? 0 : page << 16) | v;
		} else if (type == 0) {
			if (tag == 8) {   /* Input */
				if (!(v & 1)) for (u32 k = 0; k < rcount; k++) {
					u32 u = k < nu ? us[k] : umin ? umin + k : nu ? us[nu - 1] : 0, at = pos[cur] + k * rsize;
					if (u == 0x90001 && !found) { d->boff = at; d->bsz = rcount - k < 3 ? (rcount - k) * rsize : 3 * rsize; d->rid = ids[cur]; found |= 1; }
					if (u == 0x10030 && !(found & 2)) { d->xoff = at; d->xsz = rsize; d->rid = ids[cur]; found |= 2; }
					if (u == 0x10031 && !(found & 4)) { d->yoff = at; d->ysz = rsize; found |= 4; }
					if (u == 0x10038 && !(found & 8)) { d->woff = at; d->wsz = rsize; found |= 8; }
				}
				pos[cur] += rsize * rcount;
			}
			nu = 0; umin = umax = 0;
		}
	}
	(void)umax;
	return (found & 6) == 6 && d->xsz && d->ysz && d->xsz <= 32 && d->ysz <= 32;
}
static void ureport(volatile struct UhDev *d, const volatile u8 *b, u32 n) {
	if (d->protocol == 1) {
		if (n != 8) return;
		for (u32 i = 2; i < 8; i++) if (b[i] && b[i] < 4) return;
		static const u8 mods[8] = {0x1d, 0x2a, 0x38, 0x00, 0x1d, 0x36, 0x38, 0x00};
		for (u32 i = 0; i < 8; i++) if (((b[0] ^ d->previous[0]) & (1u << i)) && mods[i]) { if (i >= 4 && i != 5) ukey(0xe0); ukey(mods[i] | ((b[0] & (1u << i)) ? 0 : 0x80)); }
		for (u32 i = 2; i < 8; i++) { u8 k = d->previous[i], s = uscan(k); if (k && s && !uhas(b, k)) { if (ue0(k)) ukey(0xe0); ukey(s | 0x80); } }
		u8 old[8];
		for (u32 i = 0; i < 8; i++) old[i] = d->previous[i];
		for (u32 i = 2; i < 8; i++) { u8 k = b[i], s = uscan(k); if (k && s && !uhas(old, k)) { if (ue0(k)) ukey(0xe0); ukey(s); tspecial(k);
			/* A USB keyboard does not repeat by itself: the last key pressed repeats from usb_tick while held
			 * (2026-11-19: holding Backspace deleted one letter). Not Enter, Esc, Tab, Caps Lock or F1-F12. */
			if (k != 40 && k != 41 && k != 43 && k != 57 && k != 83 && k != 88 && !(k >= 58 && k <= 69)) { REP_KEY = k; REP_AT = K->ticks() + 500; } } }
		if (REP_KEY && !uhas(b, (u8)REP_KEY)) REP_KEY = 0;
		for (u32 i = 0; i < 8; i++) d->previous[i] = b[i];
		return;
	}
	if (d->hid) {   /* report protocol: the fields where the descriptor says, the wheel among them */
		if (d->rid) { if (!n || b[0] != d->rid) return; b++; n--; }
		int32_t hx = hid_bits(b, n, d->xoff, d->xsz, 1), hy = hid_bits(b, n, d->yoff, d->ysz, 1), hw = hid_bits(b, n, d->woff, d->wsz, 1);
		u32 hb = (u32)hid_bits(b, n, d->boff, d->bsz, 0) & 7;
		int32_t x = M->x + hx, y = M->y + hy;
		if (x < 0) x = 0; if (y < 0) y = 0; if (x >= (int32_t)SW) x = (int32_t)SW - 1; if (y >= (int32_t)SH) y = (int32_t)SH - 1;
		M->x = x; M->y = y; M->buttons = hb; M->pad += (u32)hw; M->packets++;
		return;
	}
	if (n < 3 || n > 8) return;
	int32_t dx = (int8_t)b[1], dy = (int8_t)b[2];
	int32_t x = M->x + dx, y = M->y + dy;
	if (x < 0) x = 0;
	if (y < 0) y = 0;
	if (x >= (int32_t)SW) x = (int32_t)SW - 1;
	if (y >= (int32_t)SH) y = (int32_t)SH - 1;
	M->x = x; M->y = y; M->buttons = b[0] & 7; M->packets++;
	d->previous[0] = b[0] & 7;
}
static u64 uput(u64 ring, volatile u32 *index, volatile u32 *cycle, u64 p, u32 status, u32 control) {
	volatile struct UhTrb *r = (void *)ring; u32 i = *index; u64 at = ring + i * 16;
	r[i].p = p; r[i].s = status; __asm__ volatile("mfence" ::: "memory"); r[i].c = control | *cycle;
	i++;
	if (i == 255) { r[255].p = ring; r[255].s = 0; r[255].c = (6u << 10) | 2 | *cycle; i = 0; *cycle ^= 1; }
	*index = i; return at;
}
static void usubmit(volatile struct Uh *h, volatile struct UhDev *d) {
	if (d->pending || d->error) return;
	d->pending_pa = uput(d->ring, &d->producer, &d->cycle, d->input + 3584, (d->mps < 8 ? d->mps : 8), (1u << 10) | 32 | 4);
	d->pending = 1; uw(h->db + d->slot * 4, d->dci);
}
static int uevent(volatile struct Uh *h, struct UhTrb *out) {
	volatile struct UhTrb *r = (void *)h->event; u32 i = h->consumer, c = r[i].c;
	if ((c & 1) != h->event_cycle) return 0;
	__asm__ volatile("lfence" ::: "memory");
	out->p = r[i].p; out->s = r[i].s; out->c = c; i++;
	if (i == 256) { i = 0; h->event_cycle ^= 1; }
	h->consumer = i; uq(h->rt + 0x18, h->event + i * 16 + 8); return 1;
}
/* The devices on a port are gone (pulled out, or the port saw a new connection): marked, their slots go back in
 * ureap. A keyboard's held keys are let go. */
static void ugone(volatile struct Uh *h, u32 port) {
	for (u32 i = 0; i < h->devices; i++) {
		volatile struct UhDev *d = &h->dev[i];
		if (d->port != port || d->error == 0x100) continue;
		d->error = 0x100; d->pending = 0;
		if (d->vendor) { V.presente = 0; vstarted = 0; }
		else if (d->storage) { d->ready = 0; if (h->storages) h->storages--; U.conectadas = total_sticks(); }
		else if (d->protocol == 2) { if (h->mouse) h->mouse--; if (!total_mouse()) M->ready = 0; }
		else { REP_KEY = 0; for (u32 k = 2; k < 8; k++) { u8 scan = uscan(d->previous[k]); if (scan) ukey(scan | 0x80); } if (d->previous[0] & 2) ukey(0xaa); if (d->previous[0] & 32) ukey(0xb6); if (h->keyboard) h->keyboard--; }
	}
}
static void uasync(volatile struct Uh *h, const struct UhTrb *e) {
	if (((e->c >> 10) & 63) == 34) {
		u32 port = (u32)(e->p >> 24) & 255;
		if (!port || port > h->ports) return;
		if (!(ur(h->op + 0x400 + (port - 1) * 16) & 1)) ugone(h, port);
		return;
	}
	if (((e->c >> 10) & 63) != 32) return;
	u32 slot = e->c >> 24, ep = (e->c >> 16) & 31, cc = e->s >> 24;
	for (u32 i = 0; i < h->devices; i++) {
		volatile struct UhDev *d = &h->dev[i];
		if (d->vendor && d->slot == slot && d->error != 0x100) {   /* the vendor device's bulk transfers */
			if (ep == d->v_in_dci) {
				for (u32 k = 0; k < USBVENDOR_RX_N; k++) if (VRX[k].state == 1 && VRX[k].trb == e->p) {
					u32 left = e->s & 0xffffff;
					if (cc == 1 || cc == 13) { VRX[k].len = left <= USBVENDOR_RX_SIZE ? USBVENDOR_RX_SIZE - left : 0; V.rx++; }
					else { VRX[k].len = 0; V.rx_errors++; V.error = 0x400 + cc; if (cc == 6) vhalt |= 1; }
					VRX[k].state = 2; break;
				}
				return;
			}
			for (u32 p = 0; p < d->v_nout; p++) if (ep == d->v_out_dci[p]) {
				for (u32 k = 0; k < USBVENDOR_TX_N; k++) if (VTX[k].state == 1 && (VTX[k].trb == e->p || (VTX0[k] && VTX0[k] == e->p))) {
					if (cc == 1 || cc == 13) V.tx++; else { V.tx_errors++; V.error = 0x500 + cc; if (cc == 6) vhalt |= 2u << p; }
					VTX[k].state = 0; V.tx_libres++; break;
				}
				return;
			}
			return;
		}
		if (d->slot != slot || d->dci != ep || !d->pending || e->p != d->pending_pa) continue;
		d->pending = 0;
		if (cc != 1 && cc != 13) { d->error = cc; return; }
		u32 left = e->s & 0xffffff, requested = d->mps < 8 ? d->mps : 8;
		if (left > requested) { d->error = 255; return; }
		d->bytes = requested - left; d->packets++; h->packets++;
		ureport(d, (const volatile u8 *)(d->input + 3584), d->bytes); usubmit(h, d); return;
	}
}
static int ucomplete(volatile struct Uh *h, u64 pointer, u32 type, u32 slot) {
	u64 t = K->ticks();
	while (K->ticks() - t < (WAIT_MS ? WAIT_MS : 1000)) {
		struct UhTrb e;
		if (!uevent(h, &e)) { __asm__ volatile("pause"); continue; }
		u32 ty = (e.c >> 10) & 63;
		if (ty == type && e.p == pointer && (!slot || (e.c >> 24) == slot)) { u32 cc = e.s >> 24; h->last_s = e.s; if (cc == 1 || cc == 13) return type == 33 ? (int)(e.c >> 24) : 1; h->error = 0x100 + cc; return 0; }
		uasync(h, &e);
	}
	h->error = 0x200 + type; return 0;
}
static int ucommand(volatile struct Uh *h, u64 p, u32 type, u32 slot) { u64 at = uput(h->command, &h->producer, &h->cycle, p, 0, (type << 10) | (slot << 24)); uw(h->db, 0); return ucomplete(h, at, 33, 0); }
static int ucontrol(volatile struct Uh *h, volatile struct UhDev *d, u8 reqtype, u8 request, uint16_t value, uint16_t index, uint16_t size) {
	if (size > 512) return 0;
	u64 setup = (u64)reqtype | ((u64)request << 8) | ((u64)value << 16) | ((u64)index << 32) | ((u64)size << 48);
	uput(d->control, &d->ep0producer, &d->ep0cycle, setup, 8, (2u << 10) | 64 | (size ? 3u << 16 : 0));
	if (size) uput(d->control, &d->ep0producer, &d->ep0cycle, d->input + 3072, size, (3u << 10) | (1u << 16));
	u64 at = uput(d->control, &d->ep0producer, &d->ep0cycle, 0, 0, (4u << 10) | 32 | (size ? 0 : 1u << 16));
	uw(h->db + d->slot * 4, 1); return ucomplete(h, at, 32, d->slot);
}
/* The same with data to the device (reqtype bit 7 clear): the data are already at input + 3072. */
static int ucontrol_out(volatile struct Uh *h, volatile struct UhDev *d, u8 reqtype, u8 request, uint16_t value, uint16_t index, uint16_t size) {
	if (size > 512 || (reqtype & 0x80)) return 0;
	if (!size) return ucontrol(h, d, reqtype, request, value, index, 0);
	u64 setup = (u64)reqtype | ((u64)request << 8) | ((u64)value << 16) | ((u64)index << 32) | ((u64)size << 48);
	uput(d->control, &d->ep0producer, &d->ep0cycle, setup, 8, (2u << 10) | 64 | (2u << 16));
	uput(d->control, &d->ep0producer, &d->ep0cycle, d->input + 3072, size, 3u << 10);
	u64 at = uput(d->control, &d->ep0producer, &d->ep0cycle, 0, 0, (4u << 10) | 32 | (1u << 16));
	uw(h->db + d->slot * 4, 1); return ucomplete(h, at, 32, d->slot);
}
/* ---- Memory sticks (2026-11-19): mass storage, SCSI over bulk-only transport ---- */
/* The two bulk endpoints, from empty rings: added the first time; after a failure dropped and added again, which is
 * what puts the host's packet sequence back to the start on both (a Reset Endpoint only does it on a halted one;
 * 2026-11-19 the HP gave transaction errors, code X-000104, after a reset that left the two sides out of step). */
static int ubulk_setup(volatile struct Uh *h, volatile struct UhDev *d, int again) {
	u32 size = h->ctx, top = d->in_dci > d->out_dci ? d->in_dci : d->out_dci, bits = (1u << d->in_dci) | (1u << d->out_dci);
	if (again) {   /* stopped first; one already halted refuses this, which is fine */
		u32 dcis[2] = {d->in_dci, d->out_dci};
		for (u32 i = 0; i < 2; i++) { u64 at = uput(h->command, &h->producer, &h->cycle, 0, 0, (15u << 10) | (d->slot << 24) | (dcis[i] << 16)); uw(h->db, 0); ucomplete(h, at, 33, 0); }
	}
	zero((void *)d->in_ring, 4096); zero((void *)d->out_ring, 4096);
	d->in_prod = d->out_prod = 0; d->in_cyc = d->out_cyc = 1;
	volatile u32 *in = (void *)d->input, *sc = (void *)(d->input + size);
	zero((void *)d->input, size * 33); in[0] = again ? bits : 0; in[1] = 1 | bits;
	for (u32 i = 0; i < size / 4; i++) sc[i] = ((volatile u32 *)d->output)[i];
	sc[0] = (sc[0] & 0x07ffffff) | (top << 27);
	volatile u32 *ei = (void *)(d->input + size * (d->in_dci + 1)), *eo = (void *)(d->input + size * (d->out_dci + 1));
	ei[1] = (6u << 3) | 6 | (d->in_mps << 16); *(volatile u64 *)&ei[2] = d->in_ring | 1; ei[4] = 1024;
	eo[1] = (2u << 3) | 6 | (d->out_mps << 16); *(volatile u64 *)&eo[2] = d->out_ring | 1; eo[4] = 1024;
	return ucommand(h, d->input, 12, d->slot) != 0;
}
/* The configuration has no keyboard or mouse: a stick's interface (class 8, subclass 6, protocol 0x50) and its two
 * bulk endpoints are set up. Nothing is asked of the stick yet: that waits for usb.disco->abrir. */
static int ustorage_set(volatile struct Uh *h, volatile struct UhDev *d, const volatile u8 *buf, u32 total, u32 configuration) {
	u32 inside = 0, in_ep = 0, out_ep = 0, in_mps = 0, out_mps = 0;
	for (u32 at = 0; at + 2 <= total;) {
		u32 n = buf[at], type = buf[at + 1];
		if (n < 2 || n > total - at) return 0;
		if (type == 4 && n >= 9) { if (inside && in_ep && out_ep) break; inside = buf[at + 5] == 8 && buf[at + 6] == 6 && buf[at + 7] == 0x50 && buf[at + 3] == 0; in_ep = out_ep = 0; if (inside) d->iface = buf[at + 2]; }
		if (type == 5 && inside && n >= 7 && (buf[at + 3] & 3) == 2) {
			u32 addr = buf[at + 2], mp = buf[at + 4] | (buf[at + 5] << 8);
			if (addr & 0x80) { if (!in_ep) { in_ep = addr; in_mps = mp; } } else if (!out_ep) { out_ep = addr; out_mps = mp; }
		}
		at += n;
	}
	if (!inside || !in_ep || !out_ep || !in_mps || !out_mps) return 0;
	if (!ucontrol(h, d, 0, 9, (uint16_t)configuration, 0, 0)) return 0;
	d->in_ring = upage(); d->out_ring = upage(); d->cmdbuf = upage(); d->dma_base = (u64)K->alloc(32);
	if (!d->in_ring || !d->out_ring || !d->cmdbuf || !d->dma_base) return 0;
	d->dma = (d->dma_base + 0xffff) & ~0xffffull;
	d->in_ep = in_ep; d->out_ep = out_ep; d->in_dci = (in_ep & 15) * 2 + 1; d->out_dci = (out_ep & 15) * 2;
	d->in_mps = in_mps; d->out_mps = out_mps;
	if (!ubulk_setup(h, d, 0)) return 0;
	d->storage = 1; d->protocol = 0x50; h->devices++; h->storages++; U.conectadas = total_sticks();
	return 1;
}
/* A stick that fails never stops the controller: its error is put in the range uenumerate only reports (a timeout
 * here would otherwise leave the keyboard and mouse without a driver). */
static int uscsi(volatile struct UhDev *d, const u8 *cdb, u32 cl, int in, u32 len);
static int ustorage(volatile struct Uh *h, volatile struct UhDev *d, const volatile u8 *buf, u32 total, u32 configuration) {
	if (ustorage_set(h, d, buf, total, configuration)) {
		/* Realtek's driver disk (0bda:1a2b): ejected, the adapter comes back as the Wi-Fi device (0bda:c811). */
		if (d->vid == 0x0bda && d->pid == 0x1a2b) { u8 ej[6] = {0x1b, 0, 0, 0, 2, 0}; uscsi(d, ej, 6, 0, 0); }
		return 1;
	}
	h->error = 0x330; return 0;
}
/* A vendor-class interface (class, subclass and protocol 0xff) with one bulk IN and 1 to 4 bulk OUT endpoints: the
 * Wi-Fi adapter (2026-11-23). Only one at a time. Its rings and buffers are set up here; receiving starts with
 * usb.vendor->arrancar, when the module that drives it has the device ready. */
static volatile struct UhDev *uvdev(void);
static int uvendor_set(volatile struct Uh *h, volatile struct UhDev *d, const volatile u8 *buf, u32 total, u32 configuration) {
	if (uvdev()) return 0;
	u32 inside = 0, done = 0, in_ep = 0, in_mps = 0, nout = 0, out_ep[4], out_mps[4];
	for (u32 at = 0; at + 2 <= total;) {
		u32 n = buf[at], type = buf[at + 1];
		if (n < 2 || n > total - at) return 0;
		if (type == 4 && n >= 9) { if (inside) done = 1; if (!done) { inside = buf[at + 5] == 0xff && buf[at + 3] == 0; if (inside) d->iface = buf[at + 2]; } }
		if (type == 5 && inside && !done && n >= 7 && (buf[at + 3] & 3) == 2) {
			u32 addr = buf[at + 2], mp = buf[at + 4] | (buf[at + 5] << 8);
			if (addr & 0x80) { if (!in_ep) { in_ep = addr; in_mps = mp & 0x7ff; } }
			else if (nout < 4) { out_ep[nout] = addr; out_mps[nout] = mp & 0x7ff; nout++; }
		}
		at += n;
	}
	if (!inside || !in_ep || !in_mps || !nout) return 0;
	for (u32 p = 0; p < nout; p++) if (!out_mps[p]) return 0;
	if (!ucontrol(h, d, 0, 9, (uint16_t)configuration, 0, 0)) return 0;
	d->v_in_ring = upage(); d->v_rx_base = (u64)K->alloc(80); d->v_tx_base = (u64)K->alloc(80);
	if (!d->v_in_ring || !d->v_rx_base || !d->v_tx_base) return 0;
	for (u32 p = 0; p < nout; p++) { d->v_out_ring[p] = upage(); if (!d->v_out_ring[p]) return 0; }
	d->v_in_ep = in_ep; d->v_in_mps = in_mps; d->v_in_dci = (in_ep & 15) * 2 + 1; d->v_nout = nout;
	u32 size = h->ctx, top = d->v_in_dci, bits = 1u << d->v_in_dci;
	for (u32 p = 0; p < nout; p++) { d->v_out_ep[p] = out_ep[p]; d->v_out_mps[p] = out_mps[p]; d->v_out_dci[p] = (out_ep[p] & 15) * 2; bits |= 1u << d->v_out_dci[p]; if (d->v_out_dci[p] > top) top = d->v_out_dci[p]; }
	zero((void *)d->v_in_ring, 4096); d->v_in_prod = 0; d->v_in_cyc = 1;
	volatile u32 *in = (void *)d->input, *sc = (void *)(d->input + size);
	zero((void *)d->input, size * 33); in[1] = 1 | bits;
	for (u32 i = 0; i < size / 4; i++) sc[i] = ((volatile u32 *)d->output)[i];
	sc[0] = (sc[0] & 0x07ffffff) | (top << 27);
	volatile u32 *ei = (void *)(d->input + size * (d->v_in_dci + 1));
	ei[1] = (6u << 3) | 6 | (in_mps << 16); *(volatile u64 *)&ei[2] = d->v_in_ring | 1; ei[4] = 1024;
	for (u32 p = 0; p < nout; p++) {
		zero((void *)d->v_out_ring[p], 4096); d->v_out_prod[p] = 0; d->v_out_cyc[p] = 1;
		volatile u32 *eo = (void *)(d->input + size * (d->v_out_dci[p] + 1));
		eo[1] = (2u << 3) | 6 | (out_mps[p] << 16); *(volatile u64 *)&eo[2] = d->v_out_ring[p] | 1; eo[4] = 1024;
	}
	if (!ucommand(h, d->input, 12, d->slot)) return 0;
	u64 rx = (d->v_rx_base + 0xffff) & ~0xffffull, tx = (d->v_tx_base + 0xffff) & ~0xffffull;
	for (u32 k = 0; k < USBVENDOR_RX_N; k++) { VRX[k].pa = rx + k * USBVENDOR_RX_SIZE; VRX[k].state = 0; VRX[k].trb = 0; VRX[k].len = 0; }
	for (u32 k = 0; k < USBVENDOR_TX_N; k++) { VTX[k].pa = tx + k * USBVENDOR_TX_SIZE; VTX[k].state = 0; VTX[k].trb = 0; }
	vrx_head = vrx_next = 0; vstarted = 0; vhalt = 0;
	d->vendor = 1; d->protocol = 0xff; h->devices++;
	V.vid = d->vid; V.pid = d->pid; V.nout = nout; V.in_ep = (u8)in_ep;
	for (u32 p = 0; p < 4; p++) V.out_ep[p] = p < nout ? (u8)out_ep[p] : 0;
	V.tx = V.rx = V.tx_errors = V.rx_errors = 0; V.error = 0; V.tx_libres = USBVENDOR_TX_N;
	V.generacion++; V.presente = 1;
	return 1;
}
static int uvendor(volatile struct Uh *h, volatile struct UhDev *d, const volatile u8 *buf, u32 total, u32 configuration) {
	if (uvendor_set(h, d, buf, total, configuration)) return 1;
	h->error = 0x340; return 0;
}
/* The Realtek adapters first show a small disk with the Windows driver (0bda:1a2b); ejected, they come back as the
 * Wi-Fi device. */
static int uvendor_class(const volatile u8 *buf, u32 total) {
	for (u32 at = 0; at + 2 <= total;) { u32 n = buf[at]; if (n < 2 || n > total - at) return 0; if (buf[at + 1] == 4 && n >= 9 && buf[at + 3] == 0 && buf[at + 5] == 0xff) return 1; at += n; }
	return 0;
}
static int udevice(volatile struct Uh *h, u32 port) {
	volatile struct UhPort *diag = &h->port[port - 1];
	diag->stage = 1; diag->error = 0; diag->slot = 0; diag->identity = 0; diag->attempts++;
	if (h->devices == UH_MAX) return 0;
	u64 reg = h->op + 0x400 + (port - 1) * 16; u32 ps = ur(reg); diag->before = ps;
	if (!(ps & 1)) return 0;
	diag->stage = 2; udelay(100); ps = ur(reg);
	if (!(ps & 1)) return 0;
	/* The port reset: up to two, half a second each (2026-11-23: the HP's Wi-Fi adapter failed here, 0x302, with
	 * 200 ms and one try). */
	for (u32 tries = 0; !(ps & 2) && tries < 2; tries++) {
		uw(reg, uneutral(ps) | 16);
		uportwait(reg, 16, 0, 500); uportwait(reg, 2, 2, 500);
		ps = ur(reg);
		if (!(ps & 1)) return 0;
		if (!(ps & 2)) udelay(50);
	}
	if (!(ps & 2)) return 0;
	diag->stage = 3; udelay(10); ps = ur(reg);
	u32 speed = (ps >> 10) & 15;
	if (speed < 1 || speed > 4) return 0;   /* 4: USB 3 (SuperSpeed), memory sticks */
	volatile struct UhDev *d = &h->dev[h->devices]; zero(d, sizeof(*d)); d->hc = h->idx; d->port = port; d->speed = speed;
	diag->stage = 4; d->input = upage(); d->output = upage(); d->control = upage(); d->ring = upage();
	if (!d->input || !d->output || !d->control || !d->ring) return 0;
	diag->stage = 5; int slot = ucommand(h, 0, 9, 0);
	if (slot < 1 || slot > (int)UH_MAX) return 0;
	d->slot = (u32)slot; diag->slot = d->slot;
	((volatile u64 *)h->dcbaa)[d->slot] = d->output; u32 size = h->ctx;
	volatile u32 *in = (void *)d->input, *sc = (void *)(d->input + size), *ep = (void *)(d->input + size * 2);
	in[1] = 3; sc[0] = (speed << 20) | (1u << 27); sc[1] = port << 16;
	ep[1] = (4u << 3) | 6 | ((speed == 4 ? 512u : speed == 3 ? 64u : 8u) << 16); *(volatile u64 *)&ep[2] = d->control | 1; ep[4] = 8;
	diag->stage = 6; d->ep0cycle = 1;
	if (!ucommand(h, d->input, 11, d->slot)) return 0;
	diag->stage = 7;
	if (!ucontrol(h, d, 0x80, 6, 0x100, 0, 8)) return 0;
	const volatile u8 *buf = (const volatile void *)(d->input + 3072); u32 packet = buf[7];
	diag->identity = buf[4] | ((u32)buf[5] << 8) | ((u32)buf[6] << 16); diag->stage = 8;
	if (speed == 4) { if (packet != 9) return 0; packet = 512; }   /* USB 3 gives the size as a power of two */
	else if (packet != 8 && packet != 16 && packet != 32 && packet != 64) return 0;
	if (speed == 1 && packet != 8) {
		zero((void *)d->input, size * 3); in[1] = 2;
		for (u32 i = 0; i < size / 4; i++) ep[i] = ((volatile u32 *)(d->output + size))[i];
		ep[1] = (ep[1] & 0xffff) | packet << 16;
		if (!ucommand(h, d->input, 13, d->slot)) return 0;
	}
	/* The whole device descriptor: maker and product (2026-11-23, the Wi-Fi adapter). A device that does not give
	 * it goes on as before. */
	if (ucontrol(h, d, 0x80, 6, 0x100, 0, 18) && buf[0] == 18) { d->vid = buf[8] | ((u32)buf[9] << 8); d->pid = buf[10] | ((u32)buf[11] << 8); }
	diag->stage = 9;
	if (!ucontrol(h, d, 0x80, 6, 0x200, 0, 9)) return 0;
	u32 total = buf[2] | ((u32)buf[3] << 8);
	if (buf[0] != 9 || buf[1] != 2 || total < 9 || total > 512 || !buf[5]) return 0;
	diag->stage = 10; u32 configuration = buf[5];
	if (!ucontrol(h, d, 0x80, 6, 0x200, 0, (uint16_t)total)) return 0;
	u32 candidate = 0, iface = 0, protocol = 0, endpoint = 0, mps = 0, interval = 0, rdlen = 0, rdlen_c = 0;
	for (u32 at = 0; at + 2 <= total;) {
		u32 n = buf[at], type = buf[at + 1];
		if (n < 2 || n > total - at) return 0;
		if (type == 4) { if (n < 9) return 0; candidate = buf[at + 5] == 3 && buf[at + 6] == 1 && (buf[at + 7] == 1 || buf[at + 7] == 2) && buf[at + 3] == 0; iface = buf[at + 2]; protocol = buf[at + 7]; rdlen_c = 0; }
		if (type == 0x21 && candidate && n >= 9) rdlen_c = buf[at + 7] | ((u32)buf[at + 8] << 8);   /* the HID descriptor: its report descriptor's length */
		if (type == 5 && candidate) rdlen = rdlen_c;
		if (type == 5 && candidate) {
			if (n < 7) return 0;
			u32 addr = buf[at + 2], attr = buf[at + 3], mp = buf[at + 4] | (buf[at + 5] << 8);
			if ((addr & 0x80) && (addr & 15) && (attr & 3) == 3 && mp && mp <= 64 && buf[at + 6]) { endpoint = addr; d->iface = iface; d->protocol = protocol; mps = mp; interval = buf[at + 6]; break; }
		}
		at += n;
	}
	diag->stage = 11;
	if (!endpoint && uvendor_class(buf, total)) return uvendor(h, d, buf, total, configuration);
	if (!endpoint) return ustorage(h, d, buf, total, configuration);
	if (mps < (d->protocol == 1 ? 8u : 3u)) return 0;
	d->dci = (endpoint & 15) * 2 + 1; d->mps = mps; d->interval = interval;
	diag->stage = 12;
	if (!ucontrol(h, d, 0, 9, (uint16_t)configuration, 0, 0)) return 0;
	diag->stage = 13;
	/* A mouse whose report descriptor is understood runs in report protocol (the wheel); otherwise in boot protocol. */
	d->hid = 0;
	if (d->protocol == 2 && rdlen && rdlen <= 512 && ucontrol(h, d, 0x81, 6, 0x2200, (uint16_t)d->iface, (uint16_t)rdlen) && hid_mouse(d, buf, rdlen) && mps >= 3)
		d->hid = ucontrol(h, d, 0x21, 11, 1, (uint16_t)d->iface, 0) ? 1 : 0;
	if (!d->hid && !ucontrol(h, d, 0x21, 11, 0, (uint16_t)d->iface, 0)) return 0;
	zero((void *)d->input, size * 33); in[1] = 1 | (1u << d->dci);
	for (u32 i = 0; i < size / 4; i++) sc[i] = ((volatile u32 *)d->output)[i];
	sc[0] = (sc[0] & 0x07ffffff) | (d->dci << 27);
	ep = (void *)(d->input + size * (d->dci + 1));
	u32 exponent = 0, period = 1;
	while (period < interval && exponent < 7) { period *= 2; exponent++; }
	ep[0] = (speed == 3 ? (interval > 16 ? 15 : interval - 1) : exponent + 3) << 16;
	ep[1] = (7u << 3) | 6 | (mps << 16); *(volatile u64 *)&ep[2] = d->ring | 1; ep[4] = 8 | (mps << 16);
	diag->stage = 14;
	if (!ucommand(h, d->input, 12, d->slot)) return 0;
	diag->stage = 15; d->cycle = 1; h->devices++;
	if (d->protocol == 2) { h->mouse++; M->ready = 1; } else h->keyboard++;
	usubmit(h, d); return 1;
}
/* A device's pages back to the kernel, once the controller has let its slot go. */
static void ufree(volatile struct UhDev *d) {
	u64 pages[12] = {d->input, d->output, d->control, d->ring, d->in_ring, d->out_ring, d->cmdbuf, d->v_in_ring, d->v_out_ring[0], d->v_out_ring[1], d->v_out_ring[2], d->v_out_ring[3]};
	for (u32 i = 0; i < 12; i++) if (pages[i]) K->free((void *)pages[i], 1);
	if (d->dma_base) K->free((void *)d->dma_base, 32);
	if (d->v_rx_base) K->free((void *)d->v_rx_base, 80);
	if (d->v_tx_base) K->free((void *)d->v_tx_base, 80);
}
/* Each physical connection is attempted once. A failed slot is disabled before its pages go back. */
static int uenumerate(volatile struct Uh *h, u32 port) {
	volatile struct UhPort *diag = &h->port[port - 1]; u32 prior = h->error; h->error = 0;
	int ok = udevice(h, port); diag->after = ur(h->op + 0x400 + (port - 1) * 16);
	if (ok) {
		/* A connection change seen while enumerating, with the device still there, is the reset's own (2026-11-24:
		 * the HP's Wi-Fi adapter was found and then taken as pulled out on the next look). Not for Realtek's driver
		 * disk: ejected, it really does go and come back as the Wi-Fi device. */
		volatile struct UhDev *n = &h->dev[h->devices - 1]; u64 reg = h->op + 0x400 + (port - 1) * 16; u32 ps = ur(reg);
		if ((ps & 1) && (ps & (1u << 17)) && !(n->vid == 0x0bda && n->pid == 0x1a2b)) uw(reg, uneutral(ps) | (1u << 17));
		h->error = prior; return 1;
	}
	u32 failure = h->error ? h->error : 0x300 + diag->stage; diag->error = failure;
	/* A device that fails never takes the keyboard and mouse with it (2026-11-19: changing one memory stick for
	 * another left the HP without input): its slot is given back and the controller goes on. If the controller
	 * does not confirm, the pages stay allocated (it may still point at them). */
	volatile struct UhDev *d = &h->dev[h->devices];
	int freed = !d->slot || ucommand(h, 0, 10, d->slot);
	if (d->slot) ((volatile u64 *)h->dcbaa)[d->slot] = 0;
	if (freed) ufree(d);
	zero(d, sizeof(*d)); h->error = prior ? prior : failure; return 1;
}
/* Devices pulled out: their slots back to the controller and their places in dev[] free again, so sticks can be
 * changed any number of times. Not from the clock: it waits for the controller. */
static void ureap(volatile struct Uh *h) {
	for (u32 i = 0; i < h->devices;) {
		volatile struct UhDev *d = &h->dev[i];
		if (d->error != 0x100) { i++; continue; }
		int freed = !d->slot || ucommand(h, 0, 10, d->slot);
		if (d->slot) ((volatile u64 *)h->dcbaa)[d->slot] = 0;
		if (freed) ufree(d);
		h->devices--;
		if (i != h->devices) memcpy((void *)d, (const void *)&h->dev[h->devices], sizeof(*d));
		zero(&h->dev[h->devices], sizeof(h->dev[0]));
	}
}
static u64 bar_size(u32 bdf, u32 lo, u32 hi64) {
	u32 cmd = upci(bdf, 4);
	upci_write(bdf, 4, cmd & ~2u);              /* memory decode off while sizing */
	upci_write(bdf, 16, 0xffffffffu); u32 m = upci(bdf, 16) & ~15u; upci_write(bdf, 16, lo);
	if (hi64) { u32 hi = upci(bdf, 20); upci_write(bdf, 20, 0xffffffffu); upci_write(bdf, 20, hi); }
	upci_write(bdf, 4, cmd);
	return m ? (u64)(~m + 1u) : 0;
}
/* Awake (D0) and answering at its addresses, as the firmware leaves the ones it used; on those nothing is written. */
static void uwake(u32 bdf) {
	u32 bar0 = upci(bdf, 16), bar1 = upci(bdf, 20), cmd = upci(bdf, 4);
	if (cmd & (1u << 20)) for (u32 c = upci(bdf, 0x34) & 252, i = 0; c && i < 48; c = (upci(bdf, c) >> 8) & 252, i++) {
		if ((upci(bdf, c) & 255) != 1) continue;
		u32 pm = upci(bdf, c + 4);
		if (pm & 3) { upci_write(bdf, c + 4, pm & ~0x8003u); udelay(20); upci_write(bdf, 16, bar0); upci_write(bdf, 20, bar1); upci_write(bdf, 4, cmd & 0xffff); }
		break;
	}
	cmd = upci(bdf, 4); if (!(cmd & 2)) upci_write(bdf, 4, (cmd & 0xffff) | 2);
}
static int uinitialize(volatile struct Uh *h, u32 bdf) {
	h->bdf = bdf; h->pci_id = upci(bdf, 0); uwake(bdf);
	u32 lo = upci(bdf, 16);
	if ((lo & 1) || ((lo & 6) != 0 && (lo & 6) != 4)) { h->error = 2; return 0; }
	u64 bar = lo & ~15u;
	if ((lo & 6) == 4) bar |= (u64)upci(bdf, 20) << 32;
	if (!bar || (bar & 4095)) { h->error = 3; return 0; }
	h->aperture = bar_size(bdf, lo, (lo & 6) == 4);
	if (h->aperture < 4096 || h->aperture > 0x200000) { h->error = 12; return 0; }
	/* The registers must not lie in RAM (E820), as the old driver checked. */
	u32 count = *(volatile uint16_t *)0x5004;
	if (!count || count > 128 || *(volatile uint16_t *)0x5006 != 1) { h->error = 13; return 0; }
	for (u32 i = 0; i < count; i++) {
		const volatile u64 *e = (void *)(0x5010ull + i * 24); u64 end = e[0] + e[1];
		if (((volatile u32 *)e)[4] == 1 && bar < end && bar + h->aperture > e[0]) { h->error = 14; return 0; }
	}
	h->mmio = KAPI_HAS(K, mapear) ? K->mapear(bar, h->aperture) : K->map_uncached(bar, h->aperture) ? bar : 0;
	if (!h->mmio) { h->error = 15; return 0; }
	u64 m = h->mmio; u32 cap = ur(m), params = ur(m + 4), hc = ur(m + 16), dboff = ur(m + 20) & ~3u, rtoff = ur(m + 24) & ~31u;
	u32 length = cap & 255, ports = params >> 24;
	if (length < 32 || length > 128 || !ports || ports > 64 || (params & 255) < UH_MAX || dboff > h->aperture - 20 || rtoff > h->aperture - 64 || length + 0x400 + ports * 16 > h->aperture) { h->error = 4; return 0; }
	h->ports = ports; h->ctx = hc & 4 ? 64 : 32; h->op = m + length; h->db = m + dboff; h->rt = m + rtoff + 32;
	/* BIOS hand-off: from here the BIOS's PS/2 emulation of the USB keyboard stops; keys come through this driver. */
	u32 ext = (hc >> 16) * 4;
	for (u32 i = 0; ext && i < 64; i++) {
		if (ext < 32 || ext > h->aperture - 8) { h->error = 5; return 0; }
		u32 v = ur(m + ext);
		if ((v & 255) == 1) { uw(m + ext, v | (1u << 24)); if (!uwait(m + ext, 1u << 16, 0)) { h->error = 6; return 0; } uw(m + ext + 4, ur(m + ext + 4) & 0xffff0000u); break; }
		u32 next = (v >> 8) & 255;
		if (!next) break;
		ext += next * 4;
	}
	uw(h->op, ur(h->op) & ~1u);
	if (!uwait(h->op + 4, 1, 1)) { h->error = 7; return 0; }
	uw(h->op, 2);
	if ((h->pci_id & 65535) == 0x8086) udelay(1);
	if (!uwait(h->op, 2, 0) || !uwait(h->op + 4, 2048, 0) || !(ur(h->op + 8) & 1)) { h->error = 8; return 0; }
	h->dcbaa = upage(); h->command = upage(); h->event = upage();
	if (!h->dcbaa || !h->command || !h->event) { h->error = 9; return 0; }
	u32 sp = ur(m + 8), scratch = ((sp >> 27) & 31) | (((sp >> 21) & 31) << 5);
	h->scratch_required = scratch;
	if (scratch > (4096u - 512u) / sizeof(u64)) { h->error = 10; return 0; }
	if (scratch) {
		((volatile u64 *)h->dcbaa)[0] = h->dcbaa + 512;
		for (u32 i = 0; i < scratch; i++) { u64 page = upage(); if (!page) { h->error = 9; return 0; } ((volatile u64 *)(h->dcbaa + 512))[i] = page; h->scratch_allocated++; }
	}
	h->cycle = 1; h->event_cycle = 1;
	((volatile u64 *)(h->dcbaa + 256))[0] = h->event; ((volatile u32 *)(h->dcbaa + 256))[2] = 256;
	uw(h->op + 0x38, UH_MAX); uq(h->op + 0x30, h->dcbaa); uq(h->op + 0x18, h->command | 1);
	uw(h->rt, 0); uw(h->rt + 8, 1); uq(h->rt + 0x10, h->dcbaa + 256); uq(h->rt + 0x18, h->event);
	h->original_command = upci(bdf, 4) & 65535; upci_write(bdf, 4, h->original_command | 6);
	uw(h->op, 1);
	if (!uwait(h->op + 4, 1, 0)) { h->error = 11; return 0; }
	if (!uroute(h)) return 0;
	for (u32 port = 1; port <= ports; port++) { u64 reg = h->op + 0x400 + (port - 1) * 16; u32 ps = ur(reg); if ((hc & 8) && !(ps & (1u << 9))) uw(reg, uneutral(ps) | (1u << 9)); }
	udelay(100);
	if (ur(h->op + 4) & ((1u << 12) | (1u << 2) | 1u)) { h->error = 0x224; return 0; }
	for (u32 port = 1; port <= ports && h->devices < UH_MAX; port++) {
		volatile struct UhPort *diag = &h->port[port - 1];
		u64 reg = h->op + 0x400 + (port - 1) * 16; u32 ps = ur(reg);
		if (ps & 0x00fe0000u) uw(reg, uneutral(ps) | (ps & 0x00fe0000u));   /* what changed before now: seen */
		diag->before = diag->after = ur(reg); diag->connected = diag->after & 1;
		/* A device that fails at start is tried again by usb.buscar, as one plugged in later (2026-11-23: "intentos 1") */
		if (diag->connected) { u32 before = h->devices; uenumerate(h, port); if (h->devices == before) diag->connected = 0; }
	}
	h->ready = 1; return 1;
}
/* The laptop's own keyboard (2026-12-22): the PS/2 controller, that UEFI leaves without interrupts and maybe off. Only
 * when there is no USB keyboard at start, so nothing of it is touched on the HP. Read from the clock with its
 * interrupt masked: some AMD laptops do not deliver it the classic way. PS2: 0 not used, 1 read, no answer, 2 answers. */
static u32 PS2, PS2_E0, PS2_CFG, PS2_ACK;
static u8 pin(u16 p) { u8 v; __asm__ volatile("inb %w1,%0" : "=a"(v) : "Nd"(p)); return v; }
static void pout(u16 p, u8 v) { __asm__ volatile("outb %0,%w1" :: "a"(v), "Nd"(p)); }
static int ps2_out(u16 p, u8 v) { u64 t = K->ticks(); while (pin(0x64) & 2) if (K->ticks() - t > 100) return 0; pout(p, v); return 1; }
static int ps2_in(u32 ms) { u64 t = K->ticks(); do { u8 st = pin(0x64); if (st & 1) { u8 v = pin(0x60); if (!(st & 0x20)) return v; } } while (K->ticks() - t < ms); return -1; }
static void ps2_flush(void) { for (u32 i = 0; i < 64 && (pin(0x64) & 1); i++) { pin(0x60); udelay(1); } }
static void ps2_start(void) {
	if (pin(0x64) == 0xff) return;   /* no such controller */
	__asm__ volatile("cli"); pout(0x21, pin(0x21) | 2); __asm__ volatile("sti");
	ps2_out(0x64, 0xad); ps2_out(0x64, 0xa7); ps2_flush();
	ps2_out(0x64, 0x20); int c = ps2_in(200); PS2_CFG = c < 0 ? 0xfff : (u32)c;
	/* No interrupts (read from the clock), the keyboard's line on, translated to set 1. */
	ps2_out(0x64, 0x60); ps2_out(0x60, (u8)(((c < 0 ? 0 : c) & ~0x13) | 0x60));
	ps2_out(0x64, 0xae); ps2_flush();
	PS2_ACK = 0xfff; PS2 = 1;
	for (u32 i = 0; i < 3 && PS2 == 1; i++) {   /* "send keys", up to three times */
		ps2_out(0x60, 0xf4); int a; u32 n = 0;
		while (n++ < 8 && (a = ps2_in(200)) >= 0) { PS2_ACK = (u32)a; if (a == 0xfa) { PS2 = 2; break; } }
	}
}
static void ps2_key(u8 c) {
	if (c == 0xfa || c == 0xfe || c == 0x00 || c == 0xff) return;
	ukey(c);
	if (c == 0xe0) { PS2_E0 = 1; return; }
	u32 e = PS2_E0; PS2_E0 = 0;
	if (c & 0x80) return;
	if (e) tspecial(c == 0x4d ? 79 : c == 0x4b ? 80 : c == 0x50 ? 81 : c == 0x48 ? 82 : 0);
	else tspecial(c >= 0x3b && c <= 0x44 ? (u8)(c - 0x3b + 58) : c == 0x57 ? 68 : c == 0x58 ? 69 : 0);
}
/* From the clock, every 4 ms: reports and disconnections only; never waits. Skipped while a command runs. */
static volatile u32 PS2_READ;
static void usb_tick(void) {
	if (PS2_READ) for (u32 i = 0; i < 8; i++) { u8 st = pin(0x64); if (!(st & 1) || st == 0xff) break; u8 c = pin(0x60); if (!(st & 0x20)) ps2_key(c); }
	if (BUSY) return;
	for (u32 n = 0; n < NC; n++) {
		volatile struct Uh *h = &HC[n];
		if (!h->ready) continue;
		for (u32 i = 0; i < 32; i++) { struct UhTrb e; if (!uevent(h, &e)) break; uasync(h, &e); }
	}
	/* The held key: after half a second, 30 times a second, as a PS/2 keyboard does by itself. */
	if (REP_KEY) { u64 t = K->ticks(); if (t >= REP_AT) { u8 k = (u8)REP_KEY, s = uscan(k); if (ue0(k)) ukey(0xe0); if (s) ukey(s); tspecial(k); REP_AT = t + 33; } }
}
/* "usb.buscar": new connections (enumeration waits), from the interface's loop. */
static void uvrecover(void);
static int utake(void);
static void usb_scan_one(volatile struct Uh *h) {
	ureap(h);
	for (u32 port = 1; port <= h->ports; port++) {
		volatile struct UhPort *diag = &h->port[port - 1];
		u64 reg = h->op + 0x400 + (port - 1) * 16;
		u32 ps = ur(reg), connected = ps & 1, change = ps & 0x00fe0000u; diag->after = ps;
		/* The port's change bits are cleared (2026-11-23): left set, the controller sends no more events for that
		 * port, so a stick pulled out was never noticed (19-nov) and a device that reconnects by itself (the Realtek
		 * adapter after leaving its driver disk) was never seen again. A new connection drops what was there. */
		if (change) uw(reg, uneutral(ps) | change);
		if (connected && (change & (1u << 17)) && diag->connected) { ugone(h, port); ureap(h); diag->connected = 0; diag->attempts = 0; }
		/* A device that failed is tried again on the next look, three times per connection (2026-11-19: a stick
		 * plugged in while running failed once in QEMU and was then never looked at again). */
		if (!connected) { if (diag->connected) { ugone(h, port); ureap(h); } diag->connected = 0; diag->attempts = 0; }
		else if (!diag->connected && h->devices < UH_MAX) {
			u32 before = h->devices; diag->connected = 1; uenumerate(h, port);
			if (h->devices == before && diag->attempts < 3) diag->connected = 0;
		}
	}
}
static void usb_scan(void) {
	if (!utake()) return;
	uvrecover();
	for (u32 n = 0; n < NC; n++) if (HC[n].ready) usb_scan_one(&HC[n]);
	U.conectadas = total_sticks();
	BUSY = 0;
}

/* ---- "usb.disco" ---- */
static void uerr(const char *s) { u32 i = 0; for (; s[i] && i < sizeof(U.error) - 1; i++) U.error[i] = s[i]; U.error[i] = 0; }
static volatile struct UhDev *ustick(void) {
	for (u32 n = 0; n < NC; n++) for (u32 i = 0; i < HC[n].devices; i++) if (HC[n].dev[i].storage && HC[n].dev[i].error != 0x100) { H = &HC[n]; return &HC[n].dev[i]; }
	return 0;
}
/* One TRB, at most 64 KiB, from the transfer buffer or the command page. *done: bytes moved. */
static int ubulk(volatile struct UhDev *d, int in, u64 pa, u32 len, u32 *done) {
	volatile struct Uh *h = hof(d);
	u64 at = in ? uput(d->in_ring, &d->in_prod, &d->in_cyc, pa, len, (1u << 10) | 32 | 4)
	            : uput(d->out_ring, &d->out_prod, &d->out_cyc, pa, len, (1u << 10) | 32);
	uw(h->db + d->slot * 4, in ? d->in_dci : d->out_dci);
	h->last_s = 0;
	if (!ucomplete(h, at, 32, d->slot)) return 0;
	u32 left = h->last_s & 0xffffff; *done = left <= len ? len - left : 0; return 1;
}
/* A stalled endpoint back to work: Reset Endpoint, its ring from where it is, CLEAR_FEATURE(ENDPOINT_HALT). */
static void uclear(volatile struct UhDev *d, int in) {
	volatile struct Uh *h = hof(d); u32 dci = in ? d->in_dci : d->out_dci;
	u64 at = uput(h->command, &h->producer, &h->cycle, 0, 0, (14u << 10) | (d->slot << 24) | (dci << 16)); uw(h->db, 0); ucomplete(h, at, 33, 0);
	u64 ring = in ? d->in_ring : d->out_ring; u32 p = in ? d->in_prod : d->out_prod, c = in ? d->in_cyc : d->out_cyc;
	at = uput(h->command, &h->producer, &h->cycle, (ring + p * 16) | c, 0, (16u << 10) | (d->slot << 24) | (dci << 16)); uw(h->db, 0); ucomplete(h, at, 33, 0);
	ucontrol(h, d, 0x02, 1, 0, (uint16_t)(in ? d->in_ep : d->out_ep), 0);
}
/* One SCSI command: the command block, the data (in the transfer buffer), the status. 1 good, 2 the stick said
 * no (sense data follows), 0 the transfer failed. */
static int uscsi(volatile struct UhDev *d, const u8 *cdb, u32 cl, int in, u32 len) {
	volatile u8 *w = (volatile u8 *)d->cmdbuf; u32 done = 0, tag = ++d->tag;
	zero(w, 64);
	w[0] = 'U'; w[1] = 'S'; w[2] = 'B'; w[3] = 'C';
	for (u32 i = 0; i < 4; i++) { w[4 + i] = (u8)(tag >> (i * 8)); w[8 + i] = (u8)(len >> (i * 8)); }
	w[12] = in ? 0x80 : 0; w[14] = (u8)cl;
	for (u32 i = 0; i < cl; i++) w[15 + i] = cdb[i];
	if (!ubulk(d, 0, d->cmdbuf, 31, &done)) { if ((hof(d)->error & 0xff) == 6) uclear(d, 0); return 0; }
	if (len && !ubulk(d, in, d->dma, len, &done)) { if ((hof(d)->error & 0xff) != 6) return 0; uclear(d, in); }
	if (!ubulk(d, 1, d->cmdbuf + 512, 13, &done)) {
		if ((hof(d)->error & 0xff) != 6) return 0;
		uclear(d, 1);
		if (!ubulk(d, 1, d->cmdbuf + 512, 13, &done)) return 0;
	}
	volatile u8 *s = w + 512; u32 t = s[4] | (s[5] << 8) | (s[6] << 16) | ((u32)s[7] << 24);
	if (s[0] != 'U' || s[1] != 'S' || s[2] != 'B' || s[3] != 'S' || t != tag) return 0;
	return s[12] == 0 ? 1 : 2;
}
static u32 SENSE;   /* the last sense data: key, ASC, ASCQ */
static void usense(volatile struct UhDev *d) {
	u8 c[6] = {0x03, 0, 0, 0, 18, 0}; volatile u8 *b = (volatile u8 *)d->dma;
	if (uscsi(d, c, 6, 1, 18) == 1) SENSE = ((u32)(b[2] & 15) << 16) | ((u32)b[12] << 8) | b[13];
}
/* Bulk-only reset recovery (the class's own reset, then both bulk endpoints cleared): what a stick needs after a
 * command it did not accept, or every later command fails too (2026-11-19, the HP: "la memoria USB no esta lista"). */
static void ureset(volatile struct UhDev *d) {
	ucontrol(hof(d), d, 0x21, 0xff, 0, (uint16_t)d->iface, 0);
	ubulk_setup(hof(d), d, 1);
	ucontrol(hof(d), d, 0x02, 1, 0, (uint16_t)d->in_ep, 0); ucontrol(hof(d), d, 0x02, 1, 0, (uint16_t)d->out_ep, 0);
}
/* Text for an error: "(codigo T-XXXXXX)", T = 'S' sense key/ASC/ASCQ from the stick, 'X' the controller's code. */
static void uerr_code(const char *s, int sense) {
	static const char hx[] = "0123456789abcdef"; char m[80]; u32 n = 0, v = sense ? SENSE : H->error;
	for (; s[n] && n < 50; n++) m[n] = s[n];
	const char *t = " (c\242digo "; for (u32 i = 0; t[i]; i++) m[n++] = t[i];
	m[n++] = sense ? 'S' : 'X'; m[n++] = '-';
	for (int sh = 20; sh >= 0; sh -= 4) m[n++] = hx[(v >> sh) & 15];
	m[n++] = ')'; m[n] = 0; uerr(m);
}
/* The calls come from modules, maybe with interrupts closed (the AI's orders): the clock must run for the waits. */
/* One caller at a time on the controller (2026-11-23: the Wi-Fi's task and the console's memory stick could both
 * wait on the event ring and take each other's answers): the others wait their turn, giving the processor away. */
static int utake(void) {
	u64 f; __asm__ volatile("pushfq; pop %0; cli" : "=r"(f) :: "memory");
	int got = !BUSY; if (got) BUSY = 1;
	if (f & 0x200) __asm__ volatile("sti" ::: "memory");
	return got;
}
static u64 uenter(void) {
	u64 f; __asm__ volatile("pushfq; pop %0; sti" : "=r"(f) :: "memory");
	while (!utake()) { if (KAPI_HAS(K, ceder)) K->ceder(); else __asm__ volatile("pause"); }
	WAIT_MS = 5000; return f;
}
static void uleave(volatile struct Uh *h, u64 f, u32 error) { WAIT_MS = 0; h->error = error; BUSY = 0; if (!(f & 0x200)) __asm__ volatile("cli" ::: "memory"); }
static int ud_abrir(void) {
	U.presente = 0; U.sectores = 0; U.nombre[0] = 0; U.error[0] = 0;
	for (u32 k = 0; k < 3; k++) { usb_scan(); if (ustick()) break; udelay(300); }
	volatile struct UhDev *d = ustick();
	if (!d) {
		/* A port with something connected that failed: its error code, for the person reporting it. */
		for (u32 c = 0; c < NC; c++) for (u32 i = 0; i < HC[c].ports; i++) if (HC[c].port[i].connected && HC[c].port[i].error) {
			static const char hx[] = "0123456789abcdef"; char m[64] = "la memoria USB no responde (error 0x000)"; u32 e = HC[c].port[i].error;
			m[36] = hx[(e >> 8) & 15]; m[37] = hx[(e >> 4) & 15]; m[38] = hx[e & 15]; uerr(m); return 0;
		}
		uerr("no hay ninguna memoria USB conectada"); return 0;
	}
	u64 f = uenter(); u32 keep = H->error; int ok = 0;
#ifdef USB_PRUEBA_RESET
	ureset(d);   /* QEMU test only: the recovery path on every open */
#endif
	u8 inq[6] = {0x12, 0, 0, 0, 36, 0};
	if (uscsi(d, inq, 6, 1, 36) == 1) {
		volatile u8 *b = (volatile u8 *)d->dma; u32 n = 0;
		for (u32 i = 8; i < 36 && n < sizeof(U.nombre) - 1; i++) { u8 c = b[i]; if (c < 32 || c > 126) c = ' '; if (c == ' ' && (!n || U.nombre[n - 1] == ' ')) continue; U.nombre[n++] = (char)c; }
		while (n && U.nombre[n - 1] == ' ') n--;
		U.nombre[n] = 0;
	}
	/* A stick just connected answers "not ready" or "changed" a few times first. */
	u8 tur[6] = {0}; int r = 0;
	SENSE = 0; u32 resets = 0, xerr = 0;
	for (u32 i = 0; i < 40; i++) {
		r = uscsi(d, tur, 6, 0, 0);
		if (r == 1 || d->error == 0x100) break;
		if (r == 0) { xerr = H->error; if (resets++ == 2) break; ureset(d); udelay(200); continue; }
		usense(d); udelay(100);
	}
	u8 cap[10] = {0x25, 0, 0, 0, 0, 0, 0, 0, 0, 0};
	if (r != 1) { if (r == 0) H->error = xerr; uerr_code("la memoria USB no est\240 lista", r == 2); }
	else if ((r = uscsi(d, cap, 10, 1, 8)) == 2) { usense(d); r = uscsi(d, cap, 10, 1, 8); }
	if (r == 1 && !U.sectores) {
		volatile u8 *b = (volatile u8 *)d->dma;
		u32 last = ((u32)b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3], block = ((u32)b[4] << 24) | (b[5] << 16) | (b[6] << 8) | b[7];
		if (block != 512) uerr("la memoria USB no usa sectores de 512 bytes");
		else if (last == 0xffffffffu) uerr("memoria USB de m\240s de 2 TB: no admitida");
		else { U.sectores = (u64)last + 1; d->ready = 1; U.presente = 1; ok = 1; }
	} else if (r != 1 && !U.error[0]) uerr("la memoria USB no contesta");
	uleave(H, f, keep);
	return ok;
}
/* READ(10) and WRITE(10), 128 sectors (64 KiB) a time, one more try after the stick's sense data. */
static int ud_move(u64 lba, u8 *data, u32 sectors, int write) {
	volatile struct UhDev *d = ustick(); U.error[0] = 0;
	if (!d || !d->ready) { uerr("la memoria USB no est\240 abierta"); return 0; }
	if (lba + sectors > U.sectores) { uerr("sector fuera de la memoria USB"); return 0; }
	u64 f = uenter(); u32 keep = H->error; int ok = 1;
	while (sectors && ok) {
		u32 n = sectors > 128 ? 128 : sectors, bytes = n * 512;
		u8 c[10] = {write ? 0x2a : 0x28, 0, (u8)(lba >> 24), (u8)(lba >> 16), (u8)(lba >> 8), (u8)lba, 0, (u8)(n >> 8), (u8)n, 0};
		if (write) memcpy((void *)d->dma, data, bytes);
		int r = uscsi(d, c, 10, !write, bytes);
		if (r == 0) { u32 e = H->error; ureset(d); H->error = e; }
		if (r == 0 || r == 2) { if (r == 2) usense(d); r = uscsi(d, c, 10, !write, bytes); }
		if (r != 1) { uerr_code(write ? "error al escribir en la memoria USB" : "error al leer la memoria USB", r == 2); ok = 0; break; }
		if (!write) memcpy(data, (const void *)d->dma, bytes);
		data += bytes; lba += n; sectors -= n;
	}
	uleave(H, f, keep);
	return ok;
}
/* ---- "usb.vendor" (2026-11-23): the Wi-Fi adapter ---- */
static volatile struct UhDev *uvdev(void) {
	for (u32 n = 0; n < NC; n++) for (u32 i = 0; i < HC[n].devices; i++) if (HC[n].dev[i].vendor && HC[n].dev[i].error != 0x100) return &HC[n].dev[i];
	return 0;
}
static u64 vcli(void) { u64 f; __asm__ volatile("pushfq; pop %0; cli" : "=r"(f) :: "memory"); return f; }
static void vsti(u64 f) { if (f & 0x200) __asm__ volatile("sti" ::: "memory"); }
static void vpost(volatile struct UhDev *d, u32 k) {
	VRX[k].len = 0; VRX[k].state = 1;
	VRX[k].trb = uput(d->v_in_ring, &d->v_in_prod, &d->v_in_cyc, VRX[k].pa, USBVENDOR_RX_SIZE, (1u << 10) | 32 | 4);
	uw(hof(d)->db + d->slot * 4, d->v_in_dci);
}
static int uv_ctrl(u8 reqtype, u8 request, u32 value, u32 index, void *data, u32 len) {
	volatile struct UhDev *d = uvdev();
	if (!d || len > 512 || (len && !data)) return 0;
	volatile struct Uh *h = hof(d); u64 f = uenter(); u32 keep = h->error; int ok;
	volatile u8 *b = (volatile u8 *)(d->input + 3072);
	if (reqtype & 0x80) { ok = ucontrol(h, d, reqtype, request, (uint16_t)value, (uint16_t)index, (uint16_t)len); if (ok) for (u32 i = 0; i < len; i++) ((u8 *)data)[i] = b[i]; }
	else { for (u32 i = 0; i < len; i++) b[i] = ((const u8 *)data)[i]; ok = ucontrol_out(h, d, reqtype, request, (uint16_t)value, (uint16_t)index, (uint16_t)len); }
	if (!ok) V.error = h->error;
	uleave(h, f, keep);
	return ok;
}
static int uv_arrancar(void) {
	volatile struct UhDev *d = uvdev();
	if (!d) return 0;
	u64 f = vcli();
	if (!vstarted) { vrx_head = 0; for (u32 k = 0; k < USBVENDOR_RX_N; k++) vpost(d, k); vstarted = 1; }
	vsti(f); return 1;
}
static int uv_enviar(u32 pipe, const void *data, u32 len) {
	volatile struct UhDev *d = uvdev();
	if (!d || pipe >= d->v_nout || !len || len > USBVENDOR_TX_SIZE) return 0;
	u64 f = vcli(); u32 k = 0;
	while (k < USBVENDOR_TX_N && VTX[k].state) k++;
	if (k == USBVENDOR_TX_N) { vsti(f); return 0; }
	VTX[k].state = 1; V.tx_libres--;
	memcpy((void *)VTX[k].pa, data, len);
	/* A transfer of a whole number of packets ends with a zero-length one, as the device expects. */
	if (len % d->v_out_mps[pipe] == 0) {
		VTX0[k] = uput(d->v_out_ring[pipe], &d->v_out_prod[pipe], &d->v_out_cyc[pipe], VTX[k].pa, len, 1u << 10);
		VTX[k].trb = uput(d->v_out_ring[pipe], &d->v_out_prod[pipe], &d->v_out_cyc[pipe], 0, 0, (1u << 10) | 32);
	} else { VTX0[k] = 0; VTX[k].trb = uput(d->v_out_ring[pipe], &d->v_out_prod[pipe], &d->v_out_cyc[pipe], VTX[k].pa, len, (1u << 10) | 32); }
	uw(hof(d)->db + d->slot * 4, d->v_out_dci[pipe]);
	vsti(f); return 1;
}
static int uv_recibir(const u8 **data, u32 *len) {
	u32 k = vrx_head;
	if (!V.presente || VRX[k].state != 2) return 0;
	VRX[k].state = 3; *data = (const u8 *)VRX[k].pa; *len = VRX[k].len; return 1;
}
static void uv_devolver(void) {
	volatile struct UhDev *d = uvdev(); u32 k = vrx_head;
	if (VRX[k].state != 3) return;
	u64 f = vcli();
	if (d && !(vhalt & 1)) vpost(d, k); else VRX[k].state = 0;
	vrx_head = (k + 1) % USBVENDOR_RX_N;
	vsti(f);
}
/* A halted bulk endpoint back to work (from usb.buscar, never from the clock): Reset Endpoint, the ring from where
 * it is, CLEAR_FEATURE(ENDPOINT_HALT). What was in flight there is lost; receive buffers are posted again in order. */
static void uvrecover(void) {
	volatile struct UhDev *d = uvdev();
	if (!d || !vhalt) return;
	volatile struct Uh *h = hof(d);
	u32 halted = vhalt; vhalt = 0;
	for (u32 p = 0; p <= d->v_nout; p++) {
		if (!(halted & (1u << p))) continue;
		int in = p == 0; u32 dci = in ? d->v_in_dci : d->v_out_dci[p - 1];
		u64 ring = in ? d->v_in_ring : d->v_out_ring[p - 1];
		u32 prod = in ? d->v_in_prod : d->v_out_prod[p - 1], cyc = in ? d->v_in_cyc : d->v_out_cyc[p - 1];
		u64 at = uput(h->command, &h->producer, &h->cycle, 0, 0, (14u << 10) | (d->slot << 24) | (dci << 16)); uw(h->db, 0); ucomplete(h, at, 33, 0);
		at = uput(h->command, &h->producer, &h->cycle, (ring + prod * 16) | cyc, 0, (16u << 10) | (d->slot << 24) | (dci << 16)); uw(h->db, 0); ucomplete(h, at, 33, 0);
		ucontrol(h, d, 0x02, 1, 0, (uint16_t)(in ? d->v_in_ep : d->v_out_ep[p - 1]), 0);
		u64 f = vcli();
		if (in) {
			for (u32 i = 0; i < USBVENDOR_RX_N; i++) { u32 k = (vrx_head + i) % USBVENDOR_RX_N; if (VRX[k].state == 1) VRX[k].state = 0; }
			if (vstarted) for (u32 i = 0; i < USBVENDOR_RX_N; i++) { u32 k = (vrx_head + i) % USBVENDOR_RX_N; if (VRX[k].state == 0) vpost(d, k); }
		} else {
			/* Which ring each slot went to is not kept: every slot still in flight is given up (only on a halt). */
			for (u32 k = 0; k < USBVENDOR_TX_N; k++) if (VTX[k].state == 1) { VTX[k].state = 0; V.tx_libres++; }
		}
		vsti(f);
	}
}
static int ud_leer(u64 lba, void *data, u32 sectors) { return ud_move(lba, data, sectors, 0); }
static int ud_escribir(u64 lba, const void *data, u32 sectors) { return ud_move(lba, (u8 *)data, sectors, 1); }
static int ud_vaciar(void) {
	volatile struct UhDev *d = ustick();
	if (!d || !d->ready) return 0;
	u64 f = uenter(); u32 keep = H->error;
	u8 c[10] = {0x35, 0, 0, 0, 0, 0, 0, 0, 0, 0}; int r = uscsi(d, c, 10, 0, 0);
	if (r == 2) usense(d);
	if (r == 0) ureset(d);   /* a stick that refuses this command must not stay stuck for the next ones */   /* some sticks have no cache and say so: not an error */
	uleave(H, f, keep);
	return r != 0;
}

/* "usb.lista" (2026-11-23): what is connected, for the person and for the log: each device with its maker and
 * product numbers, and each port where something is connected but failed, with its error code. */
static void uhex(u32 v, u32 digits) { static const char hx[] = "0123456789abcdef"; for (int s = (int)(digits - 1) * 4; s >= 0; s -= 4) K->putc(hx[(v >> s) & 15]); }
static void usb_lista_one(volatile struct Uh *h) {
	for (u32 i = 0; i < h->devices; i++) {
		volatile struct UhDev *d = &h->dev[i];
		K->print("  puerto "); K->print_dec(d->port); K->print("  "); uhex(d->vid, 4); K->putc(':'); uhex(d->pid, 4); K->print("  ");
		K->print(d->error == 0x100 ? "quitado" : d->vendor ? "Wi-Fi (fabricante)" : d->storage ? "memoria" : d->protocol == 2 ? "raton" : d->protocol == 1 ? "teclado" : "otro");
		K->putc('\n');
	}
	for (u32 p = 0; p < h->ports; p++) {
		volatile struct UhPort *q = &h->port[p];
		if (!(q->after & 1) || !q->error) continue;
		K->print("  puerto "); K->print_dec(p + 1); K->print("  fallo 0x"); uhex(q->error, 3); K->print(" en el paso "); K->print_dec(q->stage);
		K->print(", clase "); uhex(q->identity, 6); K->print(", intentos "); K->print_dec(q->attempts);
		K->print(", estado "); uhex(q->before, 8); K->putc('/'); uhex(q->after, 8); K->putc('\n');
	}
}
static void usb_lista(void) {
	K->print("Aparatos USB:\n");
	if (!NC) K->print("  sin controladores xHCI\n");
	for (u32 n = 0; n < NC; n++) {
		volatile struct Uh *h = &HC[n];
		if (NC > 1 || !h->ready) {
			K->print(" controlador "); K->print_dec(n + 1); K->print(" ("); uhex(h->pci_id & 65535, 4); K->putc(':'); uhex(h->pci_id >> 16, 4); K->print(", PCI "); uhex(h->bdf, 4);
			K->print("): "); if (h->ready) { K->print_dec(h->ports); K->print(" puertos\n"); } else { K->print("no arranca, error 0x"); uhex(h->error, 3); K->putc('\n'); }
		}
		if (h->ready) usb_lista_one(h);
	}
	if (PS2 || !total_kb()) {
		K->print(" teclado interno: "); K->print(PS2 == 2 ? "responde" : PS2 ? "no contesta" : "sin controlador PS/2");
		K->print(" (estado "); uhex(pin(0x64), 2); K->print(", ajuste "); uhex(PS2_CFG, 3); K->print(", respuesta "); uhex(PS2_ACK, 3); K->print(")\n");
	}
}
static int in_pack(const char *name) {
	const struct BootInfo *b = K->boot_info(); const u8 *p = (const u8 *)b->pack; if (!p) return 0;
	for (u32 i = 0; i < *(const u32 *)(p + 16); i++) { const u8 *e = p + 64 + i * 20; u32 k = 0; while (name[k] && e[k] == name[k]) k++; if (!name[k] && !e[k]) return 1; }
	return 0;
}
u64 mod_main(const struct Kapi *k, const char *args) {
	(void)args;
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("USB necesita una tabla de enlaces mas nueva.\n"); return 1; }
	if (k->find("usb.buscar")) { void (*l)(void) = (void (*)(void))k->find("usb.lista"); if (l) l(); else k->print("USB ya esta funcionando.\n"); return 0; }
	const struct BootInfo *b = k->boot_info();
	SW = b->width ? b->width : 640; SH = b->height ? b->height : 480;
	HC = H = k->alloc((sizeof(struct Uh) * UC_MAX + 4095) / 4096);
	M = k->alloc(1);
	if (!H || !M) { k->print("USB: sin memoria.\n"); return 2; }
	M->magic = RATON_MAGIC; M->x = (int32_t)SW / 2; M->y = (int32_t)SH / 2;
	T = (volatile struct Teclas *)((volatile u8 *)M + 2048);
	T->magic = TECLAS_MAGIC;
	S = (volatile struct Teclas *)((volatile u8 *)M + 3072);
	S->magic = TECLAS_MAGIC;
	BUSY = 1;
	u32 ok = 0;
	for (u32 b2; NC < UC_MAX && (b2 = pci_clase(0x0c0330, 0xffffff, NC)) < PCI_END;) { HC[NC].idx = NC; NC++; ok += (u32)uinitialize(&HC[NC - 1], b2); }
	BUSY = 0;
	if (!total_kb()) { ps2_start(); PS2_READ = PS2 != 0; }
	if (!ok && PS2 != 2) {
		k->print("USB: no arranca, error ");
		k->print_hex(NC ? HC[0].error : 1);
		k->print(NC ? "\n" : " (no hay controlador xHCI)\n");
	}
	k->publish("raton", (u64)M);
	k->publish("teclas", (u64)T);
	k->publish("teclas.scan", (u64)S);   /* for the old full-screen modules (modulos/comun/viejo.h) */
	k->publish("usb.buscar", (u64)usb_scan);
	U.magic = USBDISCO_MAGIC; U.version = 1; U.abrir = ud_abrir; U.leer = ud_leer; U.escribir = ud_escribir; U.vaciar = ud_vaciar;
	k->publish("usb.disco", (u64)&U);
	V.magic = USBVENDOR_MAGIC; V.version = 1; V.ctrl = uv_ctrl; V.arrancar = uv_arrancar; V.enviar = uv_enviar; V.recibir = uv_recibir; V.devolver = uv_devolver;
	k->publish("usb.vendor", (u64)&V);
	k->publish("usb.lista", (u64)usb_lista);
	k->timer_add(usb_tick, 4);
	k->keep();
	if (in_pack("TACTIL.MOD")) k->run("tactil", "auto");   /* 2026-12-22: the laptop's touchpad, only in the image for other PCs */
	k->print("USB: teclados ");
	k->print_dec(total_kb());
	k->print(", ratones ");
	k->print_dec(total_mouse());
	k->putc('\n');
	/* Neither keyboard nor mouse: nobody could ask why, so it is said here before Inicio covers it (a photo tells). */
	if (!total_kb() && !total_mouse() && PS2 != 2) {
		k->print("\nNo hay teclado ni rat\242n. Haz una foto de esta pantalla (sigue sola en 30 segundos).\n"); usb_lista();
		for (u32 i = 0; i < 30 && !total_kb() && !total_mouse(); i++) { udelay(1000); usb_scan(); }
	}
	return 0;
}
