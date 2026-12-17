/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: a socket buffer as the driver uses it: data with room before and after, and a queue. */
#ifndef WIFI_SKB_H
#define WIFI_SKB_H
struct sk_buff {
	struct sk_buff *next, *prev;
	u8 *head, *data; u32 len, size;    /* head..head+size is the buffer; data..data+len the bytes */
	u16 queue_mapping, protocol, network_header, transport_header;
	u8 priority;
	char cb[48] __aligned(8);
};
struct sk_buff_head { struct sk_buff *next, *prev; u32 qlen; spinlock_t lock; };
struct sk_buff *alloc_skb(u32 size, gfp_t g);
void kfree_skb(struct sk_buff *s);
#define dev_alloc_skb(n) alloc_skb(n, 0)
#define dev_kfree_skb(s) kfree_skb(s)
#define dev_kfree_skb_any(s) kfree_skb(s)
#define dev_kfree_skb_irq(s) kfree_skb(s)
#define consume_skb(s) kfree_skb(s)
struct sk_buff *skb_copy(const struct sk_buff *s, gfp_t g);
static inline u8 *skb_tail_pointer(const struct sk_buff *s) { return s->data + s->len; }
static inline u32 skb_headroom(const struct sk_buff *s) { return (u32)(s->data - s->head); }
static inline u32 skb_tailroom(const struct sk_buff *s) { return s->size - skb_headroom(s) - s->len; }
static inline void skb_reserve(struct sk_buff *s, u32 n) { s->data += n; }
static inline void *skb_put(struct sk_buff *s, u32 n) { u8 *t = s->data + s->len; s->len += n; return t; }
static inline void *skb_put_zero(struct sk_buff *s, u32 n) { void *t = skb_put(s, n); memset(t, 0, n); return t; }
static inline void *skb_put_data(struct sk_buff *s, const void *d, u32 n) { void *t = skb_put(s, n); memcpy(t, d, n); return t; }
static inline void *skb_push(struct sk_buff *s, u32 n) { s->data -= n; s->len += n; return s->data; }
static inline void *skb_pull(struct sk_buff *s, u32 n) { if (n > s->len) return NULL; s->data += n; s->len -= n; return s->data; }
static inline void skb_trim(struct sk_buff *s, u32 n) { if (n < s->len) s->len = n; }
static inline u16 skb_get_queue_mapping(const struct sk_buff *s) { return s->queue_mapping; }
static inline void skb_set_queue_mapping(struct sk_buff *s, u16 q) { s->queue_mapping = q; }
static inline void skb_queue_head_init(struct sk_buff_head *q) { q->next = q->prev = (struct sk_buff *)q; q->qlen = 0; }
static inline u32 skb_queue_len(const struct sk_buff_head *q) { return q->qlen; }
static inline int skb_queue_empty(const struct sk_buff_head *q) { return q->next == (const struct sk_buff *)q; }
static inline void __skb_insert(struct sk_buff *n, struct sk_buff *prev, struct sk_buff *next, struct sk_buff_head *q) { n->next = next; n->prev = prev; next->prev = n; prev->next = n; q->qlen++; }
static inline void skb_queue_tail(struct sk_buff_head *q, struct sk_buff *n) { __skb_insert(n, q->prev, (struct sk_buff *)q, q); }
#define __skb_queue_tail skb_queue_tail
static inline void skb_queue_head(struct sk_buff_head *q, struct sk_buff *n) { __skb_insert(n, (struct sk_buff *)q, q->next, q); }
static inline void skb_unlink(struct sk_buff *s, struct sk_buff_head *q) { s->prev->next = s->next; s->next->prev = s->prev; s->next = s->prev = NULL; q->qlen--; }
#define __skb_unlink skb_unlink
static inline struct sk_buff *skb_peek(const struct sk_buff_head *q) { return skb_queue_empty(q) ? NULL : q->next; }
static inline struct sk_buff *skb_dequeue(struct sk_buff_head *q) { struct sk_buff *s = skb_peek(q); if (s) skb_unlink(s, q); return s; }
#define __skb_dequeue skb_dequeue
static inline void skb_queue_purge(struct sk_buff_head *q) { struct sk_buff *s; while ((s = skb_dequeue(q))) kfree_skb(s); }
#define skb_queue_walk_safe(q, s, t) for (s = (q)->next, t = s->next; s != (struct sk_buff *)(q); s = t, t = s->next)
#define skb_queue_walk(q, s) for (s = (q)->next; s != (struct sk_buff *)(q); s = s->next)
static inline void skb_queue_splice_init(struct sk_buff_head *from, struct sk_buff_head *to) { struct sk_buff *s; while ((s = skb_dequeue(from))) skb_queue_tail(to, s); }
#define ip_hdr(s) ((struct iphdr *)((s)->data + (s)->network_header))
#define udp_hdr(s) ((struct udphdr *)((s)->data + (s)->transport_header))
#endif
