/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI.MOD: what rtw88 (Realtek's Linux driver, BSD-3-Clause) needs of Linux, on Sistema IA Ñ. Only what the files
 * built here use. No mac80211 here: its structures are kept as plain data that wifi.c fills (one station, one
 * interface); its calls are wifi.c's own (compat.c). Locks are not needed: one task drives the chip. */
#ifndef WIFI_COMPAT_H
#define WIFI_COMPAT_H
/* As Linux on x86 (2026-11-24: without it rtw88's bitfield structs took the big-endian layout; the PHY tables'
 * conditions were read as register writes and the BB table switched the MAC off on the HP). */
#define __LITTLE_ENDIAN 1234
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32; typedef unsigned long long u64;
typedef signed char s8; typedef short s16; typedef int s32; typedef long long s64;
typedef u16 __le16; typedef u32 __le32; typedef u64 __le64; typedef u16 __be16; typedef u32 __be32;
typedef u8 __u8; typedef u16 __u16; typedef u32 __u32; typedef u64 __u64; typedef s8 __s8;
typedef long ssize_t; typedef unsigned gfp_t; typedef u64 dma_addr_t; typedef long long loff_t;
typedef struct { volatile int counter; } atomic_t;
typedef struct { int x; } spinlock_t;
typedef struct { int x; } wait_queue_head_t;

#define __packed __attribute__((packed))
#define __aligned(x) __attribute__((aligned(x)))
#define __maybe_unused __attribute__((unused))
#define __always_unused __attribute__((unused))
#define __must_check
#define __init
#define __exit
#define __iomem
#define __rcu
#define __force
#define __bitwise
#define __counted_by(x)
#define __nonstring
#define fallthrough __attribute__((fallthrough))
#define likely(x) __builtin_expect(!!(x), 1)
#define unlikely(x) __builtin_expect(!!(x), 0)
#define READ_ONCE(x) (*(volatile __typeof__(x) *)&(x))
#define WRITE_ONCE(x, v) (*(volatile __typeof__(x) *)&(x) = (v))
#define EXPORT_SYMBOL(x)
#define EXPORT_SYMBOL_GPL(x)
#define MODULE_LICENSE(x)
#define MODULE_AUTHOR(x)
#define MODULE_DESCRIPTION(x)
#define MODULE_FIRMWARE(x)
#define module_param_named(a, b, c, d)
#define MODULE_PARM_DESC(a, b)
#define BUILD_BUG_ON(c) _Static_assert(!(c), #c)
#define static_assert(c, ...) _Static_assert(c, #c)
#define ARRAY_SIZE(a) (sizeof(a) / sizeof((a)[0]))
#define min(a, b) ((a) < (b) ? (a) : (b))
#define max(a, b) ((a) > (b) ? (a) : (b))
#define min_t(t, a, b) ((t)(a) < (t)(b) ? (t)(a) : (t)(b))
#define max_t(t, a, b) ((t)(a) > (t)(b) ? (t)(a) : (t)(b))
#define clamp(v, lo, hi) min(max(v, lo), hi)
#define clamp_t(t, v, lo, hi) min_t(t, max_t(t, v, lo), hi)
#define abs(x) ({ __typeof__(x) _x = (x); _x < 0 ? -_x : _x; })
#define swap(a, b) do { __typeof__(a) _t = (a); (a) = (b); (b) = _t; } while (0)
#define DIV_ROUND_UP(n, d) (((n) + (d) - 1) / (d))
#define roundup(x, y) ((((x) + ((y) - 1)) / (y)) * (y))
#define round_up(x, y) ((((x) - 1) | ((y) - 1)) + 1)
#define ALIGN(x, a) (((x) + (a) - 1) & ~((__typeof__(x))(a) - 1))
#define IS_ALIGNED(x, a) (((x) & ((a) - 1)) == 0)
#define container_of(p, t, m) ((t *)((char *)(p) - offsetof(t, m)))
#define offsetofend(t, m) (offsetof(t, m) + sizeof(((t *)0)->m))
#define sizeof_field(t, m) sizeof(((t *)0)->m)
#define struct_size(p, m, n) (sizeof(*(p)) + sizeof((p)->m[0]) * (n))
#define flex_array_size(p, m, n) (sizeof((p)->m[0]) * (n))
#define IS_ENABLED(x) 0
#define WARN_ON(c) ({ int _c = !!(c); if (_c) wifi_warn(__FILE__, __LINE__); _c; })
#define WARN_ON_ONCE(c) WARN_ON(c)
#define WARN(c, ...) WARN_ON(c)
#define WARN_ONCE(c, ...) WARN_ON(c)
#define BUG_ON(c) WARN_ON(c)
#define might_sleep()
#define lockdep_assert_held(l) do { (void)(l); } while (0)
#define lockdep_assert_wiphy(w) do { (void)(w); } while (0)
#define U8_MAX 0xff
#define S8_MAX 127
#define S8_MIN (-128)
#define U16_MAX 0xffff
#define U32_MAX 0xffffffffu
#define S32_MAX 0x7fffffff
#define INT_MAX 0x7fffffff
#define HZ 1000
#define GFP_KERNEL 0u
#define GFP_ATOMIC 0u
#define __GFP_ZERO 0u

/* errors */
#define EPERM 1
#define ENOENT 2
#define EIO 5
#define ENXIO 6
#define E2BIG 7
#define EAGAIN 11
#define ENOMEM 12
#define EBUSY 16
#define EEXIST 17
#define ENODEV 19
#define EINVAL 22
#define ENOSPC 28
#define ERANGE 34
#define ENODATA 61
#define EOPNOTSUPP 95
#define ENOBUFS 105
#define ETIMEDOUT 110
#define EINPROGRESS 115
#define ENOTSUPP 524
#define EALREADY 114
#define EPIPE 32
#define EILSEQ 84
#define ETIME 62
#define ECOMM 70
#define EPROTO 71
#define EOVERFLOW 75
#define ESHUTDOWN 108
#define IS_ERR(p) ((unsigned long)(p) >= (unsigned long)-4095)
#define PTR_ERR(p) ((long)(p))
#define ERR_PTR(e) ((void *)(long)(e))

/* bits */
#define BIT(n) (1UL << (n))
#define BIT_ULL(n) (1ULL << (n))
#define GENMASK(h, l) (((~0UL) << (l)) & (~0UL >> (63 - (h))))
#define GENMASK_ULL(h, l) GENMASK(h, l)
#define BITS_PER_LONG 64
#define BITS_TO_LONGS(n) DIV_ROUND_UP(n, 64)
#define DECLARE_BITMAP(name, bits) unsigned long name[BITS_TO_LONGS(bits)]
#define __bf_shf(x) (__builtin_ffsll(x) - 1)
#define FIELD_PREP(m, v) ((__typeof__(m))(((u64)(v) << __bf_shf(m)) & (m)))
#define FIELD_GET(m, r) ((__typeof__(m))(((r) & (m)) >> __bf_shf(m)))
#define FIELD_MAX(m) ((__typeof__(m))((m) >> __bf_shf(m)))
#define u8_get_bits(v, m) ((u8)FIELD_GET(m, v))
#define u16_get_bits(v, m) ((u16)FIELD_GET(m, v))
#define u32_get_bits(v, m) ((u32)FIELD_GET(m, v))
#define u8_encode_bits(v, m) ((u8)FIELD_PREP(m, v))
#define u16_encode_bits(v, m) ((u16)FIELD_PREP(m, v))
#define u32_encode_bits(v, m) ((u32)FIELD_PREP(m, v))
#define le16_get_bits(v, m) ((u16)FIELD_GET(m, v))
#define le32_get_bits(v, m) ((u32)FIELD_GET(m, v))
#define le32_encode_bits(v, m) ((u32)FIELD_PREP(m, v))
#define le16_encode_bits(v, m) ((u16)FIELD_PREP(m, v))
#define u32p_replace_bits(p, v, m) (*(p) = (*(p) & ~(m)) | FIELD_PREP(m, v))
#define u8p_replace_bits(p, v, m) (*(p) = (u8)((*(p) & ~(m)) | FIELD_PREP(m, v)))
#define le32p_replace_bits(p, v, m) u32p_replace_bits(p, v, m)
#define hweight8(x) __builtin_popcount((u8)(x))
#define hweight32(x) __builtin_popcount((u32)(x))
#define hweight_long(x) __builtin_popcountl(x)
#define __ffs(x) (__builtin_ctzl(x))
#define ffs(x) __builtin_ffs(x)
#define fls(x) ((x) ? 32 - __builtin_clz(x) : 0)
#define __fls(x) (63 - __builtin_clzl(x))
#define ilog2(x) (63 - __builtin_clzll(x))
#define is_power_of_2(x) ((x) && !((x) & ((x) - 1)))
static inline void set_bit(long n, volatile unsigned long *a) { a[n / 64] |= 1UL << (n % 64); }
static inline void clear_bit(long n, volatile unsigned long *a) { a[n / 64] &= ~(1UL << (n % 64)); }
static inline int test_bit(long n, const volatile unsigned long *a) { return (a[n / 64] >> (n % 64)) & 1; }
static inline int test_and_set_bit(long n, volatile unsigned long *a) { int o = test_bit(n, a); set_bit(n, a); return o; }
static inline int test_and_clear_bit(long n, volatile unsigned long *a) { int o = test_bit(n, a); clear_bit(n, a); return o; }
#define __set_bit set_bit
#define __clear_bit clear_bit
static inline unsigned long find_next_zero_bit(const unsigned long *a, unsigned long n, unsigned long o) { for (; o < n; o++) if (!test_bit(o, a)) return o; return n; }
static inline unsigned long find_next_bit(const unsigned long *a, unsigned long n, unsigned long o) { for (; o < n; o++) if (test_bit(o, a)) return o; return n; }
#define find_first_zero_bit(a, n) find_next_zero_bit(a, n, 0)
#define find_first_bit(a, n) find_next_bit(a, n, 0)
#define for_each_set_bit(b, a, n) for ((b) = find_first_bit(a, n); (b) < (n); (b) = find_next_bit(a, n, (b) + 1))
static inline void bitmap_zero(unsigned long *a, unsigned n) { for (unsigned i = 0; i < BITS_TO_LONGS(n); i++) a[i] = 0; }
static inline int bitmap_empty(const unsigned long *a, unsigned n) { return find_first_bit(a, n) >= n; }

/* bytes */
#define cpu_to_le16(x) ((u16)(x))
#define cpu_to_le32(x) ((u32)(x))
#define cpu_to_le64(x) ((u64)(x))
#define le16_to_cpu(x) ((u16)(x))
#define le32_to_cpu(x) ((u32)(x))
#define le64_to_cpu(x) ((u64)(x))
#define cpu_to_be16(x) __builtin_bswap16(x)
#define cpu_to_be32(x) __builtin_bswap32(x)
#define be16_to_cpu(x) __builtin_bswap16(x)
#define be32_to_cpu(x) __builtin_bswap32(x)
#define htons(x) __builtin_bswap16(x)
#define ntohs(x) __builtin_bswap16(x)
#define __le16_to_cpu(x) ((u16)(x))
#define __le32_to_cpu(x) ((u32)(x))
#define le64_get_bits(v, m) ((u64)FIELD_GET(m, v))
#define u64_encode_bits(v, m) ((u64)FIELD_PREP(m, v))
#define min3(a, b, c) min(min(a, b), c)
#define max3(a, b, c) max(max(a, b), c)
#define le16_to_cpup(p) (*(const u16 *)(p))
#define le32_to_cpup(p) (*(const u32 *)(p))
#define le32_add_cpu(p, v) (*(p) += (v))
static inline u16 get_unaligned_le16(const void *p) { const u8 *b = p; return (u16)(b[0] | b[1] << 8); }
static inline u32 get_unaligned_le32(const void *p) { const u8 *b = p; return b[0] | b[1] << 8 | b[2] << 16 | (u32)b[3] << 24; }
static inline void put_unaligned_le16(u16 v, void *p) { u8 *b = p; b[0] = (u8)v; b[1] = (u8)(v >> 8); }
static inline void put_unaligned_le32(u32 v, void *p) { u8 *b = p; b[0] = (u8)v; b[1] = (u8)(v >> 8); b[2] = (u8)(v >> 16); b[3] = (u8)(v >> 24); }
static inline u8 bcd2bin(u8 v) { return (v & 15) + (v >> 4) * 10; }
static inline u8 bin2bcd(u8 v) { return (u8)(((v / 10) << 4) | (v % 10)); }

/* memory and strings (compat.c) */
void *memset(void *d, int c, size_t n);
void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n);
int memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
int snprintf(char *b, size_t n, const char *f, ...);
int scnprintf(char *b, size_t n, const char *f, ...);
void *wifi_malloc(size_t n);
void wifi_free(const void *p);
#define kmalloc(n, g) wifi_malloc(n)
#define kzalloc(n, g) wifi_malloc(n)
#define kcalloc(n, s, g) wifi_malloc((n) * (s))
#define vmalloc(n) wifi_malloc(n)
#define vzalloc(n) wifi_malloc(n)
#define kmemdup(p, n, g) ({ void *_q = wifi_malloc(n); if (_q) memcpy(_q, p, n); _q; })
#define kfree(p) wifi_free(p)
#define vfree(p) wifi_free(p)
#define kfree_sensitive(p) wifi_free(p)
#define kmalloc_obj(t, ...) ((__typeof__(t) *)wifi_malloc(sizeof(t)))
#define kzalloc_obj(t, ...) ((__typeof__(t) *)wifi_malloc(sizeof(t)))
#define kmalloc_array(n, s, g) wifi_malloc((n) * (s))
#define devm_kzalloc(d, n, g) wifi_malloc(n)
#define memzero_explicit(p, n) memset(p, 0, n)
#define ether_addr_copy(d, s) memcpy(d, s, 6)
#define ether_addr_equal(a, b) (!memcmp(a, b, 6))
#define eth_zero_addr(a) memset(a, 0, 6)
#define eth_broadcast_addr(a) memset(a, 0xff, 6)
static inline int is_zero_ether_addr(const u8 *a) { return !(a[0] | a[1] | a[2] | a[3] | a[4] | a[5]); }
static inline int is_broadcast_ether_addr(const u8 *a) { return (a[0] & a[1] & a[2] & a[3] & a[4] & a[5]) == 0xff; }
static inline int is_multicast_ether_addr(const u8 *a) { return a[0] & 1; }
static inline int is_valid_ether_addr(const u8 *a) { return !is_multicast_ether_addr(a) && !is_zero_ether_addr(a); }
void eth_random_addr(u8 *a);
#define ETH_ALEN 6
#define ETH_HLEN 14
#define ETH_P_IP 0x0800
#define ETH_P_PAE 0x888e
#define IPPROTO_UDP 17

/* time */
u64 wifi_ms(void);
void wifi_sleep_ms(u32 ms);
void wifi_udelay(u32 us);
extern volatile unsigned long jiffies;
#define udelay(us) wifi_udelay(us)
#define ndelay(ns) wifi_udelay(1)
#define mdelay(ms) wifi_udelay((ms) * 1000)
#define msleep(ms) wifi_sleep_ms(ms)
#define usleep_range(a, b) wifi_udelay(a)
#define fsleep(us) wifi_udelay(us)
#define msecs_to_jiffies(m) ((unsigned long)(m))
#define jiffies_to_msecs(j) ((unsigned)(j))
#define usecs_to_jiffies(u) ((unsigned long)((u) / 1000 + 1))
#define time_after(a, b) ((long)((b) - (a)) < 0)
#define time_before(a, b) time_after(b, a)
#define ktime_get_boottime_seconds() (wifi_ms() / 1000)
#define read_poll_timeout(op, val, cond, sleep_us, timeout_us, sleep_before, args...) ({ \
	u64 _end = wifi_ms() + (timeout_us) / 1000 + 1; int _r = 0; \
	if (sleep_before && (sleep_us)) wifi_udelay(sleep_us); \
	for (;;) { (val) = op(args); if (cond) break; if (wifi_ms() > _end) { (val) = op(args); _r = (cond) ? 0 : -ETIMEDOUT; break; } if (sleep_us) wifi_udelay(sleep_us); } _r; })
#define read_poll_timeout_atomic(op, val, cond, delay_us, timeout_us, delay_before, args...) \
	read_poll_timeout(op, val, cond, delay_us, timeout_us, delay_before, args)
#define readx_poll_timeout(op, addr, val, cond, sleep_us, timeout_us) read_poll_timeout(op, val, cond, sleep_us, timeout_us, false, addr)

/* locks, works, completions: one task drives everything; works run when wifi.c calls them */
struct mutex { int x; };
#define mutex_init(m) ((void)(m))
#define mutex_destroy(m) ((void)(m))
#define mutex_lock(m) ((void)(m))
#define mutex_unlock(m) ((void)(m))
#define spin_lock_init(l) ((void)(l))
#define spin_lock(l) ((void)(l))
#define spin_unlock(l) ((void)(l))
#define spin_lock_bh(l) ((void)(l))
#define spin_unlock_bh(l) ((void)(l))
#define spin_lock_irqsave(l, f) ((void)(l), (f) = 0)
#define spin_unlock_irqrestore(l, f) ((void)(l), (void)(f))
#define rcu_read_lock() do {} while (0)
#define rcu_read_unlock() do {} while (0)
#define synchronize_rcu() do {} while (0)
#define rcu_dereference(p) (p)
#define rcu_assign_pointer(p, v) ((p) = (v))
#define init_waitqueue_head(w) ((void)(w))
#define wake_up(w) ((void)(w))
#define atomic_set(a, v) ((a)->counter = (v))
#define atomic_read(a) ((a)->counter)
#define atomic_inc(a) ((a)->counter++)
#define atomic_dec(a) ((a)->counter--)
#define atomic_inc_return(a) (++(a)->counter)
struct work_struct { void (*func)(struct work_struct *); int pending; };
struct delayed_work { struct work_struct work; u64 due; };
struct timer_list { void (*function)(struct timer_list *); u64 due; };
#define INIT_WORK(w, f) ((w)->func = (f), (w)->pending = 0)
#define INIT_DELAYED_WORK(w, f) ((w)->work.func = (f), (w)->work.pending = 0, (w)->due = 0)
#define to_delayed_work(w) container_of(w, struct delayed_work, work)
#define timer_setup(t, f, fl) ((t)->function = (f), (t)->due = 0)
#define timer_delete_sync(t) ((t)->due = 0)
#define del_timer_sync(t) ((t)->due = 0)
#define mod_timer(t, d) ((t)->due = (d))
#define from_timer(v, t, f) container_of(t, __typeof__(*v), f)
#define timer_container_of(v, t, f) container_of(t, __typeof__(*v), f)
void wifi_queue_work(struct work_struct *w);
void wifi_queue_delayed(struct delayed_work *w, unsigned long ms);
#define schedule_work(w) wifi_queue_work(w)
#define queue_work(q, w) wifi_queue_work(w)
struct workqueue_struct { int x; };
extern struct workqueue_struct wifi_wq;
#define WQ_UNBOUND 0
#define WQ_HIGHPRI 0
#define alloc_workqueue(...) (&wifi_wq)
#define destroy_workqueue(q) ((void)(q))
#define create_singlethread_workqueue(n) (&wifi_wq)
#define round_jiffies_relative(j) (j)
#define wait_event_timeout(wq, cond, t) ({ u64 _e = wifi_ms() + (t); while (!(cond) && wifi_ms() < _e) wifi_sleep_ms(1); (cond) ? 1 : 0; })
#define cancel_work_sync(w) ((w)->pending = 0)
#define cancel_delayed_work_sync(w) ((w)->work.pending = 0)
#define cancel_delayed_work(w) ((w)->work.pending = 0)
#define flush_work(w) ((void)(w))
#define delayed_work_pending(w) ((w)->work.pending)
struct completion { volatile int done; };
#define init_completion(c) ((c)->done = 0)
#define reinit_completion(c) ((c)->done = 0)
static inline void complete(struct completion *c) { c->done = 1; }
static inline void complete_all(struct completion *c) { c->done = 1; }
#define completion_done(c) ((c)->done)
unsigned long wifi_wait_completion(struct completion *c, unsigned long ms);
#define wait_for_completion_timeout(c, t) wifi_wait_completion(c, t)
#define wait_for_completion(c) ((void)wifi_wait_completion(c, 5000))

/* lists */
struct list_head { struct list_head *next, *prev; };
#define LIST_HEAD_INIT(n) { &(n), &(n) }
#define LIST_HEAD(n) struct list_head n = LIST_HEAD_INIT(n)
static inline void INIT_LIST_HEAD(struct list_head *l) { l->next = l->prev = l; }
static inline void list_add_tail(struct list_head *n, struct list_head *h) { n->prev = h->prev; n->next = h; h->prev->next = n; h->prev = n; }
static inline void list_add(struct list_head *n, struct list_head *h) { n->next = h->next; n->prev = h; h->next->prev = n; h->next = n; }
static inline void list_del(struct list_head *e) { e->prev->next = e->next; e->next->prev = e->prev; e->next = e->prev = e; }
#define list_del_init list_del
static inline int list_empty(const struct list_head *h) { return h->next == h; }
#define list_entry(p, t, m) container_of(p, t, m)
#define list_first_entry(h, t, m) list_entry((h)->next, t, m)
#define list_first_entry_or_null(h, t, m) (list_empty(h) ? NULL : list_first_entry(h, t, m))
#define list_for_each_entry(p, h, m) for (p = list_entry((h)->next, __typeof__(*p), m); &p->m != (h); p = list_entry(p->m.next, __typeof__(*p), m))
#define list_for_each_entry_safe(p, n, h, m) for (p = list_entry((h)->next, __typeof__(*p), m), n = list_entry(p->m.next, __typeof__(*p), m); &p->m != (h); p = n, n = list_entry(n->m.next, __typeof__(*n), m))

/* EWMA, as linux/average.h */
#define DECLARE_EWMA(name, _prec, _wrcp) \
	struct ewma_##name { unsigned long internal; }; \
	static inline void ewma_##name##_init(struct ewma_##name *e) { e->internal = 0; } \
	static inline unsigned long ewma_##name##_read(struct ewma_##name *e) { return e->internal >> (_prec); } \
	static inline void ewma_##name##_add(struct ewma_##name *e, unsigned long val) { \
		unsigned long internal = READ_ONCE(e->internal); unsigned long weight_rcp = ilog2(_wrcp); unsigned long precision = _prec; \
		WRITE_ONCE(e->internal, internal ? (((internal << weight_rcp) - internal) + (val << precision)) >> weight_rcp : (val << precision)); }

/* messages (compat.c: the log) */
void wifi_log(const char *fmt, ...);
void wifi_warn(const char *file, int line);
#define pr_err(...) wifi_log(__VA_ARGS__)
#define pr_warn(...) wifi_log(__VA_ARGS__)
#define pr_info(...) wifi_log(__VA_ARGS__)
#define pr_debug(...) do {} while (0)
#define dev_err(d, ...) wifi_log(__VA_ARGS__)
#define dev_warn(d, ...) wifi_log(__VA_ARGS__)
#define dev_info(d, ...) wifi_log(__VA_ARGS__)
#define dev_err_ratelimited(d, ...) wifi_log(__VA_ARGS__)
#define net_info_ratelimited(...) do {} while (0)
#define net_warn_ratelimited(...) do {} while (0)

/* firmware */
struct firmware { size_t size; const u8 *data; };
struct device { int x; };
int request_firmware(const struct firmware **fw, const char *name, struct device *dev);
void release_firmware(const struct firmware *fw);
int request_firmware_nowait(void *mod, bool uevent, const char *name, struct device *dev, gfp_t gfp, void *ctx, void (*cont)(const struct firmware *fw, void *ctx));
#define THIS_MODULE NULL
#define devm_kmemdup(d, p, n, g) kmemdup(p, n, g)
#define devm_kmemdup_array(d, p, n, s, g) kmemdup(p, (n) * (s), g)
#define device_get_mac_address(d, a) (-ENOENT)
#define dev_coredumpv(d, p, n, g) wifi_free(p)
#define get_random_mask_addr(buf, addr, mask) memcpy(buf, addr, 6)
#define ETH_P_ARP 0x0806
#define FCS_LEN 4
struct iphdr { u8 ihl_version, tos; __be16 tot_len, id, frag_off; u8 ttl, protocol; u16 check; __be32 saddr, daddr; };
struct udphdr { __be16 source, dest, len, check; };


/* ---- Linux's USB, over Sistema IA Ñ's "usb.vendor" (usbcompat.c) ---- */
enum usb_device_speed { USB_SPEED_UNKNOWN, USB_SPEED_LOW, USB_SPEED_FULL, USB_SPEED_HIGH, USB_SPEED_WIRELESS, USB_SPEED_SUPER, USB_SPEED_SUPER_PLUS };
enum usb_device_state { USB_STATE_NOTATTACHED, USB_STATE_ATTACHED, USB_STATE_POWERED, USB_STATE_CONFIGURED = 7 };
struct usb_device_descriptor { u16 idVendor, idProduct; };
struct usb_device { enum usb_device_speed speed; enum usb_device_state state; struct usb_device_descriptor descriptor; struct device dev; };
struct usb_endpoint_descriptor { u8 bLength, bDescriptorType, bEndpointAddress, bmAttributes; __le16 wMaxPacketSize; u8 bInterval; };
struct usb_host_endpoint { struct usb_endpoint_descriptor desc; };
struct usb_interface_descriptor { u8 bLength, bDescriptorType, bInterfaceNumber, bAlternateSetting, bNumEndpoints, bInterfaceClass, bInterfaceSubClass, bInterfaceProtocol, iInterface; };
struct usb_host_interface { struct usb_interface_descriptor desc; struct usb_host_endpoint endpoint[8]; };
struct usb_interface { struct usb_host_interface altsetting[1]; struct device dev; struct usb_device *udev; void *data; };
struct usb_device_id { u16 idVendor, idProduct; unsigned long driver_info; };
struct urb;
typedef void (*usb_complete_t)(struct urb *);
struct urb { struct usb_device *dev; unsigned pipe; void *transfer_buffer; u32 transfer_buffer_length, actual_length, transfer_flags; int status; void *context; usb_complete_t complete; struct urb *next_rx; int queued; };
#define URB_ZERO_PACKET 0x40
#define usb_sndctrlpipe(d, e) (0u)
#define usb_rcvctrlpipe(d, e) (0x80u)
#define usb_sndbulkpipe(d, e) ((unsigned)(e) | 0x100u)
#define usb_rcvbulkpipe(d, e) ((unsigned)(e) | 0x180u)
static inline int usb_endpoint_num(const struct usb_endpoint_descriptor *e) { return e->bEndpointAddress & 15; }
static inline int usb_endpoint_dir_in(const struct usb_endpoint_descriptor *e) { return e->bEndpointAddress & 0x80; }
static inline int usb_endpoint_dir_out(const struct usb_endpoint_descriptor *e) { return !(e->bEndpointAddress & 0x80); }
static inline int usb_endpoint_xfer_bulk(const struct usb_endpoint_descriptor *e) { return (e->bmAttributes & 3) == 2; }
static inline int usb_endpoint_xfer_int(const struct usb_endpoint_descriptor *e) { return (e->bmAttributes & 3) == 3; }
#define interface_to_usbdev(i) ((i)->udev)
#define usb_get_dev(d) (d)
#define usb_put_dev(d) ((void)(d))
#define usb_set_intfdata(i, p) ((i)->data = (p))
#define usb_get_intfdata(i) ((i)->data)
int usb_control_msg(struct usb_device *d, unsigned pipe, u8 request, u8 reqtype, u16 value, u16 index, void *data, u16 size, int timeout);
struct urb *usb_alloc_urb(int iso, gfp_t g);
void usb_free_urb(struct urb *u);
int usb_submit_urb(struct urb *u, gfp_t g);
void usb_kill_urb(struct urb *u);
static inline void usb_fill_bulk_urb(struct urb *u, struct usb_device *d, unsigned pipe, void *buf, int len, usb_complete_t c, void *ctx) { u->dev = d; u->pipe = pipe; u->transfer_buffer = buf; u->transfer_buffer_length = (u32)len; u->complete = c; u->context = ctx; u->actual_length = 0; u->status = 0; u->transfer_flags = 0; }
int usb_reset_device(struct usb_device *d);
#define dev_dbg_ratelimited(d, ...) do {} while (0)
#define skb_reset_tail_pointer(s) ((void)(s))
#include "skb.h"
#include "ieee80211.h"
#endif
