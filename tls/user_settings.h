/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_TLS_SETTINGS_H
#define SYSAI_TLS_SETTINGS_H
#define OPENSSL_EXTRA_X509_SMALL
#define WOLFSSL_SMALL_CERT_VERIFY
#define SINGLE_THREADED
#define WOLFSSL_USER_IO
#define WOLFSSL_NO_SOCK
#define WOLFSSL_NO_PEM
#define NO_FILESYSTEM
#define NO_STDIO_FILESYSTEM
#define NO_WRITEV
#define NO_WOLFSSL_SERVER
#define NO_OLD_TLS
#define WOLFSSL_MIN_RSA_BITS 2048
#define WOLFSSL_HAVE_SP_RSA
#define WOLFSSL_SP_4096
#define WOLFSSL_RSA_VERIFY_ONLY
#define WC_NO_RSA_OAEP
#define NO_DH
#define NO_DSA
#define NO_PSK
#define NO_PWDBASED
#define NO_MD4
#define NO_MD5
#define NO_RC4
#define NO_DES3
#define NO_SHA
#define NO_SESSION_CACHE
#define NO_ERROR_STRINGS
#define WOLFSSL_SMALL_STACK
#define WOLFSSL_NO_ASM
#define WOLFSSL_SP_MATH
#define WOLFSSL_SP_SMALL
#define WOLFSSL_SP_NO_ASM
#define WOLFSSL_HAVE_SP_ECC
#define HAVE_ECC
#define ECC_USER_CURVES
#define HAVE_ECC256
#define HAVE_ECC384
#define WOLFSSL_SP_384
#define WOLFSSL_SHA384
#define WOLFSSL_SHA512
#define TFM_TIMING_RESISTANT
#define ECC_TIMING_RESISTANT
#define WC_RSA_BLINDING
#define WOLFSSL_TLS13
#define WOLFSSL_NO_TLS12
#define HAVE_HKDF
#define WC_RSA_PSS
#define HAVE_TLS_EXTENSIONS
#define HAVE_SUPPORTED_CURVES
#define HAVE_EXTENDED_MASTER
#define WOLFSSL_IP_ALT_NAME
#define HAVE_SNI
#define HAVE_AESGCM
#define WOLFSSL_AEAD_ONLY
#define NO_AES_CBC
#define HAVE_HASHDRBG
#define NO_DEV_RANDOM
#define CUSTOM_RAND_GENERATE_SEED tls_seed
#define XGMTIME(c,t) gmtime(c)
#define USER_TIME
#define XTIME tls_time
#define USER_TICKS
#define XLOWRES_TIME tls_lowres
#define SIZEOF_LONG 8
#define SIZEOF_LONG_LONG 8
#define XMALLOC_USER
#define XMALLOC tls_malloc
#define XFREE tls_free
#define XREALLOC tls_realloc
int tls_seed(unsigned char *,unsigned int);
unsigned int tls_lowres(void);
#endif
