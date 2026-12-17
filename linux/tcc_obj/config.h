/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#define TCC_VERSION "0.9.28rc"
#define TCC_TARGET_X86_64 1
#define CONFIG_TCC_MUSL 1
#define CONFIG_TCC_PREDEFS 0
#define CONFIG_TCC_BCHECK 0
#define CONFIG_TCC_BACKTRACE 0
#define CONFIG_TCC_PIE 1
#define CONFIG_TCCDIR "/tcc"
#define CONFIG_TCC_ELFINTERP "/lib/ld-musl-x86_64.so.1"
#define CONFIG_TCC_SYSINCLUDEPATHS "{B}/include:/tcc/musl/include"
#define CONFIG_TCC_LIBPATHS "{B}:/tcc/musl/lib"
#define CONFIG_TCC_CRTPREFIX "/tcc/musl/lib"
#define GCC_MAJOR 0
#define GCC_MINOR 0
