/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The network service RED.MOD publishes as "red": names (DNS) and TCP connections over "tarjeta".
 * Fixed address, as the HP has always used: 192.168.1.200/24, gateway 192.168.1.1, DNS 80.58.61.254.
 * conectar() waits (up to ~15 s); the others do not. Up to RED_SOCKETS connections at once. */
#ifndef NUCLEO2_RED_H
#define NUCLEO2_RED_H
#define RED_MAGIC 0x44455252u /* "RRED" */
#define RED_SOCKETS 64   /* 2026-11-22: 4 left pages without some of their pictures; 2026-12-16: 16 too few for WebKit (El Mundo) */
struct Red {
	u32 magic, version;
	u32 ip, mask, gateway, dns;                /* host order: 0xC0A801C8 = 192.168.1.200 */
	u32 (*resolver)(const char *name);         /* IPv4 of a name (or of "a.b.c.d"), 0 if none */
	int (*conectar)(const char *host, u32 port);  /* connection number, or -1 (reason in error) */
	int (*enviar)(int s, const u8 *data, u32 n);  /* bytes queued (may be fewer than n), -1 if closed */
	int (*recibir)(int s, u8 *data, u32 n);       /* bytes read, 0 = nothing yet, -1 = closed and all read */
	void (*cerrar)(int s);
	char error[96];
	int (*abiertas)(void);                      /* connections in use now (of RED_SOCKETS) */
	/* version 2 (2026-11-28, TRAZA.MOD): an IP datagram with the TTL chosen (1 = sent), and the ICMP that comes
	 * in, handed to whoever set icmp (called from the clock interrupt: short, never waits; 0 = nobody). */
	int (*enviar_ip)(u32 dst, u32 proto, u32 ttl, const u8 *data, u32 n);
	void (*volatile icmp)(u32 src, const u8 *data, u32 n);
	/* version 3 (2026-11-28, PUERTOS.MOD): who tried to come in, kept since the network started. Each address,
	 * protocol (6 TCP connection attempt, 17 UDP, 1 ping) and port once, with how many times and when (ms). */
	struct RedVisto *vistos;       /* RED_VISTOS of them; ip 0 = free */
	volatile u64 vistos_total, vistos_desde;
	/* version 4 (2026-12-12, servers in LINUX.MOD): listening on a TCP port. escuchar() makes it a listening port
	 * (0, or -1 if all RED_PUERTOS are taken); connections that come in are answered by RED itself and wait to be
	 * taken; aceptar() gives one of them (its number, as conectar's, with the caller's address and port), or -1
	 * when none is waiting; with tomar 0 it only looks. No waiting in any of them. dejar() stops listening and
	 * closes the ones nobody took. */
	int (*escuchar)(u32 port);
	int (*aceptar)(u32 port, int tomar, u32 *ip, u32 *rport);
	void (*dejar)(u32 port);
	/* version 5 (2026-12-17, TRAZA.MOD with a port): the TCP segments that belong to no connection (a SYN+ACK or
	 * RST answering a probe), handed to whoever set tcp, from the clock interrupt like icmp (0 = nobody). */
	void (*volatile tcp)(u32 src, const u8 *data, u32 n);
};
#define RED_PUERTOS 8
#define RED_VISTOS 256
struct RedVisto { u32 ip; u16 port; u8 proto; u8 spare; u32 count; u32 spare2; u64 first, last; };
#endif
