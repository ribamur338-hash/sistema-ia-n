/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include <stdint.h>
typedef uint64_t u64;typedef uint32_t u32;typedef uint16_t u16;typedef uint8_t u8;
typedef void (*Output)(unsigned);
#include "../include/e1000_43.h"
#include "../include/e1000_rx44.h"
static volatile struct Info *info(void){return (void *)0x88000;}
static u32 in32(u16 p){u32 v;__asm__ volatile("inl %1,%0":"=a"(v):"d"(p));return v;}
static void out32(u16 p,u32 v){__asm__ volatile("outl %0,%1"::"a"(v),"d"(p));}
static u32 cfg(u32 off){u32 old=in32(0xcf8);out32(0xcf8,0x80000000|(info()->bdf<<8)|off);u32 v=in32(0xcfc);out32(0xcf8,old);return v;}
static u32 rd(u32 r){return *(volatile u32 *)(0x401c0000ull+r);}
static u64 tsc(void){u32 a,d;__asm__ volatile("lfence;rdtsc":"=a"(a),"=d"(d)::"memory");return ((u64)d<<32)|a;}
static void str(Output o,const char *s){while(*s)o(*s++);}
struct PchState {u32 magic,pci,step,error,mdic,extcnf,fwsm,phy_id,bmcr,bmsr,owned,mac_lo,mac_hi,saved_ext;u64 waits,rate,tx_ticks;u32 tx_loops,tx_slot,gcr_before;};
_Static_assert(sizeof(struct PchState)<=256,"I217 diagnostics before RX observer");

static volatile struct PchState *pch(void){return (void *)0x88900;}
#include "i217_snapshot.h"
__attribute__((section(".text.entry"))) u64 snapshot_run(Output out,u64 operation,u64 slot){if(operation==3)snap_meta()[0]=0;else if(operation<=2)snap_capture((u32)operation,(u32)slot);else if(operation>=11&&operation<=13&&out)snap_show(out,(u32)operation-10);return 0;}
