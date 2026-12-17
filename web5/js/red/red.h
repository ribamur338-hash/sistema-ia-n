/* NAV's door to the browser's own connections (phase B, 2026-11-12): JS.BIN does HTTP and TLS over the
 * sockets of WEB.MOD (web/web.h) and answers NAV in the same terms as the kernel's broker (ipc 22 and 23),
 * so NAV keeps its own logic. Redirects, cookies and long addresses (js/red/url.h) stay inside JS.BIN.
 * The body goes to the shared sink, where NAV already reads it. */
#ifndef SYSAI_RED_H
#define SYSAI_RED_H
#include <stdint.h>
#include "../../web/web.h"
/* Fourth jump of JS.BIN's entry table, with its own mark after it. */
#define NET_ENTRY_OFF 32u
#define NET_SIGN_OFF 40u
#define NET_SIGN 0x3154454e42455757ull /* "WWEBNET1" */
#define NET_MAGIC 0x3154454eu /* "NET1" */
enum {NET_START=1,NET_STEP=2,NET_STOP=3,NET_POST=5};
/* Answers of NET_START: */
#define NET_OK 1u
#define NET_NO 0u      /* not for us: NAV uses the kernel's broker, as before */
#define NET_BAD 2u     /* refused (address); the job says why */
struct NetJob {
 uint32_t magic,op,token,pad;
 char url[192];
 /* As BrowserResponse: state, error and flags of HTTP47 (frame/include/http47.h). */
 uint32_t state,error,status,flags,header_bytes,body_bytes,redirects,sock;
 char final[192];
 char headers[1024];
 uint64_t sent,received;
 /* NET_POST (2026-12-14, CLAUDE.MOD: the Claude API): op 5 starts a POST with this body (an address the engine
  * reads, in nucleo2's shared memory) and these extra header lines ("Name: value\r\n" each). Never followed to
  * another address; the answer's body comes back whatever its status (an error's JSON too). */
 uint64_t post_body;
 uint32_t post_bytes,post_long;
 char post_head[1536];
};
typedef uint32_t (*NetCall)(struct NetJob *job);
/* The first MiB of WEB's 4 MiB, after the box: the job, the cookie jar and the long addresses. */
#define NET_JOB_OFF (WEB_OFF+0x2000ull)
#define NET_JAR_OFF (WEB_OFF+0x4000ull)
#define NET_JAR_COUNT 128u
#define NET_URLS_OFF (WEB_OFF+0x24000ull)
#define NET_URLS_COUNT 430u
_Static_assert(NET_URLS_OFF+16+NET_URLS_COUNT*2048ull<=WEB_RX_OFF,"the table stays before the rings");
_Static_assert(sizeof(struct NetJob)<=0x2000,"job page");
#endif
