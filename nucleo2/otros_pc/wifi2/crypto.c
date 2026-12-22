/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: the cryptography of WPA2-PSK with CCMP, written from the standards (FIPS 180 SHA-1, RFC 2104 HMAC,
 * RFC 2898 PBKDF2, IEEE 802.11 PRF and CCMP, FIPS 197 AES, RFC 3394 key wrap, RFC 3610 CCM). No outside code.
 * Checked against the standards' test vectors (prueba_crypto.c, on the Lenovo). */
#include "crypto.h"

static void *cmemcpy(void *d, const void *s, unsigned long n) { u8 *p = d; const u8 *q = s; while (n--) *p++ = *q++; return d; }
static void cmemset(void *d, int c, unsigned long n) { u8 *p = d; while (n--) *p++ = (u8)c; }

/* ---- SHA-1 ---- */
struct Sha1 { u32 h[5]; u64 len; u8 buf[64]; u32 n; };
static u32 rol(u32 x, int n) { return (x << n) | (x >> (32 - n)); }
static void sha1_block(struct Sha1 *s, const u8 *p) {
	u32 w[80];
	for (int i = 0; i < 16; i++) w[i] = (u32)p[4 * i] << 24 | (u32)p[4 * i + 1] << 16 | (u32)p[4 * i + 2] << 8 | p[4 * i + 3];
	for (int i = 16; i < 80; i++) w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
	u32 a = s->h[0], b = s->h[1], c = s->h[2], d = s->h[3], e = s->h[4];
	for (int i = 0; i < 80; i++) {
		u32 f, k;
		if (i < 20) { f = (b & c) | (~b & d); k = 0x5a827999; } else if (i < 40) { f = b ^ c ^ d; k = 0x6ed9eba1; }
		else if (i < 60) { f = (b & c) | (b & d) | (c & d); k = 0x8f1bbcdc; } else { f = b ^ c ^ d; k = 0xca62c1d6; }
		u32 t = rol(a, 5) + f + e + k + w[i]; e = d; d = c; c = rol(b, 30); b = a; a = t;
	}
	s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d; s->h[4] += e;
}
static void sha1_init(struct Sha1 *s) { s->h[0] = 0x67452301; s->h[1] = 0xefcdab89; s->h[2] = 0x98badcfe; s->h[3] = 0x10325476; s->h[4] = 0xc3d2e1f0; s->len = 0; s->n = 0; }
static void sha1_add(struct Sha1 *s, const u8 *p, u32 n) {
	s->len += n;
	while (n) { u32 k = 64 - s->n < n ? 64 - s->n : n; cmemcpy(s->buf + s->n, p, k); s->n += k; p += k; n -= k; if (s->n == 64) { sha1_block(s, s->buf); s->n = 0; } }
}
static void sha1_end(struct Sha1 *s, u8 out[20]) {
	u64 bits = s->len * 8; u8 pad = 0x80; sha1_add(s, &pad, 1); pad = 0;
	while (s->n != 56) sha1_add(s, &pad, 1);
	u8 l[8]; for (int i = 0; i < 8; i++) l[i] = (u8)(bits >> (56 - 8 * i)); sha1_add(s, l, 8);
	for (int i = 0; i < 5; i++) { out[4 * i] = (u8)(s->h[i] >> 24); out[4 * i + 1] = (u8)(s->h[i] >> 16); out[4 * i + 2] = (u8)(s->h[i] >> 8); out[4 * i + 3] = (u8)s->h[i]; }
}
void sha1(const u8 *p, u32 n, u8 out[20]) { struct Sha1 s; sha1_init(&s); sha1_add(&s, p, n); sha1_end(&s, out); }

/* ---- HMAC-SHA1 over several pieces ---- */
void hmac_sha1_v(const u8 *key, u32 kl, u32 parts, const u8 *const *p, const u32 *n, u8 out[20]) {
	u8 k[64], t[20]; cmemset(k, 0, 64);
	if (kl > 64) sha1(key, kl, k); else cmemcpy(k, key, kl);
	struct Sha1 s; u8 pad[64];
	for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x36;
	sha1_init(&s); sha1_add(&s, pad, 64); for (u32 i = 0; i < parts; i++) sha1_add(&s, p[i], n[i]); sha1_end(&s, t);
	for (int i = 0; i < 64; i++) pad[i] = k[i] ^ 0x5c;
	sha1_init(&s); sha1_add(&s, pad, 64); sha1_add(&s, t, 20); sha1_end(&s, out);
}
void hmac_sha1(const u8 *key, u32 kl, const u8 *d, u32 n, u8 out[20]) { hmac_sha1_v(key, kl, 1, &d, &n, out); }

/* ---- the PSK from the passphrase: PBKDF2-HMAC-SHA1, 4096 rounds, 32 bytes (IEEE 802.11 J.4) ---- */
void wpa_psk(const char *pass, const u8 *ssid, u32 ssid_len, u8 psk[32]) {
	u32 pl = 0; while (pass[pl]) pl++;
	for (u32 blk = 1; blk <= 2; blk++) {
		u8 salt[36], u[20], t[20]; cmemcpy(salt, ssid, ssid_len); salt[ssid_len] = (u8)(blk >> 24); salt[ssid_len + 1] = (u8)(blk >> 16); salt[ssid_len + 2] = (u8)(blk >> 8); salt[ssid_len + 3] = (u8)blk;
		hmac_sha1((const u8 *)pass, pl, salt, ssid_len + 4, u); cmemcpy(t, u, 20);
		for (int i = 1; i < 4096; i++) { hmac_sha1((const u8 *)pass, pl, u, 20, u); for (int j = 0; j < 20; j++) t[j] ^= u[j]; }
		cmemcpy(psk + (blk - 1) * 20, t, blk == 1 ? 20 : 12);
	}
}

/* ---- PRF-n of IEEE 802.11 (12.7.1.2): HMAC-SHA1(K, label || 0 || data || i) ---- */
void wpa_prf(const u8 *key, u32 kl, const char *label, const u8 *data, u32 dl, u8 *out, u32 olen) {
	u32 ll = 0; while (label[ll]) ll++;
	u8 zero = 0, i = 0, h[20];
	for (u32 done = 0; done < olen; i++) {
		const u8 *p[4] = {(const u8 *)label, &zero, data, &i}; u32 n[4] = {ll, 1, dl, 1};
		hmac_sha1_v(key, kl, 4, p, n, h);
		u32 k = olen - done < 20 ? olen - done : 20; cmemcpy(out + done, h, k); done += k;
	}
}

/* ---- AES-128 ---- */
static u8 SB[256], ISB[256];
static u8 xt(u8 x) { return (u8)((x << 1) ^ ((x >> 7) * 0x1b)); }
static u8 gmul(u8 a, u8 b) { u8 r = 0; while (b) { if (b & 1) r ^= a; a = xt(a); b >>= 1; } return r; }
static void aes_tables(void) {
	if (SB[0] == 0x63) return;
	u8 p = 1, q = 1;
	do {
		p = p ^ (u8)(p << 1) ^ (p & 0x80 ? 0x1b : 0);
		q ^= q << 1; q ^= q << 2; q ^= q << 4; if (q & 0x80) q ^= 0x09;
		u8 x = q ^ (u8)((q << 1) | (q >> 7)) ^ (u8)((q << 2) | (q >> 6)) ^ (u8)((q << 3) | (q >> 5)) ^ (u8)((q << 4) | (q >> 4));
		SB[p] = x ^ 0x63;
	} while (p != 1);
	SB[0] = 0x63;
	for (int i = 0; i < 256; i++) ISB[SB[i]] = (u8)i;
}
void aes_key(struct Aes *a, const u8 key[16]) {
	aes_tables(); u8 *w = a->rk; cmemcpy(w, key, 16); u8 rc = 1;
	for (int i = 16; i < 176; i += 4) {
		u8 t[4] = {w[i - 4], w[i - 3], w[i - 2], w[i - 1]};
		if (i % 16 == 0) { u8 x = t[0]; t[0] = SB[t[1]] ^ rc; t[1] = SB[t[2]]; t[2] = SB[t[3]]; t[3] = SB[x]; rc = xt(rc); }
		for (int j = 0; j < 4; j++) w[i + j] = w[i - 16 + j] ^ t[j];
	}
}
void aes_enc(const struct Aes *a, const u8 in[16], u8 out[16]) {
	u8 s[16]; for (int i = 0; i < 16; i++) s[i] = in[i] ^ a->rk[i];
	for (int r = 1; r <= 10; r++) {
		u8 t[16];
		for (int i = 0; i < 16; i++) t[i] = SB[s[(i + 4 * (i % 4)) % 16]];   /* SubBytes + ShiftRows */
		if (r < 10) for (int c = 0; c < 4; c++) { u8 *m = t + 4 * c, a0 = m[0], a1 = m[1], a2 = m[2], a3 = m[3];
			m[0] = xt(a0) ^ xt(a1) ^ a1 ^ a2 ^ a3; m[1] = a0 ^ xt(a1) ^ xt(a2) ^ a2 ^ a3; m[2] = a0 ^ a1 ^ xt(a2) ^ xt(a3) ^ a3; m[3] = xt(a0) ^ a0 ^ a1 ^ a2 ^ xt(a3); }
		for (int i = 0; i < 16; i++) s[i] = t[i] ^ a->rk[16 * r + i];
	}
	cmemcpy(out, s, 16);
}
void aes_dec(const struct Aes *a, const u8 in[16], u8 out[16]) {
	u8 s[16]; for (int i = 0; i < 16; i++) s[i] = in[i] ^ a->rk[160 + i];
	for (int r = 9; r >= 0; r--) {
		u8 t[16];
		for (int i = 0; i < 16; i++) t[(i + 4 * (i % 4)) % 16] = ISB[s[i]];   /* InvShiftRows + InvSubBytes */
		for (int i = 0; i < 16; i++) t[i] ^= a->rk[16 * r + i];
		if (r > 0) for (int c = 0; c < 4; c++) { u8 *m = t + 4 * c, a0 = m[0], a1 = m[1], a2 = m[2], a3 = m[3];
			m[0] = gmul(a0, 14) ^ gmul(a1, 11) ^ gmul(a2, 13) ^ gmul(a3, 9); m[1] = gmul(a0, 9) ^ gmul(a1, 14) ^ gmul(a2, 11) ^ gmul(a3, 13);
			m[2] = gmul(a0, 13) ^ gmul(a1, 9) ^ gmul(a2, 14) ^ gmul(a3, 11); m[3] = gmul(a0, 11) ^ gmul(a1, 13) ^ gmul(a2, 9) ^ gmul(a3, 14); }
		cmemcpy(s, t, 16);
	}
	cmemcpy(out, s, 16);
}

/* ---- AES key unwrap (RFC 3394): the GTK from message 3. n = length of the wrapped data (8 more than the key). ---- */
int aes_unwrap(const u8 kek[16], const u8 *in, u32 n, u8 *out) {
	if (n < 24 || n % 8) return 0;
	struct Aes a; aes_key(&a, kek); u32 blocks = n / 8 - 1; u8 A[8], b[16];
	cmemcpy(A, in, 8); cmemcpy(out, in + 8, n - 8);
	for (int j = 5; j >= 0; j--) for (u32 i = blocks; i >= 1; i--) {
		u64 t = (u64)blocks * (u32)j + i;
		cmemcpy(b, A, 8); for (int k = 0; k < 8; k++) b[7 - k] ^= (u8)(t >> (8 * k));
		cmemcpy(b + 8, out + (i - 1) * 8, 8); aes_dec(&a, b, b);
		cmemcpy(A, b, 8); cmemcpy(out + (i - 1) * 8, b + 8, 8);
	}
	for (int k = 0; k < 8; k++) if (A[k] != 0xa6) return 0;
	return 1;
}

/* ---- CCMP (IEEE 802.11 12.5.3): CCM with an 8-byte MIC, 13-byte nonce (priority, A2, PN), AAD from the header.
 * hdr: the 802.11 header (hl bytes); the 8-byte CCMP header follows it in the frame. ---- */
static void ccmp_nonce_aad(const u8 *hdr, u32 hl, u64 pn, u8 nonce[13], u8 aad[32], u32 *alen) {
	u16 fc = hdr[0] | hdr[1] << 8; int qos = (fc & 0x008c) == 0x0088, a4 = (fc & 0x0300) == 0x0300;
	u8 prio = qos ? hdr[a4 ? 30 : 24] & 15 : 0;
	nonce[0] = prio; cmemcpy(nonce + 1, hdr + 10, 6); for (int i = 0; i < 6; i++) nonce[7 + i] = (u8)(pn >> (40 - 8 * i));
	/* AAD: FC masked (subtype bits 4-6 for data, retry, PM, more data cleared; protected set), A1-A3, SC masked
	 * to the fragment number, A4 if there, QoS control masked to the TID. */
	u8 *a = aad + 2; u32 n = 0;
	a[n++] = (u8)(hdr[0] & ((fc & 0x000c) == 0x0008 ? 0x8f : 0xff)); a[n++] = (u8)((hdr[1] & 0xc7) | 0x40);
	cmemcpy(a + n, hdr + 4, 18); n += 18;
	a[n++] = hdr[22] & 0x0f; a[n++] = 0;
	if (a4) { cmemcpy(a + n, hdr + 24, 6); n += 6; }
	if (qos) { a[n++] = hdr[a4 ? 30 : 24] & 0x0f; a[n++] = 0; }
	(void)hl; aad[0] = (u8)(n >> 8); aad[1] = (u8)n; *alen = n + 2;
}
static void ccm_mic(const struct Aes *a, const u8 nonce[13], const u8 *aad, u32 alen, const u8 *m, u32 len, u8 mic[16]) {
	u8 x[16], b[16]; b[0] = 0x59; cmemcpy(b + 1, nonce, 13); b[14] = (u8)(len >> 8); b[15] = (u8)len;   /* flags: Adata, M=8, L=2 */
	aes_enc(a, b, x);
	for (u32 i = 0; i < alen; i += 16) { for (u32 k = 0; k < 16; k++) x[k] ^= i + k < alen ? aad[i + k] : 0; aes_enc(a, x, x); }
	for (u32 i = 0; i < len; i += 16) { for (u32 k = 0; k < 16 && i + k < len; k++) x[k] ^= m[i + k]; aes_enc(a, x, x); }
	cmemcpy(mic, x, 16);
}
static void ccm_ctr(const struct Aes *a, const u8 nonce[13], u16 i, u8 out[16]) { u8 b[16]; b[0] = 1; cmemcpy(b + 1, nonce, 13); b[14] = (u8)(i >> 8); b[15] = (u8)i; aes_enc(a, b, out); }
/* Encrypts data (len bytes) in place and writes the MIC after it (8 bytes). */
void ccmp_encrypt(const u8 tk[16], const u8 *hdr, u32 hl, u64 pn, u8 *data, u32 len) {
	struct Aes a; aes_key(&a, tk); u8 nonce[13], aad[32], mic[16], s[16]; u32 alen;
	ccmp_nonce_aad(hdr, hl, pn, nonce, aad, &alen); ccm_mic(&a, nonce, aad, alen, data, len, mic);
	for (u32 i = 0; i < len; i += 16) { ccm_ctr(&a, nonce, (u16)(i / 16 + 1), s); for (u32 k = 0; k < 16 && i + k < len; k++) data[i + k] ^= s[k]; }
	ccm_ctr(&a, nonce, 0, s); for (int k = 0; k < 8; k++) data[len + k] = mic[k] ^ s[k];
}
/* Decrypts data (len bytes, the MIC follows) in place; 1 when the MIC is right. */
int ccmp_decrypt(const u8 tk[16], const u8 *hdr, u32 hl, u64 pn, u8 *data, u32 len) {
	struct Aes a; aes_key(&a, tk); u8 nonce[13], aad[32], mic[16], s[16], want[8]; u32 alen;
	ccmp_nonce_aad(hdr, hl, pn, nonce, aad, &alen);
	ccm_ctr(&a, nonce, 0, s); for (int k = 0; k < 8; k++) want[k] = data[len + k] ^ s[k];
	for (u32 i = 0; i < len; i += 16) { ccm_ctr(&a, nonce, (u16)(i / 16 + 1), s); for (u32 k = 0; k < 16 && i + k < len; k++) data[i + k] ^= s[k]; }
	ccm_mic(&a, nonce, aad, alen, data, len, mic);
	u8 d = 0; for (int k = 0; k < 8; k++) d |= mic[k] ^ want[k];
	return d == 0;
}
