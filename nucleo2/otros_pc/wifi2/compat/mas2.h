/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI2.MOD: the calls of mac80211 and cfg80211 rtw89 makes beyond rtw88's; compat.c does them for one interface and one station. */
#ifndef WIFI2_MAS2_H
#define WIFI2_MAS2_H
struct led_classdev_mc { struct led_classdev led_cdev; };
struct ieee80211_vif_chanctx_switch { struct ieee80211_vif *vif; struct ieee80211_bss_conf *link_conf; struct ieee80211_chanctx_conf *old_ctx, *new_ctx; };
struct ieee80211_prep_tx_info { u16 duration, subtype; u8 success : 1, was_assoc : 1; int link_id; };
extern struct ieee80211_sta *wifi_sta; extern volatile int wifi_sta_up;
#define for_each_station(s, hw) for ((s) = wifi_sta_up ? wifi_sta : NULL; (s); (s) = NULL)
#define ieee80211_vif_is_mld(v) false
#define ieee80211_vif_usable_links(v) 0
#define ieee80211_set_active_links(v, l) 0
#define ieee80211_set_active_links_async(v, l) do {} while (0)
#define ieee80211_tu_to_usec(t) ((t) * 1024)
#define cfg80211_channel_is_psc(c) false
#define ieee80211_get_tid(h) (*(((u8 *)(h)) + (ieee80211_has_a4((h)->frame_control) ? 30 : 24)) & 15)
#define ieee80211_get_sn(h) (((h)->seq_ctrl & IEEE80211_SCTL_SEQ) >> 4)
static inline int ieee80211_has_a4(__le16 fc) { return (fc & 0x0300) == 0x0300; }
static inline int ieee80211_has_pm(__le16 fc) { return !!(fc & IEEE80211_FCTL_PM); }
static inline int ieee80211_is_assoc_req(__le16 fc) { return (fc & 0xfc) == IEEE80211_STYPE_ASSOC_REQ; }
static inline int ieee80211_is_pspoll(__le16 fc) { return (fc & 0xfc) == 0xa4; }
static inline int ieee80211_is_trigger(__le16 fc) { return (fc & 0xfc) == 0x24; }
static inline unsigned ieee80211_hdrlen(__le16 fc) {
	if ((fc & 0x0c) == 0x08) { unsigned n = 24; if (ieee80211_has_a4(fc)) n = 30; if (fc & 0x80) { n += 2; if (fc & IEEE80211_FCTL_ORDER) n += 4; } return n; }
	if ((fc & 0x0c) == 0x04) return (fc & 0xe0) == 0xc0 ? 10 : 16;
	return (fc & 0x0c) == 0 && (fc & IEEE80211_FCTL_ORDER) ? 28 : 24;
}
static inline bool ieee80211_sn_less(u16 a, u16 b) { return ((a - b) & 0xfff) > 0x800; }
#define ieee80211_he_oper_size(p) 7
#define ieee80211_he_6ghz_oper(p) ((const struct ieee80211_he_6ghz_oper *)NULL)
#define cfg80211_6ghz_power_type(c, f) IEEE80211_REG_UNSET_AP
#define cfg80211_find_elem(id, p, n) ((const struct element *)NULL)
#define cfg80211_find_ext_elem(id, p, n) ((const struct element *)NULL)
#define cfg80211_bss_iter(w, d, f, x) do { (void)(f); } while (0)
#define cfg80211_chandef_create(d, c, t) (memset(d, 0, sizeof *(d)), (d)->chan = (c), (d)->width = NL80211_CHAN_WIDTH_20, (d)->center_freq1 = (c)->center_freq)
#define get_wiphy_regdom(w) ((const struct ieee80211_regdomain *)NULL)
#define wiphy_rfkill_start_polling(w) do {} while (0)
#define wiphy_rfkill_stop_polling(w) do {} while (0)
#define wiphy_rfkill_set_hw_state(w, b) wifi_rfkill(b)
void wifi_rfkill(int blocked);
#define ieee80211_rx_napi(hw, s, skb, n) ieee80211_rx_irqsafe(hw, skb)
#define ieee80211_tx_status_ni(hw, skb) ieee80211_tx_status_irqsafe(hw, skb)
#define ieee80211_schedule_txq(hw, t) do {} while (0)
#define ieee80211_return_txq(hw, t, f) do {} while (0)
#define ieee80211_next_txq(hw, ac) ((struct ieee80211_txq *)NULL)
#define ieee80211_txq_schedule_start(hw, ac) do {} while (0)
#define ieee80211_txq_schedule_end(hw, ac) do {} while (0)
#define ieee80211_tx_dequeue_ni(hw, t) ((struct sk_buff *)NULL)
#define ieee80211_stop_tx_ba_session(s, t) 0
#define ieee80211_sta_ps_transition(s, p) 0
#define ieee80211_sta_pspoll(s) do {} while (0)
#define ieee80211_sta_uapsd_trigger(s, t) do {} while (0)
#define ieee80211_sta_recalc_aggregates(s) do {} while (0)
#define ieee80211_beacon_get_template(hw, v, o, l) ((struct sk_buff *)NULL)
#define ieee80211_beacon_loss(v) ieee80211_connection_loss(v)
#define ieee80211_beacon_cntdwn_is_complete(v, l) false
#define ieee80211_csa_finish(v, l) do {} while (0)
#define ieee80211_ready_on_channel(hw) do {} while (0)
#define ieee80211_remain_on_channel_expired(hw) do {} while (0)
#define dev_coredumpv_no(d, p, n, g) wifi_free(p)
#define skb_reset_mac_header(s) ((void)(s))
#define skb_queue_splice(from, to) skb_queue_splice_init(from, to)
#define __skb_queue_head_init skb_queue_head_init
#define skb_get(s) (s)
#define _ieee80211_set_sband_iftype_data(sb, d, n) ((sb)->iftype_data = (d), (sb)->n_iftype_data = (n))
int pskb_expand_head(struct sk_buff *s, int head, int tail, gfp_t g);
static const u8 rfc1042_header[6] __attribute__((unused)) = {0xaa, 0xaa, 0x03, 0, 0, 0};
#define dev_kfree_skb_irq_no(s) kfree_skb(s)
#endif
