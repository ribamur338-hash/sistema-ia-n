/* TLS for the browser's own connections (js/red/tls.c, wolfSSL): one session per WEB.MOD socket. */
#ifndef SYSAI_RED_TLS_H
#define SYSAI_RED_TLS_H
#include <stdint.h>
int tls_ready(void);                         /* built in and its roots loaded (or loadable) */
int tls_begin(uint32_t sock,const char *host);
int tls_handshake(uint32_t sock);            /* 1 done, 0 not yet, -1 failed */
int tls_write(uint32_t sock,const uint8_t *p,uint32_t n);  /* bytes taken, 0 not now, -1 failed */
int tls_read(uint32_t sock,uint8_t *p,uint32_t n);         /* bytes, 0 not yet, -1 closed or failed */
void tls_end(uint32_t sock);
/* Socket side, from red.c. */
uint32_t s_write(uint32_t i,const uint8_t *p,uint32_t n);
uint32_t s_read(uint32_t i,uint8_t *p,uint32_t n);
int s_ended(uint32_t i);
uint64_t red_ms(void);
#endif
