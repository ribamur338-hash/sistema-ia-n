/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI2.MOD: what compat.c and wifi2.c share. */
#ifndef WIFI2_WIFI_H
#define WIFI2_WIFI_H
struct ieee80211_vif; struct ieee80211_sta; struct sk_buff;
extern struct ieee80211_vif *wifi_vif;
extern struct ieee80211_sta *wifi_sta;
extern volatile int wifi_vif_up, wifi_sta_up, wifi_lost;
extern u8 wifi_bssid[6];
void wifi_rx(struct sk_buff *skb);
void wifi_tx_status(struct sk_buff *skb);
extern struct ieee80211_hw *wifi_hw; extern int wifi_probing;
struct pci_dev; struct pci_device_id; struct pci_driver;
extern struct pci_driver *const wifi_driver;
int wifi_find(struct pci_dev *d, const struct pci_device_id **found);
int wifi_memory(void);
void wifi_poll(void);
void wifi_rx_drain(void);
void wifi_pump(void);
void wifi_dump(const char *why);
void wifi_run_works(void);
void wifi_log_init(void);
void wifi_log_text(const char *s);
void wifi_time_init(void);
extern char *wifi_log_buf;
extern volatile u32 wifi_log_len, wifi_log_wrapped;
#endif
