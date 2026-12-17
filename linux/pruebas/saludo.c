/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* libsaludo.so: biblioteca de la prueba de carga dinamica (2026-12-04). */
int saludo_cuenta, saludo_iniciada;
__thread int saludo_tls = 5;
__attribute__((constructor)) static void empieza(void) { saludo_iniciada = 1; }
const char *saludo(int n) { saludo_cuenta += n; return "hola desde libsaludo.so"; }
int *saludo_mi_tls(void) { return &saludo_tls; }
