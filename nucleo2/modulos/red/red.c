/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* RED.MOD: IPv4, ARP, DNS and TCP as a module, published as "red" (include/red.h), over TARJETA.MOD.
 * The TCP is the old system's own (web5/net/tcpx.h, used by WEB.MOD and SERVTCP.MOD on the HP): reliable
 * sending (go-back-N, retransmission from ~300 ms doubling up to 4 s, three duplicate ACKs), in-order
 * receiving, window scaling both ways, closing with FIN. DNS and ARP as WEB.MOD did them. What changed:
 * the frames come from "tarjeta"'s receiver, the work is done from the clock every 10 ms, the address
 * is the HP's fixed one (as the old kernel configured it: 192.168.1.200, gateway .1, DNS 80.58.61.254),
 * and it answers ARP questions for its own address (the old kernel did that for it).
 * Console: red | red prueba [host] [ruta]  (an HTTP download, to see it work). */
#include "../../include/kapi.h"
#include "../../include/cpu.h"
#include "../../include/tarjeta.h"
#include "../../include/red.h"
__attribute__((used)) const char mod_ayuda[] = "Red TCP/IP: red | red prueba [sitio] [ruta]";
typedef unsigned short u16;
typedef int int32_t;

void *memset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; return d; }
void *memcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }

/* The HP's fixed address. 2026-12-18: only in the image for other PCs (pack entry RED.DHCP) the router gives one. */
#define MY_IP (R.ip)
#define MY_MASK (R.mask)
#define MY_GW (R.gateway)
#define MY_DNS (R.dns)
#define RX_BYTES 0x40000u        /* 256 KiB per connection */
#define TX_BYTES 0x10000u        /* 64 KiB */

static const struct Kapi *K;
static struct Tarjeta *T;
static struct Red R = {.ip = 0xC0A801C8u /* 192.168.1.200 */, .mask = 0xFFFFFF00u, .gateway = 0xC0A80101u, .dns = 0x503A3DFEu /* 80.58.61.254 */};
static u64 clock10(void) { return K->ticks() / 10; }
static u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static u32 be32(const u8 *p) { return (u32)p[0] << 24 | (u32)p[1] << 16 | (u32)p[2] << 8 | p[3]; }
static void put16(u8 *p, u16 v) { p[0] = (u8)(v >> 8); p[1] = (u8)v; }
static void put32(u8 *p, u32 v) { p[0] = (u8)(v >> 24); p[1] = (u8)(v >> 16); p[2] = (u8)(v >> 8); p[3] = (u8)v; }
static void err(const char *s) { u32 i = 0; while (s[i] && i < 95) { R.error[i] = s[i]; i++; } R.error[i] = 0; }
static u64 lock(void) { u64 f; __asm__ volatile("pushfq;popq %0;cli" : "=r"(f) :: "memory"); return f; }
static void unlock(u64 f) { __asm__ volatile("pushq %0;popfq" :: "r"(f) : "memory", "cc"); }

/* ---------------- TCP (web5/net/tcpx.h) ---------------- */
#define TX_FIN 1u
#define TX_SYN 2u
#define TX_RST 4u
#define TX_PSH 8u
#define TX_ACK 16u
#define TCPX_MSS 1460u
#define TCPX_RTO 30u
#define TCPX_RTO_MAX 400u
#define TCPX_TRIES 10u
#define TCPX_RWIN (44u * TCPX_MSS)   /* 2026-12-15: 64 KiB (was 11 KiB: over Wi-Fi, 30 ms each way, at most ~390 KB/s per connection) */
#define TCPX_WS 4u
#define TCPX_OOO 16u
enum {X_IDLE, X_ARP, X_SYN, X_EST, X_CLOSING, X_CLOSED, X_FAIL, X_SYNR};   /* X_SYNR: came in, SYN+ACK sent */
enum {XE_NONE = 0, XE_CARD = 2, XE_REFUSED = 3, XE_RESET = 4, XE_SYN = 5, XE_LOST = 6, XE_ARP = 7};
struct Tcpx {
	u64 timer, last_rx, una, nxt, top, tail, rcv, cons, edge;
	u64 segs_in, segs_out, retx, bad, dropped;
	u8 *low, *rxr, *txr;
	u32 ip, hop, port, lport, iss, irs, state, error, tries, rto, peer_ws, ws_on, mss, wnd, dupacks;
	u32 fin_req, fin_out, fin_sent, fin_acked, fin_got, need_ack, probe, inq;   /* inq: came in, not taken yet */
	u16 ipid; u8 mac[6];
	u32 nooo, fin_on; u64 fin_at; struct { u64 a, b; } ooo[TCPX_OOO];   /* pieces that came ahead of a lost one, already in their place in rxr */
};
static struct Tcpx S[RED_SOCKETS];
static struct Tcpx *TCPX;
#define TCPX_RX (TCPX->rxr)
#define TCPX_TX (TCPX->txr)
/* 2026-12-08 (security review): sequence numbers, ports and DNS ids from RDRAND; the clock only if it fails. */
static u32 tcpx_rnd(void) {
	if (cpu_rdrand()) for (u32 i = 0; i < 32; i++) { u32 v; u8 ok; __asm__ volatile("rdrand %0; setc %1" : "=r"(v), "=qm"(ok) :: "cc"); if (ok) return v; }
	u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); return lo ^ (hi * 0x9e3779b9u);
}
static u32 tcpx_fold(u64 s) { while (s >> 16) s = (s & 0xffff) + (s >> 16); return (u32)s; }
static u64 tcpx_sum(u64 s, const u8 *p, u32 n) { while (n >= 2) { s += (u32)p[0] << 8 | p[1]; p += 2; n -= 2; } if (n) s += (u32)p[0] << 8; return s; }
static u16 tcpx_tcpsum(u32 src, u32 dst, const u8 *t, u32 n) { u64 s = (src >> 16) + (src & 0xffff) + (dst >> 16) + (dst & 0xffff) + 6 + n; return (u16)~tcpx_fold(tcpx_sum(s, t, n)); }
static void tcpx_fail(u32 e) { struct Tcpx *c = TCPX; if (c->state != X_FAIL) { c->error = e; c->state = X_FAIL; } }
static u32 tcpx_ackno(void) { struct Tcpx *c = TCPX; return c->irs + 1 + (u32)c->rcv + c->fin_got; }
static u64 tcpx_offer(void) { struct Tcpx *c = TCPX; u64 room = c->cons + RX_BYTES - c->rcv; return room > TCPX_RWIN ? TCPX_RWIN : room; }
static int tcpx_seg(u8 flags, u32 seq, u64 at, u32 n) {
	struct Tcpx *c = TCPX; u8 *f = c->low; for (u32 i = 0; i < 14 + 20 + 20 + 12; i++) f[i] = 0;
	for (u32 i = 0; i < 6; i++) { f[i] = c->mac[i]; f[6 + i] = T->mac[i]; } f[12] = 8; f[13] = 0;
	u8 *t = f + 34, *o = t + 20; u32 hl = 20;
	if (flags & TX_SYN) { o[0] = 2; o[1] = 4; put16(o + 2, TCPX_MSS); hl = 24; if (!(flags & TX_ACK) || c->ws_on) { o[4] = 1; o[5] = 3; o[6] = 3; o[7] = TCPX_WS; hl = 28; } }   /* the answer to a SYN scales only if the caller did */
	u32 adv = 65535;
	if (!(flags & TX_SYN)) { u32 ws = c->ws_on ? TCPX_WS : 0; u64 w = tcpx_offer() >> ws; adv = w > 65535 ? 65535 : (u32)w; c->edge = c->rcv + ((u64)adv << ws); }
	put16(t, (u16)c->lport); put16(t + 2, (u16)c->port); put32(t + 4, seq); put32(t + 8, flags & TX_ACK ? tcpx_ackno() : 0); t[12] = (u8)((hl / 4) << 4); t[13] = flags; put16(t + 14, (u16)adv);
	for (u32 i = 0; i < n; i++) t[hl + i] = TCPX_TX[(at + i) & (TX_BYTES - 1)];
	u8 *ip = f + 14; ip[0] = 0x45; put16(ip + 2, (u16)(20 + hl + n)); put16(ip + 4, ++c->ipid); put16(ip + 6, 0x4000); ip[8] = 64; ip[9] = 6; put32(ip + 12, MY_IP); put32(ip + 16, c->ip);
	put16(ip + 10, (u16)~tcpx_fold(tcpx_sum(0, ip, 20))); put16(t + 16, tcpx_tcpsum(MY_IP, c->ip, t, hl + n));
	int ok = T->enviar(f, 14 + 20 + hl + n); if (ok) c->segs_out++;
	if (flags & TX_ACK) c->need_ack = 0;
	return ok;
}
static u32 tcpx_sndseq(void) { struct Tcpx *c = TCPX; return c->iss + 1 + (u32)c->nxt + (c->fin_out && c->nxt == c->tail ? 1u : 0u); }
static void tcpx_ack(void) { tcpx_seg(TX_ACK, tcpx_sndseq(), 0, 0); }
static void tcpx_options(const u8 *t, u32 hl, u32 *mss, u32 *ws) {
	for (u32 i = 20; i < hl;) { u8 k = t[i]; if (!k) break; if (k == 1) { i++; continue; } if (i + 1 >= hl || t[i + 1] < 2 || i + t[i + 1] > hl) break;
		if (k == 2 && t[i + 1] == 4) *mss = be16(t + i + 2); if (k == 3 && t[i + 1] == 3) *ws = t[i + 2] + 1u; i += t[i + 1]; }
}
/* 2026-12-20: what comes after a lost segment is kept (it was thrown away: 6 losses made the server send 147 segments
 * again), and each one is answered at once, so that the server sees the loss (3 equal ACKs) instead of waiting
 * for its timer. A piece [a, b) joins those it touches; with no room in the list it is dropped, as before. */
static void tcpx_ahead(u64 a, u64 b) {
	struct Tcpx *c = TCPX; u32 k = 0;
	for (u32 i = 0; i < c->nooo; i++) {
		if (c->ooo[i].a <= b && a <= c->ooo[i].b) { if (c->ooo[i].a < a) a = c->ooo[i].a; if (c->ooo[i].b > b) b = c->ooo[i].b; }
		else c->ooo[k++] = c->ooo[i];
	}
	if (k < TCPX_OOO) { c->ooo[k].a = a; c->ooo[k].b = b; k++; } else c->dropped++;
	c->nooo = k;
}
/* The pieces that follow on from what has just come in order. */
static void tcpx_join(void) {
	struct Tcpx *c = TCPX;
	for (u32 i = 0; i < c->nooo;) if (c->ooo[i].a <= c->rcv) { if (c->ooo[i].b > c->rcv) c->rcv = c->ooo[i].b; c->ooo[i] = c->ooo[--c->nooo]; i = 0; } else i++;
}
static void tcpx_in(const u8 *t, u32 n) {
	struct Tcpx *c = TCPX; u32 hl = (u32)(t[12] >> 4) * 4;
	if (hl < 20 || hl > n || tcpx_tcpsum(c->ip, MY_IP, t, n)) { c->bad++; return; }
	u8 fl = t[13]; u32 seq = be32(t + 4), ack = be32(t + 8), win = be16(t + 14), size = n - hl; c->segs_in++; c->last_rx = clock10();
	if (c->state == X_SYN) {
		if (fl & TX_RST) { if ((fl & TX_ACK) && ack == c->iss + 1) tcpx_fail(XE_REFUSED); return; }
		if ((fl & (TX_SYN | TX_ACK)) != (TX_SYN | TX_ACK) || ack != c->iss + 1) return;
		u32 mss = 536, ws = 0; tcpx_options(t, hl, &mss, &ws);
		c->mss = mss < TCPX_MSS ? mss : TCPX_MSS; if (c->mss < 64) c->mss = 64;
		c->ws_on = ws ? 1 : 0; c->peer_ws = ws ? (ws - 1 > 14 ? 14 : ws - 1) : 0;
		c->irs = seq; c->wnd = win; c->state = X_EST; c->need_ack = 1; c->tries = 0; c->rto = TCPX_RTO; c->timer = 0; return;
	}
	if (c->state == X_SYNR) {                                       /* a connection coming in (2026-12-12) */
		if (fl & TX_RST) { c->state = X_IDLE; return; }
		if (fl & TX_SYN) { c->timer = 0; return; }                  /* our SYN+ACK was lost: again at the next tick */
		if (!(fl & TX_ACK) || ack != c->iss + 1) return;
		c->wnd = win << c->peer_ws; c->state = X_EST; c->inq = 1; c->tries = 0; c->rto = TCPX_RTO; c->timer = 0;
	}
	if (c->state != X_EST && c->state != X_CLOSING) return;
	int32_t off = (int32_t)(seq - (c->irs + 1 + (u32)c->rcv));
	/* RFC 5961: a reset counts only with the exact sequence number; one merely inside the window gets an ACK back
	 * (the real peer then resets with the right number, a blind attacker cannot). */
	if (fl & TX_RST) { if (off == 0) tcpx_fail(XE_RESET); else if (off > 0 && (u64)off < RX_BYTES) c->need_ack = 1; return; }
	if (fl & TX_SYN) { c->need_ack = 1; return; }
	if (fl & TX_ACK) {
		int32_t d = (int32_t)(ack - (c->iss + 1 + (u32)c->una)); u64 lim = c->top - c->una + (c->fin_sent ? 1u : 0u);
		u32 w = win << c->peer_ws;
		if (d > 0 && (u64)d <= lim) {
			c->una += (u64)d; if (c->una > c->tail) { c->una = c->tail; c->fin_acked = 1; }
			if (c->nxt < c->una) c->nxt = c->una;
			c->tries = 0; c->rto = TCPX_RTO; c->timer = 0; c->dupacks = 0; c->probe = 0; c->wnd = w;
		} else if (d == 0) {
			if (!size && !(fl & TX_FIN) && w == c->wnd && c->una < c->top) { if (++c->dupacks == 3) { c->nxt = c->una; c->fin_out = 0; c->retx++; } }
			c->wnd = w;
		}
	}
	if (size) {
		if (off > 0) {
			u64 at = c->rcv + (u64)off;
			if (at + size > c->cons + RX_BYTES) c->dropped++;
			else { for (u32 i = 0; i < size; i++) TCPX_RX[(at + i) & (RX_BYTES - 1)] = t[hl + i]; tcpx_ahead(at, at + size); }
			tcpx_ack();
		}
		else {
			u32 skip = (u32)-off;
			if (skip >= size) c->need_ack = 1;
			else { u64 room = c->cons + RX_BYTES - c->rcv; u32 k = size - skip; if (k > room) { k = (u32)room; c->dropped++; }
				for (u32 i = 0; i < k; i++) TCPX_RX[(c->rcv + i) & (RX_BYTES - 1)] = t[hl + skip + i];
				c->rcv += k; c->need_ack = 1; if (c->nooo) { tcpx_join(); tcpx_ack(); } }
		}
	}
	if ((fl & TX_FIN) && !c->fin_got && seq + size - (c->irs + 1 + (u32)c->rcv) <= RX_BYTES) { c->fin_on = 1; c->fin_at = (u64)(seq + size - (c->irs + 1)); }
	if (c->fin_on && !c->fin_got && (u32)c->rcv == (u32)c->fin_at) { c->fin_got = 1; c->need_ack = 1; }
}
static void tcpx_pump(void) {
	struct Tcpx *c = TCPX; u64 right = c->una + c->wnd;
	if (c->probe && right <= c->nxt && c->nxt < c->tail) right = c->nxt + 1;
	while (c->nxt < c->tail && c->nxt < right) {
		u64 k = c->tail - c->nxt; if (k > c->mss) k = c->mss; if (k > right - c->nxt) k = right - c->nxt;
		if (!tcpx_seg(TX_ACK | TX_PSH, c->iss + 1 + (u32)c->nxt, c->nxt, (u32)k)) break;
		c->nxt += k; if (c->nxt > c->top) c->top = c->nxt;
	}
	c->probe = 0;
	if (c->fin_req && !c->fin_out && c->nxt == c->tail) { if (tcpx_seg(TX_FIN | TX_ACK, c->iss + 1 + (u32)c->tail, 0, 0)) { c->fin_out = c->fin_sent = 1; } }
}

/* ---------------- ARP ---------------- */
struct ArpE { u32 ip; u8 mac[6]; u64 until; };
static struct ArpE arp[8];
static u32 arp_next;
static u8 *arp_buf, *dns_buf;
static int arp_find(u32 ip, u8 *mac) {
	u64 now = clock10();
	for (u32 i = 0; i < 8; i++) if (arp[i].ip == ip && arp[i].until > now) { for (u32 j = 0; j < 6; j++) mac[j] = arp[i].mac[j]; return 1; }
	return 0;
}
/* 2026-12-08 (security review, ARP spoofing): only answers to a question of ours are learnt (asked in the last 3 s,
 * addressed to us), and an address already known keeps its card until it expires: a stranger's unsolicited reply
 * or a second, later answer cannot take the router's place. */
static u32 asked_ip[4]; static u64 asked_until[4]; static u32 asked_next;
static void arp_ask(u32 ip) { u32 j = asked_next++ % 4; asked_ip[j] = ip; asked_until[j] = clock10() + 300; }
static int arp_asked(u32 ip) { u64 now = clock10(); for (u32 i = 0; i < 4; i++) if (asked_ip[i] == ip && asked_until[i] > now) return 1; return 0; }
static void arp_learn(u32 ip, const u8 *mac) {
	u64 now = clock10();
	for (u32 i = 0; i < 8; i++) if (arp[i].ip == ip) { if (arp[i].until > now) return; for (u32 j = 0; j < 6; j++) arp[i].mac[j] = mac[j]; arp[i].until = now + 6000; return; }
	u32 j = arp_next++ % 8; arp[j].ip = ip; for (u32 k = 0; k < 6; k++) arp[j].mac[k] = mac[k]; arp[j].until = clock10() + 6000;
}
static void arp_frame(u8 *f, u32 op, const u8 *to_mac, u32 to_ip) {
	for (u32 i = 0; i < 60; i++) f[i] = 0;
	for (u32 i = 0; i < 6; i++) { f[i] = op == 1 ? 0xff : to_mac[i]; f[6 + i] = T->mac[i]; f[22 + i] = T->mac[i]; if (op == 2) f[32 + i] = to_mac[i]; }
	f[12] = 8; f[13] = 6; f[15] = 1; f[16] = 8; f[18] = 6; f[19] = 4; f[21] = (u8)op; put32(f + 28, MY_IP); put32(f + 38, to_ip);
}
static u32 hop_for(u32 ip) { return (ip & MY_MASK) == (MY_IP & MY_MASK) ? ip : MY_GW; }

/* ---------------- DNS (as WEB.MOD) ---------------- */
static volatile u32 dns_id, dns_port, dns_ip, dns_done;
/* 2026-12-08 (security review): the answer must repeat our question (name, type, class), not only id and port. */
static u8 dns_q[310]; static u32 dns_qn;
static u8 low_ascii(u8 c) { return c >= 'A' && c <= 'Z' ? (u8)(c + 32) : c; }
static int dns_skip(const u8 *p, u32 n, u32 *at) {
	for (u32 hops = 0; hops < 128; hops++) { if (*at >= n) return 0; u8 l = p[*at]; if (!l) { (*at)++; return 1; } if ((l & 0xc0) == 0xc0) { *at += 2; return *at <= n; } if (l & 0xc0) return 0; *at += 1u + l; }
	return 0;
}
static void dns_in(const u8 *p, u32 n) {
	if (n < 12 || be16(p) != dns_id || !(p[2] & 0x80)) return;
	u32 qd = be16(p + 4), an = be16(p + 6), at = 12;
	if (qd != 1 || !dns_qn || 12 + dns_qn > n) return;
	for (u32 i = 0; i < dns_qn; i++) if (low_ascii(p[12 + i]) != low_ascii(dns_q[i])) return;
	if ((p[3] & 15) != 0) { dns_ip = 0; dns_done = 1; return; }
	at = 12 + dns_qn;
	for (u32 i = 0; i < an && i < 32; i++) {
		if (!dns_skip(p, n, &at) || at + 10 > n) break;
		u32 type = be16(p + at), cls = be16(p + at + 2), len = be16(p + at + 8); at += 10;
		if (at + len > n) break;
		if (type == 1 && cls == 1 && len == 4) { u32 ip = be32(p + at); if (ip && ip != 0xffffffffu) { dns_ip = ip; dns_done = 1; return; } }
		at += len;
	}
	dns_ip = 0; dns_done = 1;
}

/* ---------------- Who tried to come in (PUERTOS.MOD shows it) ---------------- */
static struct RedVisto vistos[RED_VISTOS];
static void seen(u32 ip, u32 proto, u32 port) {
	u64 now = K->ticks(); u32 old = 0;
	R.vistos_total++;
	for (u32 i = 0; i < RED_VISTOS; i++) {
		struct RedVisto *v = &vistos[i];
		if (v->ip == ip && v->proto == proto && v->port == port) { v->count++; v->last = now; return; }
		if (!v->ip) { old = i; break; }
		if (v->last < vistos[old].last) old = i;
	}
	struct RedVisto *v = &vistos[old];
	v->ip = 0; v->proto = (u8)proto; v->port = (u16)port; v->count = 1; v->first = v->last = now; v->ip = ip;
}

/* ---------------- Frames in (from the card's receiver, in the clock interrupt) ---------------- */
static void incoming(const u8 *f, u32 src, const u8 *t, u32 n);
static void dhcp_in(const u8 *f, u32 len);
static volatile u32 dhcp_on;
static void red_rx(const u8 *f, u32 len) {
	if (len >= 42 && f[12] == 8 && f[13] == 6) {
		u32 op = be16(f + 20), spa = be32(f + 28), tpa = be32(f + 38);
		int to_us = 1; for (u32 i = 0; i < 6; i++) if (f[i] != T->mac[i]) to_us = 0;
		if (spa && op == 2 && tpa == MY_IP && to_us && arp_asked(spa)) arp_learn(spa, f + 22);
		if (op == 1 && tpa == MY_IP) { arp_frame(arp_buf, 2, f + 22, spa); T->enviar(arp_buf, 60); }   /* who has .200? we do */
		return;
	}
	if (len < 34 || f[12] != 8 || f[13] != 0 || (f[14] & 0xf0) != 0x40 || (be16(f + 20) & 0x3fff)) return;
	if (dhcp_on && f[23] == 17 && f[14] == 0x45 && len >= 42 + 240 && be16(f + 34) == 67 && be16(f + 36) == 68) { dhcp_in(f + 42, len - 42); return; }
	u32 ihl = (u32)(f[14] & 15) * 4, tot = be16(f + 16), src = be32(f + 26), dst = be32(f + 30);
	if (ihl < 20 || tot < ihl + 8 || tot > len - 14 || dst != MY_IP || tcpx_fold(tcpx_sum(0, f + 14, ihl)) != 0xffff) return;
	const u8 *t = f + 14 + ihl; u32 n = tot - ihl;
	if (f[23] == 6 && n >= 20 && (t[13] & (TX_SYN | TX_ACK)) == TX_SYN) seen(src, 6, be16(t + 2));
	else if (f[23] == 17 && n >= 8 && !(src == MY_DNS && be16(t) == 53)) seen(src, 17, be16(t + 2));
	else if (f[23] == 1 && n >= 8 && t[0] == 8) seen(src, 1, 0);
	if (f[23] == 6 && n >= 20) {
		u32 sp = be16(t), dp = be16(t + 2);
		for (u32 i = 0; i < RED_SOCKETS; i++) { struct Tcpx *c = &S[i]; if (c->state != X_IDLE && c->lport == dp && c->port == sp && c->ip == src) { if (ihl == 20) { TCPX = c; tcpx_in(t, n); } return; } }
		{ void (*h)(u32, const u8 *, u32) = R.tcp; if (h) h(src, t, n); }   /* version 5: TRAZA.MOD's port probes */
		if (ihl == 20 && (t[13] & (TX_SYN | TX_ACK | TX_RST)) == TX_SYN) incoming(f, src, t, n);
		return;
	}
	if (f[23] == 1 && n >= 8) { void (*h)(u32, const u8 *, u32) = R.icmp; if (h) h(src, t, n); return; }
	if (f[23] == 17 && n >= 8 && src == MY_DNS && be16(t) == 53 && be16(t + 2) == dns_port) dns_in(t + 8, n - 8);
}

/* ---------------- Listening (version 4, 2026-12-12) ---------------- */
static volatile u32 lports[RED_PUERTOS];
/* A SYN for a port we listen on: a free connection takes it and answers SYN+ACK (from step, at the next tick).
 * Replies go straight to the sender's MAC (the router's, or the neighbour's), so no ARP is needed. */
static void incoming(const u8 *f, u32 src, const u8 *t, u32 n) {
	u32 dp = be16(t + 2), ok = 0, hl = (u32)(t[12] >> 4) * 4;
	for (u32 k = 0; k < RED_PUERTOS; k++) if (lports[k] == dp) ok = 1;
	if (!ok || hl < 20 || hl > n || tcpx_tcpsum(src, MY_IP, t, n)) return;
	u32 waiting = 0; for (u32 i = 0; i < RED_SOCKETS; i++) if (S[i].state != X_IDLE && S[i].lport == dp && (S[i].state == X_SYNR || S[i].inq)) waiting++;
	if (waiting >= 4) return;                                       /* a backlog of 4; the caller tries again */
	int id = -1; for (u32 i = 0; i < RED_SOCKETS; i++) if (S[i].state == X_IDLE) { id = (int)i; break; }
	if (id < 0) return;
	struct Tcpx *c = &S[id];
	u8 *low = c->low, *rxr = c->rxr, *txr = c->txr;
	{ u8 *z = (u8 *)c; for (u32 i = 0; i < sizeof(*c); i++) z[i] = 0; }
	c->low = low; c->rxr = rxr; c->txr = txr;
	u32 mss = 536, ws = 0; tcpx_options(t, hl, &mss, &ws);
	c->mss = mss < TCPX_MSS ? mss : TCPX_MSS; if (c->mss < 64) c->mss = 64;
	c->ws_on = ws ? 1 : 0; c->peer_ws = ws ? (ws - 1 > 14 ? 14 : ws - 1) : 0;
	c->ip = src; c->port = be16(t); c->lport = dp; c->irs = be32(t + 4); c->iss = tcpx_rnd(); c->rto = TCPX_RTO;
	for (u32 i = 0; i < 6; i++) c->mac[i] = f[6 + i];
	c->hop = hop_for(src); c->last_rx = clock10(); c->tries = 0; c->timer = 0; c->state = X_SYNR;
}
static int s_escuchar(u32 port) {
	if (!port || port > 65535) return -1;
	for (u32 k = 0; k < RED_PUERTOS; k++) if (lports[k] == port) return 0;
	for (u32 k = 0; k < RED_PUERTOS; k++) if (!lports[k]) { lports[k] = port; return 0; }
	err("Ya se escucha en todos los puertos"); return -1;
}
static int s_aceptar(u32 port, int tomar, u32 *ip, u32 *rport) {
	u64 f = lock(); int r = -1;
	for (u32 i = 0; i < RED_SOCKETS; i++) { struct Tcpx *c = &S[i]; if (c->inq && c->lport == port && c->state != X_IDLE) { if (tomar) { c->inq = 0; if (ip) *ip = c->ip; if (rport) *rport = c->port; } r = (int)i; break; } }
	unlock(f); return r;
}
static void s_cerrar(int s);
static void s_dejar(u32 port) {
	for (u32 k = 0; k < RED_PUERTOS; k++) if (lports[k] == port) lports[k] = 0;
	for (u32 i = 0; i < RED_SOCKETS; i++) {
		struct Tcpx *c = &S[i];
		if (c->lport != port || c->state == X_IDLE) continue;
		if (c->state == X_SYNR) { u64 f = lock(); c->state = X_IDLE; unlock(f); } else if (c->inq) { c->inq = 0; s_cerrar((int)i); }
	}
}

/* ---------------- Each connection, every 10 ms (clock interrupt) ---------------- */
static void step(struct Tcpx *c, u64 now) {
	TCPX = c;
	if (c->state == X_ARP) {
		if (arp_find(c->hop, c->mac)) { c->state = X_SYN; c->timer = now + 100; c->tries = 1; tcpx_seg(TX_SYN, c->iss, 0, 0); }
		else if (now >= c->timer) { if (c->tries >= 3) { tcpx_fail(XE_ARP); return; } c->tries++; c->timer = now + 100; arp_ask(c->hop); arp_frame(c->low, 1, c->mac, c->hop); T->enviar(c->low, 60); }
		return;
	}
	if (c->state == X_SYNR) { if (now >= c->timer) { if (c->tries >= 5) { c->state = X_IDLE; return; } c->tries++; c->timer = now + 100 * c->tries; tcpx_seg(TX_SYN | TX_ACK, c->iss, 0, 0); } return; }
	if (c->state == X_SYN) { if (now >= c->timer) { if (c->tries >= 5) { tcpx_fail(XE_SYN); return; } c->tries++; c->timer = now + 100 * c->tries; tcpx_seg(TX_SYN, c->iss, 0, 0); } return; }
	if (c->state != X_EST && c->state != X_CLOSING) return;
	tcpx_pump();
	int flight = c->una < c->tail || (c->fin_sent && !c->fin_acked);
	if (!flight) c->timer = 0;
	else if (!c->timer) c->timer = now + c->rto;
	else if (now >= c->timer) {
		if (!c->wnd && c->una < c->tail) { c->probe = 1; if (now - c->last_rx > 6000) { tcpx_fail(XE_LOST); return; } }
		else if (++c->tries > TCPX_TRIES) { tcpx_fail(XE_LOST); return; }
		c->rto = c->rto * 2 > TCPX_RTO_MAX ? TCPX_RTO_MAX : c->rto * 2; c->timer = now + c->rto; c->nxt = c->una; c->fin_out = 0; c->retx++;
		tcpx_pump();
	}
	if (c->need_ack) tcpx_ack();
	if (c->state == X_CLOSING && c->fin_acked && c->fin_got) c->state = X_CLOSED;
}
/* The Wi-Fi (2026-11-23, the HP's cable was broken): WIFI.MOD publishes its own card as "wifi.tarjeta". While it is
 * connected (state 2) the frames go through it; when it is not, back to the cable card, if there is one. */
static struct Tarjeta *T_cable;
static void pick_card(void) {
	struct Tarjeta *w = (struct Tarjeta *)K->find("wifi.tarjeta");
	if (w && (w->magic != TARJETA_MAGIC || !w->recibir)) w = 0;
	if (w && w->state == 2 && T != w) { w->recibir(red_rx); T = w; }
	else if (T && T != T_cable && (!w || w->state != 2) && T_cable) T = T_cable;
}
/* ---------------- DHCP (2026-12-18, only with the pack entry RED.DHCP: other PCs) ---------------- */
static u8 *dhcp_buf; static u32 dhcp_xid; static volatile u32 dhcp_type, dhcp_ip, dhcp_srv, dhcp_mask, dhcp_gw, dhcp_dns, dhcp_secs;
static void dhcp_in(const u8 *p, u32 n) {                        /* in the clock interrupt */
	if (p[0] != 2 || be32(p + 4) != dhcp_xid || be32(p + 236) != 0x63825363u) return;
	for (u32 i = 0; i < 6; i++) if (p[28 + i] != T->mac[i]) return;
	u32 type = 0, srv = 0, mask = 0xFFFFFF00u, gw = 0, dns = 0, secs = 3600;
	for (u32 i = 240; i < n && p[i] != 255;) {
		if (!p[i]) { i++; continue; }
		if (i + 2 > n || i + 2 + p[i + 1] > n) break;
		const u8 *v = p + i + 2; u32 l = p[i + 1];
		if (p[i] == 53 && l) type = v[0];
		if (l >= 4) { if (p[i] == 1) mask = be32(v); if (p[i] == 3) gw = be32(v); if (p[i] == 6) dns = be32(v); if (p[i] == 54) srv = be32(v); if (p[i] == 51) secs = be32(v); }
		i += 2 + l;
	}
	if (type != 2 && type != 5 && type != 6) return;
	if (type != 6) { dhcp_ip = be32(p + 16); dhcp_srv = srv; dhcp_mask = mask; dhcp_gw = gw; dhcp_dns = dns ? dns : gw; dhcp_secs = secs; }
	dhcp_type = type;
}
static void dhcp_send(u32 type, u32 ip, u32 srv) {
	u8 *f = dhcp_buf; for (u32 i = 0; i < 342; i++) f[i] = 0;
	for (u32 i = 0; i < 6; i++) { f[i] = 0xff; f[6 + i] = T->mac[i]; f[42 + 28 + i] = T->mac[i]; }
	f[12] = 8; f[14] = 0x45; put16(f + 16, 328); f[22] = 64; f[23] = 17; put32(f + 30, 0xffffffffu); put16(f + 24, (u16)~tcpx_fold(tcpx_sum(0, f + 14, 20)));
	put16(f + 34, 68); put16(f + 36, 67); put16(f + 38, 308);
	u8 *p = f + 42; p[0] = 1; p[1] = 1; p[2] = 6; put32(p + 4, dhcp_xid); p[10] = 0x80; put32(p + 236, 0x63825363u);
	u8 *o = p + 240; *o++ = 53; *o++ = 1; *o++ = (u8)type;
	if (type == 3) { *o++ = 50; *o++ = 4; put32(o, ip); o += 4; *o++ = 54; *o++ = 4; put32(o, srv); o += 4; }
	*o++ = 55; *o++ = 4; *o++ = 1; *o++ = 3; *o++ = 6; *o++ = 51; *o = 255;
	T->enviar(f, 342);
}
static int dhcp_wait(u32 type, u32 ms) { u64 t = K->ticks(); while (K->ticks() - t < ms) { if (dhcp_type == type) return 1; if (dhcp_type == 6) return 0; K->dormir(20); } return 0; }
static volatile u32 dhcp_ok;
static int dhcp_ask(void) {
	dhcp_xid = tcpx_rnd(); dhcp_type = 0; dhcp_send(1, 0, 0); if (!dhcp_wait(2, 2000)) return 0;
	u32 ip = dhcp_ip, srv = dhcp_srv; dhcp_type = 0; dhcp_send(3, ip, srv); if (!dhcp_wait(5, 2000) || !dhcp_ip) return 0;
	u64 f = lock();
	if (R.ip != dhcp_ip || R.gateway != dhcp_gw) for (u32 i = 0; i < 8; i++) arp[i].until = 0;
	R.ip = dhcp_ip; R.mask = dhcp_mask; R.gateway = dhcp_gw; R.dns = dhcp_dns; unlock(f);
	dhcp_ok = 1; return 1;
}
static int in_pack(const char *name);
/* The clock from the Internet (2026-12-22), once: PONHORA.MOD, only in the image for other PCs. */
static void hora_task(void *arg) { (void)arg; K->run("ponhora", "auto"); }
/* Asks when the link comes up or the card changes (cable, Wi-Fi), and again at half the time given. */
static void dhcp_task(void *arg) {
	(void)arg; struct Tarjeta *last = 0; u32 wait = 1000, clock_set = !in_pack("PONHORA.MOD");
	for (;;) {
		while (!(T && T->state == 2 && T->link)) { last = 0; K->dormir(200); }
		if (!dhcp_ask()) { K->dormir(wait); if (wait < 16000) wait *= 2; continue; }
		if (!clock_set) { clock_set = 1; K->tarea(hora_task, 0, 16); }
		last = T; wait = 1000; u64 t = K->ticks(), half = dhcp_secs > 0x100000 ? 0x20000000ull : dhcp_secs < 120 ? 60000 : dhcp_secs * 500ull;
		while (K->ticks() - t < half && T == last && T->state == 2 && T->link) K->dormir(500);
	}
}
static int in_pack(const char *name) {
	const struct BootInfo *b = K->boot_info(); const u8 *p = (const u8 *)b->pack; if (!p) return 0;
	for (u32 i = 0; i < *(const u32 *)(p + 16); i++) { const u8 *e = p + 64 + i * 20; u32 k = 0; while (name[k] && e[k] == name[k]) k++; if (!name[k] && !e[k]) return 1; }
	return 0;
}
static void red_tick(void) { pick_card(); u64 now = clock10(); for (u32 i = 0; i < RED_SOCKETS; i++) if (S[i].state != X_IDLE) step(&S[i], now); }

/* ---------------- The service (the caller's side; interrupts on) ---------------- */
static int wait_ms(u64 ms, volatile u32 *done) { u64 t = K->ticks(); while (!*done && K->ticks() - t < ms) K->dormir(1); return *done != 0; }
static int arp_wait(u32 ip, u8 *mac) {
	for (u32 tries = 0; tries < 3; tries++) {
		if (arp_find(ip, mac)) return 1;
		u64 f = lock(); arp_ask(ip); arp_frame(dns_buf, 1, mac, ip); unlock(f); T->enviar(dns_buf, 60);
		u64 t = K->ticks(); while (K->ticks() - t < 1000) { if (arp_find(ip, mac)) return 1; K->dormir(1); }
	}
	return 0;
}
static u32 parse_ip(const char *s) {
	u32 v = 0;
	for (u32 part = 0; part < 4; part++) {
		u32 n = 0, d = 0; while (*s >= '0' && *s <= '9') { n = n * 10 + (u32)(*s++ - '0'); d++; }
		if (!d || n > 255 || (part < 3 && *s++ != '.')) return 0;
		v = v << 8 | n;
	}
	return *s ? 0 : v;
}
/* The automatic repair (user, 2026-11-14: "la red se autoarregla"; on the HP after a restart the card kept running
 * and received nothing, RX=0): the router did not answer and not one frame came in meanwhile, so the card is
 * started again (TARJETA.MOD's reiniciar, PHY power cycle) and asked once more. Once a minute at most. */
static u64 repaired_at;
static int card_repair(u64 rx0) {
	/* 2026-11-21: also when frames come in but the router's answer does not (the HP after the day's restarts). */
	(void)rx0; if (!T->reiniciar) return 0;
	u64 now = K->ticks();
	if (repaired_at && now - repaired_at < 60000) return 0;
	repaired_at = now ? now : 1;
	return T->reiniciar() && T->state == 2;
}
/* The cable without link and the Wi-Fi still connecting (just after starting): its turn is waited, 20 s at most. */
static void wait_wifi(void) {
	struct Tarjeta *w = (struct Tarjeta *)K->find("wifi.tarjeta");
	if (!w || w->magic != TARJETA_MAGIC || T == w || (T && T->state == 2 && T->link)) return;
	u64 t = K->ticks();
	while (w->state != 2 && w->state != 4 && K->ticks() - t < 20000) K->dormir(1);
	u64 f = lock(); pick_card(); unlock(f);
}
static u32 s_resolver(const char *name) {
	wait_wifi();
	u32 ip = parse_ip(name);
	if (ip) return ip;
	u8 mac[6];
	u64 rx0 = T->rx;
	if (!arp_wait(hop_for(MY_DNS), mac) && !(card_repair(rx0) && arp_wait(hop_for(MY_DNS), mac))) { err("El router no contesta (ARP)"); return 0; }
	for (u32 tries = 0; tries < 4; tries++) {
		u8 *f = dns_buf, *q = f + 42; u32 n = 12;
		u64 fl = lock();
		dns_done = 0; dns_ip = 0; dns_id = tcpx_rnd() & 0xffff; dns_port = 50000 + (tcpx_rnd() % 10000);
		for (u32 i = 0; i < 12; i++) q[i] = 0;
		put16(q, (u16)dns_id); q[2] = 1; q[5] = 1;
		const char *s = name;
		while (*s && n < 300) { u32 l = 0; while (s[l] && s[l] != '.') l++; if (!l || l > 63) { unlock(fl); err("Nombre no valido"); return 0; } q[n++] = (u8)l; for (u32 i = 0; i < l; i++) q[n++] = (u8)s[i]; s += l; if (*s) s++; }
		q[n++] = 0; q[n++] = 0; q[n++] = 1; q[n++] = 0; q[n++] = 1;
		dns_qn = n - 12; for (u32 i = 0; i < dns_qn; i++) dns_q[i] = q[12 + i];
		for (u32 i = 0; i < 6; i++) { f[i] = mac[i]; f[6 + i] = T->mac[i]; } f[12] = 8; f[13] = 0;
		u8 *ip4 = f + 14, *u = f + 34; for (u32 i = 0; i < 20; i++) ip4[i] = 0;
		ip4[0] = 0x45; put16(ip4 + 2, (u16)(28 + n)); put16(ip4 + 4, (u16)(dns_id ^ 0x5a5a)); ip4[8] = 64; ip4[9] = 17; put32(ip4 + 12, MY_IP); put32(ip4 + 16, MY_DNS);
		put16(ip4 + 10, (u16)~tcpx_fold(tcpx_sum(0, ip4, 20))); put16(u, (u16)dns_port); put16(u + 2, 53); put16(u + 4, (u16)(8 + n)); put16(u + 6, 0);
		unlock(fl);
		T->enviar(f, 42 + n);
		if (wait_ms(1500, &dns_done)) { if (dns_ip) return dns_ip; err("Ese nombre no existe (DNS)"); return 0; }
	}
	err("El servidor de nombres no contesta (DNS)");
	return 0;
}
static int s_conectar(const char *host, u32 port) {
	wait_wifi();
	if (!T || T->state != 2) { err("La tarjeta de red no esta lista"); return -1; }
	u32 ip = s_resolver(host);
	if (!ip) return -1;
	u64 rx0 = T->rx;
	/* 2026-11-21: the repair also here (the service calls an address straight, without the resolver's ARP). */
	for (u32 attempt = 0;; attempt++) {
	int id = -1;
	u64 f = lock();
	for (u32 i = 0; i < RED_SOCKETS; i++) if (S[i].state == X_IDLE) { id = (int)i; break; }
	if (id < 0) { unlock(f); err("Ya estan abiertas todas las conexiones"); return -1; }
	struct Tcpx *c = &S[id];
	u8 *low = c->low, *rxr = c->rxr, *txr = c->txr;
	{ u8 *z = (u8 *)c; for (u32 i = 0; i < sizeof(*c); i++) z[i] = 0; }
	c->low = low; c->rxr = rxr; c->txr = txr;
	c->ip = ip; c->port = port; c->lport = 40000 + (tcpx_rnd() & 8191);
	for (u32 j = 0, k = 0; j < RED_SOCKETS && k < 64; j++) if (&S[j] != c && S[j].state != X_IDLE && S[j].lport == c->lport) { c->lport = 40000 + (tcpx_rnd() & 8191); j = (u32)-1; k++; }   /* a local port no other connection has */
	c->iss = tcpx_rnd(); c->rto = TCPX_RTO; c->mss = 536;
	c->last_rx = clock10(); c->hop = hop_for(ip); c->state = X_ARP; c->tries = 0; c->timer = 0;
	unlock(f);
	u64 t = K->ticks();
	while (c->state == X_ARP || c->state == X_SYN) { if (K->ticks() - t > 15000) { f = lock(); c->state = X_IDLE; unlock(f); err("Sin respuesta del servidor"); return -1; } K->dormir(1); }
	if (c->state != X_EST) {
		u32 e = c->error; f = lock(); c->state = X_IDLE; unlock(f);
		if (e == XE_ARP && !attempt && card_repair(rx0)) continue;
		err(e == XE_REFUSED ? "El servidor rechaza la conexion" : e == XE_ARP ? "El router no contesta (ARP)" : "No se pudo conectar");
		return -1;
	}
	return id;
	}
}
/* An IP datagram with the TTL chosen (TRAZA.MOD: ICMP echo with TTL 1, 2, 3...). Caller's side. */
static u8 *ip_buf;
static u16 ip_id;
static int s_enviar_ip(u32 dst, u32 proto, u32 ttl, const u8 *p, u32 n) {
	wait_wifi();
	if (!T || T->state != 2 || n > 1480) { err("La tarjeta de red no esta lista"); return 0; }
	u8 mac[6];
	if (!arp_wait(hop_for(dst), mac)) { err("El router no contesta (ARP)"); return 0; }
	u8 *f = ip_buf, *ip4 = f + 14;
	for (u32 i = 0; i < 6; i++) { f[i] = mac[i]; f[6 + i] = T->mac[i]; } f[12] = 8; f[13] = 0;
	for (u32 i = 0; i < 20; i++) ip4[i] = 0;
	ip4[0] = 0x45; put16(ip4 + 2, (u16)(20 + n)); put16(ip4 + 4, ++ip_id); ip4[8] = (u8)(ttl ? ttl : 64); ip4[9] = (u8)proto;
	put32(ip4 + 12, MY_IP); put32(ip4 + 16, dst); put16(ip4 + 10, (u16)~tcpx_fold(tcpx_sum(0, ip4, 20)));
	for (u32 i = 0; i < n; i++) ip4[20 + i] = p[i];
	u32 len = 34 + n; if (len < 60) { for (u32 i = len; i < 60; i++) f[i] = 0; len = 60; }
	return T->enviar(f, len) ? 1 : 0;
}
static int s_abiertas(void) { int n = 0; for (u32 i = 0; i < RED_SOCKETS; i++) if (S[i].state != X_IDLE) n++; return n; }
static int s_enviar(int s, const u8 *p, u32 n) {
	if (s < 0 || s >= RED_SOCKETS) return -1;
	struct Tcpx *c = &S[s];
	if (c->state != X_EST || c->fin_req) return -1;
	u64 f = lock();
	u64 room = TX_BYTES - (c->tail - c->una); if (n > room) n = (u32)room;
	for (u32 i = 0; i < n; i++) c->txr[(c->tail + i) & (TX_BYTES - 1)] = p[i];
	c->tail += n;
	unlock(f);
	return (int)n;
}
static int s_recibir(int s, u8 *p, u32 n) {
	if (s < 0 || s >= RED_SOCKETS) return -1;
	struct Tcpx *c = &S[s];
	u64 f = lock();
	TCPX = c;
	u64 have = c->rcv - c->cons; if (have > n) have = n;
	for (u64 i = 0; i < have; i++) p[i] = c->rxr[(c->cons + i) & (RX_BYTES - 1)];
	c->cons += have;
	if (have && c->rcv + tcpx_offer() >= c->edge + TCPX_RWIN / 2) c->need_ack = 1;
	int r = have ? (int)have : (c->fin_got || (c->state != X_EST && c->state != X_CLOSING)) ? -1 : 0;
	unlock(f);
	return r;
}
static void s_cerrar(int s) {
	if (s < 0 || s >= RED_SOCKETS) return;
	struct Tcpx *c = &S[s];
	u64 f = lock(); if (c->state == X_EST) { c->fin_req = 1; c->state = X_CLOSING; } unlock(f);
	u64 t = K->ticks(); while (c->state == X_CLOSING && K->ticks() - t < 2000) K->dormir(1);
	f = lock();
	TCPX = c;
	if (c->irs && c->state != X_CLOSED && c->state != X_IDLE && !(c->state == X_FAIL && (c->error == XE_RESET || c->error == XE_REFUSED))) tcpx_seg(TX_RST | TX_ACK, tcpx_sndseq(), 0, 0);
	c->state = X_IDLE;
	unlock(f);
}

/* ---------------- Console ---------------- */
static int word(const char **p, const char *w) { const char *s = *p; while (*w) if (*s++ != *w++) return 0; if (*s && *s != ' ') return 0; while (*s == ' ') s++; *p = s; return 1; }
static void ip_text(u32 v) { for (u32 i = 0; i < 4; i++) { if (i) K->putc('.'); K->print_dec((v >> (24 - 8 * i)) & 255); } }
static void show(struct Red *r) {
	K->print("Red: IP "); ip_text(r->ip); K->print(", puerta "); ip_text(r->gateway); K->print(", DNS "); ip_text(r->dns); K->putc('\n');
}
static void prueba(struct Red *r, const char *a) {
	char host[128] = "example.com", path[128] = "/";
	if (*a) { u32 i = 0; while (a[i] && a[i] != ' ' && i < 127) { host[i] = a[i]; i++; } host[i] = 0; a += i; while (*a == ' ') a++; }
	if (*a) { u32 i = 0; while (a[i] && i < 127) { path[i] = a[i]; i++; } path[i] = 0; }
	K->print("Buscando "); K->print(host); K->print("...\n");
	u32 ip = r->resolver(host);
	if (!ip) { K->print("DNS: "); K->print(r->error); K->putc('\n'); return; }
	K->print("  "); K->print(host); K->print(" = "); ip_text(ip); K->putc('\n');
	u64 t0 = K->ticks();
	int s = r->conectar(host, 80);
	if (s < 0) { K->print("No conecta: "); K->print(r->error); K->putc('\n'); return; }
	K->print("  conectado en "); K->print_dec(K->ticks() - t0); K->print(" ms\n");
	char req[400]; u32 n = 0;
	const char *parts[5] = {"GET ", path, " HTTP/1.0\r\nHost: ", host, "\r\nUser-Agent: SYSTEM-AI-nucleo2\r\nConnection: close\r\n\r\n"};
	for (u32 k = 0; k < 5; k++) for (const char *q = parts[k]; *q && n < 399; q++) req[n++] = *q;
	r->enviar(s, (const u8 *)req, n);
	static u8 buf[4096]; u64 total = 0, shown = 0; u64 t = K->ticks();
	for (;;) {
		int got = r->recibir(s, buf, sizeof buf);
		if (got < 0) break;
		if (got > 0) {
			for (int i = 0; i < got && shown < 300; i++, shown++) { u8 c = buf[i]; if (c == '\r') continue; K->putc(c >= 32 || c == '\n' ? c : '.'); }
			total += (u64)got; t = K->ticks();
		} else { if (K->ticks() - t > 10000) { K->print("\n(se acabo el tiempo)"); break; } K->dormir(1); }
	}
	r->cerrar(s);
	K->print("\n  recibidos "); K->print_dec(total); K->print(" bytes en "); K->print_dec(K->ticks() - t0); K->print(" ms\n");
}

u64 mod_main(const struct Kapi *k, const char *args) {
	K = k;
	if (!KAPI_HAS(k, keep)) { k->print("RED necesita una tabla de enlaces mas nueva.\n"); return 1; }
	struct Red *r = (struct Red *)k->find("red");
	const char *a = args;
	if (r) { if (word(&a, "prueba")) prueba(r, a); else show(r); return 0; }
	/* The Wi-Fi starts first (it returns at once and connects in its own task, to the network saved by
	 * "wifi conectar"); without the adapter it just returns. */
	if (!k->find("wifi.tarjeta")) k->run("wifi", "auto");
	/* No USB adapter: the laptop's own Wi-Fi (2026-12-22), only in the image for other PCs. */
	if (in_pack("WIFI2.MOD")) k->run("wifi2", "auto");   /* with the USB adapter there it goes, unless on trial */
	T = (struct Tarjeta *)k->find("tarjeta");
	if (!T) { k->run("tarjeta", ""); T = (struct Tarjeta *)k->find("tarjeta"); }
	if (T && T->magic != TARJETA_MAGIC) T = 0;
	T_cable = T;
	if (!T) { T = (struct Tarjeta *)k->find("wifi.tarjeta"); if (T && T->magic != TARJETA_MAGIC) T = 0; }
	if (!T) { k->print("RED: no hay tarjeta de red\n"); return 1; }
	arp_buf = k->alloc(1); dns_buf = k->alloc(1); ip_buf = k->alloc(1);
	if (!arp_buf || !dns_buf || !ip_buf) { k->print("RED: sin memoria\n"); return 1; }
	for (u32 i = 0; i < RED_SOCKETS; i++) {
		S[i].low = k->alloc(1); S[i].rxr = k->alloc(RX_BYTES / 4096); S[i].txr = k->alloc(TX_BYTES / 4096);
		if (!S[i].low || !S[i].rxr || !S[i].txr) { k->print("RED: sin memoria\n"); return 1; }
	}
	R.enviar_ip = s_enviar_ip; R.icmp = 0; R.tcp = 0;
	R.vistos = vistos; R.vistos_total = 0; R.vistos_desde = k->ticks();
	R.escuchar = s_escuchar; R.aceptar = s_aceptar; R.dejar = s_dejar;
	R.magic = RED_MAGIC; R.version = 5;
	R.abiertas = s_abiertas;
	R.resolver = s_resolver; R.conectar = s_conectar; R.enviar = s_enviar; R.recibir = s_recibir; R.cerrar = s_cerrar;
	T->recibir(red_rx);
	k->timer_add(red_tick, 10);
	k->publish("red", (u64)&R);
	k->keep();
	if (in_pack("RED.DHCP") && (dhcp_buf = k->alloc(1))) {
		dhcp_on = 1; k->tarea(dhcp_task, 0, 4);
		u64 t = k->ticks(); while (!dhcp_ok && T->link && k->ticks() - t < 5000) k->dormir(20);
	}
	show(&R);
	if (word(&a, "prueba")) prueba(&R, a);
	return 0;
}
