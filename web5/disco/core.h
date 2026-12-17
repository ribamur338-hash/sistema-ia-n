/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* DISCO.MOD: data partition driver and file system, loaded from the module pack.
 * blk() is the only way to the disk: it refuses every write below DATA_LBA, so nothing that
 * runs can rewrite the kernel or the system area. Only the USB updater can, with the user there.
 * Layout: DATA_LBA superblock, +8 directory (4096 entries), +2048 contiguous file extents. */
#include <stdint.h>
#include "../ext/big.h"
#include "../net/src/net45_stack.h"
typedef uint8_t u8;typedef uint16_t u16;typedef uint32_t u32;typedef uint64_t u64;
#define DATA_LBA 65536ull
#define DIR_LBA (DATA_LBA+8)
#define DIR_SECTORS 1024u
#define FILES_LBA (DATA_LBA+2048)
#define MAX_FILES 4096u
#define AHCI_VA 0x401e0000ull
#define FRAME_ENTRY 0x25e1a0ull
#define STATE (BIG_KVA+0x100000ull)
#define CMD STATE
#define BUF ((u8 *)(STATE+0x1000))
#define BUF_BYTES 0x7e000u
#define DIR ((struct Entry *)(BIG_KVA+0x180000ull))
#define PHYS(x) ((u64)(x)-BIG_KVA+BIG_PA)
#define MAGIC 0x31304446494153ull
struct Super {u64 magic,sectors,generation;u8 pad[488];};
struct Entry {char name[96];u64 lba,bytes;u32 used,pad[3];};
_Static_assert(sizeof(struct Super)==512&&sizeof(struct Entry)==128,"disk format");
struct Disk {u32 bdf,old,port;u64 sectors;};
_Static_assert(BUF_BYTES<=0x7f000,"buffer stays below the directory");
/* ---- Text ---- */
#ifndef PUT_HOOK
#define PUT_HOOK(c)
#endif
/* PUT_ALLOWED: a module running inside the frame service (IA.MOD from Inicio) must not reenter it. */
#ifndef PUT_ALLOWED
#define PUT_ALLOWED 1
#endif
static void put(u32 c){__asm__ volatile("outb %%al,$0xe9"::"a"(c));if(PUT_ALLOWED)((void(*)(u32,u64))FRAME_ENTRY)(1,c);PUT_HOOK(c);}
static void text(const char *s){while(*s)put((u8)*s++);}
static void num(u64 v){char b[24];u32 n=0;do{b[n++]=(char)('0'+v%10);v/=10;}while(v);while(n)put((u8)b[--n]);}
static void size(u64 bytes){if(bytes>=1ull<<30){num(bytes>>30);text(" GiB");}else if(bytes>=1ull<<20){num(bytes>>20);text(" MiB");}else{num(bytes);text(" B");}}
static void zero(void *p,u64 n){u8 *d=p;__asm__ volatile("rep stosb":"+D"(d),"+c"(n):"a"(0):"memory");}
static void move(void *p,const void *q,u64 n){u8 *d=p;const u8 *s=q;__asm__ volatile("rep movsb":"+D"(d),"+S"(s),"+c"(n)::"memory");}
static int same(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static int word(const char **p,const char *w){const char *s=*p;while(*w)if(*s++!=*w++)return 0;if(*s&&*s!=' ')return 0;while(*s==' ')s++;*p=s;return 1;}
/* ---- AHCI ---- */
static u32 cfg(u32 bdf,u32 off){__asm__ volatile("outl %0,%1"::"a"(0x80000000u|(bdf<<8)|off),"d"((u16)0xcf8));u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"((u16)0xcfc));return v;}
static void cmdreg(u32 bdf,u16 v){__asm__ volatile("outl %0,%1"::"a"(0x80000000u|(bdf<<8)|4),"d"((u16)0xcf8));__asm__ volatile("outw %0,%1"::"a"(v),"d"((u16)0xcfc));}
static u32 rd(u32 r){return *(volatile u32 *)(AHCI_VA+r);}
static void wr(u32 r,u32 v){*(volatile u32 *)(AHCI_VA+r)=v;}
static int wait(u32 r,u32 mask,u32 want){for(u32 i=0;i<4000000;i++){if((rd(r)&mask)==want)return 1;__asm__ volatile("pause");}return 0;}
static int map(u64 abar){if(*(volatile u32 *)0xd00c!=1)return 0;volatile u64 *pt=(void *)*(volatile u64 *)0xd028;if((u64)pt<0x1000||(u64)pt>=0x200000||pt[480]||pt[481])return 0;for(u32 i=0;i<2;i++){pt[480+i]=(abar&~0xfffull)+i*4096+0x800000000000001bull;__asm__ volatile("invlpg (%0)"::"r"(AHCI_VA+i*4096):"memory");}return 1;}
static void unmap(void){volatile u64 *pt=(void *)*(volatile u64 *)0xd028;for(u32 i=0;i<2;i++){pt[480+i]=0;__asm__ volatile("invlpg (%0)"::"r"(AHCI_VA+i*4096):"memory");}}
static void port_stop(u32 p){u32 b=0x100+p*0x80;wr(b+0x18,rd(b+0x18)&~1u);wait(b+0x18,1u<<15,0);wr(b+0x18,rd(b+0x18)&~16u);wait(b+0x18,1u<<14,0);}
static int port_start(u32 p){u32 b=0x100+p*0x80;port_stop(p);if(rd(b+0x18)&(1u<<15|1u<<14))return 0;wr(b,(u32)PHYS(CMD));wr(b+4,0);wr(b+8,(u32)PHYS(CMD+0x400));wr(b+12,0);wr(b+0x14,0);wr(b+0x30,~0u);wr(b+0x10,~0u);wr(b+0x18,rd(b+0x18)|16u);if(!wait(b+0x20,0x88,0))return 0;wr(b+0x18,rd(b+0x18)|1u);return 1;}
static int io(u32 p,void *data,u8 cmd,u64 lba,u32 count,u32 bytes,u32 write){
 u32 b=0x100+p*0x80;volatile u32 *h=(void *)CMD;volatile u8 *f=(void *)(CMD+0x500);volatile u32 *prd=(void *)(CMD+0x580);zero((void *)CMD,1024+256+256);
 h[0]=5|(write?1u<<6:0)|(bytes?1u<<16:0);h[2]=(u32)PHYS(CMD+0x500);
 f[0]=0x27;f[1]=0x80;f[2]=cmd;f[4]=(u8)lba;f[5]=(u8)(lba>>8);f[6]=(u8)(lba>>16);f[7]=0x40;f[8]=(u8)(lba>>24);f[9]=(u8)(lba>>32);f[10]=(u8)(lba>>40);f[12]=(u8)count;f[13]=(u8)(count>>8);
 if(bytes){prd[0]=(u32)PHYS(data);prd[3]=bytes-1;}
 __asm__ volatile("mfence":::"memory");wr(b+0x10,~0u);wr(b+0x38,1);
 for(u32 i=0;i<40000000;i++){if(rd(b+0x10)&(1u<<30))return 0;if(!(rd(b+0x38)&1))return !(rd(b+0x20)&1);__asm__ volatile("pause");}return 0;
}
/* The padlock: every disk access goes through here. */
static int blk(struct Disk *d,void *data,u64 lba,u32 count,u32 write){
 if(!count||lba+count>d->sectors)return 0;
 if(write&&lba<DATA_LBA)return 0;
 if(!io(d->port,data,write?0x35:0x25,lba,count,count*512,write))return 0;
 return !write||io(d->port,0,0xea,0,0,0,0);
}
static int disk_open(struct Disk *d){
 u32 id=0;for(u32 s=0;s<32*8&&!id;s++)if((cfg(s,8)>>8)==0x010601)id=s+1;if(!id){text("Disco: no hay controladora AHCI\n");return 0;}d->bdf=id-1;
 u32 bar=cfg(d->bdf,0x24);d->old=cfg(d->bdf,4)&0xffff;if(!(bar&~0xfu)||(bar&1)||!map(bar&~0xfu)){text("Disco: registros no disponibles\n");return 0;}
 cmdreg(d->bdf,(u16)(d->old|6));if(rd(0x24)&1){wr(0x28,rd(0x28)|2);wait(0x28,1,0);}wr(4,rd(4)|(1u<<31));
 u32 pi=rd(0xc);for(u32 p=0;p<32;p++){if(!(pi&(1u<<p)))continue;u32 b=0x100+p*0x80,st=rd(b+0x28);if((st&15)!=3||((st>>8)&15)!=1||rd(b+0x24)!=0x101)continue;if(!port_start(p))continue;
  volatile u16 *w=(void *)BUF;if(io(p,BUF,0xec,0,0,512,0)){d->port=p;d->sectors=(u64)w[100]|(u64)w[101]<<16|(u64)w[102]<<32;
   /* Only a disk installed by SYSTEM AI: partition 2, type 0xDB, right after the system. */
   if(blk(d,BUF,0,1,0)&&BUF[0x1FE]==0x55&&BUF[0x1FF]==0xAA&&BUF[0x1D2]==0xDB&&*(u32 *)(BUF+0x1D6)==DATA_LBA)return 1;}
  port_stop(p);}
 text("Disco: no hay particion de datos de SYSTEM AI\n");cmdreg(d->bdf,(u16)d->old);unmap();return 0;
}
static void disk_close(struct Disk *d){port_stop(d->port);cmdreg(d->bdf,(u16)d->old);unmap();}
/* The maintenance key sits in the last system sector: only the full USB update writes it, and
 * pack updates cannot carry it over the network. */
#define KEY_LBA 65535ull
#define KEY_MAGIC 0x59454b4941535953ull /* "SYSAIKEY" */
static int key_read(struct Disk *d,u8 *key){int ok=blk(d,BUF,KEY_LBA,1,0)&&*(u64 *)BUF==KEY_MAGIC;if(ok)move(key,BUF+8,32);zero(BUF,512);return ok;}
/* ---- File system ---- */
static int super_ok(struct Disk *d){const struct Super *s=(void *)BUF;return blk(d,BUF,DATA_LBA,1,0)&&s->magic==MAGIC&&s->sectors==d->sectors;}
static int dir_load(struct Disk *d){for(u32 i=0;i<DIR_SECTORS;i+=64)if(!blk(d,(u8 *)DIR+i*512ull,DIR_LBA+i,64,0))return 0;return 1;}
/* One entry's sector goes out last: a power cut leaves the previous version of the file. */
static int dir_put(struct Disk *d,u32 i){u32 s=i/4;return blk(d,(u8 *)DIR+s*512ull,DIR_LBA+s,1,1);}
static u32 dir_find(const char *n){for(u32 i=0;i<MAX_FILES;i++)if(DIR[i].used&&same(DIR[i].name,n))return i;return MAX_FILES;}
/* First gap, among all extents, that holds n sectors. */
static u64 alloc(struct Disk *d,u64 n){u64 at=FILES_LBA;for(;;){u64 next=0;for(u32 i=0;i<MAX_FILES;i++){if(!DIR[i].used)continue;u64 s=DIR[i].lba,e=s+(DIR[i].bytes+511)/512;if(s<at+n&&at<e&&e>next)next=e;}if(!next)break;at=next;}return at+n<=d->sectors?at:0;}
static int fs_write(struct Disk *d,const char *name,const u8 *data,u64 bytes){
 u32 n=0;while(name[n])n++;if(!n||n>95){text("Nombre no valido\n");return 0;}u64 sectors=(bytes+511)/512;if(!sectors)sectors=1;
 u32 old=dir_find(name),slot=old;if(slot==MAX_FILES)for(u32 i=0;i<MAX_FILES;i++)if(!DIR[i].used){slot=i;break;}if(slot==MAX_FILES){text("Directorio lleno\n");return 0;}
 u64 lba=alloc(d,sectors);if(!lba){text("Disco lleno\n");return 0;}
 for(u64 i=0;i<sectors;i+=2048){u32 c=sectors-i>2048?2048:(u32)(sectors-i);if(!blk(d,(void *)(data+i*512),lba+i,c,1)){text("Error de escritura\n");return 0;}}
 struct Entry *e=&DIR[slot];zero(e,sizeof(*e));move(e->name,name,n);e->lba=lba;e->bytes=bytes;e->used=1;
 if(!dir_put(d,slot)){text("Error escribiendo el directorio\n");return 0;}return 1;
}
