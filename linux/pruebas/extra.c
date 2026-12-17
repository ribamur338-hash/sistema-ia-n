/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* libextra.so: se carga con dlopen en la prueba de carga dinamica; usa libsaludo.so (2026-12-04). */
const char *saludo(int n);
int doble(int x) { saludo(1); return 2 * x; }
