# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""RAM module integration and console adapter. Core observer lives in ram41.c."""
from pathlib import Path
import os,json,hashlib,struct
R=0x8f200

def ram41(c):
 def e(x,t='RAM observer adapter'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'RAM snapshot')
 def text(l):c.ref('488d35',l,4,'RAM display text',True);j('e8','console_text')
 def number(off):a('488b0425',R+off);j('e8','console_decimal')
 c.label('ram41_update');e('9cfa554889e54883e4f031ff','save flags/RBP, align native C call')
 j('e8','ram41_native');e('4889ec5d9dc3','restore frame and IF')
 c.label('ram41_show');e('53554154415541564157')
 a('f70425',R+12,struct.pack('<I',1));j('0f84','ram41_no_e820')
 for label,b,pct in (('ram41_usable',32,216),):
  text(label);number(b);text('ram41_bytes');a('8b0425',R+pct);j('e8','ram41_percent');text('ram41_base_e820')
 j('e9','ram41_show_pmm')
 c.label('ram41_no_e820');text('ram41_e820_missing')
 c.label('ram41_show_pmm');a('f70425',R+12,struct.pack('<I',2));j('0f84','ram41_no_pmm')
 text('ram41_managed');number(80);text('ram41_bytes')
 a('8b0425',R+220);j('e8','ram41_percent');text('ram41_base_e820')
 for label,b,pct in (('ram41_occupied',96,228),('ram41_free',88,232),('ram41_fixed',104,236),('ram41_assigned',112,240)):
  text(label);number(b);text('ram41_bytes');a('8b0425',R+pct);j('e8','ram41_percent');text('ram41_base_pmm')
 j('e9','ram41_show_combined')
 c.label('ram41_no_pmm');text('ram41_pmm_missing')
 c.label('ram41_show_combined');a('833c25',R+12,b'\x07');j('0f85','ram41_no_combined')
 for label,b,pct in (('ram41_unmanaged',120,224),('ram41_reserved',128,244)):
  text(label);number(b);text('ram41_bytes');a('8b0425',R+pct);j('e8','ram41_percent');text('ram41_base_e820')
 text('ram41_scope');j('e9','ram41_show_end')
 c.label('ram41_no_combined');text('ram41_combined_missing')
 c.label('ram41_show_end');e('415f415e415d415c5d5bc3')
 c.label('ram41_percent');e('83f8ff');j('0f84','ram41_percent_missing')
 e('31d2b96400000048f7f152','basis points to integer and remainder')
 j('e8','console_decimal');e('b02e');j('e8','console_putc');e('584883f80a');j('0f83','ram41_percent_fraction')
 e('50b030');j('e8','console_putc');e('58')
 c.label('ram41_percent_fraction');j('e8','console_decimal');e('b025');j('e9','console_putc')
 c.label('ram41_percent_missing');text('ram41_not_available');e('c3')
 for l,s in {
  'ram41_usable':'\nRAM E820 utilizable: ', 'ram41_managed':'PMM administrada: ',
  'ram41_occupied':'PMM ocupada (incluye fijada): ', 'ram41_free':'PMM libre: ',
  'ram41_fixed':'PMM reservada/fijada (parte de ocupada): ', 'ram41_assigned':'PMM asignada no fijada: ',
  'ram41_unmanaged':'E820 utilizable fuera de PMM: ', 'ram41_reserved':'RAM utilizable reservada total: ',
  'ram41_scope':'Reserva total = util baja + fragmentos + fijada PMM.\nNo sumar reserva PMM otra vez a ocupada.\n',
  'ram41_bytes':' bytes; ', 'ram41_base_e820':' de E820 utilizable\n', 'ram41_base_pmm':' de PMM administrada\n',
  'ram41_not_available':'no disponible', 'ram41_e820_missing':'\nRAM E820: no disponible (mapa invalido/incompleto).\n',
  'ram41_pmm_missing':'PMM: no disponible (estado/contadores incompatibles).\n',
  'ram41_combined_missing':'Relacion E820/PMM y reserva total: no disponible.\n'
 }.items():c.label(l);c.raw(s.encode('ascii')+b'\0',l)
 root=Path(__file__).resolve().parents[1];name='ram41_test.bin' if os.environ.get('RAM41_TEST') else 'ram41_release.bin'
 hashes=json.loads((root/'native/ram41-sha256.json').read_text());data=(root/'native'/name).read_bytes()
 if hashlib.sha256(data).hexdigest()!=hashes[name]:raise ValueError('RAM41 native binary changed')
 for source,digest in hashes['sources'].items():
  if hashlib.sha256((root/'src'/source).read_bytes()).hexdigest()!=digest:raise ValueError('Run compile_ram41.py after C changes')
 c.label('ram41_native');c.raw(data,'freestanding RAM observer; verified PIC binary')
