/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WIFI2.MOD: what rtw89 needs of Linux beyond what rtw88 did (compat.h): PCI and DMA, the "wiphy" works, NAPI, references. */
#ifndef WIFI2_MAS_H
#define WIFI2_MAS_H
#define umin(a, b) ((u64)(a) < (u64)(b) ? (a) : (b))
#define umax(a, b) ((u64)(a) > (u64)(b) ? (a) : (b))
#define IPPROTO_TCP 6
#define NET_SKB_PAD 64
#define NET_IP_ALIGN 0
#define atomic64_inc_return(a) (++*(a))
#define atomic64_read(a) (*(a))
#define UINT_MAX 0xffffffffu
#define U64_MAX 0xffffffffffffffffull
#define S16_MAX 32767
#define ESRCH 3
#define EFAULT 14
#define ENOLINK 67
#define ENOTCONN 107
#define ECONNRESET 104
#define ECANCELED 125
#define NSEC_PER_USEC 1000L
#define USEC_PER_MSEC 1000L
typedef long long ktime_t; typedef unsigned long kernel_ulong_t; typedef struct { int refs; } refcount_t; typedef int irqreturn_t; typedef int pci_ers_result_t; typedef int pci_channel_state_t;
struct rcu_head { int x; };
#define KBUILD_MODNAME "rtw89"
#define __acquires(x)
#define __releases(x)
#define __acquire(x) ((void)0)
#define __release(x) ((void)0)
#define __printf(a, b)
#define __free(x)
#define __counted_by_le(x)
#define __must_hold(x)
#define __flex_counter(x) (*(size_t *)0)
#define DECLARE_FLEX_ARRAY(t, n) struct { struct { } __empty_##n; t n[]; }
#define struct_group(name, ...) union { struct { __VA_ARGS__ }; struct { __VA_ARGS__ } name; }
#define struct_group_tagged(tag, name, ...) union { struct { __VA_ARGS__ }; struct tag { __VA_ARGS__ } name; }
#define struct_size_t(t, m, n) (sizeof(t) + sizeof(((t *)0)->m[0]) * (n))
#define container_of_const(p, t, m) container_of(p, t, m)
#define typecheck(t, x) 1
#define __same_type(a, b) __builtin_types_compatible_p(__typeof__(a), __typeof__(b))
#define BITS_PER_BYTE 8
#define BITS_PER_TYPE(t) (sizeof(t) * 8)
#define BITS_TO_BYTES(n) DIV_ROUND_UP(n, 8)
#define DIV_ROUND_CLOSEST(x, d) ({ __typeof__(x) _x = (x); __typeof__(d) _d = (d); ((__typeof__(x))-1 > 0 || (__typeof__(d))-1 > 0 || ((_x > 0) == (_d > 0))) ? ((_x + (_d / 2)) / _d) : ((_x - (_d / 2)) / _d); })
#define DIV_ROUND_DOWN_ULL(a, b) ((u64)(a) / (b))
#define DIV_ROUND_UP_ULL(a, b) (((u64)(a) + (b) - 1) / (b))
#define ALIGN_DOWN(x, a) ((x) & ~((__typeof__(x))(a) - 1))
#define round_down(x, a) ALIGN_DOWN(x, a)
#define roundup_u64(x, y) ((((u64)(x) + (y) - 1) / (y)) * (y))
#define div_u64(a, b) ((u64)(a) / (b))
#define div_u64_rem(a, b, r) ({ u64 _a = (a); *(r) = (u32)(_a % (b)); _a / (b); })
#define div64_u64(a, b) ((u64)(a) / (b))
#define lower_32_bits(x) ((u32)(x))
#define upper_32_bits(x) ((u32)((u64)(x) >> 32))
static inline s32 sign_extend32(u32 v, int bit) { int s = 31 - bit; return (s32)(v << s) >> s; }
static inline s64 sign_extend64(u64 v, int bit) { int s = 63 - bit; return (s64)(v << s) >> s; }
#define field_get(m, r) FIELD_GET(m, r)
#define field_prep(m, v) FIELD_PREP(m, v)
#define FIELD_GET_SIGNED(m, r) ({ u64 _m = (m); (s64)((u64)(r) << __builtin_clzll(_m)) >> (__builtin_clzll(_m) + __builtin_ctzll(_m)); })
#define FIELD_FIT(m, v) (!((((u64)(v)) << __bf_shf(m)) & ~(u64)(m)))
#define u8_replace_bits(o, v, m) ((u8)(((o) & ~(m)) | FIELD_PREP(m, v)))
#define u16_replace_bits(o, v, m) ((u16)(((o) & ~(m)) | FIELD_PREP(m, v)))
#define u32_replace_bits(o, v, m) ((u32)(((o) & ~(m)) | FIELD_PREP(m, v)))
#define le32_replace_bits(o, v, m) u32_replace_bits(o, v, m)
#define le16_replace_bits(o, v, m) u16_replace_bits(o, v, m)
#define le64_encode_bits(v, m) ((u64)FIELD_PREP(m, v))
#define u16p_replace_bits(p, v, m) (*(p) = u16_replace_bits(*(p), v, m))
#define le16p_replace_bits(p, v, m) u16p_replace_bits(p, v, m)
#define le64p_replace_bits(p, v, m) (*(p) = (*(p) & ~(u64)(m)) | FIELD_PREP(m, v))
#define le16_add_cpu(p, v) (*(p) += (v))
#define le64_to_cpup(p) (*(const u64 *)(p))
#define be16_to_cpup(p) __builtin_bswap16(*(const u16 *)(p))
#define hweight16(x) __builtin_popcount((u16)(x))
#define hweight64(x) __builtin_popcountll(x)
#define assign_bit(n, a, v) ((v) ? set_bit(n, a) : clear_bit(n, a))
#define __assign_bit assign_bit
#define __test_and_set_bit test_and_set_bit
#define __test_and_clear_bit test_and_clear_bit
#define find_last_bit(a, n) ({ unsigned long _i = (n), _r = (n); while (_i--) if (test_bit(_i, a)) { _r = _i; break; } _r; })
static inline void bitmap_fill(unsigned long *a, unsigned n) { for (unsigned i = 0; i < BITS_TO_LONGS(n); i++) a[i] = ~0ul; if (n % 64) a[n / 64] = (1ul << (n % 64)) - 1; }
static inline void bitmap_copy(unsigned long *d, const unsigned long *s, unsigned n) { for (unsigned i = 0; i < BITS_TO_LONGS(n); i++) d[i] = s[i]; }
static inline void bitmap_or(unsigned long *d, const unsigned long *a, const unsigned long *b, unsigned n) { for (unsigned i = 0; i < BITS_TO_LONGS(n); i++) d[i] = a[i] | b[i]; }
static inline unsigned bitmap_weight(const unsigned long *a, unsigned n) { unsigned c = 0; for (unsigned i = 0; i < n; i++) c += test_bit(i, a); return c; }
static inline void *memchr_inv(const void *p, int c, size_t n) { const u8 *b = p; for (; n; n--, b++) if (*b != (u8)c) return (void *)b; return NULL; }
#define str_yes_no(v) ((v) ? "yes" : "no")
#define str_on_off(v) ((v) ? "on" : "off")
#define str_enable_disable(v) ((v) ? "enable" : "disable")
#define str_enabled_disabled(v) ((v) ? "enabled" : "disabled")
int strncmp(const char *a, const char *b, size_t n);

/* locks: one task drives everything */
#define DEFINE_SPINLOCK(x) spinlock_t x
#define DEFINE_MUTEX(x) struct mutex x
#define WIFI_GUARD_(...) do {} while (0)
#define guard(n) WIFI_GUARD_
#define scoped_guard(n, ...) if (1)
#define spin_lock_irq(l) ((void)(l))
#define spin_unlock_irq(l) ((void)(l))
#define local_bh_disable() do {} while (0)
#define local_bh_enable() do {} while (0)
#define rcu_access_pointer(p) (p)
#define rcu_dereference_protected(p, c) (p)
#define rcu_dereference_check(p, c) (p)
#define rcu_dereference_all(p) (p)
#define rcu_dereference_all_check(p, c) (p)
#define rcu_read_lock_held() 1
#define rcu_read_lock_any_held() 1
#define lockdep_is_held(l) 1
#define kfree_rcu(p, m) wifi_free(p)
#define atomic_cmpxchg(a, o, n) ({ int _o = (a)->counter; if (_o == (o)) (a)->counter = (n); _o; })
#define atomic_add_unless(a, v, u) ((a)->counter != (u) ? ((a)->counter += (v), 1) : 0)
#define refcount_set(r, v) ((r)->refs = (v))
#define refcount_read(r) ((r)->refs)
#define refcount_inc(r) ((r)->refs++)
#define refcount_inc_not_zero(r) ((r)->refs ? ((r)->refs++, 1) : 0)
#define refcount_dec_and_test(r) (--(r)->refs == 0)
#define wmb() __asm__ volatile("sfence" ::: "memory")
#define rmb() __asm__ volatile("lfence" ::: "memory")
#define mb() __asm__ volatile("mfence" ::: "memory")
#define dma_wmb() wmb()
#define dma_rmb() rmb()
#define smp_mb() mb()

/* memory */
#define krealloc(p, n, g) wifi_realloc(p, n)
void *wifi_realloc(void *p, size_t n);
#define kzalloc_objs(o, n, ...) ((__typeof__(o) *)wifi_malloc(sizeof(o) * (n)))
#define kmalloc_objs(o, n, ...) kzalloc_objs(o, n)
#define kzalloc_flex(o, m, n, ...) ((__typeof__(o) *)wifi_malloc(sizeof(o) + sizeof((o).m[0]) * (n)))
#define kmalloc_flex(o, m, n, ...) kzalloc_flex(o, m, n)
#define kvzalloc_obj(t, ...) kzalloc_obj(t)
#define devm_kzalloc_obj(d, o, ...) kzalloc_obj(o)
#define devm_kzalloc_objs(d, o, n, ...) kzalloc_objs(o, n)
#define devm_kzalloc_flex(d, o, m, n, ...) kzalloc_flex(o, m, n)
#define devm_kcalloc(d, n, s, g) wifi_malloc((n) * (s))
#define devm_kfree(d, p) wifi_free(p)
#define dev_get_drvdata(d) ((d)->drvdata)
#define dev_set_drvdata(d, p) ((d)->drvdata = (p))
#define dev_info_once(d, ...) wifi_log(__VA_ARGS__)
#define dev_dbg(d, ...) do {} while (0)
#define firmware_request_nowarn request_firmware
u32 get_random_u32(void);

/* time */
u64 wifi_us(void);
#define ktime_get() ((ktime_t)(wifi_us() * 1000))
#define ktime_get_boottime_ns() (wifi_us() * 1000)
#define ktime_get_ns() (wifi_us() * 1000)
#define ktime_us_delta(a, b) (((a) - (b)) / 1000)
#define ktime_ms_delta(a, b) (((a) - (b)) / 1000000)
#define ktime_sub(a, b) ((a) - (b))
#define ktime_to_us(a) ((a) / 1000)
#define ktime_to_ms(a) ((a) / 1000000)
#define time_after_eq(a, b) ((long)((a) - (b)) >= 0)
#define time_before_eq(a, b) time_after_eq(b, a)
#define time_is_before_jiffies(a) time_after((unsigned long)wifi_ms(), a)
#define time_is_after_jiffies(a) time_before((unsigned long)wifi_ms(), a)
#define secs_to_jiffies(s) ((unsigned long)(s) * 1000)
#define poll_timeout_us(op, cond, sleep_us, timeout_us, sleep_before) ({ u64 _end = wifi_ms() + (timeout_us) / 1000 + 1; int _r = 0; if (sleep_before) wifi_udelay(sleep_us); for (;;) { op; if (cond) break; if (wifi_ms() > _end) { op; _r = (cond) ? 0 : -ETIMEDOUT; break; } if (sleep_us) wifi_udelay(sleep_us); } _r; })
#define poll_timeout_us_atomic poll_timeout_us

/* lists */
static inline void list_move_tail(struct list_head *e, struct list_head *h) { e->prev->next = e->next; e->next->prev = e->prev; list_add_tail(e, h); }
static inline void list_splice_tail(struct list_head *l, struct list_head *h) { if (list_empty(l)) return; struct list_head *a = l->next, *b = l->prev; a->prev = h->prev; h->prev->next = a; b->next = h; h->prev = b; }
static inline void list_splice_tail_init(struct list_head *l, struct list_head *h) { list_splice_tail(l, h); INIT_LIST_HEAD(l); }
#define list_for_each(p, h) for (p = (h)->next; p != (h); p = p->next)
#define list_for_each_safe(p, n, h) for (p = (h)->next, n = p->next; p != (h); p = n, n = p->next)
#define list_last_entry(h, t, m) list_entry((h)->prev, t, m)
#define list_next_entry(p, m) list_entry((p)->m.next, __typeof__(*(p)), m)
#define list_for_each_entry_rcu(p, h, m, ...) list_for_each_entry(p, h, m)
#define list_add_tail_rcu list_add_tail
#define list_del_rcu list_del

/* the "wiphy" works: run one at a time from the task's loop, never inside a wait (as in Linux, where a wait keeps the lock) */
struct wiphy; struct wiphy_work;
typedef void (*wiphy_work_func_t)(struct wiphy *, struct wiphy_work *);
struct wiphy_work { wiphy_work_func_t func; int pending; };
struct wiphy_delayed_work { struct wiphy_work work; u64 due; };
#define wiphy_work_init(w, f) ((w)->func = (f), (w)->pending = 0)
#define wiphy_delayed_work_init(w, f) ((w)->work.func = (f), (w)->work.pending = 0, (w)->due = 0)
void wiphy_work_queue(struct wiphy *w, struct wiphy_work *k);
void wiphy_delayed_work_queue(struct wiphy *w, struct wiphy_delayed_work *k, unsigned long ms);
#define wiphy_work_cancel(w, k) ((k)->pending = 0)
#define wiphy_delayed_work_cancel(w, k) ((k)->work.pending = 0)
#define wiphy_delayed_work_pending(w, k) ((k)->work.pending != 0)
void wiphy_work_flush(struct wiphy *w, struct wiphy_work *k);
void wiphy_delayed_work_flush(struct wiphy *w, struct wiphy_delayed_work *k);
#define wiphy_lock(w) ((void)(w))
#define wiphy_unlock(w) ((void)(w))
#define queue_delayed_work(q, w, ms) wifi_queue_delayed(w, ms)
#define mod_delayed_work(q, w, ms) wifi_queue_delayed(w, ms)
#define schedule_delayed_work(w, ms) wifi_queue_delayed(w, ms)
#define alloc_ordered_workqueue(...) (&wifi_wq)

/* NAPI: the ring is looked at from the task's loop and from every wait (compat.c: wifi_poll) */
struct napi_struct { int (*poll)(struct napi_struct *, int); int enabled, scheduled; };
struct net_device { int x; };
#define NAPI_POLL_WEIGHT 64
extern struct net_device wifi_netdev; extern struct napi_struct *wifi_napi;
#define alloc_netdev_dummy(n) (&wifi_netdev)
#define free_netdev(n) ((void)(n))
#define netif_napi_add(d, n, p) ((n)->poll = (p), (n)->enabled = 0, (n)->scheduled = 0, wifi_napi = (n))
#define netif_napi_del(n) (wifi_napi = NULL)
#define napi_enable(n) ((n)->enabled = 1)
#define napi_disable(n) ((n)->enabled = 0)
#define napi_synchronize(n) ((void)(n))
#define napi_schedule(n) ((n)->scheduled = 1)
#define napi_is_scheduled(n) ((n)->scheduled)
#define napi_complete_done(n, w) ((n)->scheduled = 0, 1)
#define IRQ_NONE 0
#define IRQ_HANDLED 1
#define IRQ_WAKE_THREAD 2
#define IRQF_SHARED 0
typedef irqreturn_t (*irq_handler_t)(int, void *);
int wifi_irq(irq_handler_t top, irq_handler_t thread, void *dev);
#define devm_request_threaded_irq(d, irq, top, thread, fl, name, dev) wifi_irq(top, thread, dev)
#define devm_free_irq(d, irq, dev) ((void)wifi_irq(NULL, NULL, NULL))
#define synchronize_irq(i) ((void)(i))

/* PCI and DMA: memory comes from below 4 GiB (compat.c), its address is the bus address; x86 keeps the caches */
struct pci_dev { u16 vendor, device, subsystem_vendor, subsystem_device; u32 bdf, irq; struct device dev; struct pci_dev *up; };
struct pci_device_id { u32 vendor, device; unsigned long driver_data; };
struct dev_pm_ops { int x; };
struct pci_error_handlers { const void *error_detected, *slot_reset, *resume; };
struct pci_driver { const char *name; const struct pci_device_id *id_table; int (*probe)(struct pci_dev *, const struct pci_device_id *); void (*remove)(struct pci_dev *); void (*shutdown)(struct pci_dev *); struct { const struct dev_pm_ops *pm; } driver; const struct pci_error_handlers *err_handler; };
#define PCI_DEVICE(v, d) .vendor = (v), .device = (d)
#define PCI_VENDOR_ID_REALTEK 0x10ec
#define PCI_VENDOR_ID_INTEL 0x8086
#define PCI_VENDOR_ID_ASMEDIA 0x1b21
#define PCI_VENDOR_ID_SPACEMIT 0x201f
#define PCI_DEVICE_ID_SPACEMIT_K3 0x0002
#define PCI_VENDOR_ID_HP 0x103c
#define PCI_IRQ_MSI 1
#define PCI_IRQ_INTX 2
#define PCI_IRQ_LEGACY 2
#define PCI_D0 0
#define PCI_ERS_RESULT_NEED_RESET 3
#define PCI_ERS_RESULT_DISCONNECT 4
#define PCI_ERS_RESULT_RECOVERED 5
#define MODULE_DEVICE_TABLE(a, b)
#define module_pci_driver(d) struct pci_driver *const wifi_driver = &(d)
#define SIMPLE_DEV_PM_OPS(n, a, b) const struct dev_pm_ops n = {0}
#define DEFINE_SIMPLE_DEV_PM_OPS(n, a, b) const struct dev_pm_ops n = {0}
int pci_read_config_byte(struct pci_dev *d, int at, u8 *v);
int pci_read_config_word(struct pci_dev *d, int at, u16 *v);
int pci_read_config_dword(struct pci_dev *d, int at, u32 *v);
int pci_write_config_byte(struct pci_dev *d, int at, u8 v);
int pci_write_config_word(struct pci_dev *d, int at, u16 v);
int pcie_capability_read_word(struct pci_dev *d, int at, u16 *v);
int pcie_capability_clear_and_set_word(struct pci_dev *d, int at, u16 clr, u16 set);
#define pcie_capability_set_word(d, at, v) pcie_capability_clear_and_set_word(d, at, 0, v)
#define pcie_capability_clear_word(d, at, v) pcie_capability_clear_and_set_word(d, at, v, 0)
int pci_enable_device(struct pci_dev *d);
void pci_set_master(struct pci_dev *d);
void *pci_iomap(struct pci_dev *d, int bar, unsigned long n);
unsigned long pci_resource_len(struct pci_dev *d, int bar);
#define pci_find_ext_capability(d, c) 0
#define pci_disable_device(d) ((void)(d))
#define pci_set_drvdata(d, p) ((d)->dev.drvdata = (p))
#define pci_get_drvdata(d) ((d)->dev.drvdata)
#define pci_request_regions(d, n) 0
#define pci_release_regions(d) ((void)(d))
#define pci_iounmap(d, p) ((void)(d))
#define pci_upstream_bridge(d) ((d)->up)
#define pci_alloc_irq_vectors(d, a, b, f) 1
#define pci_free_irq_vectors(d) ((void)(d))
#define pci_enable_wake(d, s, e) 0
#define pci_d3cold_disable(d) ((void)(d))
#define to_pci_dev(d) container_of(d, struct pci_dev, dev)
#define DMA_BIT_MASK(n) ((n) == 64 ? ~0ull : (1ull << (n)) - 1)
#define DMA_TO_DEVICE 1
#define DMA_FROM_DEVICE 2
#define dma_set_mask_and_coherent(d, m) 0
void *dma_alloc_coherent(struct device *d, size_t n, dma_addr_t *a, gfp_t g);
void dma_free_coherent(struct device *d, size_t n, void *p, dma_addr_t a);
dma_addr_t wifi_dma(void *p, size_t n);
#define dma_map_single(d, p, n, dir) wifi_dma(p, n)
#define dma_mapping_error(d, a) ((a) == 0)
#define dma_unmap_single(d, a, n, dir) do {} while (0)
#define dma_sync_single_for_cpu(d, a, n, dir) __asm__ volatile("" ::: "memory")
#define dma_sync_single_for_device(d, a, n, dir) __asm__ volatile("" ::: "memory")
static inline u8 readb(const volatile void *a) { return *(const volatile u8 *)a; }
static inline u16 readw(const volatile void *a) { return *(const volatile u16 *)a; }
static inline u32 readl(const volatile void *a) { return *(const volatile u32 *)a; }
static inline void writeb(u8 v, volatile void *a) { __asm__ volatile("" ::: "memory"); *(volatile u8 *)a = v; }
static inline void writew(u16 v, volatile void *a) { __asm__ volatile("" ::: "memory"); *(volatile u16 *)a = v; }
static inline void writel(u32 v, volatile void *a) { __asm__ volatile("" ::: "memory"); *(volatile u32 *)a = v; }

/* the maker's tables of machines: none apply */
struct dmi_system_id { struct { int slot; const char *s; } matches[4]; void *driver_data; const char *ident; };
enum { DMI_SYS_VENDOR = 1, DMI_PRODUCT_NAME, DMI_PRODUCT_FAMILY, DMI_PRODUCT_SKU, DMI_BOARD_VENDOR, DMI_BOARD_NAME };
#define DMI_MATCH(a, b) {a, b}
#define DMI_EXACT_MATCH(a, b) {a, b}
#define dmi_first_match(t) ((const struct dmi_system_id *)NULL)
struct mc_subled { int x; };
struct arphdr { __be16 ar_hrd, ar_pro; u8 ar_hln, ar_pln; __be16 ar_op; };
#define ARPHRD_ETHER 1
#define ARPOP_REQUEST 1
#define ARPOP_REPLY 2
#define IPPROTO_ICMP 1
typedef struct { u8 b[16]; } guid_t;
#define GUID_INIT(a, b, c, d0, d1, d2, d3, d4, d5, d6, d7) {{(a) & 0xff, ((a) >> 8) & 0xff, ((a) >> 16) & 0xff, ((a) >> 24) & 0xff, (b) & 0xff, ((b) >> 8) & 0xff, (c) & 0xff, ((c) >> 8) & 0xff, d0, d1, d2, d3, d4, d5, d6, d7}}
void sort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *), void (*swp)(void *, void *, int));
#endif
