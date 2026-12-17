# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only linked in the new RAM test image; no test entry in the normal image."""
def ram41_tests(c):
 c.label('ram41_test_dispatch')
 c.emit('9cfa554889e54883e4f0bf01000000','save flags/frame, align, native RAM tests')
 c.ref('e8','ram41_native',4,'native RAM tests only',True)
 c.ref('e8','hw39_query',4,'refresh compatible API after providers are restored',True)
 c.emit('4889ec5d9dc3','restore frame and IF')
