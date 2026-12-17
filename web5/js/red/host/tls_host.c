#define NOMINMAX
/* Host test (Windows) of the browser's TLS settings: same wolfSSL, same user_settings.h, same roots. */
#include <winsock2.h>
#include <ws2tcpip.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "user_settings.h"
#include <wolfssl/ssl.h>
int red_seed(unsigned char *o,unsigned int n){for(unsigned i=0;i<n;i++)o[i]=(unsigned char)(rand()^(clock()<<3));return 0;}
time_t red_time(time_t *t){return time(t);}
struct tm *red_gmtime(const time_t *t,struct tm *r){struct tm *g=gmtime(t);*r=*g;return r;}
unsigned int red_lowres(void){return (unsigned)time(0);}
word32 LowResTimer(void){return (word32)time(0);}
void *red_malloc(size_t n){return malloc(n);}void red_free(void *p){free(p);}void *red_realloc(void *p,size_t n){return realloc(p,n);}
static int verify(int pre,WOLFSSL_X509_STORE_CTX *st){if(!pre)printf("verify: error %d depth %d\n",st->error,st->error_depth);return pre;}
int main(int argc,char **argv){
 const char *host=argc>1?argv[1]:"example.com";WSADATA w;WSAStartup(0x202,&w);srand((unsigned)time(0));
 FILE *f=fopen("../raices.bin","rb");static unsigned char roots[1<<20];size_t rn=fread(roots,1,sizeof roots,f);fclose(f);
 wolfSSL_Init();wolfSSL_Debugging_ON();WOLFSSL_CTX *ctx=wolfSSL_CTX_new(wolfSSLv23_client_method());wolfSSL_CTX_SetMinVersion(ctx,WOLFSSL_TLSV1_2);
 wolfSSL_CTX_set_verify(ctx,WOLFSSL_VERIFY_PEER,verify);int loaded=0;
 for(size_t p=0;p+2<rn;){unsigned n=roots[p]|roots[p+1]<<8;p+=2;if(wolfSSL_CTX_load_verify_buffer(ctx,roots+p,n,WOLFSSL_FILETYPE_ASN1)==WOLFSSL_SUCCESS)loaded++;p+=n;}
 printf("roots %d\n",loaded);
 struct addrinfo *ai;if(getaddrinfo(host,"443",0,&ai)){printf("dns\n");return 1;}SOCKET s=socket(AF_INET,SOCK_STREAM,0);for(struct addrinfo *a=ai;a;a=a->ai_next)if(a->ai_family==AF_INET){if(!connect(s,a->ai_addr,(int)a->ai_addrlen))break;}
 WOLFSSL *ssl=wolfSSL_new(ctx);wolfSSL_UseSNI(ssl,WOLFSSL_SNI_HOST_NAME,host,(unsigned short)strlen(host));wolfSSL_check_domain_name(ssl,host);wolfSSL_set_fd(ssl,(int)s);
 int r=wolfSSL_connect(ssl);printf("connect %d err %d version %s cipher %s\n",r,wolfSSL_get_error(ssl,r),wolfSSL_get_version(ssl),wolfSSL_get_cipher(ssl));
 return 0;
}
