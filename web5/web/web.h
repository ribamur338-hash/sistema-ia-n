/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* WEB: the browser's own connections (phase B, 2026-11-12). The kernel's TCP46 has one connection
 * and HTTP47 a 192-byte URL and a 384-byte request; both stay for the AI.
 *
 * WEB.MOD (CPL0, resident) moves TCP segments for WEB_CONNS sockets, with its own ARP and DNS. It
 * lives on two pointers in RAM, so the kernel does not change: the NIC's poll (it runs one step after
 * every poll, whoever polls) and the NIC's receive observer (its frames stay, the rest go on).
 * MONDAT.BIN asks it once a second to put them back if a reset of the card took them away.
 *
 * NAV and JS.BIN (CPL3) talk to it through the box below, in the shared region: they ask for a
 * socket to host:port, then write into its send ring and read from its receive ring. TLS and HTTP
 * run in JS.BIN, in the browser's own time. Every number NAV writes is checked before use. */
#ifndef SYSAI_WEB_H
#define SYSAI_WEB_H
#include <stdint.h>
#define WEB_CONNS 4u
/* Offsets in the shared region (ext/big.h), visible to the kernel at BIG_KVA and to NAV at BIG_UVA.
 * They are the last 4 MiB of the JS heap (js/jsmapa.h: the layout arena gave them up). */
#define WEB_OFF 0x7000000ull
#define WEB_BYTES 0x400000ull
#if defined(JS_WEB_OFF)
_Static_assert(JS_WEB_OFF==WEB_OFF,"the same 4 MiB as js/jsmapa.h");
#endif
#define WEB_RX_OFF (WEB_OFF+0x100000ull)
#define WEB_RX_BYTES 0x80000u
#define WEB_TX_OFF (WEB_OFF+0x300000ull)
#define WEB_TX_BYTES 0x40000u
#define WEB_MAGIC 0x31584f4242455757ull /* "WWEBBOX1" */
enum {WC_NONE,WC_OPEN,WC_CLOSE,WC_ABORT};
enum {WS_IDLE,WS_DNS,WS_ARP,WS_SYN,WS_OPEN,WS_CLOSING,WS_CLOSED,WS_FAIL};
/* Errors: the TCP ones as net/tcpx.h, then the module's own. */
enum {WE_NONE=0,WE_CARD=2,WE_REFUSED=3,WE_RESET=4,WE_SYN=5,WE_LOST=6,WE_ARP=7,WE_DNS=9,WE_NAME=10,WE_BAD=11,WE_GONE=12};
struct WebSock {
 /* Written by NAV: the order, then req+1. */
 uint32_t cmd,req,port,ip;char host[256];
 uint64_t tx_tail,rx_cons;
 /* Written by WEB.MOD: done = the last req taken. */
 uint32_t done,state,error,peer;
 uint64_t tx_acked,rx_head;
 uint32_t fin,lport;
 uint64_t retx,segs;
};
struct WebBox {
 uint64_t magic;uint32_t version,conns;
 uint64_t beats,unix_time,clock;
 uint32_t rx_bytes,tx_bytes,dns_server,installed;
 uint64_t frames_in,frames_out,dns_queries,dns_cached,arp_asked;
 uint64_t reserved[4];
 struct WebSock s[WEB_CONNS];
};
_Static_assert(sizeof(struct WebSock)==344,"socket record");
_Static_assert(sizeof(struct WebBox)<=0x2000,"box page");
/* Kernel-only: the module's state is in pages from the kernel's allocator; this slot (last bytes of
 * the AI status page, zero at every boot) says where. */
#define WEB_SLOT_VA 0x600efff0ull
#define WEB_KMAGIC 0x314b424557ull
#endif
