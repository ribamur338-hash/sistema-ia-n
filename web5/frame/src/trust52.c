/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Native bounded root store: secondary IDE slave, explicit disk identity.
   Sector 0 selects one committed bank; never fall back to an older bank. */
#include "tls_port/user_settings.h"
#include <wolfssl/ssl.h>
#include <wolfssl/wolfcrypt/asn.h>
#include <wolfssl/wolfcrypt/sha256.h>
#include "../include/trust52.h"
#include "../include/tls50.h"
#include "../include/tls49.h"
#include "tls_port/string.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
static struct Root52Info *info(void){return (void *)ROOT52_INFO;}
#define CURRENT ((u8 *)0x160000)
#define NEXT ((u8 *)0x165000)
#define IO ((u8 *)0x16a000)
#define SELECTOR ((u8 *)0x16a200)
enum {MEMORY=1,BUSY,DISK,INTEGRITY,FORMAT,CA,DUPLICATE,FULL,SLOT,IMPORT,EMPTY,CAPACITY,AUTHORIZATION,PACKAGE};
/* An inspected package is not trusted. A full SHA256 approval is volatile,
   single-use, time-limited, and bound to the exact committed store snapshot. */
struct Entry54 {u32 slot,length,exists,reserved;const u8 *der;const char *label;u8 fingerprint[32];};
struct Pack54 {u32 count,added;struct Entry54 *entries;u8 hash[32],source[32];};
static struct {u32 pending,authorized,capacity;u64 generation,expires;u8 hash[32],base[32];} approval54;
static struct Entry54 *bulk54;
static u32 bulk_count54;
static void clear54(void){memset(&approval54,0,sizeof(approval54));info()->pending=info()->authorized=info()->package_count=info()->package_added=0;info()->approval_until=0;}
static void free54(struct Pack54 *p){if(p->entries)XFREE(p->entries,0,0);memset(p,0,sizeof(*p));}

static u32 memory_ok;
static int err(u32 e){info()->error=e;return 0;}
static int invalidate(u32 e){clear54();info()->ready=info()->count=0;info()->generation=0;info()->capacity=info()->max_capacity=info()->bank_sectors=info()->disk_sectors=0;memset(CURRENT,0,0xb000);return err(e);}
static u32 rd32(const u8 *p){u32 v;memcpy(&v,p,4);return v;}
static u64 rd64(const u8 *p){u64 v;memcpy(&v,p,8);return v;}
static void wr32(u8 *p,u32 v){memcpy(p,&v,4);}
static void wr64(u8 *p,u64 v){memcpy(p,&v,8);}
static int hash(const void *p,u32 n,u8 *d){return wc_Sha256Hash(p,n,d)==0;}
static u32 disk_sectors,bank_sectors,capacity,used_sectors,bank_start,highest;
static u64 operation_end;
static u8 expected_hash[32];
#define META CURRENT
#define DER (CURRENT+512)
#define OUT NEXT
static int timedout(void);
static u8 in8(u16 port){u8 v;__asm__ volatile("inb %1,%0":"=a"(v):"Nd"(port));return v;}
static void out8(u16 port,u8 v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(port));}
static void delay(void){for(u32 i=0;i<4;i++)in8(0x376);}
static int wait(u32 mode){
 for(u32 k=0;k<100000;k++){if(timedout())return 0;u8 s=in8(0x376);if(!s||s==255)return 0;if(s&128)continue;if(s&0x21)return 0;if(mode==0||(mode==1?!!(s&8):!(s&8)))return 1;}return 0;
}
static int controller(void){
 u32 n=*(volatile u32 *)0x5900c;if(n>128)return 0;
 for(u32 i=0;i<n;i++){const volatile u8 *p=(void *)(u64)(0x59040+i*16);if(p[10]==1&&p[11]==1&&!(p[9]&4)&&(p[12]&1))return 1;}return 0;
}
static int identify(void){
 disk_sectors=0;if(!controller())return 0;out8(0x376,2);out8(0x176,0xb0);delay();
 /* An earlier failing command can leave ERR set; selection must clear BSY. */
 u32 k;for(k=0;k<100000;k++){u8 s=in8(0x376);if(!s||s==255)return 0;if(!(s&128))break;}if(k==100000)return 0;
 for(u16 p=0x172;p<=0x175;p++)out8(p,0);out8(0x177,0xec);delay();if(!wait(1)||in8(0x174)||in8(0x175))return 0;
 u16 *d=(void *)IO;for(u32 i=0;i<256;i++)__asm__ volatile("inw %1,%0":"=a"(d[i]):"Nd"((u16)0x170));delay();if(!wait(2))return 0;
 if((d[0]&0x8000)||!(d[49]&512))return 0;u32 sectors=rd32(IO+120);if(sectors<13||sectors>=0x10000000u||!(sectors&1))return 0;disk_sectors=sectors;
 if((d[106]&0xc000)==0x4000&&(d[106]&0x1000)&&rd32(IO+234)!=256)return 0;
 const char *serial="SYSAI052ROOTS       ";for(u32 i=0;i<20;i++)if(IO[20+(i^1)]!=(u8)serial[i])return 0;return 1;
}
static int address(u32 lba){
 if(!disk_sectors||lba>=disk_sectors||lba>=0x10000000u||timedout())return 0;out8(0x176,0xf0|(lba>>24));delay();if(!wait(0))return 0;
 out8(0x172,1);out8(0x173,(u8)lba);out8(0x174,(u8)(lba>>8));out8(0x175,(u8)(lba>>16));return 1;
}
static int read_sector(u32 lba,void *dest){
 if(!address(lba))return 0;out8(0x177,0x20);delay();if(!wait(1))return 0;u16 *p=dest;
 for(u32 i=0;i<256;i++)__asm__ volatile("inw %1,%0":"=a"(p[i]):"Nd"((u16)0x170));delay();return wait(2);
}
static int write_sector(u32 lba,const void *src){
 if(!address(lba))return 0;out8(0x177,0x30);delay();if(!wait(1))return 0;const u16 *p=src;
 for(u32 i=0;i<256;i++)__asm__ volatile("outw %0,%1"::"a"(p[i]),"Nd"((u16)0x170));delay();if(!wait(2))return 0;
 out8(0x177,0xe7);delay();if(!wait(2)||!read_sector(lba,IO))return 0;return !memcmp(src,IO,512);
}
void trust52_prepare(void){
 if(info()->magic==ROOT52_MAGIC)return;memset(info(),0,sizeof(*info()));info()->magic=ROOT52_MAGIC;info()->version=3;info()->size=sizeof(*info());
 u64 p=0x160000;if(*(volatile u64 *)0x88cf0!=0x32524f4f544d454dull){err(MEMORY);return;}
 for(;p<0x16b000;p+=4096){u64 e=*(volatile u64 *)(0x4000+(p>>12)*8);if(*(volatile u8 *)(0x10000+(p>>12))!=8||(e&7)!=3||(e&0x000ffffffffff000ull)!=p)break;}
 if(p!=0x16b000){err(MEMORY);return;}
 for(p=0x160000;p<0x16b000;p+=4096){*(volatile u64 *)(0x4000+(p>>12)*8)|=0x8000000000000000ull;__asm__ volatile("invlpg (%0)"::"r"(p):"memory");}
 memset(CURRENT,0,0xb000);memory_ok=1;
}
/* Admit only a single, exact DER, self-issued CA with keyCertSign and a
   cryptographically valid self-signature. wolfSSL owns all ASN.1/crypto. */
static int valid_root(const u8 *der,u32 n){
 if(n<4||n>2048||der[0]!=0x30)return 0;u32 len=der[1],off=2;
 if(len&128){u32 k=len&127;if(!k||k>2||n<2+k||!der[2])return 0;len=0;for(u32 i=0;i<k;i++)len=(len<<8)|der[off++];if(len<128||(k==2&&len<256))return 0;}if(len!=n-off)return 0;
 DecodedCert *c=XMALLOC(sizeof(*c),0,0);if(!c)return 0;InitDecodedCert(c,der,n,0);
 int ok=ParseCert(c,CA_TYPE,VERIFY,0)==0&&c->isCA&&c->selfSigned&&c->extKeyUsageSet&&(c->extKeyUsage&KEYUSE_KEY_CERT_SIGN)&&CheckCertSignaturePubKey(der,n,0,c->publicKey,c->pubKeySize,c->keyOID)==0;
 FreeDecodedCert(c);XFREE(c,0,0);return ok;
}
static u64 ticks53(void){return *(volatile u64 *)0x8f020;}
static int timedout(void){return ticks53()>=operation_end;}
static int zero(const u8 *p,u32 n){for(u32 i=0;i<n;i++)if(p[i])return 0;return 1;}
static int digest_update(wc_Sha256 *h,const void *p,u32 n){return !timedout()&&wc_Sha256Update(h,p,n)==0;}
static int read_slot(u32 i){
 if(i>=capacity)return 0;u32 start=bank_start+1+5*i;
 if(!read_sector(start,META))return 0;
 for(u32 j=0;j<4;j++)if(!read_sector(start+1+j,DER+j*512))return 0;return 1;
}
static int scan(void *context){
 if(!memory_ok)return err(MEMORY);info()->ready=0;
 if(!identify()||!read_sector(0,SELECTOR))return invalidate(DISK);
 u8 h[32];u32 cap=rd32(SELECTOR+28);
 if(memcmp(SELECTOR,"SYSAI053ROOTSTOR",16)||rd32(SELECTOR+16)!=2||rd32(SELECTOR+20)!=disk_sectors||rd32(SELECTOR+24)>1||!rd64(SELECTOR+32)||!zero(SELECTOR+76,404)||!hash(SELECTOR,480,h)||memcmp(h,SELECTOR+480,32))return invalidate(INTEGRITY);
 bank_sectors=(disk_sectors-1)/2;
 if(rd32(SELECTOR+72)!=bank_sectors||!cap||(u64)1+5ull*cap>bank_sectors)return invalidate(FORMAT);
 capacity=cap;used_sectors=1+5*cap;bank_start=1+bank_sectors*rd32(SELECTOR+24);memcpy(expected_hash,SELECTOR+40,32);
 if(!read_sector(bank_start,META))return invalidate(DISK);
 u32 count=rd32(META+16);
 if(memcmp(META,"SYSAIRT3",8)||rd64(META+8)!=rd64(SELECTOR+32)||count>cap||rd32(META+20)!=cap||!zero(META+24,488))return invalidate(FORMAT);
 u8 *seen=count?XMALLOC((u64)count*32,0,0):0;
 if(count&&!seen)return invalidate(MEMORY);
 wc_Sha256 sha;int code=INTEGRITY;u32 found=0;highest=0;
 if(wc_InitSha256(&sha)!=0){if(seen)XFREE(seen,0,0);return invalidate(MEMORY);}
 if(!digest_update(&sha,META,512))goto fail;
 for(u32 i=0;i<cap;i++){
  if(!read_slot(i)){code=DISK;goto fail;}
  if(!digest_update(&sha,META,512)||!digest_update(&sha,DER,2048))goto fail;
  u32 n=rd32(META);if(n>2048||rd32(META+4)||!zero(META+40,472)){code=FORMAT;goto fail;}
  if(!n){if(!zero(META,512)||!zero(DER,2048)){code=FORMAT;goto fail;}continue;}
  if(!zero(DER+n,2048-n)||!hash(DER,n,h)||memcmp(h,META+8,32))goto fail;
  if(found>=count){code=FORMAT;goto fail;}
  for(u32 j=0;j<found;j++){if(!(j&63)&&timedout())goto fail;if(!memcmp(seen+j*32,h,32)){code=FORMAT;goto fail;}}
  memcpy(seen+found*32,h,32);found++;highest=i+1;
  if(context&&(!valid_root(DER,n)||timedout()||wolfSSL_CTX_load_verify_buffer(context,DER,n,WOLFSSL_FILETYPE_ASN1)!=WOLFSSL_SUCCESS)){code=CA;goto fail;}
 }
 if(found!=count||wc_Sha256Final(&sha,h)!=0||memcmp(h,expected_hash,32))goto fail;
 wc_Sha256Free(&sha);if(seen)XFREE(seen,0,0);
 info()->active=rd32(SELECTOR+24);info()->generation=rd64(SELECTOR+32);info()->count=count;info()->capacity=cap;info()->max_capacity=(bank_sectors-1)/5;info()->bank_sectors=bank_sectors;info()->disk_sectors=disk_sectors;
 info()->ready=1;info()->error=0;info()->reads++;
 if(context&&!count)return err(EMPTY);return 1;
fail:wc_Sha256Free(&sha);if(seen)XFREE(seen,0,0);return invalidate(code);
}
int trust52_apply(void *context){
 operation_end=ticks53()+2000;u64 end=((volatile struct Tls49Info *)TLS49_INFO)->deadline;if(end<operation_end)operation_end=end;
 return scan(context);
}
static int commit(u32 slot,const u8 *der,u32 length,u32 new_capacity,u32 new_count){
 if(info()->generation==~0ull||!new_capacity||(u64)1+5ull*new_capacity>bank_sectors)return err(FORMAT);
 u64 generation=info()->generation+1;u32 new_used=1+5*new_capacity,active=1-info()->active,start=1+bank_sectors*active;
 wc_Sha256 old_sha,new_sha;u8 old_h[32],new_h[32],fingerprint[32];int code=DISK;
 if(wc_InitSha256(&old_sha)!=0)return invalidate(MEMORY);
 if(wc_InitSha256(&new_sha)!=0){wc_Sha256Free(&old_sha);return invalidate(MEMORY);}
 if(length&&!hash(der,length,fingerprint))goto fail;
 u32 total=used_sectors>new_used?used_sectors:new_used;
 for(u32 sector=0;sector<total;sector++){
  if(sector<used_sectors){if(!read_sector(bank_start+sector,OUT)||!digest_update(&old_sha,OUT,512))goto fail;}else memset(OUT,0,512);
  if(sector>=new_used){if(!zero(OUT,512)){code=FORMAT;goto fail;}continue;}
  if(!sector){memset(OUT,0,512);memcpy(OUT,"SYSAIRT3",8);wr64(OUT+8,generation);wr32(OUT+16,new_count);wr32(OUT+20,new_capacity);}
  else if(slot!=~0u&&(sector-1)/5==slot){
   u32 part=(sector-1)%5;memset(OUT,0,512);
   if(length){if(!part){wr32(OUT,length);memcpy(OUT+8,fingerprint,32);}else{u32 offset=(part-1)*512;if(offset<length){u32 n=length-offset;if(n>512)n=512;memcpy(OUT,der+offset,n);}}}
  }
  if(sector&&bulk54){u32 position=(sector-1)/5,part=(sector-1)%5;
   for(u32 i=0;i<bulk_count54;i++)if(!bulk54[i].exists&&bulk54[i].slot==position){
    const struct Entry54 *e=bulk54+i;memset(OUT,0,512);
    if(!part){wr32(OUT,e->length);memcpy(OUT+8,e->fingerprint,32);}else{u32 offset=(part-1)*512;if(offset<e->length){u32 n=e->length-offset;if(n>512)n=512;memcpy(OUT,e->der+offset,n);}}
    break;
   }
  }
  if(!digest_update(&new_sha,OUT,512)||!write_sector(start+sector,OUT))goto fail;
 }
 if(wc_Sha256Final(&old_sha,old_h)!=0||memcmp(old_h,expected_hash,32)||wc_Sha256Final(&new_sha,new_h)!=0){code=INTEGRITY;goto fail;}
 /* Do not overwrite a concurrently changed selector, even with a good bank. */
 if(!read_sector(0,IO)||memcmp(IO,SELECTOR,512)){code=INTEGRITY;goto fail;}
 memset(SELECTOR,0,512);memcpy(SELECTOR,"SYSAI053ROOTSTOR",16);wr32(SELECTOR+16,2);wr32(SELECTOR+20,disk_sectors);wr32(SELECTOR+24,active);wr32(SELECTOR+28,new_capacity);wr64(SELECTOR+32,generation);memcpy(SELECTOR+40,new_h,32);wr32(SELECTOR+72,bank_sectors);
 if(!hash(SELECTOR,480,SELECTOR+480)||!write_sector(0,SELECTOR))goto fail;
 wc_Sha256Free(&old_sha);wc_Sha256Free(&new_sha);
 if(!scan(0))return 0;info()->mutations++;return 1;
fail:wc_Sha256Free(&old_sha);wc_Sha256Free(&new_sha);return invalidate(code);
}
static void text(void(*o)(unsigned),const char *p){while(*p)o(*p++);}
static void num(void(*o)(unsigned),u64 x){char b[24];u32 n=0;do{b[n++]='0'+x%10;x/=10;}while(x);while(n)o(b[--n]);}
static void status(void(*o)(unsigned)){text(o,"ROOTS ready=");num(o,info()->ready);text(o," error=");num(o,info()->error);text(o," count=");num(o,info()->count);text(o," generation=");num(o,info()->generation);text(o," capacity=");num(o,info()->capacity);text(o," disk_max=");num(o,info()->max_capacity);text(o," pending=");num(o,info()->pending);text(o," authorized=");num(o,info()->authorized);o('\n');}
static int number(const char *p,u32 *out){u32 x=0,n=0;while(*p>='0'&&*p<='9'){u32 d=*p++-'0';if(x>(0xffffffffu-d)/10)return 0;x=x*10+d;n++;}if(!n||*p||!x)return 0;*out=x;return 1;}
static int file54(const char *name,const u8 **data,u32 *size){
 u32 k=0;while(name[k]){if(++k>12)return err(IMPORT);}if(!k)return err(IMPORT);
 u64 api=*(volatile u64 *)0x88c80;if(!api)return err(IMPORT);u64 n=((u64(*)(const char *))api)(name);
 if(n<128||n>65536)return err(PACKAGE);*data=(void *)0x70000;*size=(u32)n;return 1;
}
static int package54(const char *name,struct Pack54 *p){
 const u8 *data;u32 n;u8 h[32];memset(p,0,sizeof(*p));if(!file54(name,&data,&n))return 0;
 if(memcmp(data,"SYSAIR54",8)||rd32(data+8)!=1||rd32(data+16)!=n||rd32(data+20)!=1||zero(data+24,32)||!zero(data+88,8)||!hash(data,96,h)||memcmp(h,data+96,32)||!hash(data+128,n-128,h)||memcmp(h,data+56,32))return err(PACKAGE);
 u32 count=rd32(data+12);if(!count||count>(n-128)/81)return err(PACKAGE);
 p->entries=XMALLOC((u64)count*sizeof(*p->entries),0,0);if(!p->entries)return err(MEMORY);memset(p->entries,0,count*sizeof(*p->entries));p->count=count;
 if(!hash(data,n,p->hash))goto invalid;memcpy(p->source,data+24,32);
 u32 offset=128;for(u32 i=0;i<count;i++){
  if(timedout()||offset>n||n-offset<80)goto invalid;const u8 *entry=data+offset;u32 size=rd32(entry);
  if(!size||size>2048||rd32(entry+4)||!zero(entry+72,8)||size>n-offset-80)goto invalid;
  u32 chars=0;while(chars<32&&entry[40+chars]){if(entry[40+chars]<32||entry[40+chars]>126)goto invalid;chars++;}
  if(!chars||chars==32||!zero(entry+40+chars,32-chars))goto invalid;
  struct Entry54 *e=p->entries+i;e->slot=~0u;e->length=size;e->der=entry+80;e->label=(const char *)entry+40;
  if(!hash(e->der,size,e->fingerprint)||memcmp(e->fingerprint,entry+8,32))goto invalid;
  for(u32 j=0;j<i;j++)if(!memcmp(e->fingerprint,p->entries[j].fingerprint,32))goto invalid;
  if(!valid_root(e->der,size)){free54(p);return err(CA);}offset+=80+size;
 }
 if(offset!=n)goto invalid;
 u32 *free_slots=XMALLOC((u64)count*4,0,0);if(!free_slots){free54(p);return err(MEMORY);}u32 free_count=0;
 for(u32 slot=0;slot<capacity;slot++){
  if(!read_sector(bank_start+1+5*slot,META)){XFREE(free_slots,0,0);free54(p);return invalidate(DISK);}
  if(!rd32(META)){if(free_count<count)free_slots[free_count++]=slot;continue;}
  for(u32 i=0;i<count;i++)if(!memcmp(META+8,p->entries[i].fingerprint,32))p->entries[i].exists=1;
 }
 for(u32 i=0;i<count;i++)if(!p->entries[i].exists){if(p->added>=free_count){XFREE(free_slots,0,0);free54(p);return err(FULL);}p->entries[i].slot=free_slots[p->added++];}
 XFREE(free_slots,0,0);return 1;
invalid:free54(p);return err(PACKAGE);
}
static int binding54(void){return approval54.pending&&ticks53()<approval54.expires&&approval54.generation==info()->generation&&approval54.capacity==capacity&&!memcmp(approval54.base,expected_hash,32);}
static int unhex54(const char *p,u8 *hash){
 for(u32 i=0;i<64;i++){char c=p[i];u32 v;if(c>='0'&&c<='9')v=c-'0';else if(c>='a'&&c<='f')v=c-'a'+10;else if(c>='A'&&c<='F')v=c-'A'+10;else return 0;if(!(i&1))hash[i/2]=v<<4;else hash[i/2]|=v;}
 return p[64]==0;
}
static void hex54(void(*o)(unsigned),const u8 *h){for(u32 i=0;i<32;i++){o("0123456789abcdef"[h[i]>>4]);o("0123456789abcdef"[h[i]&15]);}}
static int handle54(void(*o)(unsigned),const char *line){
 if(!strcmp(line,"roots cancel")){clear54();status(o);return 1;}
 if(!strncmp(line,"roots inspect ",14)){
  clear54();struct Pack54 p;if(!package54(line+14,&p)){status(o);return 1;}
  approval54.pending=1;approval54.capacity=capacity;approval54.generation=info()->generation;approval54.expires=ticks53()+30000;memcpy(approval54.hash,p.hash,32);memcpy(approval54.base,expected_hash,32);
  info()->pending=1;info()->package_count=p.count;info()->package_added=p.added;info()->approval_until=approval54.expires;
  text(o,"PACKAGE sha256=");hex54(o,p.hash);text(o,"\nSOURCE sha256=");hex54(o,p.source);text(o,"\nCERTIFICATES=");num(o,p.count);text(o," ADDITIONS=");num(o,p.added);text(o," EXPLICIT AUTHORIZATION REQUIRED\n");
  for(u32 i=0;i<p.count;i++){text(o,p.entries[i].label);text(o," sha256=");hex54(o,p.entries[i].fingerprint);o('\n');}
  free54(&p);status(o);return 1;
 }
 if(!strncmp(line,"roots authorize ",16)){
  u8 supplied[32];if(!binding54()||!unhex54(line+16,supplied)||memcmp(supplied,approval54.hash,32)){clear54();err(AUTHORIZATION);}else{approval54.authorized=1;info()->authorized=1;}
  status(o);return 1;
 }
 if(!strncmp(line,"roots import ",13)){
  u8 authorized_hash[32];int allowed=binding54()&&approval54.authorized;memcpy(authorized_hash,approval54.hash,32);clear54();
  if(!allowed){err(AUTHORIZATION);status(o);return 1;}
  struct Pack54 p;if(!package54(line+13,&p)){status(o);return 1;}
  if(memcmp(authorized_hash,p.hash,32)){free54(&p);err(AUTHORIZATION);status(o);return 1;}
  if(p.added){bulk54=p.entries;bulk_count54=p.count;commit(~0u,0,0,capacity,info()->count+p.added);bulk54=0;bulk_count54=0;}
  free54(&p);status(o);return 1;
 }
 return 0;
}

void trust52_command(void(*o)(unsigned),const char *line){
 operation_end=ticks53()+2000;if(!scan(0)){status(o);return;}
 if(handle54(o,line))return;
 if(!strcmp(line,"roots")||!strcmp(line,"roots load")){
  status(o);for(u32 i=0;i<capacity;i++){
   if(!read_sector(bank_start+1+5*i,META)){invalidate(DISK);status(o);return;}
   if(rd32(META)){text(o,"ROOT ");num(o,i+1);text(o," sha256=");for(u32 k=0;k<32;k++){u8 v=META[8+k];o("0123456789abcdef"[v>>4]);o("0123456789abcdef"[v&15]);}o('\n');}
  }return;
 }
 clear54();
 if(!strncmp(line,"roots add ",10)){
  const char *name=line+10;u32 len=0;while(name[len]){if(++len>12){err(IMPORT);goto done;}}if(!len){err(IMPORT);goto done;}
  u64 api=*(volatile u64 *)0x88c80;if(!api){err(IMPORT);goto done;}u64 n=((u64(*)(const char *))api)(name);
  if(!n||n>2048){err(IMPORT);goto done;}const u8 *der=(void *)0x70000;u8 h[32];if(!valid_root(der,(u32)n)||!hash(der,(u32)n,h)){err(CA);goto done;}
  u32 slot=~0u;for(u32 i=0;i<capacity;i++){
   if(!read_sector(bank_start+1+5*i,META)){invalidate(DISK);goto done;}
   if(rd32(META)){if(!memcmp(META+8,h,32)){err(DUPLICATE);goto done;}}else if(slot==~0u)slot=i;
  }
  if(slot==~0u){err(FULL);goto done;}commit(slot,der,(u32)n,capacity,info()->count+1);
 }else if(!strncmp(line,"roots del ",10)){
  u32 slot;if(!number(line+10,&slot)||slot>capacity){err(SLOT);goto done;}slot--;
  if(!read_sector(bank_start+1+5*slot,META)){invalidate(DISK);goto done;}if(!rd32(META)){err(SLOT);goto done;}
  commit(slot,0,0,capacity,info()->count-1);
 }else if(!strncmp(line,"roots capacity ",15)){
  u32 cap;if(!number(line+15,&cap)||cap>info()->max_capacity||cap<highest){err(CAPACITY);goto done;}
  if(cap!=capacity)commit(~0u,0,0,cap,info()->count);
 }else err(FORMAT);
done:memset(OUT,0,512);status(o);
}
