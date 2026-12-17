/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: Wi-Fi with the USB adapter Realtek RTL8811CU (the user's NV973, 0bda:c811), 2026-11-23.
 * The chip is driven by rtw88, Realtek's Linux driver (BSD-3-Clause, the files beside this one, almost as they
 * are), over compat.c. This file is what mac80211 and wpa_supplicant would do for one station: scan, open
 * authentication, association (legacy rates), the WPA2-PSK 4-way and group handshakes, CCMP in software, and
 * Ethernet frames in and out as a "tarjeta" (include/tarjeta.h) published as "wifi.tarjeta" for RED.MOD.
 * Everything runs in its own task; the clock only queues frames. Its log goes to "wifi registro".
 * Console: wifi | wifi redes | wifi conectar RED CLAVE | wifi olvidar | wifi registro */
#include "main.h"
#include "usb.h"
#include "rtw8821c.h"
#include "wifi.h"
#include "crypto.h"
#include "../../include/kapi.h"
#include "../../include/usbvendor.h"
#include "../../include/tarjeta.h"
#include "../../include/disco.h"
#include "../../include/pen.h"

__attribute__((used)) const char mod_ayuda[] = "Wi-Fi USB: wifi (estado y redes) | wifi redes | wifi conectar NUMERO CLAVE | wifi olvidar | wifi registro";

extern const struct Kapi *K;
extern struct UsbVendor *UV;
struct ieee80211_vif *wifi_vif;
struct ieee80211_sta *wifi_sta;
volatile int wifi_vif_up, wifi_sta_up, wifi_lost;
u8 wifi_bssid[6];

static struct ieee80211_hw *HW;
static struct usb_device UDEV;
static struct usb_interface UIF;
static struct usb_device_id UID;
static struct Tarjeta T;
static Receptor receptor;

/* the state, as "wifi" shows it */
enum { W_NADA, W_ARRANCANDO, W_LISTO, W_BUSCANDO, W_CONECTANDO, W_CONECTADO, W_FALLO };
static volatile int state = W_NADA;
static const char *const state_text[] = {"sin adaptador", "arrancando el chip", "listo, sin conectar", "buscando redes", "conectando", "conectado", "fallo"};
static char why[96];              /* the last failure, for the person */
static volatile int task_on, req_scan, req_connect, req_forget;

/* ---- the networks seen ---- */
struct Bss { u8 bssid[6], ssid[33], ssid_len, ch, rsn[64], rsn_len, rates[16], nrates, dtim, ht, wmm; s8 rssi; u16 capab, beacon_int; u32 seen; };
#define BSS_MAX 40
static struct Bss B[BSS_MAX]; static u32 nbss;
static struct Bss *cur;           /* the one being joined */
static char want_ssid[33]; static u8 want_ssid_len, psk[32]; static int have_psk;

/* ---- the link ---- */
static enum nl80211_band band;
static u16 seq_no;
static volatile int auth_ok, assoc_ok, assoc_status, auth_status; static u16 aid;
static u8 my_mac[6];
/* WPA2 */
static u8 anonce[32], snonce[32], ptk[48], gtk[32], gtk_id, rsn_ie[24], rsn_ie_len, group_cipher_ok;
static u64 replay_last; static volatile int keys_ok; static u64 tx_pn, rx_pn_ptk, rx_pn_gtk; static u8 eapol_ver = 1;

static void set_why(const char *s) { u32 i = 0; for (; s[i] && i < sizeof why - 1; i++) why[i] = s[i]; why[i] = 0; wifi_log("FALLO: %s\n", s); }

/* ---- the ops of rtw88's mac80211.c ---- */
typedef int (*f_start)(struct ieee80211_hw *);
typedef int (*f_vif)(struct ieee80211_hw *, struct ieee80211_vif *);
typedef int (*f_config)(struct ieee80211_hw *, int, u32);
typedef void (*f_bss)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_bss_conf *, u64);
typedef int (*f_sta)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_sta *);
typedef void (*f_scan_start)(struct ieee80211_hw *, struct ieee80211_vif *, const u8 *);
typedef void (*f_scan_end)(struct ieee80211_hw *, struct ieee80211_vif *);
typedef void (*f_prep)(struct ieee80211_hw *, struct ieee80211_vif *, void *);
typedef void (*f_tx)(struct ieee80211_hw *, struct ieee80211_tx_control *, struct sk_buff *);
typedef void (*f_filter)(struct ieee80211_hw *, unsigned int, unsigned int *, u64);
#define OP(name, type) ((type)rtw_ops.name)

static void filter(int promisc) { unsigned int f = promisc ? FIF_BCN_PRBRESP_PROMISC : 0; OP(configure_filter, f_filter)(HW, FIF_BCN_PRBRESP_PROMISC, &f, 0); }

/* ---- the chip ---- */
static struct ieee80211_channel *chan_of(int ch) {
	for (int b = 0; b < 2; b++) {
		struct ieee80211_supported_band *sb = HW->wiphy->bands[b]; if (!sb) continue;
		for (int i = 0; i < sb->n_channels; i++) if (sb->channels[i].hw_value == ch) return &sb->channels[i];
	}
	return NULL;
}
static int set_channel(int ch) {
	struct ieee80211_channel *c = chan_of(ch); if (!c) return 0;
	HW->conf.chandef.chan = c; HW->conf.chandef.width = NL80211_CHAN_WIDTH_20_NOHT; HW->conf.chandef.center_freq1 = c->center_freq; HW->conf.chandef.center_freq2 = 0;
	band = c->band;
	OP(config, f_config)(HW, 0, IEEE80211_CONF_CHANGE_CHANNEL);
	return 1;
}
static int chip_start(void) {
	state = W_ARRANCANDO;
	UDEV.speed = USB_SPEED_HIGH; UDEV.state = USB_STATE_CONFIGURED; UDEV.descriptor.idVendor = (u16)UV->vid; UDEV.descriptor.idProduct = (u16)UV->pid;
	UIF.udev = &UDEV;
	struct usb_host_interface *a = &UIF.altsetting[0]; u32 n = 0;
	a->desc.bInterfaceClass = 0xff; a->desc.bInterfaceSubClass = 0xff; a->desc.bInterfaceProtocol = 0xff;
	a->endpoint[n].desc.bEndpointAddress = UV->in_ep; a->endpoint[n].desc.bmAttributes = 2; a->endpoint[n].desc.wMaxPacketSize = 512; n++;
	for (u32 p = 0; p < UV->nout && n < 8; p++, n++) { a->endpoint[n].desc.bEndpointAddress = UV->out_ep[p]; a->endpoint[n].desc.bmAttributes = 2; a->endpoint[n].desc.wMaxPacketSize = 512; }
	a->desc.bNumEndpoints = (u8)n;
	UID.idVendor = (u16)UV->vid; UID.idProduct = (u16)UV->pid; UID.driver_info = (unsigned long)&rtw8821c_hw_spec;
	wifi_log("adaptador %04x:%04x, entrada %02x, %u salidas\n", UV->vid, UV->pid, UV->in_ep, UV->nout);
	UV->arrancar();
	int r = rtw_usb_probe(&UIF, &UID);
	if (r) { set_why("el chip no arranca (rtw_usb_probe)"); wifi_log("rtw_usb_probe = %d\n", r); return 0; }
	HW = usb_get_intfdata(&UIF);
	if (!HW) { set_why("el controlador no dejo el dispositivo"); return 0; }
	struct rtw_dev *rd = HW->priv;
	wifi_log("chip %08x, corte %u, MAC %pM, firmware %u.%u.%u\n", rd->hal.chip_version, rd->hal.cut_version, rd->efuse.addr, rd->fw.version, rd->fw.sub_version, rd->fw.sub_index);
	memcpy(my_mac, rd->efuse.addr, 6);
	wifi_dump("tras el firmware");
	r = OP(start, f_start)(HW);
	wifi_dump("tras start");
	if (r) { set_why("no se pudo encender la radio (start)"); wifi_log("start = %d\n", r); return 0; }
	wifi_vif = wifi_malloc(sizeof(struct ieee80211_vif) + sizeof(struct rtw_vif) + 64);
	wifi_sta = wifi_malloc(sizeof(struct ieee80211_sta) + sizeof(struct rtw_sta_info) + 64);
	if (!wifi_vif || !wifi_sta) { set_why("sin memoria"); return 0; }
	wifi_vif->type = NL80211_IFTYPE_STATION; memcpy(wifi_vif->addr, my_mac, 6);
	r = OP(add_interface, f_vif)(HW, wifi_vif);
	if (r) { set_why("no se pudo crear la interfaz"); wifi_log("add_interface = %d\n", r); return 0; }
	wifi_vif_up = 1;
	for (int i = 0; i < 6; i++) T.mac[i] = my_mac[i];
	set_channel(1);
	state = W_LISTO;
	wifi_log("chip listo\n");
	return 1;
}

/* ---- sending ---- */
static void tx(struct sk_buff *s, int data) {
	struct ieee80211_hdr *h = (struct ieee80211_hdr *)s->data;
	h->seq_ctrl = (u16)((seq_no++ & 0xfff) << 4);
	struct ieee80211_tx_info *info = IEEE80211_SKB_CB(s); memset(info, 0, sizeof *info);
	info->control.vif = wifi_vif; info->band = band;
	s->queue_mapping = data ? IEEE80211_AC_BE : IEEE80211_AC_VO; s->priority = 0;
	struct ieee80211_tx_control c = {.sta = data && wifi_sta_up && !is_multicast_ether_addr(h->addr1) ? wifi_sta : NULL};
	OP(tx, f_tx)(HW, &c, s);
}
static struct sk_buff *frame(u16 fc, const u8 *a1, const u8 *a3, u32 body) {
	struct sk_buff *s = alloc_skb(128 + 24 + body + 16, 0); if (!s) return NULL;
	skb_reserve(s, 128); struct ieee80211_hdr_3addr *h = skb_put_zero(s, 24);
	h->frame_control = fc; h->duration_id = is_multicast_ether_addr(a1) ? 0 : 0x013a;
	memcpy(h->addr1, a1, 6); memcpy(h->addr2, my_mac, 6); memcpy(h->addr3, a3, 6); return s;
}
static u8 *put_rates(u8 *p, enum nl80211_band b) {
	static const u8 r24[] = {0x82, 0x84, 0x8b, 0x96, 0x0c, 0x12, 0x18, 0x24}, x24[] = {0x30, 0x48, 0x60, 0x6c};
	static const u8 r5[] = {0x8c, 0x12, 0x98, 0x24, 0xb0, 0x48, 0x60, 0x6c};
	if (b == NL80211_BAND_2GHZ) { *p++ = 1; *p++ = 8; memcpy(p, r24, 8); p += 8; *p++ = 50; *p++ = 4; memcpy(p, x24, 4); p += 4; }
	else { *p++ = 1; *p++ = 8; memcpy(p, r5, 8); p += 8; }
	return p;
}
/* For the association: the router's own rate list (status 18 = a basic rate missing). With selectors,
   the membership selectors (0xff HT required, 0xfe VHT required) go too; without, only real rates. */
static u8 *put_ap_rates(u8 *p, const u8 *r, u32 n, int selectors) {
	u8 v[16]; u32 m = 0;
	for (u32 i = 0; i < n && m < 16; i++) if (selectors || (r[i] & 0x7f) < 0x7e) v[m++] = r[i];
	u32 a = m > 8 ? 8 : m;
	*p++ = 1; *p++ = (u8)a; memcpy(p, v, a); p += a;
	if (m > a) { *p++ = 50; *p++ = (u8)(m - a); memcpy(p, v + a, m - a); p += m - a; }
	return p;
}
static void probe(const u8 *ssid, u32 len) {
	static const u8 bc[6] = {0xff, 0xff, 0xff, 0xff, 0xff, 0xff};
	struct sk_buff *s = frame(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_REQ, bc, bc, 64); if (!s) return;
	u8 *p = skb_tail_pointer(s), *q = p; *q++ = 0; *q++ = (u8)len; memcpy(q, ssid, len); q += len; q = put_rates(q, band);
	skb_put(s, (u32)(q - p)); tx(s, 0);
}

/* ---- receiving ---- */
static void eapol_rx(const u8 *p, u32 n);
static void bss_seen(const struct ieee80211_mgmt *m, u32 len, s8 rssi) {
	const u8 *ie = m->u.beacon.variable; u32 il = len > 36 ? len - 36 : 0;
	struct Bss *b = NULL;
	for (u32 i = 0; i < nbss; i++) if (ether_addr_equal(B[i].bssid, m->bssid)) b = &B[i];
	if (!b) { if (nbss == BSS_MAX) return; b = &B[nbss++]; memset(b, 0, sizeof *b); memcpy(b->bssid, m->bssid, 6); }
	b->rssi = rssi; b->capab = m->u.beacon.capab_info; b->beacon_int = m->u.beacon.beacon_int; b->seen = (u32)wifi_ms();
	b->ch = HW->conf.chandef.chan ? (u8)HW->conf.chandef.chan->hw_value : 0;
	b->nrates = 0; b->ht = 0; b->wmm = 0;   /* each beacon gives the whole list again */
	for (u32 i = 0; i + 2 <= il && i + 2 + ie[i + 1] <= il; i += 2 + ie[i + 1]) {
		u8 id = ie[i], l = ie[i + 1]; const u8 *d = ie + i + 2;
		if (id == 0 && l <= 32 && (l || !b->ssid_len)) { b->ssid_len = l; memcpy(b->ssid, d, l); b->ssid[l] = 0; }
		else if (id == 3 && l == 1) b->ch = d[0];
		else if (id == 48 && l + 2 <= sizeof b->rsn) { b->rsn_len = l + 2; memcpy(b->rsn, ie + i, l + 2); }
		else if ((id == 1 || id == 50) && b->nrates + l <= sizeof b->rates) { memcpy(b->rates + b->nrates, d, l); b->nrates += l; }
		else if (id == 5 && l >= 2) b->dtim = d[1];
		else if (id == 45 && l >= 26) b->ht = 1;
		else if (id == 221 && l >= 5 && d[0] == 0x00 && d[1] == 0x50 && d[2] == 0xf2 && d[3] == 2) b->wmm = 1;
	}
}
/* The 802.11 header's length (QoS and HT control included). */
static u32 hdr_len(const u8 *f) { u16 fc = f[0] | f[1] << 8; u32 n = 24; if ((fc & 0x0300) == 0x0300) n += 6; if ((fc & 0x008c) == 0x0088) { n += 2; if (fc & 0x8000) n += 4; } return n; }
static u32 data_seen;   /* data frames from the router while joining (2026-11-27) */
static void data_rx(u8 *f, u32 len) {
	u16 fc = f[0] | f[1] << 8;
	if (!(fc & IEEE80211_FCTL_FROMDS) || (fc & IEEE80211_FCTL_TODS)) return;
	if (!ether_addr_equal(f + 10, wifi_bssid)) return;
	data_seen++;
	if ((fc & 0x00f0) & 0x0040) return;   /* null data and the like */
	u32 hl = hdr_len(f); if (len < hl + 8) return;
	u8 *p = f + hl; u32 n = len - hl;
	int mc = is_multicast_ether_addr(f + 4);
	if (fc & IEEE80211_FCTL_PROTECTED) {
		if (!keys_ok || n < 16 || !(p[3] & 0x20)) return;
		u64 pn = (u64)p[0] | (u64)p[1] << 8 | (u64)p[4] << 16 | (u64)p[5] << 24 | (u64)p[6] << 32 | (u64)p[7] << 40;
		const u8 *tk = mc ? gtk : ptk + 32; u64 *last = mc ? &rx_pn_gtk : &rx_pn_ptk;
		if (mc && !group_cipher_ok) return;
		if (pn <= *last && *last) { return; }
		/* The AAD takes the header as it came, so CCMP decrypts on a copy of it. */
		if (!ccmp_decrypt(tk, f, hl, pn, p + 8, n - 16)) { wifi_log("CCMP: MIC rechazado (%s)\n", mc ? "grupo" : "par"); return; }
		*last = pn; p += 8; n -= 16;
	} else if (keys_ok) {
		/* After the handshake only EAPOL may come in clear. */
		if (n < 8 || p[6] != 0x88 || p[7] != 0x8e) return;
	}
	if (n < 8 || p[0] != 0xaa || p[1] != 0xaa || p[2] != 0x03) return;
	u16 type = (u16)(p[6] << 8 | p[7]);
	if (type == 0x888e) { eapol_rx(p + 8, n - 8); return; }
	if (!keys_ok || !receptor || n - 8 > 1500) return;
	u8 e[1514]; memcpy(e, f + 4, 6); memcpy(e + 6, f + 16, 6); e[12] = p[6]; e[13] = p[7]; memcpy(e + 14, p + 8, n - 8);
	T.rx++;
	/* RED.MOD's receiver runs from the clock: it is called here with interrupts closed, as there. */
	u64 fl; __asm__ volatile("pushfq; pop %0; cli" : "=r"(fl) :: "memory");
	receptor(e, 14 + n - 8);
	if (fl & 0x200) __asm__ volatile("sti" ::: "memory");
}
void wifi_rx(struct sk_buff *s) {
	struct ieee80211_rx_status *st = IEEE80211_SKB_RXCB(s);
	if ((st->flag & RX_FLAG_FAILED_FCS_CRC) || s->len < 24 + 4) { kfree_skb(s); return; }
	u8 *f = s->data; u32 len = s->len - 4;   /* the FCS (RCR: BIT_APP_FCS) */
	u16 fc = f[0] | f[1] << 8;
	if (ieee80211_is_mgmt(fc)) {
		struct ieee80211_mgmt *m = (struct ieee80211_mgmt *)f; u16 st2 = fc & IEEE80211_FCTL_STYPE;
		if ((st2 == IEEE80211_STYPE_BEACON || st2 == IEEE80211_STYPE_PROBE_RESP) && len >= 36) bss_seen(m, len, st->signal);
		else if (ether_addr_equal(m->da, my_mac) && cur && ether_addr_equal(m->bssid, cur->bssid)) {
			if (st2 == IEEE80211_STYPE_AUTH && len >= 30 && m->u.auth.auth_transaction == 2) { auth_status = m->u.auth.status_code; auth_ok = 1; }
			else if (st2 == IEEE80211_STYPE_ASSOC_RESP && len >= 30) { assoc_status = m->u.assoc_resp.status_code; aid = m->u.assoc_resp.aid & 0x3fff; assoc_ok = 1; }
			else if ((st2 == IEEE80211_STYPE_DEAUTH || st2 == IEEE80211_STYPE_DISASSOC) && len >= 26) {
				wifi_log("el router corta (%s, motivo %u)\n", st2 == IEEE80211_STYPE_DEAUTH ? "deauth" : "disassoc", m->u.deauth.reason_code);
				if (state == W_CONECTADO || state == W_CONECTANDO) wifi_lost = 3;
			}
		}
	} else if (ieee80211_is_data(fc) && (state == W_CONECTANDO || state == W_CONECTADO)) data_rx(f, len);
	kfree_skb(s);
}
void wifi_tx_status(struct sk_buff *s) { kfree_skb(s); }

/* ---- data out: Ethernet from RED.MOD (from the clock: only queued here) ---- */
#define TXQ 64
static u8 *txq_buf; static volatile u32 txq_len[TXQ], txq_head, txq_tail;
static int t_enviar(const u8 *e, u64 len) {
	if (state != W_CONECTADO || !keys_ok || len < 14 || len > 1514) return 0;
	/* RED.MOD sends from the clock and from its callers: one at a time */
	u64 fl; __asm__ volatile("pushfq; pop %0; cli" : "=r"(fl) :: "memory");
	u32 t = txq_tail; int ok = ((t + 1) % TXQ) != txq_head;
	if (ok) { memcpy(txq_buf + t * 1536, e, len); txq_len[t] = (u32)len; txq_tail = (t + 1) % TXQ; } else T.drops++;
	if (fl & 0x200) __asm__ volatile("sti" ::: "memory");
	return ok;
}
static void send_data(const u8 *e, u32 len, int encrypt) {
	u32 body = len - 14;
	struct sk_buff *s = frame(IEEE80211_FTYPE_DATA | IEEE80211_FCTL_TODS | (encrypt ? IEEE80211_FCTL_PROTECTED : 0), wifi_bssid, e, 8 + 8 + body + 8);
	if (!s) return;
	u8 *h = s->data;
	if (encrypt) {
		u64 pn = ++tx_pn; u8 *c = skb_put(s, 8);
		c[0] = (u8)pn; c[1] = (u8)(pn >> 8); c[2] = 0; c[3] = 0x20; c[4] = (u8)(pn >> 16); c[5] = (u8)(pn >> 24); c[6] = (u8)(pn >> 32); c[7] = (u8)(pn >> 40);
	}
	u8 *p = skb_put(s, 8 + body);
	p[0] = 0xaa; p[1] = 0xaa; p[2] = 3; p[3] = p[4] = p[5] = 0; p[6] = e[12]; p[7] = e[13]; memcpy(p + 8, e + 14, body);
	if (encrypt) { skb_put(s, 8); ccmp_encrypt(ptk + 32, h, 24, tx_pn, p, 8 + body); }   /* the AAD leaves the sequence number out */
	tx(s, 1); T.tx++;
}
static void tx_drain(void) {
	while (txq_head != txq_tail) { u32 h = txq_head; send_data(txq_buf + h * 1536, txq_len[h], 1); txq_head = (h + 1) % TXQ; }
}
static int t_recibir(Receptor r) { receptor = r; return 1; }
static int t_reiniciar(void) { if (state == W_CONECTADO) wifi_lost = 4; return 1; }
static int t_parar(void) { return 1; }

/* ---- WPA2-PSK: the 4-way and group handshakes (IEEE 802.11 12.7.6) ---- */
static u16 be16(const u8 *p) { return (u16)(p[0] << 8 | p[1]); }
static u64 be64(const u8 *p) { u64 v = 0; for (int i = 0; i < 8; i++) v = v << 8 | p[i]; return v; }
static void eapol_send(u16 info, const u8 *replay, const u8 *nonce, const u8 *kd, u32 kdl, int encrypt) {
	u8 e[14 + 4 + 95 + 64]; u32 n = 4 + 95 + kdl; memset(e, 0, sizeof e);
	memcpy(e, wifi_bssid, 6); memcpy(e + 6, my_mac, 6); e[12] = 0x88; e[13] = 0x8e;
	u8 *x = e + 14; x[0] = eapol_ver; x[1] = 3; x[2] = (u8)((95 + kdl) >> 8); x[3] = (u8)(95 + kdl);
	u8 *k = x + 4; k[0] = 2; k[1] = (u8)(info >> 8); k[2] = (u8)info; memcpy(k + 5, replay, 8);
	if (nonce) memcpy(k + 13, nonce, 32);
	k[93] = (u8)(kdl >> 8); k[94] = (u8)kdl; if (kdl) memcpy(k + 95, kd, kdl);
	u8 mic[20]; hmac_sha1(ptk, 16, x, n, mic); memcpy(k + 77, mic, 16);
	send_data(e, 14 + n, encrypt);
}
static int mic_ok(u8 *x, u32 n) {
	u8 got[16], mic[20]; memcpy(got, x + 4 + 77, 16); memset(x + 4 + 77, 0, 16);
	hmac_sha1(ptk, 16, x, n, mic); memcpy(x + 4 + 77, got, 16);
	return !memcmp(got, mic, 16);
}
static void derive_ptk(void) {
	u8 d[76]; const u8 *a = wifi_bssid, *s = my_mac;
	if (memcmp(a, s, 6) < 0) { memcpy(d, a, 6); memcpy(d + 6, s, 6); } else { memcpy(d, s, 6); memcpy(d + 6, a, 6); }
	if (memcmp(anonce, snonce, 32) < 0) { memcpy(d + 12, anonce, 32); memcpy(d + 44, snonce, 32); } else { memcpy(d + 12, snonce, 32); memcpy(d + 44, anonce, 32); }
	wpa_prf(psk, 32, "Pairwise key expansion", d, 76, ptk, 48);
}
static int find_gtk(const u8 *kd, u32 n) {
	for (u32 i = 0; i + 2 <= n && i + 2 + kd[i + 1] <= n; i += 2 + kd[i + 1]) {
		const u8 *d = kd + i + 2; u8 l = kd[i + 1];
		if (kd[i] == 0xdd && l >= 6 + 16 && d[0] == 0x00 && d[1] == 0x0f && d[2] == 0xac && d[3] == 1) {
			gtk_id = d[4] & 3; u32 gl = l - 6u > 32 ? 32 : l - 6u; memcpy(gtk, d + 6, gl); rx_pn_gtk = 0; return 1;
		}
		if (kd[i] == 0xdd && l == 0) break;
	}
	return 0;
}
static u32 eapol_m1, eapol_m3;   /* 2026-11-27: which step of the 4-way the router reached, for the message */
static void eapol_rx(const u8 *in, u32 n) {
	if (n < 4 + 95 || in[1] != 3) return;
	{ u16 i0 = be16(in + 5); if ((i0 & 0x0008) && (i0 & 0x0080) && !(i0 & 0x0100)) eapol_m1++; else if ((i0 & 0x0188) == 0x0188) eapol_m3++; }
	u8 x[1024]; u32 total = 4 + be16(in + 2); if (total > n || total > sizeof x) return;
	memcpy(x, in, total); u8 *k = x + 4;
	if (k[0] != 2) { wifi_log("EAPOL: descriptor %u no admitido (solo RSN)\n", k[0]); return; }
	u16 info = be16(k + 1); u64 replay = be64(k + 5); u32 kdl = be16(k + 93);
	if (95 + kdl > total - 4) return;
	if ((info & 7) != 2) { wifi_log("EAPOL: version de clave %u no admitida (solo HMAC-SHA1/AES)\n", info & 7); set_why("el router pide un cifrado que falta (version de clave)"); return; }
	eapol_ver = x[0];
	if (info & 0x0008) {   /* pairwise */
		if ((info & 0x0080) && !(info & 0x0100)) {   /* message 1: ANonce */
			memcpy(anonce, k + 13, 32);
			{   /* SNonce: SHA-1 of the clock counter read many times (its low bits vary with every read) and the MAC */
				u8 pool[256 + 6], h1[20], h2[20];
				for (int i = 0; i < 256; i++) { u32 lo, hi; __asm__ volatile("rdtsc" : "=a"(lo), "=d"(hi)); pool[i] = (u8)(lo ^ (lo >> 8) ^ hi); for (volatile int w = 0; w < (lo & 31); w++) {} }
				memcpy(pool + 256, my_mac, 6); sha1(pool, sizeof pool, h1); pool[0] ^= 0x5a; sha1(pool, sizeof pool, h2);
				memcpy(snonce, h1, 20); memcpy(snonce + 20, h2, 12);
			}
			derive_ptk();
			wifi_log("EAPOL 1/4 recibido, envio 2/4\n");
			eapol_send(0x010a, k + 5, snonce, rsn_ie, rsn_ie_len, 0);
			replay_last = replay;
			return;
		}
		if ((info & 0x0180) == 0x0180) {   /* message 3: install, GTK */
			if (memcmp(anonce, k + 13, 32)) { wifi_log("EAPOL 3/4 con otro ANonce\n"); return; }
			if (!mic_ok(x, total)) { set_why("la clave no es correcta (MIC del mensaje 3)"); return; }
			if (replay < replay_last) return;
			replay_last = replay;
			if ((info & 0x1000) && kdl >= 24) {
				u8 kd[512]; if (kdl - 8 > sizeof kd || !aes_unwrap(ptk + 16, k + 95, kdl, kd)) { set_why("no se pudo abrir la clave de grupo"); return; }
				if (!find_gtk(kd, kdl - 8)) wifi_log("EAPOL 3/4 sin GTK\n");
			}
			wifi_log("EAPOL 3/4 bien, envio 4/4\n");
			eapol_send(0x030a, k + 5, NULL, NULL, 0, 0);
			tx_pn = 0; rx_pn_ptk = 0; keys_ok = 1;
			return;
		}
		/* a MIC-only frame of the 4-way after a wrong key: the AP gave up */
		return;
	}
	/* group key handshake, message 1 */
	if ((info & 0x0380) == 0x0380 && keys_ok) {
		if (!mic_ok(x, total) || replay <= replay_last) return;
		replay_last = replay;
		u8 kd[512]; if (kdl < 24 || kdl - 8 > sizeof kd || !aes_unwrap(ptk + 16, k + 95, kdl, kd) || !find_gtk(kd, kdl - 8)) { wifi_log("EAPOL de grupo sin GTK\n"); return; }
		wifi_log("clave de grupo renovada (id %u)\n", gtk_id);
		eapol_send(0x0302, k + 5, NULL, NULL, 0, 1);
	}
}

/* ---- scanning ---- */
static const u8 chans[] = {1, 6, 11, 2, 3, 4, 5, 7, 8, 9, 10, 12, 13, 36, 40, 44, 48, 52, 56, 60, 64, 100, 104, 108, 112, 116, 120, 124, 128, 132, 136, 140};
static void wait_pump(u32 ms) { u64 end = wifi_ms() + ms; while (wifi_ms() < end) { wifi_pump(); wifi_sleep_ms(1); } }
static void do_scan(void) {
	int was = state; state = W_BUSCANDO; nbss = 0;
	OP(sw_scan_start, f_scan_start)(HW, wifi_vif, my_mac); filter(1);
	for (u32 i = 0; i < sizeof chans; i++) {
		struct ieee80211_channel *c = chan_of(chans[i]); if (!c || (c->flags & IEEE80211_CHAN_DISABLED)) continue;
		set_channel(chans[i]);
		if (!(c->flags & (IEEE80211_CHAN_NO_IR | IEEE80211_CHAN_RADAR))) { probe(NULL, 0); if (want_ssid_len) probe((const u8 *)want_ssid, want_ssid_len); }
		wait_pump(c->flags & (IEEE80211_CHAN_NO_IR | IEEE80211_CHAN_RADAR) ? 150 : 100);
	}
	OP(sw_scan_complete, f_scan_end)(HW, wifi_vif);
	wifi_log("busqueda: %u redes\n", nbss);
	wifi_dump("tras la busqueda");
	for (u32 i = 0; i < nbss; i++) wifi_log("  %pM canal %u senal %d %s %s\n", B[i].bssid, B[i].ch, B[i].rssi, B[i].rsn_len ? "RSN" : (B[i].capab & 0x10) ? "WEP/WPA1" : "abierta", B[i].ssid);
	state = was == W_BUSCANDO ? W_LISTO : was;
}

/* ---- joining: authentication, association, the 4-way handshake ---- */
static int rsn_suite(const u8 *r, u32 n, u32 *group, int *pairwise_ccmp, int *akm_psk, int *mfp_required) {
	if (n < 8 || r[0] != 48 || r[2] != 1 || r[3] != 0) return 0;
	u32 i = 4; *group = (u32)r[i] << 24 | r[i + 1] << 16 | r[i + 2] << 8 | r[i + 3]; i += 4;
	*pairwise_ccmp = 0; *akm_psk = 0; *mfp_required = 0;
	if (i + 2 > n) return 1;
	u32 c = r[i] | r[i + 1] << 8; i += 2;
	for (u32 k = 0; k < c && i + 4 <= n; k++, i += 4) if (r[i] == 0 && r[i + 1] == 0x0f && r[i + 2] == 0xac && r[i + 3] == 4) *pairwise_ccmp = 1;
	if (i + 2 > n) return 1;
	c = r[i] | r[i + 1] << 8; i += 2;
	for (u32 k = 0; k < c && i + 4 <= n; k++, i += 4) if (r[i] == 0 && r[i + 1] == 0x0f && r[i + 2] == 0xac && r[i + 3] == 2) *akm_psk = 1;
	if (i + 2 <= n) *mfp_required = (r[i] & 0x40) != 0;
	return 1;
}
static u32 rates_mask(const struct Bss *b, enum nl80211_band bd) {
	struct ieee80211_supported_band *sb = HW->wiphy->bands[bd]; u32 m = 0;
	for (int i = 0; sb && i < sb->n_bitrates; i++) for (u32 k = 0; k < b->nrates; k++) if ((b->rates[k] & 0x7f) * 5 == sb->bitrates[i].bitrate) m |= 1u << i;
	return m ? m : (bd == NL80211_BAND_2GHZ ? 0xfff : 0xff);
}
static void leave(void) {
	if (wifi_sta_up) { OP(sta_remove, f_sta)(HW, wifi_vif, wifi_sta); wifi_sta_up = 0; }
	if (wifi_vif->cfg.assoc) { wifi_vif->cfg.assoc = 0; wifi_vif->cfg.aid = 0; OP(bss_info_changed, f_bss)(HW, wifi_vif, &wifi_vif->bss_conf, BSS_CHANGED_ASSOC); }
	keys_ok = 0; T.state = 3; T.link = 0;
}
static int join(void) {
	state = W_CONECTANDO; T.state = 3; keys_ok = 0; why[0] = 0;
	struct Bss *best = NULL;
	for (int round = 0; round < 2 && !best; round++) {
		if (round || !nbss) do_scan();
		for (u32 i = 0; i < nbss; i++) if (B[i].ssid_len == want_ssid_len && !memcmp(B[i].ssid, want_ssid, want_ssid_len) && (!best || B[i].rssi > best->rssi)) best = &B[i];
	}
	if (!best) { set_why("no se ve esa red"); return 0; }
	u32 group; int pccmp, apsk, mfp;
	if (!best->rsn_len || !rsn_suite(best->rsn, best->rsn_len, &group, &pccmp, &apsk, &mfp)) { set_why((best->capab & 0x10) ? "la red usa WEP o WPA antiguo (no admitido)" : "la red es abierta (sin clave): no admitida"); return 0; }
	if (!pccmp) { set_why("la red no ofrece cifrado AES (CCMP)"); return 0; }
	if (!apsk) { set_why("la red usa WPA3 o empresa: hace falta WPA2-PSK"); return 0; }
	if (mfp) { set_why("la red exige tramas de gestion protegidas (WPA3)"); return 0; }
	group_cipher_ok = group == 0x000fac04;
	if (!group_cipher_ok) wifi_log("aviso: la clave de grupo no es CCMP (%08x): no llegaran las difusiones\n", group);
	cur = best; memcpy(wifi_bssid, best->bssid, 6);
	wifi_log("conectando a %s (%pM), canal %u, senal %d\n", best->ssid, best->bssid, best->ch, best->rssi);
	/* our RSN element: group as the AP's, CCMP, PSK, no capabilities */
	u8 *r = rsn_ie; r[0] = 48; r[1] = 20; r[2] = 1; r[3] = 0; r[4] = (u8)(group >> 24); r[5] = (u8)(group >> 16); r[6] = (u8)(group >> 8); r[7] = (u8)group;
	r[8] = 1; r[9] = 0; r[10] = 0; r[11] = 0x0f; r[12] = 0xac; r[13] = 4; r[14] = 1; r[15] = 0; r[16] = 0; r[17] = 0x0f; r[18] = 0xac; r[19] = 2; r[20] = 0; r[21] = 0; rsn_ie_len = 22;
	set_channel(best->ch);
	wifi_vif->bss_conf.bssid = wifi_bssid; OP(bss_info_changed, f_bss)(HW, wifi_vif, &wifi_vif->bss_conf, BSS_CHANGED_BSSID);
	OP(mgd_prepare_tx, f_prep)(HW, wifi_vif, NULL);
	{ char t[64]; u32 n = 0; t[0] = 0; for (u32 i = 0; i < best->nrates && n + 4 < sizeof t; i++) n += (u32)snprintf(t + n, sizeof t - n, " %02x", best->rates[i]);
	  wifi_log("router: HT %u, WMM %u, capacidades %04x, tasas%s\n", best->ht, best->wmm, best->capab, t); }
	u32 first_status = 0;
	/* Two tries: first as the router advertises (HT 20 MHz and WMM, which routers in n mode require),
	   then plain legacy rates. Each starts from a fresh open system authentication. */
	char msg[96];
	for (int mode = 0; mode < 2; mode++) {
		int ht = mode == 0 && best->ht, wmm = mode == 0 && (best->wmm || best->ht);
		if (mode == 1 && !best->ht && !best->wmm) break;   /* the first try was already legacy */
		auth_ok = 0; auth_status = 0;
		for (int t = 0; t < 3 && !auth_ok; t++) {
			struct sk_buff *s = frame(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_AUTH, best->bssid, best->bssid, 6); if (!s) return 0;
			u8 *p = skb_put_zero(s, 6); p[2] = 1; tx(s, 0);
			u64 end = wifi_ms() + 300; while (!auth_ok && wifi_ms() < end) { wifi_pump(); wifi_sleep_ms(1); }
		}
		if (!auth_ok) { set_why("el router no contesta (autenticacion)"); return 0; }
		if (auth_status) { snprintf(msg, sizeof msg, "el router rechaza la autenticacion (codigo %u)", (u32)auth_status); set_why(msg); return 0; }
		assoc_ok = 0; assoc_status = 0;
		for (int t = 0; t < 3 && !assoc_ok; t++) {
			struct sk_buff *s = frame(IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_ASSOC_REQ, best->bssid, best->bssid, 4 + 34 + 16 + 24 + 28 + 9 + 16); if (!s) return 0;
			u8 *p = skb_tail_pointer(s), *q = p;
			u16 cap = 0x0001 | (best->capab & 0x0020) | (best->capab & 0x0400) | 0x0010; *q++ = (u8)cap; *q++ = (u8)(cap >> 8); *q++ = 10; *q++ = 0;
			*q++ = 0; *q++ = best->ssid_len; memcpy(q, best->ssid, best->ssid_len); q += best->ssid_len;
			q = best->nrates ? put_ap_rates(q, best->rates, best->nrates, ht) : put_rates(q, band); memcpy(q, rsn_ie, rsn_ie_len); q += rsn_ie_len;
			if (ht) {   /* HT capabilities: 20 MHz, SM power save off, short GI 20, MCS 0-7 */
				*q++ = 45; *q++ = 26; memset(q, 0, 26); q[0] = 0x2c; q[1] = 0x00; q[2] = 0x03; q[3] = 0xff; q += 26;
			}
			if (wmm) { static const u8 w[] = {221, 7, 0x00, 0x50, 0xf2, 2, 0, 1, 0}; memcpy(q, w, sizeof w); q += sizeof w; }
			skb_put(s, (u32)(q - p)); tx(s, 0);
			u64 end = wifi_ms() + 400; while (!assoc_ok && wifi_ms() < end) { wifi_pump(); wifi_sleep_ms(1); }
		}
		if (!assoc_ok) { set_why("el router no contesta (asociacion)"); return 0; }
		wifi_log("asociacion %s: estado %u\n", ht || wmm ? "con HT/WMM" : "sin HT", (u32)assoc_status);
		if (!assoc_status) break;
		if (mode == 0) first_status = (u32)assoc_status;
		if (mode == 1 || (!best->ht && !best->wmm)) break;
	}
	if (assoc_status) {
		if (first_status && first_status != (u32)assoc_status) snprintf(msg, sizeof msg, "el router rechaza la asociacion (codigos %u y %u)", first_status, (u32)assoc_status);
		else snprintf(msg, sizeof msg, "el router rechaza la asociacion (codigo %u)", (u32)assoc_status);
		set_why(msg); return 0;
	}
	wifi_log("asociado, AID %u\n", aid);
	/* the AP as a station for the chip (rate control in the firmware), then the link as associated */
	struct ieee80211_sta *st = wifi_sta; memset(st, 0, sizeof *st + sizeof(struct rtw_sta_info));
	memcpy(st->addr, best->bssid, 6); st->aid = aid; st->deflink.supp_rates[band] = rates_mask(best, band);
	st->deflink.bandwidth = IEEE80211_STA_RX_BW_20; st->deflink.rx_nss = 1; st->deflink.sta = st; memcpy(st->deflink.addr, best->bssid, 6);
	int rr = OP(sta_add, f_sta)(HW, wifi_vif, st); if (rr) { set_why("el chip no admite al router (sta_add)"); return 0; }
	wifi_sta_up = 1;
	struct ieee80211_bss_conf *bc = &wifi_vif->bss_conf;
	bc->beacon_int = best->beacon_int ? best->beacon_int : 100; bc->dtim_period = best->dtim ? best->dtim : 1;
	bc->use_short_slot = band == NL80211_BAND_5GHZ || (best->capab & 0x0400); bc->chanreq_oper = HW->conf.chandef;
	wifi_vif->cfg.assoc = 1; wifi_vif->cfg.aid = aid; wifi_vif->cfg.ps = 0;
	OP(bss_info_changed, f_bss)(HW, wifi_vif, bc, BSS_CHANGED_ASSOC | BSS_CHANGED_BEACON_INT | BSS_CHANGED_ERP_SLOT);
	filter(0);
	eapol_m1 = eapol_m3 = data_seen = 0;
	/* the 4-way handshake, started by the router */
	u64 end = wifi_ms() + 5000; while (!keys_ok && !why[0] && wifi_ms() < end) { wifi_pump(); wifi_sleep_ms(1); }
	if (!keys_ok) {
		if (!why[0]) {
			if (!eapol_m1) snprintf(msg, sizeof msg, "el router no empieza la clave (no llega el paso 1; %u tramas de datos)", data_seen);
			else if (!eapol_m3) snprintf(msg, sizeof msg, "clave incorrecta: el router no acepta el paso 2 (%u veces el paso 1)", eapol_m1);
			else snprintf(msg, sizeof msg, "el paso 3 de la clave llega mal (%u)", eapol_m3);
			set_why(msg);
		}
		return 0;
	}
	state = W_CONECTADO; T.state = 2; T.link = 1; T.speed = 54; wifi_lost = 0;
	wifi_log("CONECTADO a %s\n", best->ssid);
	return 1;
}

/* ---- the saved network: Wifi/red.txt = name, then the PSK in hex (never the passphrase) ---- */
static struct Disco *disk(void) {
	struct Disco *d = (struct Disco *)K->find("disco");
	if (!d) { K->run("disco", ""); d = (struct Disco *)K->find("disco"); }
	return d && d->magic == DISCO_MAGIC && d->abrir() ? d : NULL;
}
static const char *const CONF = "Wifi/red.txt";
static int conf_load(void) {
	struct Disco *d = disk(); if (!d) return 0;
	for (u32 i = 0; i < MAX_FILES; i++) {
		const struct Entry *e = &d->dir[i]; if (!e->used || strcmp(e->name, CONF)) continue;
		if (!e->bytes || e->bytes > 4096) return 0;
		u8 *b = K->alloc(1); if (!b) return 0;
		int ok = d->leer(e->lba, b, (u32)((e->bytes + 511) / 512)); u32 n = (u32)e->bytes, k = 0;
		if (ok) { while (k < n && b[k] != '\n' && k < 32) { want_ssid[k] = (char)b[k]; k++; } want_ssid[k] = 0; want_ssid_len = (u8)k; k++;
			static const char hx[] = "0123456789abcdef"; int good = 1;
			for (u32 j = 0; j < 32 && good; j++) { int hi = -1, lo = -1; for (int z = 0; z < 16; z++) { if (k + 2 * j < n && b[k + 2 * j] == hx[z]) hi = z; if (k + 2 * j + 1 < n && b[k + 2 * j + 1] == hx[z]) lo = z; } if (hi < 0 || lo < 0) good = 0; else psk[j] = (u8)(hi << 4 | lo); }
			have_psk = good && want_ssid_len; }
		K->free(b, 1); return have_psk;
	}
	return 0;
}
static int conf_save(void) {
	struct Disco *d = disk(); if (!d) return 0;
	char b[128]; u32 n = 0; for (u32 i = 0; i < want_ssid_len; i++) b[n++] = want_ssid[i]; b[n++] = '\n';
	static const char hx[] = "0123456789abcdef"; for (u32 i = 0; i < 32; i++) { b[n++] = hx[psk[i] >> 4]; b[n++] = hx[psk[i] & 15]; } b[n++] = '\n';
	return d->escribir(CONF, (const u8 *)b, n);
}

/* ---- the task ---- */
static void wifi_task(void *arg) {
	(void)arg;
	if (!chip_start()) { state = W_FALLO; T.state = 4; task_on = 0; return; }
	/* No network saved yet: the networks around are looked for at once, so "wifi" can show them (user, 2026-11-23:
	 * "antes de conectarme el wifi descubra las redes que detecta"). */
	if (!have_psk) req_scan = 1;
	u64 retry_at = 0;
	for (;;) {
		wifi_pump(); tx_drain();
		if (!UV->presente) { state = W_NADA; T.state = 4; set_why("se ha quitado el adaptador"); task_on = 0; return; }
		if (req_forget) { req_forget = 0; if (state == W_CONECTADO || state == W_CONECTANDO) leave(); state = W_LISTO; have_psk = 0; }
		if (req_scan) { if (state != W_CONECTADO) do_scan(); req_scan = 0; }   /* connected: the list as it was (a scan leaves the channel) */
		if (req_connect) { req_connect = 0; if (state == W_CONECTADO) leave(); state = W_LISTO; retry_at = 1; }
		if (state == W_CONECTADO && wifi_lost) { wifi_log("enlace perdido (%d): vuelvo a conectar\n", wifi_lost); leave(); state = W_LISTO; retry_at = wifi_ms() + 2000; wifi_lost = 0; }
		if (have_psk && state == W_LISTO && retry_at && wifi_ms() >= retry_at) {
			if (!join()) { leave(); state = W_LISTO; retry_at = wifi_ms() + 10000; } else retry_at = 0;
		}
		wifi_sleep_ms(2);
	}
}
static int start_task(void) {
	if (task_on) return 1;
	if (!KAPI_HAS(K, tarea_fin)) { K->print("WIFI necesita el nucleo con tareas.\n"); return 0; }
	task_on = 1; state = W_ARRANCANDO;   /* before the task runs: "wifi" right after must not say "sin adaptador" */
	if (K->tarea(wifi_task, 0, 64) < 0) { task_on = 0; state = W_NADA; K->print("WIFI: no hay sitio para otra tarea\n"); return 0; }
	return 1;
}

/* ---- the console ---- */
static int word(const char **a, const char *w) {
	const char *s = *a; while (*s == ' ') s++; u32 i = 0; while (w[i] && s[i] == w[i]) i++;
	if (w[i] || (s[i] && s[i] != ' ')) return 0; *a = s + i; while (**a == ' ') (*a)++; return 1;
}
static void show(void) {
	K->print("Wi-Fi: "); K->print(state_text[state]);
	if (state >= W_LISTO && state <= W_CONECTADO) { char b[64]; snprintf(b, sizeof b, "  (MAC %pM)", my_mac); K->print(b); }
	K->putc('\n');
	if (state == W_CONECTADO && cur) { char b[160]; snprintf(b, sizeof b, "  red %s, canal %u, senal %d dBm; enviados %u, recibidos %u\n", cur->ssid, cur->ch, cur->rssi, (u32)T.tx, (u32)T.rx); K->print(b); }
	else if (have_psk) { K->print("  red guardada: "); K->print(want_ssid); K->putc('\n'); }
	if (why[0]) { K->print("  ultimo fallo: "); K->print(why); K->putc('\n'); }
}
/* The networks seen, one line per name (the strongest of its access points), strongest first, numbered for
 * "wifi conectar NUMERO CLAVE". */
static u8 shown[BSS_MAX]; static u32 nshown;
static void list_networks(int print) {
	nshown = 0;
	for (u32 i = 0; i < nbss; i++) {
		if (!B[i].ssid_len) continue;
		u32 k = 0; for (; k < nshown; k++) { struct Bss *o = &B[shown[k]]; if (o->ssid_len == B[i].ssid_len && !memcmp(o->ssid, B[i].ssid, o->ssid_len)) break; }
		if (k < nshown) { if (B[i].rssi > B[shown[k]].rssi) shown[k] = (u8)i; continue; }
		shown[nshown++] = (u8)i;
	}
	for (u32 a = 1; a < nshown; a++) for (u32 b = a; b > 0 && B[shown[b]].rssi > B[shown[b - 1]].rssi; b--) { u8 t = shown[b]; shown[b] = shown[b - 1]; shown[b - 1] = t; }
	if (!print) return;
	if (!nshown) { K->print("  No se ve ninguna red.\n"); return; }
	K->print("Redes que se ven:\n");
	for (u32 k = 0; k < nshown; k++) {
		struct Bss *b = &B[shown[k]]; int s = b->rssi, bars = s >= -55 ? 4 : s >= -67 ? 3 : s >= -75 ? 2 : 1; char line[120];
		snprintf(line, sizeof line, "  %2u. %-32s %s  %-5s canal %u (%s)\n", k + 1, (const char *)b->ssid, bars == 4 ? "****" : bars == 3 ? "*** " : bars == 2 ? "**  " : "*   ",
			b->rsn_len ? "WPA2" : (b->capab & 0x10) ? "WEP" : "libre", b->ch, b->ch > 14 ? "5 GHz" : "2,4 GHz");
		K->print(line);
	}
	K->print("Para conectar: wifi conectar NUMERO CLAVE   (por ejemplo: wifi conectar 1 miclave)\n");
}
/* The chip starting (a few seconds after plugging) and the first search: waited for, 25 s at most. */
static void wait_list(void) {
	u64 end = K->ticks() + 25000;
	while ((state == W_ARRANCANDO || req_scan || state == W_BUSCANDO) && K->ticks() < end) K->dormir(100);
}
static void save_log(void) {
	struct Disco *d = disk(); if (!d || !wifi_log_buf) { K->print("WIFI: no se puede escribir en el disco\n"); return; }
	u8 t[6]; K->rtc(t); char name[40]; snprintf(name, sizeof name, "Wifi/registro_%02u%02u%02u_%02u%02u.txt", t[2], t[1], t[0], t[3], t[4]);
	u32 n = wifi_log_wrapped ? 256u * 1024 : wifi_log_len; u8 *b = K->alloc(64);
	if (!b) return;
	if (wifi_log_wrapped) { u32 a = 256u * 1024 - wifi_log_len; memcpy(b, wifi_log_buf + wifi_log_len, a); memcpy(b + a, wifi_log_buf, wifi_log_len); } else memcpy(b, wifi_log_buf, n);
	int ok = d->escribir(name, b, n); K->free(b, 64);
	K->print(ok ? "Registro guardado en " : "No se pudo guardar "); K->print(name); K->putc('\n');
	/* And to the memory stick at once, if there is one (user, 2026-11-24: "cuanto trabajo das con cosas que tendrian
	 * que ser automaticas"). */
	if (ok) {
		struct Pen *p = (struct Pen *)K->find("pen");
		if (!p) { K->run("pen", ""); p = (struct Pen *)K->find("pen"); }
		if (p && p->magic == PEN_MAGIC && p->a_usb(name)) K->print("Copiado tambien a la memoria USB.\n");
	}
}
static int adapter(int wait) {
	if (!UV) { UV = (struct UsbVendor *)K->find("usb.vendor"); if (UV && UV->magic != USBVENDOR_MAGIC) UV = NULL; }
	if (!UV) return 0;
	/* An adapter just plugged, or still showing its driver disk (USB.MOD ejects it and it comes back as the
	 * Wi-Fi device), takes a few seconds: looked for again for 4 s. */
	void (*scan)(void) = (void (*)(void))K->find("usb.buscar");
	for (u32 i = 0; i < (wait ? 8u : 1u) && scan && !UV->presente; i++) { scan(); if (!UV->presente) K->dormir(500); }
	return UV->presente && UV->vid == 0x0bda;
}

/* Each "wifi" loads a new copy of the module (2026-11-24: on the HP every "wifi" said "sin adaptador" and started
 * one more task on the chip): once one copy stays in memory, the others hand it the order and go. */
static u64 orden(const char *args);
u64 mod_main(const struct Kapi *k, const char *args) {
	u64 (*resident)(const char *) = (u64 (*)(const char *))k->find("wifi.orden");
	if (resident) return resident(args);
	K = k;
	return orden(args);
}
static u64 orden(const char *args) {
	static int ready;
	const struct Kapi *k = K;
	const char *a = args ? args : "";
	if (!ready) {
		/* "auto" (from RED.MOD) is silent and never an error: without the adapter there is just no Wi-Fi */
		const char *b = a; int quiet = word(&b, "auto");
		if (!KAPI_HAS(k, tarea_fin)) { if (!quiet) k->print("WIFI necesita el nucleo con tareas.\n"); return quiet ? 0 : 1; }
		if (!adapter(!quiet)) { if (!quiet) { void (*l)(void) = (void (*)(void))k->find("usb.lista"); k->print("Wi-Fi: no hay adaptador USB Realtek conectado.\n"); if (l) l(); } return quiet ? 0 : 1; }
		wifi_log_init(); wifi_time_init();
		txq_buf = k->alloc(TXQ * 1536 / 4096 + 1);
		if (!txq_buf) { k->print("WIFI: sin memoria\n"); return 2; }
		T.magic = TARJETA_MAGIC; T.version = 1; T.enviar = t_enviar; T.recibir = t_recibir; T.reiniciar = t_reiniciar; T.parar = t_parar; T.state = 3;
		k->publish("wifi.tarjeta", (u64)&T);
		k->publish("wifi.mod", 1);
		conf_load();
		if (!start_task()) return 3;
		ready = 1;
		k->keep();
		k->publish("wifi.orden", (u64)orden);
		if (have_psk) { want_ssid[want_ssid_len] = 0; wifi_log("red guardada: %s\n", want_ssid); req_connect = 1; }
		if (word(&a, "auto")) return 0;
	}
	/* The adapter gone (or not found when the task stopped): looked for again, and the chip started again (2026-11-24:
	 * the HP said "sin adaptador" for good once it had been lost). */
	const char *rg = a;
	if ((state == W_NADA || state == W_FALLO) && !task_on && !word(&rg, "registro")) {
		wifi_vif_up = 0; wifi_sta_up = 0;
		if (!adapter(1)) { void (*l)(void) = (void (*)(void))k->find("usb.lista"); k->print("Wi-Fi: no hay adaptador USB Realtek conectado.\n"); if (l) l(); return 1; }
		why[0] = 0; k->print("Wi-Fi: adaptador encontrado, arrancando el chip...\n");
		if (!start_task()) return 3;
	}
	if (word(&a, "redes")) {
		if (state == W_ARRANCANDO) { k->print("Arrancando el adaptador...\n"); wait_list(); }
		if (state < W_LISTO || state == W_FALLO) { show(); if (state == W_FALLO) save_log(); return 0; }
		if (state != W_CONECTADO) { req_scan = 1; k->print("Buscando redes...\n"); wait_list(); }
		list_networks(1);
		if (!nbss) save_log();   /* nothing seen: the log goes to the stick by itself */
		return 0;
	}
	if (word(&a, "conectar")) {
		/* NUMERO CLAVE (from the list) or RED CLAVE; a name with spaces goes between quotes */
		char ssid[33]; u32 n = 0; const char *s = a;
		if (*s == '"') { s++; while (*s && *s != '"' && n < 32) ssid[n++] = *s++; if (*s == '"') s++; }
		else while (*s && *s != ' ' && n < 32) ssid[n++] = *s++;
		ssid[n] = 0; while (*s == ' ') s++;
		u32 num = 0, digits = 1; for (u32 i = 0; i < n; i++) { if (ssid[i] < '0' || ssid[i] > '9') digits = 0; else num = num * 10 + (u32)(ssid[i] - '0'); }
		if (n && n <= 2 && digits) {
			if (!nshown) list_networks(0);
			if (!num || num > nshown) { k->print("Ese numero no esta en la lista: escribe wifi para verla.\n"); return 1; }
			struct Bss *b = &B[shown[num - 1]]; memcpy(ssid, b->ssid, b->ssid_len); n = b->ssid_len; ssid[n] = 0;
		}
		u32 pl = (u32)strlen(s); while (pl && s[pl - 1] == ' ') pl--;
		if (!n || pl < 8 || pl > 63) { k->print("Uso: wifi conectar NUMERO CLAVE  (el numero de la lista de wifi; la clave tiene de 8 a 63 letras)\n"); return 1; }
		char pass[64]; memcpy(pass, s, pl); pass[pl] = 0;
		memcpy(want_ssid, ssid, n + 1); want_ssid_len = (u8)n;
		wpa_psk(pass, (const u8 *)ssid, n, psk); memset(pass, 0, sizeof pass); have_psk = 1;
		if (!conf_save()) k->print("Aviso: no se pudo guardar la red en el disco.\n");
		why[0] = 0; req_connect = 1;
		k->print("Conectando a "); k->print(ssid); k->print("...\n");
		u64 end = k->ticks() + 30000;
		while (k->ticks() < end && state != W_CONECTADO && !(why[0] && state == W_LISTO)) k->dormir(100);
		show();
		return state == W_CONECTADO ? 0 : 1;
	}
	if (word(&a, "olvidar")) { req_forget = 1; struct Disco *d = disk(); if (d) d->borrar(CONF); k->print("Red olvidada.\n"); return 0; }
	if (word(&a, "registro")) { save_log(); return 0; }
	/* "wifi": its state; not connected, the networks around */
	if (state == W_ARRANCANDO || (req_scan && state != W_CONECTADO)) { k->print("Buscando redes...\n"); wait_list(); }
	show();
	if (state == W_LISTO || state == W_CONECTANDO) list_networks(1);
	return 0;
}
