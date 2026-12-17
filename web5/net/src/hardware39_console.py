# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Console adapter; the inventory module has no dependency on this adapter."""
import struct
INFO=0x6600

def hardware39_console(c):
 def e(x,t='hardware console'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'hardware ABI')
 def load(addr):a('488b0425',addr)
 # Presentation adapter is separate from detection/query and uses existing console ABI.
 c.label('hw39_show');e('53554154415541564157');j('e8','hw39_query')
 def text(label):c.ref('488d35',label,4,'display text',True);j('e8','console_text')
 def number(addr):load(addr);j('e8','console_decimal')
 text('hw39_title');e('be20660000');j('e8','console_text')
 text('hw39_model');e('be00670000');j('e8','console_text')
 j('e8','ram41_show')
 c.label('hw39_show_scheduler');a('f70425',INFO+232,struct.pack('<I',4));j('0f84','hw39_show_no_scheduler')
 text('hw39_preempt');number(INFO+176);j('e9','hw39_show_sample')
 c.label('hw39_show_no_scheduler');text('hw39_scheduler_missing')
 c.label('hw39_show_sample');text('hw39_sample');number(INFO+128)
 for label,off,mask in (('hw39_sse2',52,1<<26),('hw39_nx',72,1<<20),('hw39_lm',72,1<<29),('hw39_avx',48,1<<28)):
  text(label);a('8b0425',INFO+off);e('25'+struct.pack('<I',mask).hex()+'0f95c00fb6c0');j('e8','console_decimal')
 text('hw39_caps')
 for off in (48,52,56,60,64,72):
  a('8b0425',INFO+off);e('50c1e810');j('e8','console_hex16');e('58');j('e8','console_hex16');e('b020');j('e8','console_putc')
 text('hw39_avx_note');a('f70425',INFO+232,struct.pack('<I',16));j('0f84','hw40_show_missing');text('hw40_cpu_label');a('8b0425',INFO+328);j('e8','console_decimal');text('hw40_cpu_window');a('8b0425',INFO+332);j('e8','console_decimal');text('hw40_cpu_seq');number(INFO+336);text('hw40_cpu_end');j('e9','hw40_show_done');c.label('hw40_show_missing');text('hw40_cpu_missing');c.label('hw40_show_done');e('415f415e415d415c5d5bc3')
 for label,value in {
  'hw39_title':'Hardware nativo v1\nCPU: ', 'hw39_model':'\nModelo (vacio=sin dato): ',
  'hw39_ram':'\nRAM util E820 (bytes): ', 'hw39_managed':'\nPMM paginas administradas: ',
  'hw39_free':' libres: ', 'hw39_used':' ocupadas: ',
  'hw39_preempt':'\nPreempciones de usuario acumuladas: ', 'hw39_sample':' muestra: ',
  'hw39_caps':'\nCPUID hex 1:ECX/EDX 7:EBX/ECX/EDX ext1:EDX\n',
  'hw39_ram_missing':'\nRAM E820: no disponible', 'hw39_pmm_missing':'\nUso PMM: no disponible',
  'hw39_scheduler_missing':'\nActividad del planificador: no disponible',
  'hw39_sse2':'\nCapacidades CPU (1=si): SSE2=', 'hw39_nx':' NX=', 'hw39_lm':' x86-64=', 'hw39_avx':' AVX hardware=',
  'hw39_avx_note':'\nAVX requiere habilitacion de estado por el sistema.\n',
  'hw40_cpu_label':'CPU: ', 'hw40_cpu_window':'% valido; ventana=', 'hw40_cpu_seq':' ticks (~1 s), intervalo=', 'hw40_cpu_end':'\n',
  'hw40_cpu_missing':'CPU: no disponible (sin intervalo completo o temporizador inactivo).\n'
 }.items():c.label(label);c.raw(value.encode('ascii')+b'\0',label)

