/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_UI82_H
#define SYSAI_UI82_H
/* Preserve the complete 0.81 state prefix; use its unused supervisor page tail. */
struct Ui82 {
 u32 initialized,anchor,dragging,scroll_start,visible_end,last_click,last_index;
 u32 menu,menu_index,reduce_motion,mic_ready,audio_active,audio_id;
 u32 speech_ids[8],speech_head,reply_until,drawn_state,last_anim,phase;
 u32 full_draws,dirty_draws,animation_frames,last_scale,last_contrast,last_focus;
 u32 clock_tick,clock_valid,clock_hour,clock_minute,clock_day,clock_month,clock_year,observed_states;
 u32 palette[256];
};
_Static_assert(sizeof(struct Ui81)<=2048,"0.81 prefix is unchanged");
_Static_assert(sizeof(struct Ui82)<=2048,"0.82 stays in the existing page");
static volatile struct Ui82 *u82(void){return (void *)((u64)u81()+2048);}
#endif
