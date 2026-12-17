/* wolfSSL for the browser's own TLS (js/red/tls.c), in JS.BIN at CPL3. Client only, TLS 1.2 and 1.3,
 * ECDHE with P-256, P-384 and X25519, RSA and ECDSA signatures checked, AES-GCM and ChaCha20-Poly1305,
 * SHA-256 and SHA-384. Memory from its own 2 MiB (js/jsmapa.h: TLS_HEAP_OFF); entropy from RDRAND. */
#ifndef SYSAI_RED_TLS_SETTINGS_H
#define SYSAI_RED_TLS_SETTINGS_H
#define SINGLE_THREADED
#define WOLFSSL_USER_IO
#define WOLFSSL_NO_SOCK
#define WOLFSSL_NO_PEM
#define NO_FILESYSTEM
#define NO_STDIO_FILESYSTEM
#define NO_WRITEV
#define NO_WOLFSSL_SERVER
#define NO_OLD_TLS
#define WOLFSSL_TLS13
#define HAVE_TLS_EXTENSIONS
#define HAVE_SUPPORTED_CURVES
#define HAVE_EXTENDED_MASTER
#define WOLFSSL_ALT_CERT_CHAINS
#define HAVE_SNI
#define HAVE_HKDF
#define HAVE_AEAD
#define HAVE_AESGCM
#define WOLFSSL_AES_128
#define WOLFSSL_AES_256
#define HAVE_CHACHA
#define HAVE_POLY1305
#define HAVE_ONE_TIME_AUTH
#define WOLFSSL_SHA384
#define WOLFSSL_SHA512
#define HAVE_ECC
#define ECC_USER_CURVES
#define HAVE_ECC256
#define HAVE_ECC384
#define ECC_SHAMIR
#define ECC_TIMING_RESISTANT
#define HAVE_CURVE25519
#define WOLFSSL_MIN_RSA_BITS 2048
#define WOLFSSL_RSA_PUBLIC_ONLY
#define WOLFSSL_RSA_VERIFY_INLINE
#define WC_RSA_PSS
#define WC_RSA_BLINDING
#define WC_NO_RSA_OAEP
#define TFM_TIMING_RESISTANT
#define WOLFSSL_SP_MATH_ALL
#define WOLFSSL_HAVE_SP_RSA
#define WOLFSSL_HAVE_SP_ECC
#define WOLFSSL_SP_384
#define WOLFSSL_SP_4096
#define WOLFSSL_SP_NO_MALLOC
#define SP_INT_BITS 4096
#define SP_WORD_SIZE 64
#define HAVE___UINT128_T 1
#define WOLFSSL_NO_ASM
#define WOLFSSL_SP_NO_ASM
#define NO_DH
#define NO_DSA
#define NO_PSK
#define NO_PWDBASED
#define NO_MD4
#define NO_MD5
#define NO_RC4
#define NO_DES3
#define NO_AES_CBC
#define NO_SESSION_CACHE
#define NO_ERROR_STRINGS
#define WOLFSSL_AEAD_ONLY
#define WOLFSSL_IP_ALT_NAME
#define HAVE_HASHDRBG
#define NO_DEV_RANDOM
#define CUSTOM_RAND_GENERATE_SEED red_seed
#define TIME_OVERRIDES
#define XGMTIME red_gmtime
#define XTIME red_time
#define USER_TICKS
#define XLOWRES_TIME red_lowres
#define SIZEOF_LONG 8
#define SIZEOF_LONG_LONG 8
#define XMALLOC_USER
#define XMALLOC(s,h,t) red_malloc(s)
#define XFREE(p,h,t) red_free(p)
#define XREALLOC(p,n,h,t) red_realloc(p,n)
#define WOLFSSL_GENERAL_ALIGNMENT 16
#define HAVE_TIME_T_TYPE
#define HAVE_TM_TYPE
#include <stddef.h>
#include <string.h>
#include <time.h>
/* What JS.BIN's small libc lacks; red/tls.c has them. */
char *strncpy(char *d,const char *s,size_t n);
char *strncat(char *d,const char *s,size_t n);
int strcasecmp(const char *a,const char *b);
int strncasecmp(const char *a,const char *b,size_t n);
int red_seed(unsigned char *,unsigned int);
unsigned int red_lowres(void);
time_t red_time(time_t *);
struct tm *red_gmtime(const time_t *,struct tm *);
void *red_malloc(size_t);
void red_free(void *);
void *red_realloc(void *,size_t);
#endif
