/* Long addresses (phase B, 2026-11-12). NAV keeps every address in 192 bytes (tabs, history, links,
 * pictures, forms); some pages need longer ones (Wikipedia's style sheets, search redirects). An address
 * that does not fit is kept whole in a table in the shared region, and NAV gets a short mark for it,
 * "~SSS-GGGG" (slot and a check), plus whatever NAV appends to it (a form's "?a=b"). Only JS.BIN reads the
 * table: the layout (js/maqueta.c) writes marks, the connections (js/red/red.c) read them.
 * The table lives until the machine is switched off; a mark whose slot was reused no longer matches. */
#ifndef SYSAI_URL_H
#define SYSAI_URL_H
#include <stdint.h>
#define URL_MAX 2048u
/* in: an address or a mark (with anything after it); out: URL_MAX bytes. 0 if a mark is stale. */
int url_expand(const char *in,char *out);
/* in: any address up to URL_MAX; out: 192 bytes, the address itself or its mark. */
int url_short(const char *in,char *out);
/* base (an address or a mark) and a reference as found in a page; out: URL_MAX bytes. */
int url_join(const char *base,const char *ref,char *out);
#endif
