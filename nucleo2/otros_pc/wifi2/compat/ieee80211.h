/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: the parts of mac80211 and cfg80211 (Linux's Wi-Fi layers) that rtw88 touches, kept as plain data.
 * Field names as in Linux, so the driver's code compiles as it is; wifi.c fills them for one station. */
#ifndef WIFI_IEEE80211_H
#define WIFI_IEEE80211_H
struct regulatory_request; struct seq_file;

enum nl80211_band { NL80211_BAND_2GHZ, NL80211_BAND_5GHZ, NL80211_BAND_60GHZ, NL80211_BAND_6GHZ, NL80211_BAND_S1GHZ, NL80211_BAND_LC, NUM_NL80211_BANDS };
enum nl80211_iftype { NL80211_IFTYPE_UNSPECIFIED, NL80211_IFTYPE_ADHOC, NL80211_IFTYPE_STATION, NL80211_IFTYPE_AP, NL80211_IFTYPE_AP_VLAN,
	NL80211_IFTYPE_WDS, NL80211_IFTYPE_MONITOR, NL80211_IFTYPE_MESH_POINT, NL80211_IFTYPE_P2P_CLIENT, NL80211_IFTYPE_P2P_GO, NL80211_IFTYPE_P2P_DEVICE };
enum nl80211_chan_width { NL80211_CHAN_WIDTH_20_NOHT, NL80211_CHAN_WIDTH_20, NL80211_CHAN_WIDTH_40, NL80211_CHAN_WIDTH_80, NL80211_CHAN_WIDTH_80P80,
	NL80211_CHAN_WIDTH_160, NL80211_CHAN_WIDTH_5, NL80211_CHAN_WIDTH_10 };
enum nl80211_dfs_regions { NL80211_DFS_UNSET, NL80211_DFS_FCC, NL80211_DFS_ETSI, NL80211_DFS_JP };
enum nl80211_reg_initiator { NL80211_REGDOM_SET_BY_CORE, NL80211_REGDOM_SET_BY_USER, NL80211_REGDOM_SET_BY_DRIVER, NL80211_REGDOM_SET_BY_COUNTRY_IE };
enum nl80211_sar_type { NL80211_SAR_TYPE_POWER };
enum nl80211_cqm_rssi_threshold_event { NL80211_CQM_RSSI_THRESHOLD_EVENT_LOW, NL80211_CQM_RSSI_THRESHOLD_EVENT_HIGH, NL80211_CQM_RSSI_BEACON_LOSS_EVENT };
#define NL80211_SCAN_FLAG_RANDOM_ADDR BIT(3)
#define NL80211_SCAN_FLAG_RANDOM_SN BIT(12)
#define NL80211_FEATURE_SCAN_RANDOM_MAC_ADDR BIT(29)
enum nl80211_ext_feature_index { NL80211_EXT_FEATURE_SET_SCAN_DWELL, NL80211_EXT_FEATURE_SCAN_RANDOM_SN, NL80211_EXT_FEATURE_CAN_REPLACE_PTK0, NL80211_EXT_FEATURE_AIRTIME_FAIRNESS };
enum ieee80211_smps_mode { IEEE80211_SMPS_AUTOMATIC, IEEE80211_SMPS_OFF, IEEE80211_SMPS_STATIC, IEEE80211_SMPS_DYNAMIC };
enum ieee80211_sta_rx_bandwidth { IEEE80211_STA_RX_BW_20, IEEE80211_STA_RX_BW_40, IEEE80211_STA_RX_BW_80, IEEE80211_STA_RX_BW_160, IEEE80211_STA_RX_BW_320 };
enum ieee80211_ac_numbers { IEEE80211_AC_VO, IEEE80211_AC_VI, IEEE80211_AC_BE, IEEE80211_AC_BK };
enum ieee80211_ampdu_mlme_action { IEEE80211_AMPDU_RX_START, IEEE80211_AMPDU_RX_STOP, IEEE80211_AMPDU_TX_START, IEEE80211_AMPDU_TX_STOP_CONT,
	IEEE80211_AMPDU_TX_STOP_FLUSH, IEEE80211_AMPDU_TX_STOP_FLUSH_CONT, IEEE80211_AMPDU_TX_OPERATIONAL };
#define IEEE80211_NUM_TIDS 16
#define IEEE80211_NUM_ACS 4
#define IEEE80211_MAX_SSID_LEN 32
#define IEEE80211_MAX_DATA_LEN 2304
#define IEEE80211_MAX_MPDU_LEN_VHT_11454 11454
#define IEEE80211_MAX_AMPDU_BUF_HT 64

/* the frame header */
struct ieee80211_hdr { __le16 frame_control, duration_id; u8 addr1[6], addr2[6], addr3[6]; __le16 seq_ctrl; u8 addr4[6]; } __packed;
struct ieee80211_hdr_3addr { __le16 frame_control, duration_id; u8 addr1[6], addr2[6], addr3[6]; __le16 seq_ctrl; } __packed;
#define IEEE80211_FCTL_FTYPE 0x000c
#define IEEE80211_FCTL_STYPE 0x00f0
#define IEEE80211_FCTL_TODS 0x0100
#define IEEE80211_FCTL_FROMDS 0x0200
#define IEEE80211_FCTL_MOREFRAGS 0x0400
#define IEEE80211_FCTL_RETRY 0x0800
#define IEEE80211_FCTL_PM 0x1000
#define IEEE80211_FCTL_MOREDATA 0x2000
#define IEEE80211_FCTL_PROTECTED 0x4000
#define IEEE80211_FCTL_ORDER 0x8000
#define IEEE80211_FTYPE_MGMT 0x0000
#define IEEE80211_FTYPE_CTL 0x0004
#define IEEE80211_FTYPE_DATA 0x0008
#define IEEE80211_STYPE_ASSOC_REQ 0x0000
#define IEEE80211_STYPE_ASSOC_RESP 0x0010
#define IEEE80211_STYPE_PROBE_REQ 0x0040
#define IEEE80211_STYPE_PROBE_RESP 0x0050
#define IEEE80211_STYPE_BEACON 0x0080
#define IEEE80211_STYPE_DISASSOC 0x00a0
#define IEEE80211_STYPE_AUTH 0x00b0
#define IEEE80211_STYPE_DEAUTH 0x00c0
#define IEEE80211_STYPE_ACTION 0x00d0
#define IEEE80211_STYPE_PSPOLL 0x00a0
#define IEEE80211_STYPE_NULLFUNC 0x0040
#define IEEE80211_STYPE_QOS_DATA 0x0080
#define IEEE80211_STYPE_QOS_NULLFUNC 0x00c0
#define IEEE80211_SCTL_FRAG 0x000f
#define IEEE80211_SCTL_SEQ 0xfff0
static inline int ieee80211_has_tods(__le16 fc) { return !!(fc & IEEE80211_FCTL_TODS); }
static inline int ieee80211_has_fromds(__le16 fc) { return !!(fc & IEEE80211_FCTL_FROMDS); }
static inline int ieee80211_has_protected(__le16 fc) { return !!(fc & IEEE80211_FCTL_PROTECTED); }
static inline int ieee80211_is_mgmt(__le16 fc) { return (fc & IEEE80211_FCTL_FTYPE) == IEEE80211_FTYPE_MGMT; }
static inline int ieee80211_is_ctl(__le16 fc) { return (fc & IEEE80211_FCTL_FTYPE) == IEEE80211_FTYPE_CTL; }
static inline int ieee80211_is_data(__le16 fc) { return (fc & IEEE80211_FCTL_FTYPE) == IEEE80211_FTYPE_DATA; }
static inline int ieee80211_is_data_qos(__le16 fc) { return (fc & (IEEE80211_FCTL_FTYPE | 0x0080)) == (IEEE80211_FTYPE_DATA | 0x0080); }
static inline int ieee80211_is_beacon(__le16 fc) { return (fc & (IEEE80211_FCTL_FTYPE | IEEE80211_FCTL_STYPE)) == (IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_BEACON); }
static inline int ieee80211_is_probe_resp(__le16 fc) { return (fc & (IEEE80211_FCTL_FTYPE | IEEE80211_FCTL_STYPE)) == (IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_RESP); }
static inline int ieee80211_is_probe_req(__le16 fc) { return (fc & (IEEE80211_FCTL_FTYPE | IEEE80211_FCTL_STYPE)) == (IEEE80211_FTYPE_MGMT | IEEE80211_STYPE_PROBE_REQ); }
static inline int ieee80211_is_nullfunc(__le16 fc) { return (fc & (IEEE80211_FCTL_FTYPE | IEEE80211_FCTL_STYPE)) == (IEEE80211_FTYPE_DATA | IEEE80211_STYPE_NULLFUNC); }
static inline int ieee80211_is_qos_nullfunc(__le16 fc) { return (fc & (IEEE80211_FCTL_FTYPE | IEEE80211_FCTL_STYPE)) == (IEEE80211_FTYPE_DATA | IEEE80211_STYPE_QOS_NULLFUNC); }
static inline int ieee80211_is_any_nullfunc(__le16 fc) { return ieee80211_is_nullfunc(fc) || ieee80211_is_qos_nullfunc(fc); }
struct ieee80211_mgmt { __le16 frame_control, duration; u8 da[6], sa[6], bssid[6]; __le16 seq_ctrl;
	union { struct { __le16 auth_alg, auth_transaction, status_code; u8 variable[]; } __packed auth;
		struct { __le16 reason_code; } __packed deauth;
		struct { __le16 capab_info, listen_interval; u8 variable[]; } __packed assoc_req;
		struct { __le16 capab_info, status_code, aid; u8 variable[]; } __packed assoc_resp;
		struct { __le64 timestamp; __le16 beacon_int, capab_info; u8 variable[]; } __packed beacon;
		struct { __le64 timestamp; __le16 beacon_int, capab_info; u8 variable[]; } __packed probe_resp;
	} u; } __packed;

/* rates and capabilities */
struct ieee80211_rate { u32 flags; u16 bitrate, hw_value, hw_value_short; };
struct ieee80211_mcs_info { u8 rx_mask[10]; __le16 rx_highest; u8 tx_params, reserved[3]; } __packed;
struct ieee80211_sta_ht_cap { u16 cap; bool ht_supported; u8 ampdu_factor, ampdu_density; struct ieee80211_mcs_info mcs; };
struct ieee80211_vht_mcs_info { __le16 rx_mcs_map, rx_highest, tx_mcs_map, tx_highest; } __packed;
struct ieee80211_sta_vht_cap { bool vht_supported; u32 cap; struct ieee80211_vht_mcs_info vht_mcs; };
#define IEEE80211_HT_CAP_LDPC_CODING 0x0001
#define IEEE80211_HT_CAP_SUP_WIDTH_20_40 0x0002
#define IEEE80211_HT_CAP_SGI_20 0x0020
#define IEEE80211_HT_CAP_SGI_40 0x0040
#define IEEE80211_HT_CAP_TX_STBC 0x0080
#define IEEE80211_HT_CAP_RX_STBC 0x0300
#define IEEE80211_HT_CAP_RX_STBC_SHIFT 8
#define IEEE80211_HT_CAP_MAX_AMSDU 0x0800
#define IEEE80211_HT_CAP_DSSSCCK40 0x1000
#define IEEE80211_HT_MCS_TX_DEFINED 0x01
#define IEEE80211_HT_MAX_AMPDU_64K 3
#define IEEE80211_HT_MPDU_DENSITY_2 4
#define IEEE80211_HT_MPDU_DENSITY_16 7
#define IEEE80211_VHT_MCS_SUPPORT_0_7 0
#define IEEE80211_VHT_MCS_SUPPORT_0_8 1
#define IEEE80211_VHT_MCS_SUPPORT_0_9 2
#define IEEE80211_VHT_MCS_NOT_SUPPORTED 3
#define IEEE80211_VHT_CAP_MAX_MPDU_LENGTH_11454 0x00000002
#define IEEE80211_VHT_CAP_RXLDPC 0x00000010
#define IEEE80211_VHT_CAP_SHORT_GI_80 0x00000020
#define IEEE80211_VHT_CAP_SHORT_GI_160 0x00000040
#define IEEE80211_VHT_CAP_SUPP_CHAN_WIDTH_160MHZ 0x00000004
#define IEEE80211_VHT_EXT_NSS_BW_CAPABLE (1 << 13)
#define IEEE80211_VHT_MAX_AMPDU_1024K 7
#define IEEE80211_VHT_CAP_TXSTBC 0x00000080
#define IEEE80211_VHT_CAP_RXSTBC_1 0x00000100
#define IEEE80211_VHT_CAP_RXSTBC_MASK 0x00000700
#define IEEE80211_VHT_CAP_SU_BEAMFORMER_CAPABLE 0x00000800
#define IEEE80211_VHT_CAP_SU_BEAMFORMEE_CAPABLE 0x00001000
#define IEEE80211_VHT_CAP_BEAMFORMEE_STS_SHIFT 13
#define IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_SHIFT 16
#define IEEE80211_VHT_CAP_SOUNDING_DIMENSIONS_MASK (7 << 16)
#define IEEE80211_VHT_CAP_MU_BEAMFORMER_CAPABLE 0x00080000
#define IEEE80211_VHT_CAP_MU_BEAMFORMEE_CAPABLE 0x00100000
#define IEEE80211_VHT_CAP_HTC_VHT 0x00400000
#define IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_SHIFT 23
#define IEEE80211_VHT_CAP_MAX_A_MPDU_LENGTH_EXPONENT_MASK (7 << 23)

#include "he.h"

/* channels and bands */
enum ieee80211_channel_flags { IEEE80211_CHAN_DISABLED = 1 << 0, IEEE80211_CHAN_NO_IR = 1 << 1, IEEE80211_CHAN_PSD = 1 << 2, IEEE80211_CHAN_RADAR = 1 << 3,
	IEEE80211_CHAN_NO_HT40PLUS = 1 << 4, IEEE80211_CHAN_NO_HT40MINUS = 1 << 5, IEEE80211_CHAN_NO_OFDM = 1 << 6, IEEE80211_CHAN_NO_80MHZ = 1 << 7, IEEE80211_CHAN_NO_160MHZ = 1 << 8 };
#define IEEE80211_CHAN_NO_IBSS IEEE80211_CHAN_NO_IR
#define IEEE80211_CHAN_PASSIVE_SCAN IEEE80211_CHAN_NO_IR
struct ieee80211_channel { enum nl80211_band band; u32 center_freq; u16 freq_offset, hw_value; u32 flags; int max_antenna_gain, max_power, max_reg_power; bool beacon_found; u32 orig_flags; int orig_mag, orig_mpwr; };
struct ieee80211_supported_band { struct ieee80211_channel *channels; struct ieee80211_rate *bitrates; enum nl80211_band band; int n_channels, n_bitrates;
	struct ieee80211_sta_ht_cap ht_cap; struct ieee80211_sta_vht_cap vht_cap; u16 n_iftype_data; const struct ieee80211_sband_iftype_data *iftype_data; };
struct cfg80211_chan_def { struct ieee80211_channel *chan; enum nl80211_chan_width width; u32 center_freq1, center_freq2; u16 freq1_offset, punctured; };
struct ieee80211_chan_req { struct cfg80211_chan_def oper, ap; };
struct ieee80211_chanctx_conf { struct cfg80211_chan_def def, min_def, ap; int radio_idx; u8 rx_chains_static, rx_chains_dynamic; bool radar_enabled; u8 drv_priv[] __aligned(8); };
int ieee80211_channel_to_frequency(int chan, enum nl80211_band band);
int ieee80211_frequency_to_channel(int freq);

/* the hardware, the interface, the station */
struct wiphy_iftype_ext_capab { enum nl80211_iftype iftype; const u8 *extended_capabilities, *extended_capabilities_mask; u8 extended_capabilities_len; u16 eml_capabilities, mld_capa_and_ops; };
struct wiphy { u32 flags, features, interface_modes, available_antennas_tx, available_antennas_rx, max_scan_ssids, max_scan_ie_len, max_sched_scan_ssids,
	max_sched_scan_ie_len, max_sched_scan_reqs, max_remain_on_channel_duration, n_iface_combinations, max_match_sets;
	struct ieee80211_supported_band *bands[NUM_NL80211_BANDS]; u32 rts_threshold, regulatory_flags; char fw_version[32]; void (*reg_notifier)(struct wiphy *, struct regulatory_request *); const void *wowlan, *iface_combinations, *sar_capa; u8 perm_addr[6]; const struct wiphy_iftype_ext_capab *iftype_ext_capab; u32 num_iftype_ext_capab; struct { u64 peer, vif; } tid_config_support; u64 ext_features; void *priv; };
#define WIPHY_FLAG_SUPPORTS_TDLS BIT(17)
#define WIPHY_FLAG_TDLS_EXTERNAL_SETUP BIT(18)
#define WIPHY_FLAG_HAS_REMAIN_ON_CHANNEL BIT(23)
static inline void wiphy_ext_feature_set(struct wiphy *w, int f) { w->ext_features |= 1ull << f; }
struct ieee80211_conf { u32 flags; int listen_interval; struct cfg80211_chan_def chandef; };
#define IEEE80211_CONF_IDLE BIT(2)
#define IEEE80211_CONF_CHANGE_CHANNEL BIT(6)
#define IEEE80211_CONF_CHANGE_IDLE BIT(8)
#define IEEE80211_CONF_CHANGE_PS BIT(3)
struct ieee80211_hw { struct ieee80211_conf conf; struct wiphy *wiphy; void *priv; u32 flags, extra_tx_headroom; u16 queues, max_rates, max_rate_tries, sta_data_size, vif_data_size, txq_data_size, chanctx_data_size, uapsd_max_sp_len, radiotap_mcs_details, radiotap_vht_details, offchannel_tx_hw_queue;
	u8 max_tx_aggregation_subframes, max_rx_aggregation_subframes; u32 max_mtu; };
#define ieee80211_hw_set(hw, f) ((void)(hw))
#define ieee80211_hw_check(hw, f) 0
#define SET_IEEE80211_DEV(hw, d) ((void)(hw))
#define SET_IEEE80211_PERM_ADDR(hw, a) memcpy((hw)->wiphy->perm_addr, a, 6)
static inline struct ieee80211_hw *wiphy_to_ieee80211_hw(struct wiphy *w) { return (struct ieee80211_hw *)w->priv; }
struct ieee80211_bss_conf { struct ieee80211_vif *vif; struct cfg80211_bss *bss; const u8 *bssid; unsigned int link_id; u8 addr[6]; u8 htc_trig_based_pkt_ext;
	bool assoc, use_short_slot, use_short_preamble, use_cts_prot, qos, idle, ps, enable_beacon, he_support, twt_requester, eht_support, mu_mimo_owner, nontransmitted, csa_active;
	u16 aid, beacon_int, assoc_capability, frame_time_rts_th; u8 dtim_period, bssid_index, bssid_indicator, transmitter_bssid[6]; s32 cqm_rssi_thold; u32 cqm_rssi_hyst, basic_rates; struct ieee80211_chan_req chanreq; int txpower;
	u64 sync_tsf; u32 sync_device_ts; u8 sync_dtim_count; struct ieee80211_p2p_noa_attr p2p_noa_attr; struct { u32 params; u16 nss_set; } he_oper; struct ieee80211_he_obss_pd he_obss_pd; struct cfg80211_he_bss_color he_bss_color;
	enum ieee80211_ap_reg_power power_type; struct ieee80211_parsed_tpe tpe; struct ieee80211_chanctx_conf *chanctx_conf;
	bool ht_ldpc, vht_ldpc, he_ldpc, vht_su_beamformer, vht_su_beamformee, vht_mu_beamformer, vht_mu_beamformee, he_su_beamformer, he_su_beamformee, he_mu_beamformer, he_full_ul_mumimo, eht_su_beamformer, eht_su_beamformee, eht_mu_beamformer;
	struct { u8 membership[8], position[16]; } mu_group; };
#define BSS_CHANGED_ASSOC BIT(0)
#define BSS_CHANGED_ERP_CTS_PROT BIT(1)
#define BSS_CHANGED_ERP_PREAMBLE BIT(2)
#define BSS_CHANGED_ERP_SLOT BIT(3)
#define BSS_CHANGED_HT BIT(4)
#define BSS_CHANGED_BASIC_RATES BIT(5)
#define BSS_CHANGED_BEACON_INT BIT(6)
#define BSS_CHANGED_BSSID BIT(7)
#define BSS_CHANGED_BEACON BIT(8)
#define BSS_CHANGED_BEACON_ENABLED BIT(9)
#define BSS_CHANGED_CQM BIT(10)
#define BSS_CHANGED_PS BIT(17)
#define BSS_CHANGED_TXPOWER BIT(18)
#define BSS_CHANGED_MU_GROUPS BIT(22)
struct ieee80211_vif_cfg { bool assoc, ps, idle, ibss_joined; u16 aid; __be32 arp_addr_list[4]; int arp_addr_cnt; u8 ssid[32]; size_t ssid_len; u8 ap_addr[6]; };
struct ieee80211_txq;
struct ieee80211_vif { enum nl80211_iftype type; struct ieee80211_bss_conf bss_conf; struct ieee80211_bss_conf *link_conf[15]; struct ieee80211_vif_cfg cfg; u8 addr[6]; bool p2p; u16 valid_links, active_links; u32 driver_flags, offload_flags; struct ieee80211_txq *txq;
	u8 drv_priv[] __aligned(8); };
#define IEEE80211_VIF_BEACON_FILTER BIT(0)
#define IEEE80211_VIF_SUPPORTS_CQM_RSSI BIT(1)
struct ieee80211_sta_aggregates { u16 max_amsdu_len, max_rc_amsdu_len, max_tid_amsdu_len[16]; };
struct ieee80211_link_sta { struct ieee80211_sta *sta; u8 addr[6]; u8 link_id; u32 supp_rates[NUM_NL80211_BANDS]; struct ieee80211_sta_ht_cap ht_cap; struct ieee80211_sta_vht_cap vht_cap; struct ieee80211_sta_he_cap he_cap; struct ieee80211_he_6ghz_capa he_6ghz_capa; struct ieee80211_sta_eht_cap eht_cap;
	enum ieee80211_sta_rx_bandwidth bandwidth; u8 rx_nss; enum ieee80211_smps_mode smps_mode; struct ieee80211_sta_aggregates agg; };
struct ieee80211_sta { u8 addr[6]; u16 aid; struct ieee80211_link_sta deflink; struct ieee80211_link_sta *link[15]; u16 valid_links, active_links; bool wme, tdls, mfp, mlo, spp_amsdu; u8 uapsd_queues, max_sp, max_amsdu_subframes; u16 max_rx_aggregation_subframes; struct ieee80211_sta_aggregates *cur; struct ieee80211_txq *txq[IEEE80211_NUM_TIDS + 1];
	u8 drv_priv[] __aligned(8); };
struct ieee80211_txq { struct ieee80211_vif *vif; struct ieee80211_sta *sta; u8 tid, ac; u8 drv_priv[] __aligned(8); };
struct ieee80211_tx_queue_params { u16 txop, cw_min, cw_max; u8 aifs; bool acm, uapsd, mu_edca; struct ieee80211_he_mu_edca_param_ac_rec mu_edca_param_rec; };
struct ieee80211_mmie { u8 element_id, length; __le16 key_id; u8 sequence_number[6], mic[8]; } __packed;
struct ieee80211_key_conf { u64 tx_pn; u32 cipher; u8 icv_len, iv_len, hw_key_idx; s8 keyidx, link_id; u16 flags; u8 keylen; u8 key[32]; };
#define IEEE80211_KEY_FLAG_GENERATE_IV BIT(1)
#define IEEE80211_KEY_FLAG_GENERATE_MMIC BIT(2)
#define IEEE80211_KEY_FLAG_PAIRWISE BIT(3)
#define IEEE80211_KEY_FLAG_SW_MGMT_TX BIT(4)
#define WLAN_CIPHER_SUITE_WEP40 0x000FAC01
#define WLAN_CIPHER_SUITE_TKIP 0x000FAC02
#define WLAN_CIPHER_SUITE_CCMP 0x000FAC04
#define WLAN_CIPHER_SUITE_WEP104 0x000FAC05
#define WLAN_CIPHER_SUITE_AES_CMAC 0x000FAC06
#define WLAN_CIPHER_SUITE_GCMP 0x000FAC08
#define WLAN_CIPHER_SUITE_GCMP_256 0x000FAC09
#define WLAN_CIPHER_SUITE_CCMP_256 0x000FAC0A

/* transmit and receive information */
struct ieee80211_tx_rate { s8 idx; u16 count : 5, flags : 11; } __packed;
struct ieee80211_tx_info { u32 flags; u32 band : 3, status_data_idr : 1, status_data : 13, hw_queue : 4, tx_time_est : 10, rsvd : 1;
	union { struct { struct ieee80211_tx_rate rates[4]; s8 rts_cts_rate_idx; u8 use_rts : 1, use_cts_prot : 1, short_preamble : 1, skip_table : 1; struct ieee80211_vif *vif; struct ieee80211_key_conf *hw_key; u32 flags; } control;
		struct { struct ieee80211_tx_rate rates[4]; s32 ack_signal; u8 ampdu_ack_len, ampdu_len, antenna; u16 tx_time; u8 flags; void *status_driver_data[2]; } status;
		void *driver_data[5]; }; };
#define IEEE80211_SKB_CB(skb) ((struct ieee80211_tx_info *)(skb)->cb)
#define IEEE80211_TX_CTL_REQ_TX_STATUS BIT(0)
#define IEEE80211_TX_CTL_ASSIGN_SEQ BIT(1)
#define IEEE80211_TX_CTL_NO_ACK BIT(2)
#define IEEE80211_TX_CTL_SEND_AFTER_DTIM BIT(5)
#define IEEE80211_TX_CTL_AMPDU BIT(6)
#define IEEE80211_TX_STAT_ACK BIT(9)
#define IEEE80211_TX_CTL_RATE_CTRL_PROBE BIT(12)
#define IEEE80211_TX_CTL_NO_PS_BUFFER BIT(17)
#define IEEE80211_TX_CTL_USE_MINRATE BIT(20)
#define IEEE80211_TX_CTL_INJECTED BIT(29)
#define IEEE80211_TX_CTRL_PORT_CTRL_PROTO BIT(0)
static inline void ieee80211_tx_info_clear_status(struct ieee80211_tx_info *i) { memset(&i->status, 0, sizeof(i->status)); }
struct ieee80211_tx_control { struct ieee80211_sta *sta; };
enum mac80211_rx_encoding { RX_ENC_LEGACY, RX_ENC_HT, RX_ENC_VHT, RX_ENC_HE, RX_ENC_EHT };
struct ieee80211_rx_status { u64 mactime, boottime_ns; u32 device_timestamp, ampdu_reference, flag; u16 freq : 13, freq_offset : 1; u8 enc_flags, encoding : 3, bw : 4; union { struct { u8 he_ru : 3, he_gi : 2, he_dcm : 1; }; struct { u8 ru : 4, gi : 2; } eht; };
	u8 rate_idx, nss, rx_flags, band, antenna; s8 signal; u8 chains; s8 chain_signal[4]; u8 link_valid : 1, link_id : 4; };
#define RX_FLAG_MMIC_ERROR BIT(0)
#define RX_FLAG_DECRYPTED BIT(1)
#define RX_FLAG_MACTIME_START BIT(2)
#define RX_FLAG_MMIC_STRIPPED BIT(3)
#define RX_FLAG_IV_STRIPPED BIT(4)
#define RX_FLAG_NO_SIGNAL_VAL BIT(5)
#define RX_FLAG_FAILED_FCS_CRC BIT(10)
#define RX_FLAG_PN_VALIDATED BIT(23)
#define RX_ENC_FLAG_SHORTPRE BIT(0)
#define RX_ENC_FLAG_SHORT_GI BIT(2)
enum rate_info_bw { RATE_INFO_BW_20, RATE_INFO_BW_5, RATE_INFO_BW_10, RATE_INFO_BW_40, RATE_INFO_BW_80, RATE_INFO_BW_160, RATE_INFO_BW_HE_RU, RATE_INFO_BW_320, RATE_INFO_BW_EHT_RU };
#define RATE_INFO_FLAGS_MCS BIT(0)
#define RATE_INFO_FLAGS_VHT_MCS BIT(1)
#define RATE_INFO_FLAGS_SHORT_GI BIT(2)
struct rate_info { u16 flags, legacy; u8 mcs, nss, bw, he_gi, he_dcm, he_ru_alloc, eht_gi, eht_ru_alloc; };
enum led_brightness { LED_OFF = 0, LED_ON = 1, LED_HALF = 127, LED_FULL = 255 };
struct led_classdev { const char *name; int (*brightness_set_blocking)(struct led_classdev *, enum led_brightness); void (*brightness_set)(struct led_classdev *, enum led_brightness); const char *default_trigger; };
u32 cfg80211_calculate_bitrate(struct rate_info *r);
#define IEEE80211_SKB_RXCB(s) ((struct ieee80211_rx_status *)(s)->cb)

/* scanning and others the driver keeps pointers to */
struct cfg80211_ssid { u8 ssid[IEEE80211_MAX_SSID_LEN]; u8 ssid_len; };
static inline int cfg80211_ssid_eq(struct cfg80211_ssid *a, struct cfg80211_ssid *b) { return a->ssid_len == b->ssid_len && !memcmp(a->ssid, b->ssid, a->ssid_len); }
struct cfg80211_scan_6ghz_params { u32 short_ssid, channel_idx; u8 bssid[6]; bool unsolicited_probe, short_ssid_valid, psc_no_listen; s8 psd_20; };
struct cfg80211_scan_request { u32 n_6ghz_params; struct cfg80211_scan_6ghz_params *scan_6ghz_params; bool scan_6ghz; struct cfg80211_ssid *ssids; int n_ssids; u32 n_channels, flags; u16 duration; bool duration_mandatory, no_cck; const u8 *ie; size_t ie_len; u8 mac_addr[6], mac_addr_mask[6];
	struct ieee80211_channel *channels[16]; };
struct ieee80211_scan_ies { const u8 *ies[NUM_NL80211_BANDS]; size_t len[NUM_NL80211_BANDS]; const u8 *common_ies; size_t common_ie_len; };
struct ieee80211_scan_request { struct ieee80211_scan_ies ies; struct cfg80211_scan_request req; };
struct cfg80211_tid_cfg { bool config_override; u8 tids; u64 mask; int noack, ampdu, rtscts, amsdu; };
struct cfg80211_tid_config { const u8 *peer; u32 n_tid_conf; struct cfg80211_tid_cfg tid_conf[]; };
struct cfg80211_scan_info { u64 scan_start_tsf; u8 tsf_bssid[6]; bool aborted; };
struct cfg80211_sched_scan_plan { u32 interval, iterations; };
struct cfg80211_match_set { struct cfg80211_ssid ssid; u8 bssid[6]; s32 rssi_thold; };
struct cfg80211_bitrate_mask { struct { u32 legacy; u8 ht_mcs[10]; u16 vht_mcs[8], he_mcs[8], eht_mcs[16]; int gi, he_gi, eht_gi, he_ltf, eht_ltf; } control[NUM_NL80211_BANDS]; };
struct cfg80211_sar_freq_ranges { u32 start_freq, end_freq; };
struct cfg80211_sar_capa { enum nl80211_sar_type type; u32 num_freq_ranges; const struct cfg80211_sar_freq_ranges *freq_ranges; };
struct cfg80211_sar_sub_specs { s32 power; u32 freq_range_index; };
struct cfg80211_sar_specs { enum nl80211_sar_type type; u32 num_sub_specs; struct cfg80211_sar_sub_specs sub_specs[]; };
struct cfg80211_sched_scan_request { const u8 *ie; size_t ie_len; u32 n_channels, n_match_sets, flags; struct cfg80211_match_set *match_sets; struct ieee80211_channel *channels[16]; };
struct ieee80211_iface_limit { u16 max, types; };
struct ieee80211_iface_combination { const struct ieee80211_iface_limit *limits; u32 num_different_channels; u16 max_interfaces; u8 n_limits; bool beacon_int_infra_match; };
struct wiphy_wowlan_support { u32 flags; int n_patterns, pattern_max_len, pattern_min_len, max_pkt_offset, max_nd_match_sets; };
struct cfg80211_wowlan { bool any, disconnect, magic_pkt; int n_patterns; void *patterns; void *nd_config; };
struct regulatory_request { char alpha2[3]; enum nl80211_reg_initiator initiator; enum nl80211_dfs_regions dfs_region; };
struct ieee80211_ops { const void *add_chanctx; const void *remove_chanctx; const void *change_chanctx; const void *switch_vif_chanctx; const void *tx; const void *wake_tx_queue; const void *start; const void *stop; const void *config; const void *add_interface; const void *remove_interface; const void *change_interface; const void *configure_filter; const void *bss_info_changed; const void *start_ap; const void *stop_ap; const void *conf_tx; const void *sta_add; const void *sta_remove; const void *set_tim; const void *set_key; const void *ampdu_action; const void *can_aggregate_in_amsdu; const void *sw_scan_start; const void *sw_scan_complete; const void *mgd_prepare_tx; const void *set_rts_threshold; const void *sta_statistics; const void *flush; const void *set_bitrate_mask; const void *set_antenna; const void *get_antenna; const void *reconfig_complete; const void *hw_scan; const void *cancel_hw_scan; const void *link_sta_rc_update; const void *set_sar_specs; const void *suspend; const void *resume; const void *set_wakeup;  const void *vif_cfg_changed; const void *link_info_changed; const void *sta_state; const void *get_survey; const void *assign_vif_chanctx; const void *unassign_vif_chanctx; const void *channel_switch_beacon; const void *remain_on_channel; const void *cancel_remain_on_channel; const void *set_tid_config; const void *can_activate_links; const void *change_vif_links; const void *change_sta_links; const void *set_rekey_data; const void *rfkill_poll; };
#define ieee80211_emulate_add_chanctx NULL
#define ieee80211_emulate_remove_chanctx NULL
#define ieee80211_emulate_change_chanctx NULL
#define ieee80211_emulate_switch_vif_chanctx NULL
struct ieee80211_hw *ieee80211_alloc_hw(size_t priv, const struct ieee80211_ops *ops);
void ieee80211_free_hw(struct ieee80211_hw *hw);
#define IEEE80211_IFACE_ITER_NORMAL 0
#define FIF_ALLMULTI BIT(1)
#define FIF_FCSFAIL BIT(2)
#define FIF_PLCPFAIL BIT(3)
#define FIF_BCN_PRBRESP_PROMISC BIT(4)
#define FIF_CONTROL BIT(5)
#define FIF_OTHER_BSS BIT(6)
#define WLAN_CIPHER_SUITE_BIP_GMAC_128 0x000FAC0B
#define WLAN_CIPHER_SUITE_BIP_GMAC_256 0x000FAC0C
#define WLAN_CIPHER_SUITE_BIP_CMAC_256 0x000FAC0D
#define IEEE80211_AMPDU_TX_START_IMMEDIATE 1
#define IEEE80211_RC_BW_CHANGED BIT(0)
#define NL80211_STA_INFO_TX_BITRATE 8
enum set_key_cmd { SET_KEY, DISABLE_KEY };
enum ieee80211_reconfig_type { IEEE80211_RECONFIG_TYPE_RESTART, IEEE80211_RECONFIG_TYPE_SUSPEND };
struct ieee80211_ampdu_params { enum ieee80211_ampdu_mlme_action action; struct ieee80211_sta *sta; u16 tid, ssn, buf_size; bool amsdu; u16 timeout; };
struct station_info { u64 filled; struct rate_info txrate; };
#define ieee80211_vif_type_p2p(v) ((v)->type)
#define IEEE80211_TX_STAT_NOACK_TRANSMITTED BIT(30)
void ieee80211_purge_tx_queue(struct ieee80211_hw *hw, struct sk_buff_head *q);
void ieee80211_stop_tx_ba_cb_irqsafe(struct ieee80211_vif *vif, const u8 *ra, u16 tid);
#define REGULATORY_STRICT_REG BIT(1)
#define REGULATORY_COUNTRY_IE_IGNORE BIT(3)
#define RX_FLAG_NO_PSDU BIT(29)
int regulatory_hint(struct wiphy *w, const char *alpha2);
int ieee80211_register_hw(struct ieee80211_hw *hw);
void ieee80211_unregister_hw(struct ieee80211_hw *hw);

/* what mac80211 would do, done by wifi.c */
void ieee80211_queue_work(struct ieee80211_hw *hw, struct work_struct *w);
void ieee80211_queue_delayed_work(struct ieee80211_hw *hw, struct delayed_work *w, unsigned long delay);
void ieee80211_iterate_active_interfaces_atomic(struct ieee80211_hw *hw, u32 flags, void (*it)(void *data, u8 *mac, struct ieee80211_vif *vif), void *data);
void ieee80211_iterate_stations_atomic(struct ieee80211_hw *hw, void (*it)(void *data, struct ieee80211_sta *sta), void *data);
struct ieee80211_sta *ieee80211_find_sta(struct ieee80211_vif *vif, const u8 *addr);
struct ieee80211_sta *ieee80211_find_sta_by_ifaddr(struct ieee80211_hw *hw, const u8 *addr, const u8 *localaddr);
void ieee80211_tx_status_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb);
void ieee80211_free_txskb(struct ieee80211_hw *hw, struct sk_buff *skb);
void ieee80211_rx_irqsafe(struct ieee80211_hw *hw, struct sk_buff *skb);
void ieee80211_stop_queues(struct ieee80211_hw *hw);
void ieee80211_wake_queues(struct ieee80211_hw *hw);
void ieee80211_connection_loss(struct ieee80211_vif *vif);
void ieee80211_cqm_rssi_notify(struct ieee80211_vif *vif, enum nl80211_cqm_rssi_threshold_event ev, s32 level, gfp_t g);
void ieee80211_scan_completed(struct ieee80211_hw *hw, struct cfg80211_scan_info *info);
void ieee80211_restart_hw(struct ieee80211_hw *hw);
struct sk_buff *ieee80211_beacon_get_tim(struct ieee80211_hw *hw, struct ieee80211_vif *vif, u16 *off, u16 *len, unsigned link);
struct sk_buff *ieee80211_pspoll_get(struct ieee80211_hw *hw, struct ieee80211_vif *vif);
struct sk_buff *ieee80211_nullfunc_get(struct ieee80211_hw *hw, struct ieee80211_vif *vif, int link, bool qos);
struct sk_buff *ieee80211_probereq_get(struct ieee80211_hw *hw, const u8 *src, const u8 *ssid, size_t ssid_len, size_t tailroom);
struct sk_buff *ieee80211_proberesp_get(struct ieee80211_hw *hw, struct ieee80211_vif *vif);
struct sk_buff *ieee80211_tx_dequeue(struct ieee80211_hw *hw, struct ieee80211_txq *txq);
void ieee80211_txq_get_depth(struct ieee80211_txq *txq, unsigned long *frame_cnt, unsigned long *byte_cnt);
int ieee80211_start_tx_ba_session(struct ieee80211_sta *sta, u16 tid, u16 timeout);
void ieee80211_request_smps(struct ieee80211_vif *vif, unsigned link, enum ieee80211_smps_mode m);
void ieee80211_iter_keys(struct ieee80211_hw *hw, struct ieee80211_vif *vif, void (*it)(struct ieee80211_hw *, struct ieee80211_vif *, struct ieee80211_sta *, struct ieee80211_key_conf *, void *), void *data);
#define ieee80211_iter_keys_rcu ieee80211_iter_keys
int cfg80211_get_ies_channel_number(const u8 *ie, size_t len, enum nl80211_band band);
#endif
