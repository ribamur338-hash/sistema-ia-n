/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Read-only MC146818 date/time provider. No guessed century/date or fallback.
 * CMOS index ownership: UP/CLI, no NMI consumer, NMI enabled PC profile.
 * No writes to port 0x71, no reads of interrupt-acknowledging register C.
 */
#include "../include/utc482.h"
#include "net45_stack.h"
typedef uint64_t u64;typedef uint32_t u32;typedef uint8_t u8;
typedef void (*Output)(unsigned);typedef u8 (*Reader)(u8);
struct Raw {u8 second,minute,hour,day,month,year,century,b,d;};
static volatile struct Utc482Info *info(void){return (void *)SYSAI_UTC482_ADDRESS;}
static void zero(volatile void *p,u32 n){volatile u8 *b=p;while(n--)*b++=0;}
static void copy(volatile void *d,const volatile void *s,u32 n){volatile u8 *a=d;const volatile u8 *b=s;while(n--)*a++=*b++;}
static u8 hardware(u8 reg){u8 value;__asm__ volatile("outb %0,$0x70"::"a"(reg):"memory");__asm__ volatile("inb $0x71,%0":"=a"(value)::"memory");return value;}
static int invalidate(u32 e){volatile struct Utc482Info *n=info();zero(&n->value,sizeof(n->value));n->flags=0;n->error=e;n->state=U482_INVALID;n->failures++;return 0;}
static int snap(Reader read,struct Raw *out){
 u8 a=0;u32 wait=10000;do{a=read(0x0a);if(!(a&0x80))break;}while(--wait);
 if(a&0x80)return U482_UIP;if((a&0x70)!=0x20)return U482_STOPPED;
 u8 d=read(0x0d),b=read(0x0b);info()->raw_b=b;info()->raw_d=d;
 if(!(d&0x80))return U482_BATTERY;if(b&0x80)return U482_STOPPED;if(b&1)return U482_FORMAT;
 out->b=b;out->d=d;out->second=read(0);out->minute=read(2);out->hour=read(4);out->day=read(7);out->month=read(8);out->year=read(9);out->century=read(0x32);
 if((read(0x0a)&0x80)||read(0x0b)!=b||read(0x0d)!=d)return U482_UNSTABLE;return 0;
}
static int same(const struct Raw *a,const struct Raw *b){const u8 *p=(const u8 *)a,*q=(const u8 *)b;for(u32 i=0;i<sizeof(*a);i++)if(p[i]!=q[i])return 0;return 1;}
static int decimal(u8 x,int binary,u32 *v){if(binary){*v=x;return 1;}if((x&15)>9||(x>>4)>9)return 0;*v=(x>>4)*10+(x&15);return 1;}
static int leap(u32 y){return !(y%4)&&((y%100)||!(y%400));}
static u32 days_in(u32 y,u32 m){const u8 count[12]={31,28,31,30,31,30,31,31,30,31,30,31};return count[m-1]+(m==2&&leap(y));}
static u32 decode(const struct Raw *r,struct Utc482Time *v,u32 *flags){
 zero(v,sizeof(*v));int binary=(r->b&4)!=0,h24=(r->b&2)!=0;u32 century,year,hour;
 if(!decimal(r->second,binary,&v->second)||!decimal(r->minute,binary,&v->minute)||!decimal(r->hour&127,binary,&hour)||!decimal(r->day,binary,&v->day)||!decimal(r->month,binary,&v->month)||!decimal(r->year,binary,&year))return U482_BCD;
 if(!decimal(r->century,binary,&century)||century<19||century>99)return U482_CENTURY;
 if(year>99)return U482_DATE;v->year=century*100+year;if(v->year<1970||v->year>9999)return U482_DATE;
 if(h24){if((r->hour&128)||hour>23)return U482_DATE;v->hour=hour;}else {if(hour<1||hour>12)return U482_DATE;v->hour=hour%12+((r->hour&128)?12:0);}
 if(v->second>59||v->minute>59||v->month<1||v->month>12||v->day<1||v->day>days_in(v->year,v->month))return U482_DATE;
 u64 days=0;for(u32 y=1970;y<v->year;y++)days+=365+leap(y);for(u32 m=1;m<v->month;m++)days+=days_in(v->year,m);days+=v->day-1;
 v->weekday=(u32)((days+3)%7)+1;v->unix_seconds=days*86400+v->hour*3600+v->minute*60+v->second;
 *flags=U482_HAS_CENTURY|U482_UTC_PROFILE|(!binary?U482_FROM_BCD:0)|(!h24?U482_FROM_12H:0);return 0;
}
static int query(Reader read){
 volatile struct Utc482Info *n=info();n->attempts++;n->generation++;n->raw_b=n->raw_d=n->retries=0;struct Raw a,b;u32 error=U482_UNSTABLE;
 for(u32 i=0;i<4;i++){
  n->retries=i+1;error=snap(read,&a);if(error==U482_UIP||error==U482_UNSTABLE)continue;if(error)return invalidate(error);
  error=snap(read,&b);if(error==U482_UIP||error==U482_UNSTABLE)continue;if(error)return invalidate(error);if(!same(&a,&b)){error=U482_UNSTABLE;continue;}
  struct Utc482Time v;u32 flags=0;error=decode(&b,&v,&flags);if(error)return invalidate(error);
  copy(&n->value,&v,sizeof(v));n->flags=flags;n->error=0;n->successes++;n->state=U482_VALID;return 1;
 }return invalidate(error);
}
static int writable(u64 p){
 u32 len=sizeof(struct Utc482Time);if(p<0x1000||p>=0x200000||len>0x200000-p)return 0;
 if(p<SYSAI_UTC482_ADDRESS+512ull&&p+len>SYSAI_UTC482_ADDRESS)return 0;
 for(u64 a=p&~4095ull;a<p+len;a+=4096){u64 e=*(volatile u64 *)(0x4000+(a>>12)*8);if((e&7)!=3||(e&0x000ffffffffff000ull)!=a)return 0;}return 1;
}
static int read_into(struct Utc482Time *out,Reader read){if(!writable((u64)out))return invalidate(U482_POINTER);if(!query(read))return 0;copy(out,&info()->value,sizeof(*out));return 1;}
static int __attribute__((used,noinline)) utc482_read_impl(struct Utc482Time *p){return read_into(p,hardware);}
static int __attribute__((used,noinline)) utc482_refresh_impl(void){return query(hardware);}
__attribute__((naked)) static int utc482_read(struct Utc482Time *p __attribute__((unused))){__asm__(N45_GATE("utc482_read_impl"));}
__attribute__((naked)) static int utc482_refresh(void){__asm__(N45_GATE("utc482_refresh_impl"));}
static const volatile struct Utc482Info *utc482_info(void){return info();}
static void prepare(void){volatile struct Utc482Info *n=info();if(n->magic==SYSAI_UTC482_MAGIC)return;zero(n,sizeof(*n));n->magic=SYSAI_UTC482_MAGIC;n->version=1;n->size=sizeof(*n);n->century_register=0x32;n->read_api=(u64)utc482_read;n->refresh_api=(u64)utc482_refresh;n->info_api=(u64)utc482_info;}
static void text(Output o,const char *p){while(*p)o(*p++);}
static void number(Output o,u64 x,u32 width){char b[24];u32 n=0;do{b[n++]='0'+x%10;x/=10;}while(x);while(n<width)b[n++]='0';while(n)o(b[--n]);}
static void console(Output o){
 struct Utc482Time v;int ok=((SysaiUtcRead)info()->read_api)(&v);if(!ok){text(o,"UTC no disponible error=");number(o,info()->error,1);o('\n');return;}
 text(o,"UTC ");number(o,v.year,4);o('-');number(o,v.month,2);o('-');number(o,v.day,2);o('T');number(o,v.hour,2);o(':');number(o,v.minute,2);o(':');number(o,v.second,2);text(o,"Z unix=");number(o,v.unix_seconds,1);o('\n');
}
#ifdef UTC482_TEST
#include "utc482_tests.h"
#endif
static u64 __attribute__((used,noinline)) utc482_run_impl(Output o,u64 mode){
 prepare();if(mode==1&&o)console(o);
#ifdef UTC482_TEST
 if(mode==2&&o)utc482_tests(o);
#endif
 return (u64)info();
}
__attribute__((naked,section(".text.entry"))) u64 utc482_run(Output o __attribute__((unused)),u64 mode __attribute__((unused))){__asm__(N45_GATE("utc482_run_impl"));}
