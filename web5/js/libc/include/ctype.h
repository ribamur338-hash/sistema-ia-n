/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
#ifndef SYSAI_CTYPE_H
#define SYSAI_CTYPE_H
static inline int isdigit(int c){return c>='0'&&c<='9';}
static inline int isspace(int c){return c==' '||(c>='\t'&&c<='\r');}
static inline int isalpha(int c){return (c|32)>='a'&&(c|32)<='z';}
static inline int isalnum(int c){return isalpha(c)||isdigit(c);}
static inline int isupper(int c){return c>='A'&&c<='Z';}
static inline int islower(int c){return c>='a'&&c<='z';}
static inline int isxdigit(int c){return isdigit(c)||((c|32)>='a'&&(c|32)<='f');}
static inline int toupper(int c){return islower(c)?c-32:c;}
static inline int tolower(int c){return isupper(c)?c+32:c;}
#endif
