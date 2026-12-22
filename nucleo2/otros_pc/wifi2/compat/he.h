/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI2.MOD: the 802.11ax (HE) and 802.11be (EHT) structures rtw89 names, by the standard's layout. */
#ifndef WIFI2_HE_H
#define WIFI2_HE_H
struct ieee80211_he_cap_elem { u8 mac_cap_info[6], phy_cap_info[11]; } __packed;
struct ieee80211_he_mcs_nss_supp { __le16 rx_mcs_80, tx_mcs_80, rx_mcs_160, tx_mcs_160, rx_mcs_80p80, tx_mcs_80p80; } __packed;
struct ieee80211_he_operation { __le32 he_oper_params; __le16 he_mcs_nss_set; u8 optional[]; } __packed;
struct ieee80211_he_6ghz_oper { u8 primary, control, ccfs0, ccfs1, minrate; } __packed;
struct ieee80211_he_6ghz_capa { __le16 capa; } __packed;
struct ieee80211_he_mu_edca_param_ac_rec { u8 aifsn, ecw_min_max, mu_edca_timer; } __packed;
struct ieee80211_he_obss_pd { bool enable; u8 sr_ctrl, non_srg_max_offset, min_offset, max_offset, bss_color_bitmap[8], partial_bssid_bitmap[8]; };
struct cfg80211_he_bss_color { u8 color; bool enabled, partial; };
struct ieee80211_sta_he_cap { bool has_he; struct ieee80211_he_cap_elem he_cap_elem; struct ieee80211_he_mcs_nss_supp he_mcs_nss_supp; u8 ppe_thres[25]; };
struct ieee80211_eht_cap_elem_fixed { u8 mac_cap_info[2], phy_cap_info[9]; } __packed;
struct ieee80211_eht_mcs_nss_supp_20mhz_only { union { struct { u8 rx_tx_mcs7_max_nss, rx_tx_mcs9_max_nss, rx_tx_mcs11_max_nss, rx_tx_mcs13_max_nss; }; u8 rx_tx_max_nss[4]; }; };
struct ieee80211_eht_mcs_nss_supp_bw { union { struct { u8 rx_tx_mcs9_max_nss, rx_tx_mcs11_max_nss, rx_tx_mcs13_max_nss; }; u8 rx_tx_max_nss[3]; }; };
struct ieee80211_eht_mcs_nss_supp { union { struct ieee80211_eht_mcs_nss_supp_20mhz_only only_20mhz; struct { struct ieee80211_eht_mcs_nss_supp_bw _80, _160, _320; } bw; }; } __packed;
struct ieee80211_sta_eht_cap { bool has_eht; struct ieee80211_eht_cap_elem_fixed eht_cap_elem; struct ieee80211_eht_mcs_nss_supp eht_mcs_nss_supp; u8 eht_ppe_thres[32]; };
struct ieee80211_sband_iftype_data { u16 types_mask; struct ieee80211_sta_he_cap he_cap; struct ieee80211_he_6ghz_capa he_6ghz_capa; struct ieee80211_sta_eht_cap eht_cap; };
struct ieee80211_p2p_noa_desc { u8 count; __le32 duration, interval, start_time; } __packed;
struct ieee80211_p2p_noa_attr { u8 index, oppps_ctwindow; struct ieee80211_p2p_noa_desc desc[4]; } __packed;
struct ieee80211_parsed_tpe_eirp { bool valid; s8 power[5]; u8 count; };
struct ieee80211_parsed_tpe_psd { bool valid; s8 power[16]; u8 count, n; };
struct ieee80211_parsed_tpe { struct ieee80211_parsed_tpe_eirp max_local[2], max_reg_client[2]; struct ieee80211_parsed_tpe_psd psd_local[2], psd_reg_client[2]; };
enum ieee80211_ap_reg_power { IEEE80211_REG_UNSET_AP, IEEE80211_REG_LPI_AP, IEEE80211_REG_SP_AP, IEEE80211_REG_VLP_AP };
struct ieee80211_radiotap_he { __le16 data1, data2, data3, data4, data5, data6; };
struct ieee80211_radiotap_he_mu { __le16 flags1, flags2; u8 ru_ch1[4], ru_ch2[4]; };
struct ieee80211_radiotap_eht { __le32 known, data[9], user_info[]; } __packed;
struct ieee80211_radiotap_eht_usig { __le32 common, value, mask; } __packed;
struct ieee80211_radiotap_tlv { __le16 type, len; u8 data[]; } __packed;
struct ieee80211_radiotap_vht { __le16 known; u8 flags, bandwidth, mcs_nss[4], coding, group_id; __le16 partial_aid; } __packed;
struct element { u8 id, datalen; u8 data[]; } __packed;
struct cfg80211_bss_ies { u64 tsf; int len; bool from_beacon; u8 data[]; };
struct cfg80211_bss { struct ieee80211_channel *channel; const struct cfg80211_bss_ies *ies, *beacon_ies, *proberesp_ies; s32 signal; u16 beacon_interval, capability; u8 bssid[6]; };
struct survey_info { struct ieee80211_channel *channel; u64 time, time_busy; u32 filled; s8 noise; };
struct ieee80211_trigger { __le16 frame_control, duration; u8 ra[6], ta[6]; __le64 common_info; u8 variable[]; } __packed;
struct ieee80211_reg_rule { u32 flags; };
struct ieee80211_regdomain { u32 n_reg_rules; char alpha2[3]; int dfs_region; struct ieee80211_reg_rule reg_rules[]; };
#endif
