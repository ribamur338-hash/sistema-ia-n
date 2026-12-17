/* Without TLS built in: https stays with the kernel (red.c answers NET_NO). */
#include "tls.h"
int tls_ready(void){return 0;}
int tls_begin(uint32_t sock,const char *host){(void)sock;(void)host;return 0;}
int tls_handshake(uint32_t sock){(void)sock;return -1;}
int tls_write(uint32_t sock,const uint8_t *p,uint32_t n){(void)sock;(void)p;(void)n;return -1;}
int tls_read(uint32_t sock,uint8_t *p,uint32_t n){(void)sock;(void)p;(void)n;return -1;}
void tls_end(uint32_t sock){(void)sock;}
int tls_last_error;
unsigned tls_roots(void){return 0;}
