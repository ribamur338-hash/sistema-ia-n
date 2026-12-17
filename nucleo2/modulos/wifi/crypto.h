/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: WPA2-PSK and CCMP cryptography (crypto.c). */
#ifndef WIFI_CRYPTO_H
#define WIFI_CRYPTO_H
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
struct Aes { u8 rk[176]; };
void sha1(const u8 *p, u32 n, u8 out[20]);
void hmac_sha1(const u8 *key, u32 kl, const u8 *d, u32 n, u8 out[20]);
void hmac_sha1_v(const u8 *key, u32 kl, u32 parts, const u8 *const *p, const u32 *n, u8 out[20]);
void wpa_psk(const char *pass, const u8 *ssid, u32 ssid_len, u8 psk[32]);
void wpa_prf(const u8 *key, u32 kl, const char *label, const u8 *data, u32 dl, u8 *out, u32 olen);
void aes_key(struct Aes *a, const u8 key[16]);
void aes_enc(const struct Aes *a, const u8 in[16], u8 out[16]);
void aes_dec(const struct Aes *a, const u8 in[16], u8 out[16]);
int aes_unwrap(const u8 kek[16], const u8 *in, u32 n, u8 *out);
void ccmp_encrypt(const u8 tk[16], const u8 *hdr, u32 hl, u64 pn, u8 *data, u32 len);
int ccmp_decrypt(const u8 tk[16], const u8 *hdr, u32 hl, u64 pn, u8 *data, u32 len);
#endif
