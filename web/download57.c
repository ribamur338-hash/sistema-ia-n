/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* Disk download streaming retired from this build: it wrote to an ATA disk that a real
 * AHCI PC does not expose. Keeps the same entry points; downloads report as unavailable. */
#include "http47_internal.h"
int download57_name(const char *n){(void)n;return 0;}
int download57_open(const char *n){(void)n;return 0;}
u32 download57_limit(void){return SYSAI_HTTP47_BODY;}
int download57_byte(u8 ch){(void)ch;return 0;}
int download57_commit(void){return 1;}
void download57_abort(void){}
void download63_recover(Output o){(void)o;}
void download64_identify(Output o){(void)o;}void download57_show(Output o){(void)o;}
