/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Minimal native active-open TCP client, supervisor SysV AMD64, UP. */
#ifndef SYSAI_TCP46_H
#define SYSAI_TCP46_H
#include <stdint.h>
#define SYSAI_TCP46_ADDRESS 0x8c000u
#define SYSAI_TCP46_MAGIC 0x3634504354415953ull
enum Tcp46State {T46_CLOSED,T46_ARP,T46_SYN_SENT,T46_ESTABLISHED,T46_FIN_WAIT1,T46_FIN_WAIT2,T46_CLOSING,T46_TIME_WAIT,T46_CLOSE_WAIT,T46_LAST_ACK,T46_FAILED};
enum Tcp46Error {T46_OK,T46_CONFIG,T46_DRIVER,T46_ROUTE,T46_ARGUMENT,T46_BUSY,T46_TX,T46_ARP_TIMEOUT,T46_RETRY_TIMEOUT,T46_RESET,T46_WINDOW,T46_CANCEL,T46_CLOSE_TIMEOUT,T46_RX_POINTER};
enum Tcp46Counter {T46_SEG_TX,T46_SEG_RX,T46_BYTES_TX,T46_BYTES_RX,T46_RETRANSMIT,T46_CHECKSUM,T46_LENGTH,T46_BAD_SEQUENCE,T46_BAD_ACK,T46_WRONG_TUPLE,T46_RESETS,T46_TIMEOUTS,T46_DUPLICATE,T46_RX_FULL,T46_CONNECTIONS,T46_CLOSES,T46_COUNTERS};
struct Tcp46Info {
 uint64_t magic;
 uint32_t version,size,state,error,remote_ip,remote_port,local_port,snd_una,snd_nxt,rcv_nxt,peer_window,rx_available,tx_pending,mss;
 uint64_t ticks,deadline,generation,counter[T46_COUNTERS];
 uint64_t connect_api,send_api,receive_api,close_api,info_api;
};
_Static_assert(sizeof(struct Tcp46Info)==256,"TCP46 public ABI v1");
typedef int (*SysaiTcpConnect)(uint32_t,uint32_t);
typedef int (*SysaiTcpSend)(const uint8_t *,uint32_t);
typedef int (*SysaiTcpReceive)(uint8_t *,uint32_t);
typedef int (*SysaiTcpClose)(void);
typedef const volatile struct Tcp46Info *(*SysaiTcpInfo)(void);
#endif
