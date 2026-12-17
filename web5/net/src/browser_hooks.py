# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import struct,hashlib,json
def hooks(c):
 def e(x):c.emit(x,'bounded browser ABI')
 def j(op,n):c.ref(op,n,4,n,True)
 c.label('browser_syscall')
 for op in (22,23,24):e('4883f8'+bytes([op]).hex());j('0f84','browser_sys_'+str(op))
 j('e9','sys_err_nosys')
 for op,size,write in [(22,336,0),(23,3120,1),(24,3276,0)]:
  c.label('browser_sys_'+str(op));e('48817b48'+struct.pack('<I',size).hex());j('0f85','sys_err_arg');e('488b7b40be'+struct.pack('<I',size).hex()+'ba'+struct.pack('<I',write).hex());j('e8','sys_user_range');e('4885c0');j('0f84','sys_err_mem')
  e('488b0425989500004885c0');j('0f84','sys_err_perm');e('488b7340bf'+struct.pack('<I',op).hex()+'ff104885c0');j('0f88','sys_reject');j('e9','sys_success')
 root=Path(__file__).resolve().parents[1]
 for label,first,last,fallback,package in [('browser_load',b'NAV.BIN\0',None,'monitor_load',root/'apps/NAV.BIN'),('browser_file',b'HTTPS58.',b'MOD\0','fat_load',root/'apps/HTTPS58.MOD')]:
  c.label(label);e('488b0748b9'+first.hex()+'4839c8');j('0f85',fallback)
  if last:e('817f08'+last.hex());j('0f85',fallback)
  blob=package.read_bytes();c.ref('488d35',label+'_package',4,'reviewed read-only package',True);e('bf00000700b9'+struct.pack('<I',len(blob)).hex()+'f3a4');e('48c7042560800600'+struct.pack('<I',len(blob)).hex()+'c7042588800600'+(b'MOD\0' if last else b'BIN\0').hex()+'b801000000c3');j('e9',label+'_end')
  c.label(label+'_package');c.raw(blob,'read-only native package');c.label(label+'_end');e('c3')
