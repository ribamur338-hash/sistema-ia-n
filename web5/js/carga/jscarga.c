/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* JSCARGA.BIN: puts the browser's JavaScript engine in place each time the browser opens. Called by the
 * kernel hook (ext/ext.c, user_map) in kernel context, with the browser process's page directory, after
 * the shared region has been mapped into it. Not a console command (no .MOD name).
 * - Reads the engine from the system area of the disk (js/jsmapa.h: LBA 0xA000) into its 2 MiB page,
 *   unless the copy already there matches the disk's header and its checksum.
 * - Copies the engine's starting variables to their page and clears the rest, so every opening starts clean.
 * - Makes the code page read and execute for the browser, never write (the kernel's alias stays its own).
 * - Leaves the clock and the result in JsInfo; ready goes last. Any failure: the browser opens without
 *   JavaScript, as before.
 * - The browser's cookies outlive the power going off (user, 2026-11-13: "el navegador ha de aceptar cookies"):
 *   on the first opening after switching on, the jar (js/red/cookies.c) comes from Navegador/cookies.bin on the
 *   data disk; on every later opening it is written there when it changed. That file is the only write. */
#define PUT_ALLOWED 0
#pragma clang diagnostic ignored "-Wunused-function"
#include "../../disco/core.h"
#include "../../ia/ia.h"
#include "../../net/include/utc482.h"
#include "../jsmapa.h"
#define NX (1ull<<63)
#define INFO ((volatile struct JsInfo *)JS_KVA(JS_INFO_OFF))
/* The header of the copy in memory, next to JsInfo. */
#define CACHED ((volatile struct JsHead *)JS_KVA(JS_INFO_OFF+64))
#define CODE ((u8 *)JS_KVA(JS_CODE_OFF))
#define UTC ((const volatile struct Utc482Info *)SYSAI_UTC482_ADDRESS)
static u64 tsc(void){u32 lo,hi;__asm__ volatile("rdtsc":"=a"(lo),"=d"(hi));return (u64)hi<<32|lo;}
static u32 fnv(const u8 *p,u64 n){u32 v=2166136261u;for(u64 i=0;i<n;i++){v^=p[i];v*=16777619u;}return v;}
static int head_same(const struct JsHead *a,const volatile struct JsHead *b){const u8 *p=(const u8 *)a;const volatile u8 *q=(const volatile u8 *)b;for(u32 i=0;i<sizeof(*a);i++)if(p[i]!=q[i])return 0;return 1;}
static void fail(u32 e){INFO->error=e;}
/* The jar: 128 records of 1 KiB, its magic first; its second word keeps the checksum of the rest as last saved. */
#define JAR_AT ((u8 *)JS_KVA(0x7000000ull+0x4000ull))
#define JAR_BYTES (128u*1024u)
#define JAR_MAGIC 0x5241414au
static const char JAR_FILE[]="Navegador/cookies.bin";
static void cookies_sync(struct Disk *d){
 if(!super_ok(d)||!dir_load(d))return;
 volatile u32 *w=(volatile u32 *)JAR_AT;
 if(w[0]!=JAR_MAGIC){
  u32 k=dir_find(JAR_FILE);if(k==MAX_FILES||DIR[k].bytes!=JAR_BYTES)return;
  if(!blk(d,JAR_AT,DIR[k].lba,JAR_BYTES/512,0)||w[0]!=JAR_MAGIC||w[1]!=fnv(JAR_AT+8,JAR_BYTES-8))zero(JAR_AT,JAR_BYTES);
  return;}
 u32 v=fnv(JAR_AT+8,JAR_BYTES-8);if(w[1]==v)return;
 w[1]=v;if(!fs_write(d,JAR_FILE,JAR_AT,JAR_BYTES))w[1]=0;
}
__attribute__((used,noinline)) u64 jscarga_impl(u64 user_pd){
 volatile struct JsInfo *in=INFO;in->ready=0;in->error=JSE_NONE;in->loads++;
 volatile u64 *pd=(void *)user_pd;if(!pd||user_pd>=0x40000000ull){fail(JSE_MAP);return 0;}
 struct Disk d;if(!disk_open(&d)){fail(JSE_DISK);return 0;}
 struct JsHead h;int ok=blk(&d,BUF,JS_LBA,1,0);if(ok)move(&h,BUF,sizeof(h));
 if(!ok||h.magic!=JS_MAGIC){disk_close(&d);fail(JSE_HEAD);return 0;}
 u64 image=(u64)h.code_bytes+h.data_bytes;
 if(!h.code_bytes||image>JS_CODE_MAX||h.data_bytes+(u64)h.bss_bytes>JS_DATA_MAX||image+512>JS_DISK_MAX){disk_close(&d);fail(JSE_SIZE);return 0;}
 /* Read again only when the disk holds something else than the copy in memory. */
 if(!head_same(&h,CACHED)||fnv(CODE,image)!=h.fnv){
  CACHED->magic=0;u32 sectors=(u32)((image+511)/512);
  if(!blk(&d,CODE,JS_LBA+1,sectors,0)){disk_close(&d);fail(JSE_READ);return 0;}
  in->reads++;
  if(fnv(CODE,image)!=h.fnv){disk_close(&d);fail(JSE_FNV);return 0;}
  move((void *)CACHED,&h,sizeof(h));
 }
 cookies_sync(&d);
 disk_close(&d);
 /* Fresh variables: the starting values, then zeros. */
 u8 *data=(u8 *)JS_KVA(JS_DATA_OFF);move(data,CODE+h.code_bytes,h.data_bytes);zero(data+h.data_bytes,JS_DATA_MAX-h.data_bytes);
 /* The code page: present, user, 2 MiB, no write, executable. */
 u32 slot=BIG_UPDE+JS_CODE_PDE;u64 want=BIG_PA+JS_CODE_OFF;
 if((pd[slot]&0x000ffffffffff000ull)!=want){fail(JSE_MAP);return 0;}
 pd[slot]=want|0x85;__asm__ volatile("invlpg (%0)"::"r"(JS_UVA(JS_CODE_OFF)):"memory");
 /* The clock: the AI's measure of the processor if it has one, or 3 GHz. */
 const volatile struct IaStatus *st=(const void *)IA_STATUS_VA;
 in->tsc_hz=st->magic==IA_STATUS_MAGIC&&st->tsc_hz?st->tsc_hz:3000000000ull;in->tsc0=tsc();
 in->unix_ms=UTC->state==U482_VALID?UTC->value.unix_seconds*1000ull:0;in->fnv=h.fnv;
 __asm__ volatile("":::"memory");in->ready=JS_READY;
 return 1;
}
__attribute__((naked,section(".text.entry"))) u64 jscarga_entry(u64 pd __attribute__((unused))){__asm__("pushfq\ncli\ncld\npushq %rbp\nmovq %rsp,%rbp\nandq $-16,%rsp\ncall jscarga_impl\nmovq %rbp,%rsp\npopq %rbp\npopfq\nret\n");}
