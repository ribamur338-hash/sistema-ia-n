/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI mini libc for the JavaScript engine (QuickJS). No system calls: whoever embeds it gives the
 * memory (sysai_libc_init), the clock and a place for debug text. Memory: an arena handed over whole;
 * blocks of up to 4 KB come back to free lists by size, bigger ones to a first-fit list that splits them.
 * The arena is meant to be thrown away whole when a page closes, so nothing is merged back.
 * Mathematics: x87 and SSE4.1 instructions (the HP's i5-4570 has them), extended precision inside. */
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <errno.h>
#include <fenv.h>
#include "libc.h"
#include "../../ia/hora.h"

int errno;
struct SysaiFile {int unused;};
static struct SysaiFile out_file,err_file,in_file;
FILE *stdout=&out_file,*stderr=&err_file,*stdin=&in_file;

/* ---- What the embedder gives ---- */
static struct {uint8_t *base;size_t bytes,top,used,peak,fails;SysaiOut out;SysaiNow now;} L;
void sysai_libc_init(void *arena,size_t bytes,SysaiOut out,SysaiNow now){
 memset(&L,0,sizeof(L));L.base=arena;L.bytes=bytes;L.out=out;L.now=now;sysai_libc_reset();
}
size_t sysai_libc_used(void){return L.used;}
size_t sysai_libc_peak(void){return L.peak;}
size_t sysai_libc_fails(void){return L.fails;}
size_t sysai_libc_carved(void){return L.top;}
static void out(const char *s,size_t n){if(L.out&&n)L.out(s,n);}

/* ---- Memory ---- */
#define HDR 16u
#define SMALL_MAX 4096u
#define CLASSES (SMALL_MAX/16u+1u)
struct Blk {size_t size;struct Blk *next;};
static struct Blk *small_free[CLASSES],*big_free;
void sysai_libc_reset(void){L.top=0;L.used=0;for(unsigned i=0;i<CLASSES;i++)small_free[i]=0;big_free=0;}
static size_t round16(size_t n){return (n+15u)&~(size_t)15u;}
static void *from_top(size_t size){
 if(size>L.bytes||L.top>L.bytes-HDR-size)return 0;
 struct Blk *b=(struct Blk *)(L.base+L.top);b->size=size;b->next=0;L.top+=HDR+size;return (uint8_t *)b+HDR;
}
void *malloc(size_t n){
 if(!n)n=1;size_t size=round16(n);void *p=0;
 if(size<=SMALL_MAX){struct Blk **l=&small_free[size/16u];if(*l){struct Blk *b=*l;*l=b->next;p=(uint8_t *)b+HDR;}}
 else for(struct Blk **l=&big_free;*l;l=&(*l)->next){struct Blk *b=*l;if(b->size<size)continue;*l=b->next;
  /* What is left over, if worth a block of its own, goes back to the lists. */
  if(b->size-size>=HDR+SMALL_MAX+16u){struct Blk *r=(struct Blk *)((uint8_t *)b+HDR+size);r->size=b->size-size-HDR;b->size=size;r->next=big_free;big_free=r;}
  p=(uint8_t *)b+HDR;break;}
 if(!p)p=from_top(size);
 if(!p){errno=ENOMEM;L.fails++;return 0;}
 L.used+=((struct Blk *)((uint8_t *)p-HDR))->size;if(L.used>L.peak)L.peak=L.used;
 return p;
}
void free(void *p){
 if(!p)return;struct Blk *b=(struct Blk *)((uint8_t *)p-HDR);L.used-=b->size;
 if(b->size<=SMALL_MAX){b->next=small_free[b->size/16u];small_free[b->size/16u]=b;}else{b->next=big_free;big_free=b;}
}
size_t malloc_usable_size(void *p){return p?((struct Blk *)((uint8_t *)p-HDR))->size:0;}
void *realloc(void *p,size_t n){
 if(!p)return malloc(n);if(!n){free(p);return 0;}
 size_t have=malloc_usable_size(p);if(n<=have)return p;
 void *q=malloc(n);if(!q)return 0;memcpy(q,p,have);free(p);return q;
}
void *calloc(size_t a,size_t b){if(b&&a>(size_t)-1/b)return 0;void *p=malloc(a*b);if(p)memset(p,0,a*b);return p;}

/* ---- Strings (the compiler must not turn these loops back into calls to themselves) ---- */
void *memcpy(void *d,const void *s,size_t n){void *r=d;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");return r;}
void *memset(void *d,int c,size_t n){void *r=d;__asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(c):"memory");return r;}
void *memmove(void *d,const void *s,size_t n){
 if((uint8_t *)d<=(const uint8_t *)s||(uint8_t *)d>=(const uint8_t *)s+n)return memcpy(d,s,n);
 volatile uint8_t *p=d;const uint8_t *q=s;while(n){n--;p[n]=q[n];}return d;
}
int memcmp(const void *a,const void *b,size_t n){const uint8_t *p=a,*q=b;for(size_t i=0;i<n;i++)if(p[i]!=q[i])return p[i]<q[i]?-1:1;return 0;}
void *memchr(const void *s,int c,size_t n){const uint8_t *p=s;for(size_t i=0;i<n;i++)if(p[i]==(uint8_t)c)return (void *)(p+i);return 0;}
size_t strlen(const char *s){size_t n=0;while(s[n])n++;return n;}
int strcmp(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return (uint8_t)*a-(uint8_t)*b;}
int strncmp(const char *a,const char *b,size_t n){for(size_t i=0;i<n;i++){if(a[i]!=b[i])return (uint8_t)a[i]-(uint8_t)b[i];if(!a[i])return 0;}return 0;}
char *strchr(const char *s,int c){for(;;s++){if(*s==(char)c)return (char *)s;if(!*s)return 0;}}
char *strrchr(const char *s,int c){const char *r=0;for(;;s++){if(*s==(char)c)r=s;if(!*s)return (char *)r;}}
char *strcpy(char *d,const char *s){char *r=d;while((*d++=*s++)){}return r;}
char *strcat(char *d,const char *s){strcpy(d+strlen(d),s);return d;}
char *strstr(const char *h,const char *n){size_t l=strlen(n);if(!l)return (char *)h;for(;*h;h++)if(!strncmp(h,n,l))return (char *)h;return 0;}
char *strdup(const char *s){size_t n=strlen(s)+1;char *d=malloc(n);if(d)memcpy(d,s,n);return d;}
int abs(int v){return v<0?-v:v;}
long labs(long v){return v<0?-v:v;}
long long llabs(long long v){return v<0?-v:v;}
long strtol(const char *s,char **end,int base){
 while(*s==' '||(*s>='\t'&&*s<='\r'))s++;int neg=0;if(*s=='-'||*s=='+')neg=*s++=='-';
 if((!base||base==16)&&s[0]=='0'&&(s[1]|32)=='x'){s+=2;base=16;}else if(!base)base=s[0]=='0'?8:10;
 long v=0;for(;;s++){int d=*s>='0'&&*s<='9'?*s-'0':(*s|32)>='a'&&(*s|32)<='z'?(*s|32)-'a'+10:99;if(d>=base)break;v=v*base+d;}
 if(end)*end=(char *)s;return neg?-v:v;
}
unsigned long strtoul(const char *s,char **end,int base){return (unsigned long)strtol(s,end,base);}
int atoi(const char *s){return (int)strtol(s,0,10);}
char *getenv(const char *name){(void)name;return 0;}
void abort(void){out("\n[js: abort]\n",13);for(;;)__asm__ volatile("ud2");}
void exit(int c){(void)c;abort();}
/* Shell sort: only kept for completeness; QuickJS sorts with its own rqsort. */
void qsort(void *base,size_t n,size_t size,int (*cmp)(const void *,const void *)){
 uint8_t *a=base,t[256];if(size>sizeof(t))return;
 for(size_t gap=n/2;gap;gap/=2)for(size_t i=gap;i<n;i++){memcpy(t,a+i*size,size);size_t j=i;
  while(j>=gap&&cmp(a+(j-gap)*size,t)>0){memcpy(a+j*size,a+(j-gap)*size,size);j-=gap;}memcpy(a+j*size,t,size);}
}

/* ---- Formatted text ---- */
struct Sink {char *b;size_t cap,n;};
static void put1(struct Sink *s,char c){if(s->n+1<s->cap)s->b[s->n]=c;s->n++;}
static void pad(struct Sink *s,int w,char c){while(w-->0)put1(s,c);}
static void field(struct Sink *s,const char *t,size_t n,int width,int left,char padc){
 int w=width>(int)n?width-(int)n:0;
 /* A sign stays in front of zeros. */
 if(!left&&padc=='0'&&n&&(t[0]=='-'||t[0]=='+')){put1(s,t[0]);t++;n--;}
 if(!left)pad(s,w,padc);for(size_t i=0;i<n;i++)put1(s,t[i]);if(left)pad(s,w,' ');
}
static size_t utoa_b(char *o,unsigned long long v,unsigned base,int upper){
 char t[24];size_t n=0;const char *dg=upper?"0123456789ABCDEF":"0123456789abcdef";
 do{t[n++]=dg[v%base];v/=base;}while(v);for(size_t i=0;i<n;i++)o[i]=t[n-1-i];return n;
}
/* %f with prec decimals into o (no padding); also the base of %e and %g. */
static size_t ftoa_f(char *o,double v,int prec){
 size_t k=0;if(signbit(v)){o[k++]='-';v=-v;}
 if(isnan(v))return k+(memcpy(o+k,"nan",3),3);if(isinf(v))return k+(memcpy(o+k,"inf",3),3);
 if(prec>17)prec=17;double scale=1;for(int i=0;i<prec;i++)scale*=10;
 if(v>=1e18){/* Too big for whole digits: the leading ones, then zeros. */int e=0;while(v>=1e17){v/=10;e++;}
  unsigned long long ip=(unsigned long long)(v+0.5);k+=utoa_b(o+k,ip,10,0);while(e--)o[k++]='0';
  if(prec){o[k++]='.';for(int i=0;i<prec;i++)o[k++]='0';}return k;}
 double r=round(v*scale);unsigned long long ip=(unsigned long long)(r/scale);double fr=r-(double)ip*scale;
 if(fr<0){fr=0;}k+=utoa_b(o+k,ip,10,0);
 if(prec){o[k++]='.';unsigned long long f=(unsigned long long)fr;char t[20];for(int i=prec-1;i>=0;i--){t[i]=(char)('0'+f%10);f/=10;}memcpy(o+k,t,(size_t)prec);k+=(size_t)prec;}
 return k;
}
static size_t ftoa_e(char *o,double v,int prec,int upper){
 size_t k=0;if(signbit(v)){o[k++]='-';v=-v;}
 if(isnan(v)||isinf(v))return k+ftoa_f(o+k,v,0);
 int e=0;if(v!=0){while(v>=10){v/=10;e++;}while(v<1){v*=10;e--;}}
 char t[40];size_t n=ftoa_f(t,v,prec);if(t[0]=='1'&&t[1]=='0'){v/=10;e++;n=ftoa_f(t,v,prec);}
 memcpy(o+k,t,n);k+=n;o[k++]=upper?'E':'e';o[k++]=e<0?'-':'+';if(e<0)e=-e;if(e<10)o[k++]='0';k+=utoa_b(o+k,(unsigned)e,10,0);return k;
}
static size_t ftoa_g(char *o,double v,int prec,int upper){
 if(!prec)prec=1;if(isnan(v)||isinf(v))return ftoa_f(o,v,0);
 double a=fabs(v);int e=0;if(a!=0){double t=a;while(t>=10){t/=10;e++;}while(t<1){t*=10;e--;}}
 size_t n=(e<-4||e>=prec)?ftoa_e(o,v,prec-1,upper):ftoa_f(o,v,prec-1-e);
 /* Without '#', trailing zeros and a lone point go. */
 size_t dot=n,ex=n;for(size_t i=0;i<n;i++){if(o[i]=='.')dot=i;if(o[i]=='e'||o[i]=='E'){ex=i;break;}}
 if(dot<ex){size_t z=ex;while(z>dot+1&&o[z-1]=='0')z--;if(z==dot+1)z=dot;memmove(o+z,o+ex,n-ex);n-=ex-z;}
 return n;
}
int vsnprintf(char *b,size_t cap,const char *f,va_list ap){
 struct Sink s={b,cap,0};
 for(;*f;f++){
  if(*f!='%'){put1(&s,*f);continue;}f++;
  int left=0,plus=0,space=0,alt=0;char padc=' ';
  for(;;f++){if(*f=='-')left=1;else if(*f=='0')padc='0';else if(*f=='+')plus=1;else if(*f==' ')space=1;else if(*f=='#')alt=1;else break;}
  int width=0;if(*f=='*'){width=va_arg(ap,int);if(width<0){left=1;width=-width;}f++;}else while(*f>='0'&&*f<='9')width=width*10+(*f++-'0');
  int prec=-1;if(*f=='.'){f++;prec=0;if(*f=='*'){prec=va_arg(ap,int);f++;}else while(*f>='0'&&*f<='9')prec=prec*10+(*f++-'0');}
  int lng=0;for(;;f++){if(*f=='l')lng++;else if(*f=='z'||*f=='j'||*f=='t')lng=2;else if(*f=='h'||*f=='L')continue;else break;}
  char t[400];size_t n=0;
  switch(*f){
   case 'd':case 'i':{long long v=lng>=2?va_arg(ap,long long):lng?va_arg(ap,long):va_arg(ap,int);
    if(v<0){t[n++]='-';n+=utoa_b(t+n,(unsigned long long)(-(v+1))+1u,10,0);}else{if(plus)t[n++]='+';else if(space)t[n++]=' ';n+=utoa_b(t+n,(unsigned long long)v,10,0);}
    if(prec>=0){padc=' ';size_t sg=(t[0]=='-'||t[0]=='+'||t[0]==' ')?1:0;while(n-sg<(size_t)prec&&n<sizeof(t)-1){memmove(t+sg+1,t+sg,n-sg);t[sg]='0';n++;}}
    field(&s,t,n,width,left,padc);break;}
   case 'u':case 'x':case 'X':case 'o':{unsigned long long v=lng>=2?va_arg(ap,unsigned long long):lng?va_arg(ap,unsigned long):va_arg(ap,unsigned);
    unsigned base=*f=='u'?10:*f=='o'?8:16;if(alt&&base==16&&v){t[n++]='0';t[n++]=*f;}n+=utoa_b(t+n,v,base,*f=='X');
    if(prec>=0){padc=' ';while(n<(size_t)prec&&n<sizeof(t)-1){memmove(t+1,t,n);t[0]='0';n++;}}
    field(&s,t,n,width,left,padc);break;}
   case 'p':{uintptr_t v=(uintptr_t)va_arg(ap,void *);t[n++]='0';t[n++]='x';n+=utoa_b(t+n,v,16,0);field(&s,t,n,width,left,' ');break;}
   case 'c':t[0]=(char)va_arg(ap,int);field(&s,t,1,width,left,' ');break;
   case 's':{const char *p=va_arg(ap,const char *);if(!p)p="(null)";size_t l=0;while(p[l]&&(prec<0||l<(size_t)prec))l++;field(&s,p,l,width,left,' ');break;}
   case 'f':case 'F':n=ftoa_f(t,va_arg(ap,double),prec<0?6:prec);if(plus&&t[0]!='-'){memmove(t+1,t,n);t[0]='+';n++;}field(&s,t,n,width,left,padc);break;
   case 'e':case 'E':n=ftoa_e(t,va_arg(ap,double),prec<0?6:prec,*f=='E');field(&s,t,n,width,left,padc);break;
   case 'g':case 'G':n=ftoa_g(t,va_arg(ap,double),prec<0?6:prec,*f=='G');field(&s,t,n,width,left,padc);break;
   case '%':put1(&s,'%');break;
   case 0:f--;break;
   default:put1(&s,'%');put1(&s,*f);break;
  }
 }
 if(cap)b[s.n<cap?s.n:cap-1]=0;return (int)s.n;
}
int snprintf(char *b,size_t n,const char *f,...){va_list ap;va_start(ap,f);int r=vsnprintf(b,n,f,ap);va_end(ap);return r;}
int sprintf(char *b,const char *f,...){va_list ap;va_start(ap,f);int r=vsnprintf(b,(size_t)-1/2,f,ap);va_end(ap);return r;}
int vfprintf(FILE *fp,const char *f,va_list ap){(void)fp;char t[1024];int r=vsnprintf(t,sizeof(t),f,ap);out(t,(size_t)r<sizeof(t)?(size_t)r:sizeof(t)-1);return r;}
int fprintf(FILE *fp,const char *f,...){va_list ap;va_start(ap,f);int r=vfprintf(fp,f,ap);va_end(ap);return r;}
int printf(const char *f,...){va_list ap;va_start(ap,f);int r=vfprintf(stdout,f,ap);va_end(ap);return r;}
int fputc(int c,FILE *fp){(void)fp;char t=(char)c;out(&t,1);return c;}
int putchar(int c){return fputc(c,stdout);}
int fputs(const char *s,FILE *fp){(void)fp;out(s,strlen(s));return 0;}
int puts(const char *s){fputs(s,stdout);out("\n",1);return 0;}
size_t fwrite(const void *p,size_t size,size_t n,FILE *fp){(void)fp;out(p,size*n);return n;}
int fflush(FILE *fp){(void)fp;return 0;}

/* ---- Time: the embedder's clock (Unix milliseconds); local time is peninsular Spain (ia/hora.h) ---- */
static long long now_ms(void){return L.now?L.now():0;}
int gettimeofday(struct timeval *tv,void *tz){(void)tz;long long m=now_ms();tv->tv_sec=m/1000;tv->tv_usec=(long)(m%1000)*1000;return 0;}
int clock_gettime(int id,struct timespec *ts){(void)id;long long m=now_ms();ts->tv_sec=m/1000;ts->tv_nsec=(long)(m%1000)*1000000;return 0;}
time_t time(time_t *t){time_t v=now_ms()/1000;if(t)*t=v;return v;}
clock_t clock(void){return now_ms();}
static long long floordiv(long long a,long long b){return a/b-((a%b)<0);}
static void civil(long long days,struct tm *r){
 long long z=days+719468,era=floordiv(z,146097);unsigned doe=(unsigned)(z-era*146097),yoe=(doe-doe/1460+doe/36524-doe/146096)/365;
 unsigned doy=doe-(365*yoe+yoe/4-yoe/100),mp=(5*doy+2)/153,d=doy-(153*mp+2)/5+1,m=mp<10?mp+3:mp-9;long long y=(long long)yoe+era*400+(m<=2);
 r->tm_year=(int)(y-1900);r->tm_mon=(int)m-1;r->tm_mday=(int)d;r->tm_wday=(int)(((days%7)+11)%7);
 r->tm_yday=(int)(days-hd_days(y,1,1));
}
struct tm *gmtime_r(const time_t *t,struct tm *r){
 long long s=*t,days=floordiv(s,86400),sec=s-days*86400;civil(days,r);
 r->tm_hour=(int)(sec/3600);r->tm_min=(int)(sec/60%60);r->tm_sec=(int)(sec%60);r->tm_isdst=0;r->tm_gmtoff=0;r->tm_zone="UTC";return r;
}
struct tm *localtime_r(const time_t *t,struct tm *r){
 struct tm g;gmtime_r(t,&g);long long minutes=floordiv(*t,60);uint32_t off=hd_offset(minutes,g.tm_year+1900);
 time_t lt=*t+(time_t)off*60;gmtime_r(&lt,r);r->tm_isdst=off==120;r->tm_gmtoff=(long)off*60;r->tm_zone=off==120?"CEST":"CET";return r;
}
static struct tm tm_static;
struct tm *gmtime(const time_t *t){return gmtime_r(t,&tm_static);}
struct tm *localtime(const time_t *t){return localtime_r(t,&tm_static);}
time_t mktime(struct tm *tm){
 long long y=tm->tm_year+1900LL,m=tm->tm_mon;y+=floordiv(m,12);m-=floordiv(m,12)*12;
 long long days=hd_days(y,(uint32_t)m+1,1)+tm->tm_mday-1;
 long long local=days*86400+tm->tm_hour*3600LL+tm->tm_min*60LL+tm->tm_sec;
 uint32_t off=hd_offset(floordiv(local,60)-60,y);time_t t=local-(time_t)off*60;localtime_r(&t,tm);return t;
}
int fesetround(int r){return r==FE_TONEAREST?0:-1;}
int fegetround(void){return FE_TONEAREST;}

/* ---- Mathematics ---- */
double fabs(double x){return __builtin_fabs(x);}
float fabsf(float x){return __builtin_fabsf(x);}
double sqrt(double x){double r;__asm__("sqrtsd %1,%0":"=x"(r):"x"(x));return r;}
float sqrtf(float x){float r;__asm__("sqrtss %1,%0":"=x"(r):"x"(x));return r;}
#define ROUNDSD(mode) double r;__asm__("roundsd $" #mode ",%1,%0":"=x"(r):"x"(x));return r
double floor(double x){ROUNDSD(9);}
double ceil(double x){ROUNDSD(10);}
double trunc(double x){ROUNDSD(11);}
double rint(double x){ROUNDSD(4);}
double nearbyint(double x){ROUNDSD(12);}
double round(double x){double t=trunc(x);if(fabs(x-t)>=0.5)t+=copysign(1.0,x);return t;}
long lrint(double x){long r;__asm__("cvtsd2si %1,%0":"=r"(r):"x"(x));return r;}
long long llrint(double x){return lrint(x);}
double copysign(double x,double y){return __builtin_copysign(x,y);}
double fmin(double a,double b){if(isnan(a))return b;if(isnan(b))return a;if(a==b)return signbit(a)?a:b;return a<b?a:b;}
double fmax(double a,double b){if(isnan(a))return b;if(isnan(b))return a;if(a==b)return signbit(a)?b:a;return a>b?a:b;}
/* x87: arguments in, result out, through memory in extended precision. */
double fmod(double x,double y){
 if(isnan(x)||isnan(y)||isinf(x)||y==0)return NAN;if(isinf(y))return x;
 long double a=x,b=y;unsigned short sw;
 do __asm__("fprem\n\tfnstsw %%ax":"+t"(a),"=a"(sw):"u"(b));while(sw&0x400);
 return copysign((double)a,x);
}
double modf(double x,double *ip){double t=trunc(x);*ip=t;return isinf(x)?copysign(0.0,x):copysign(x-t,x);}
double frexp(double x,int *e){
 if(x==0||isnan(x)||isinf(x)){*e=0;return x;}
 union{double d;uint64_t u;}v={x};int ex=(int)((v.u>>52)&0x7ff);
 if(!ex){v.d*=0x1p64;ex=(int)((v.u>>52)&0x7ff)-64;}
 *e=ex-1022;v.u=(v.u&~(0x7ffull<<52))|(0x3feull<<52);return v.d;
}
double ldexp(double x,int e){long double r=x,s=e;__asm__("fscale":"+t"(r):"u"(s));return (double)r;}
double scalbn(double x,int e){return ldexp(x,e);}
static long double x_log2(long double x){long double r;__asm__("fld1\n\tfxch\n\tfyl2x":"=t"(r):"0"(x));return r;}
/* 2^x for any x: whole part by fscale, fraction by f2xm1. */
static long double x_exp2(long double x){
 if(isnan((double)x))return x;if(x>16400)return INFINITY;if(x<-16500)return 0;
 long double i,f,r;__asm__("frndint":"=t"(i):"0"(x));f=x-i;
 __asm__("f2xm1":"=t"(r):"0"(f));r+=1;__asm__("fscale":"+t"(r):"u"(i));return r;
}
double exp(double x){if(isnan(x))return x;if(isinf(x))return x>0?x:0;return (double)x_exp2((long double)x*1.44269504088896340735992468100189214L);}
double log2(double x){if(isnan(x)||x<0)return NAN;if(x==0)return -INFINITY;if(isinf(x))return x;return (double)x_log2(x);}
double log(double x){return isnan(x)||x<=0||isinf(x)?log2(x):(double)(x_log2(x)*0.693147180559945309417232121458176568L);}
double log10(double x){return isnan(x)||x<=0||isinf(x)?log2(x):(double)(x_log2(x)*0.301029995663981195213738894724493027L);}
double log1p(double x){
 if(isnan(x)||x<-1)return NAN;if(x==-1)return -INFINITY;if(isinf(x))return x;
 if(fabs(x)<0.29){long double r,ln2=0.693147180559945309417232121458176568L,a=x;__asm__("fyl2xp1":"=t"(r):"0"(a),"u"(ln2):"st(1)");return (double)r;}
 return log(1+x);
}
double expm1(double x){
 if(isnan(x))return x;if(x==INFINITY)return x;if(x<-50)return -1;if(x==0)return x;
 if(fabs(x)<1e-5)return x+x*x/2+x*x*x/6;
 /* Below 1: 2^f - 1 straight from f2xm1, so small values keep their digits. */
 long double t=(long double)x*1.44269504088896340735992468100189214L;
 if(fabs((double)t)<1){long double r;__asm__("f2xm1":"=t"(r):"0"(t));return (double)r;}
 return (double)(x_exp2(t)-1);
}
double pow(double x,double y){
 if(y==0)return 1;if(isnan(x)||isnan(y))return NAN;
 if(isinf(y)){double a=fabs(x);if(a==1)return NAN;return (a>1)==(y>0)?INFINITY:0;}
 int yint=trunc(y)==y,yodd=yint&&fabs(y)<9007199254740992.0&&fmod(y,2)!=0;
 if(x==0)return y>0?(yodd?x:0.0):(yodd?copysign(INFINITY,x):INFINITY);
 if(isinf(x)){if(x>0)return y>0?INFINITY:0;return y>0?(yodd?-INFINITY:INFINITY):(yodd?-0.0:0.0);}
 if(x<0&&!yint)return NAN;
 /* Small whole powers by repeated squaring: exact while the result fits. */
 if(yint&&fabs(y)<=64){double b=x,r=1;long n=(long)fabs(y);while(n){if(n&1)r*=b;b*=b;n>>=1;}return y<0?1/r:r;}
 long double r=x_exp2((long double)y*x_log2(fabs(x)));return (double)(x<0&&yodd?-r:r);
}
double cbrt(double x){if(x==0||isnan(x)||isinf(x))return x;double r=pow(fabs(x),1.0/3.0);r=r-(r*r*r-fabs(x))/(3*r*r);return copysign(r,x);}
double hypot(double x,double y){
 if(isinf(x)||isinf(y))return INFINITY;if(isnan(x)||isnan(y))return NAN;
 x=fabs(x);y=fabs(y);double m=x>y?x:y,n=x>y?y:x;if(m==0)return 0;n/=m;return m*sqrt(1+n*n);
}
static long double x_atan2(long double y,long double x){long double r;__asm__("fpatan":"=t"(r):"0"(x),"u"(y):"st(1)");return r;}
double atan2(double y,double x){if(isnan(x)||isnan(y))return NAN;return (double)x_atan2(y,x);}
double atan(double x){if(isnan(x))return x;if(isinf(x))return copysign(M_PI/2,x);return (double)x_atan2(x,1);}
double asin(double x){if(isnan(x)||fabs(x)>1)return NAN;return (double)x_atan2(x,sqrt((1-x)*(1+x)));}
double acos(double x){if(isnan(x)||fabs(x)>1)return NAN;return (double)x_atan2(sqrt((1-x)*(1+x)),x);}
/* fsin, fcos and fptan take |x| < 2^63; bigger values are reduced first. */
static long double reduce(double x){if(fabs(x)<9.2e18)return x;return fmod(x,2*M_PI);}
double sin(double x){if(isnan(x)||isinf(x))return NAN;long double a=reduce(x),r;__asm__("fsin":"=t"(r):"0"(a));return (double)r;}
double cos(double x){if(isnan(x)||isinf(x))return NAN;long double a=reduce(x),r;__asm__("fcos":"=t"(r):"0"(a));return (double)r;}
double tan(double x){if(isnan(x)||isinf(x))return NAN;long double a=reduce(x),r,one;__asm__("fptan":"=t"(one),"=u"(r):"0"(a));(void)one;return (double)r;}
double sinh(double x){if(fabs(x)<1e-5)return x;if(fabs(x)<1){double e=expm1(fabs(x));return copysign((e+e/(e+1))/2,x);}double e=exp(fabs(x)/2);return copysign(e/2*e,x)-copysign(0.5/(e*e),x);}
double cosh(double x){double e=exp(fabs(x)/2);if(fabs(x)>700)return e/2*e;return (e*e+1/(e*e))/2;}
double tanh(double x){if(isnan(x))return x;if(fabs(x)>22)return copysign(1.0,x);if(fabs(x)<1e-8)return x;double e=expm1(-2*fabs(x));return copysign(-e/(e+2),x);}
double asinh(double x){if(isnan(x)||isinf(x)||x==0)return x;double a=fabs(x),r=a>1e8?log(a)+M_LN2:log1p(a+a*a/(1+sqrt(1+a*a)));return copysign(r,x);}
double acosh(double x){if(isnan(x)||x<1)return NAN;if(x>1e8)return log(x)+M_LN2;double t=x-1;return log1p(t+sqrt(2*t+t*t));}
double atanh(double x){if(isnan(x)||fabs(x)>1)return NAN;if(fabs(x)==1)return copysign(INFINITY,x);if(fabs(x)<1e-8)return x;return copysign(0.5*log1p(2*fabs(x)/(1-fabs(x))),x);}

/* ---- 128-bit division, which the compiler calls for in dtoa.c (no compiler runtime here) ---- */
typedef unsigned __int128 u128;
static u128 udivmod128(u128 n,u128 d,u128 *rem){
 if(!d){abort();}
 if(n<d){if(rem)*rem=n;return 0;}
 if(!(n>>64)&&!(d>>64)){if(rem)*rem=(uint64_t)n%(uint64_t)d;return (uint64_t)n/(uint64_t)d;}
 u128 q=0,r=0;for(int i=127;i>=0;i--){r=(r<<1)|((n>>i)&1);if(r>=d){r-=d;q|=(u128)1<<i;}}
 if(rem)*rem=r;return q;
}
u128 __udivti3(u128 n,u128 d){return udivmod128(n,d,0);}
u128 __umodti3(u128 n,u128 d){u128 r;udivmod128(n,d,&r);return r;}
__int128 __divti3(__int128 n,__int128 d){int neg=(n<0)!=(d<0);u128 q=udivmod128(n<0?-(u128)n:(u128)n,d<0?-(u128)d:(u128)d,0);return neg?-(__int128)q:(__int128)q;}
__int128 __modti3(__int128 n,__int128 d){u128 r;udivmod128(n<0?-(u128)n:(u128)n,d<0?-(u128)d:(u128)d,&r);return n<0?-(__int128)r:(__int128)r;}
