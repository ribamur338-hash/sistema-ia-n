/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* RTC CMOS UTC provider v1. QEMU PC profile, century index 0x32. */
#ifndef SYSAI_UTC482_H
#define SYSAI_UTC482_H
#include <stdint.h>
#define SYSAI_UTC482_ADDRESS 0x88b00u
#define SYSAI_UTC482_MAGIC 0x3243545549415953ull
enum Utc482State {U482_UNREAD,U482_VALID,U482_INVALID};
enum Utc482Error {U482_OK,U482_POINTER,U482_BATTERY,U482_UIP,U482_UNSTABLE,U482_BCD,U482_DATE,U482_FORMAT,U482_STOPPED,U482_CENTURY};
enum Utc482Flag {U482_FROM_BCD=1,U482_FROM_12H=2,U482_HAS_CENTURY=4,U482_UTC_PROFILE=8};
struct Utc482Time {uint32_t year,month,day,hour,minute,second,weekday,reserved;uint64_t unix_seconds;};
struct Utc482Info {
 uint64_t magic;uint32_t version,size,state,error,flags,century_register;
 uint64_t attempts,successes,failures,generation;
 struct Utc482Time value;
 uint64_t read_api,refresh_api,info_api;
 uint32_t raw_b,raw_d,retries,reserved;
};
_Static_assert(sizeof(struct Utc482Time)==40,"UTC time ABI");
_Static_assert(sizeof(struct Utc482Info)==144,"UTC info ABI");
/* 1: exact UTC result. 0: no result, valid destination left unchanged. */
typedef int (*SysaiUtcRead)(struct Utc482Time *);
typedef int (*SysaiUtcRefresh)(void);
typedef const volatile struct Utc482Info *(*SysaiUtcInfo)(void);
#endif
