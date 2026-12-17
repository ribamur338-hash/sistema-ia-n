/* The browser's cookies (phase B): kept in the shared region until the machine is switched off, never on
 * the disk. Domain, Path, Secure, Expires and Max-Age as RFC 6265; HttpOnly is kept (no script reads them
 * here anyway). Up to NET_JAR_COUNT cookies of up to ~750 bytes each. */
#ifndef SYSAI_COOKIES_H
#define SYSAI_COOKIES_H
#include <stdint.h>
/* The Cookie header's value for a request; 0 if there is none. */
int jar_header(const char *host,const char *target,int secure,char *out,uint32_t cap);
/* One Set-Cookie value from a response to host/target. */
void jar_set(const char *host,const char *target,int secure,const char *line,uint64_t now_s);
#endif
