# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""BIOS stage1: eight-sector stage2, independent native bootstrap."""
def boot(c):
 def e(x,t='stage1 real16'):c.emit(x,t)
 def j(op,l):c.ref(op,l,2,op+' '+l,True)
 e('fa');c.ref('ea','real16',2,'CS=0');e('0000')
 c.label('real16');e('31c08ed88ec08ed0bc007cfc')
 c.ref('8816','drive',2,'save BIOS drive')
 e('cd1283f824');j('0f82','disk_error')
 e('bb0080b80802b9020030f6');c.ref('8a16','drive',2,'restore drive')
 e('fbcd13');j('0f82','disk_error')
 c.ref('8a16','drive',2,'DL to stage2');e('ea00800000')
 c.label('disk_error');c.ref('be','error_text',2,'error text')
 c.label('error_loop');e('ac84c0');j('0f84','error_halt');e('e6e9');j('e9','error_loop')
 c.label('error_halt');e('faf4');j('e9','error_halt')
 c.label('drive');e('00')
 c.label('error_text');c.raw(b'STAGE1 ERROR\n\0','fail closed')
