#include <stdio.h>
#include <stdlib.h>
#include "../tls_port/user_settings.h"
#undef WOLFSSL_USER_IO
#undef WOLFSSL_NO_SOCK
#define DEBUG_WOLFSSL
#undef SIZEOF_LONG
#define SIZEOF_LONG 4
#undef SP_WORD_SIZE
#define SP_WORD_SIZE 32
#undef HAVE___UINT128_T
#undef WOLFSSL_HAVE_SP_RSA
#undef WOLFSSL_HAVE_SP_ECC
#undef WOLFSSL_SP_384
#undef WOLFSSL_SP_4096
