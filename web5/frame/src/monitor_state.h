/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#include "../include/monitor.h"
struct MonitorState {
 u64 start,idle,idle_start,dispatch_start,dispatch_id,process[6];
 u64 previous,previous_idle,previous_process[6],frequency,next,sequence;
 struct MonitorStats stats;struct MonitorView front,scratch;
 u32 owner,valid;u64 wake_count,queries,publishes,rejects;u8 dirty[16][10];
 /* Page filled each second by MONDAT.MOD through the extension hook (op 3); call 20 hands it out. */
 u64 ext;
};
_Static_assert(sizeof(struct MonitorState)<=4096,"one protected statistics page");
_Static_assert(__builtin_offsetof(struct MonitorState,process)==40,"accounting ASM ABI");
#define MON ((volatile struct MonitorState *)*(volatile u64 *)0x95a0)
static int monitor_window(u32 id){return MON&&MON->owner==id+1;}
static u32 width71(u32 id){return browser_window(id)?S->width:monitor_window(id)?700:WIDTH71;}
static u32 height71(u32 id){return browser_window(id)?S->height:monitor_window(id)?430:HEIGHT71;}
static void monitor_init(void);
static u64 lama_tsc(void);
static void monitor_service(void);
static u32 monitor_pixel(u32 x,u32 y);
static int64_t monitor_query(u64 address);
static int64_t monitor_publish(u64 address);
static void monitor_damage(u32 id);
