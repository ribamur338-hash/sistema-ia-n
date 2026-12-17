/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Extension after the 0.61 diagnostic tail, within the existing HTTP page. */
struct Atomic62 {u32 slot,prior_bank,uncertain,reserved;u64 prior_generation;};
#define A62 ((volatile struct Atomic62 *)((volatile u8 *)http47()+4024))
_Static_assert(4024+sizeof(struct Atomic62)<=4096,"transaction tail");

struct Recovery63 {u32 state,selected,valid_mask,issue_mask;u64 generation[2];u32 kind[2],checked_sectors,reason;};
#define R63 ((volatile struct Recovery63 *)((volatile u8 *)http47()+4048))
_Static_assert(4048+sizeof(struct Recovery63)==4096,"recovery tail");
/* states: 0 unchecked,1 empty,2 selected,3 recovered/degraded,4 ambiguity,5 IO/identity,6 no valid file,7 identified/pending full validation.
 * bank kind: 0 empty,1 invalid record,2 bad content,3 verified,4 IO error. */
