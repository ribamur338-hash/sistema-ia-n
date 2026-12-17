/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native ARP/IPv4/ICMP supervisor API v1. IPv4 integers are 0xAABBCCDD. */
#ifndef SYSAI_NET44_H
#define SYSAI_NET44_H
#include <stdint.h>
#define SYSAI_NET44_ADDRESS 0x89000u
#define SYSAI_NET44_MAGIC 0x343454454e415953ull
enum Net44Counter {
 N44_ARP_RX,N44_ARP_TX,N44_IP_RX,N44_IP_TX,
 N44_ECHO_REQUEST_RX,N44_ECHO_REPLY_TX,N44_ECHO_REQUEST_TX,N44_ECHO_REPLY_RX,
 N44_IGNORED,N44_LENGTH_ERRORS,N44_IP_CHECKSUM,N44_ICMP_CHECKSUM,
 N44_FRAGMENT_DROPS,N44_PROTOCOL_DROPS,N44_ARP_ERRORS,N44_TX_ERRORS,
 N44_ARP_TIMEOUTS,N44_PING_TIMEOUTS,N44_NO_ROUTE,N44_CONFIG_ERRORS,
 N44_CONFLICTS,N44_BUSY,N44_UNMATCHED_REPLY,N44_ICMP_ERRORS,N44_COUNTERS
};
enum Net44PingState {N44_IDLE,N44_WAIT_ARP,N44_WAIT_ECHO,N44_REPLY,N44_TIMEOUT,N44_FAILED};
enum Net44Error {N44_OK,N44_CONFIG,N44_DRIVER,N44_ROUTE,N44_PENDING,N44_TX,N44_ARP_TIMEOUT,N44_ECHO_TIMEOUT,N44_ARGUMENT,N44_BIND};
struct Net44Info {
 uint64_t magic;
 uint32_t version,size,configured,error,ip,mask,gateway,ping_state,ping_target,ping_next_hop;
 uint64_t ticks,last_rtt,ping_sent_tick,generation;
 uint64_t counter[N44_COUNTERS];
 uint64_t configure_api,ping_api,poll_api,info_api;
 uint32_t tick_hz,reserved;
};
_Static_assert(sizeof(struct Net44Info)==312,"net44 v1 public size");
typedef int (*SysaiIpConfigure)(uint32_t,uint32_t,uint32_t);
typedef int (*SysaiPing)(uint32_t);
typedef int (*SysaiIpPoll)(void);
typedef const volatile struct Net44Info *(*SysaiIpInfo)(void);
#endif
