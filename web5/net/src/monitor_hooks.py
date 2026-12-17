# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
from pathlib import Path
import struct
def hooks(c):
 def e(x):c.emit(x,'monitor protected accounting')
 def j(op,n):c.ref(op,n,4,n,True)
 c.label('monitor_busy');j('e8','monitor_wake');j('e9','cpu40_busy')
 c.label('monitor_tick');j('e8','monitor_wake');j('e9','cpu40_tick')
 c.label('monitor_wake');e('9c50515241504c8b0425a09500004d85c0');j('0f84','monitor_busy_end')
 e('4983781000');j('0f84','monitor_busy_end');e('0faee80f3148c1e2204809d0492b40104901400849c7401000000000')
 c.label('monitor_busy_end');e('41585a59589dc3')
 c.label('monitor_idle');e('833c259095000001');j('0f84','cpu40_busy');e('9c505241504c8b0425a09500004d85c0');j('0f84','monitor_idle_end')
 e('0faee80f3148c1e2204809d049894010')
 c.label('monitor_idle_end');e('41585a589d');j('e9','cpu40_idle')
 c.label('monitor_dispatch');e('5241504c8b0425a09500004d85c0');j('0f84','monitor_dispatch_enter')
 e('498950200faee80f3148c1e2204809d049894018')
 c.label('monitor_dispatch_enter');e('41585a');j('e8','isolation_enter')
 e('50525141504c8b0425a09500004d85c0');j('0f84','monitor_dispatch_done');e('4983781800');j('0f84','monitor_dispatch_done')
 e('0faee80f3148c1e2204809d0492b4018498b4820490144c82849c7401800000000')
 c.label('monitor_dispatch_done');e('4158595a58c3')
 c.label('monitor_syscall');e('4883f814');j('0f84','monitor_sys_read');e('4883f815');j('0f84','monitor_sys_view');j('e9','browser_syscall')
 for name,size,write,op in [('monitor_sys_read',528,1,28),('monitor_sys_view',1288,0,29)]:
  c.label(name);e('48817b48'+struct.pack('<I',size).hex());j('0f85','sys_err_arg')
  e('488b7b40be'+struct.pack('<I',size).hex()+'ba'+struct.pack('<I',write).hex());j('e8','sys_user_range');e('4885c0');j('0f84','sys_err_mem')
  e('48833c25a895000000');j('0f84','sys_err_perm');e('488b7340bf'+struct.pack('<I',op).hex()+'ff1425a89500004885c0');j('0f88','sys_reject');j('e9','sys_success')
 c.label('monitor_load');e('488b0748b94d4f4e49544f522e4839c8');j('0f85','fat_load');e('817f0842494e00');j('0f85','fat_load')
 blob=(Path(__file__).resolve().parents[1]/'apps/MONITOR.BIN').read_bytes()
 c.ref('488d35','monitor_package',4,'trusted CPL3 package',True);e('bf00000700b9'+struct.pack('<I',len(blob)).hex()+'f3a4')
 e('48c7042560800600'+struct.pack('<I',len(blob)).hex()+'c704258880060042494e00b801000000c3')
 c.label('monitor_package');c.raw(blob,'read-only native monitor CPL3 package')
