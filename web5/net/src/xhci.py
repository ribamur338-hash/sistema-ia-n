# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""xHCI software initialization: capability snapshot only, no device writes.

Called only for PCI 0c:03:30 with interrupts disabled by console_usb_show.
Temporary VMM slots 510/511 must both be empty. Leaf PTEs are supervisor,
read-only, NX, PCD|PWT (UC with the boot PAT); they are removed on all exits.
No PMM ownership changes and no PCI COMMAND, MMIO, DMA or port writes.
"""
import struct
INFO=0x5a000
CAPACITY=16
RECORD_SIZE=128
WINDOW=0x401fe000

def xhci(c):
 def e(h):c.emit(h,'xHCI capability discovery')
 def j(op,l):c.ref(op,l,4,'xHCI '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'xHCI state')
 def text(s):c.ref('488d35','xhci_str_'+s,4,'xHCI text',True);j('e8','pci_text')
 def cfg(off):
  e('4489e04409e8c1e0080d'+struct.pack('<I',0x80000000|off).hex());j('e8','usb_cfg')
 def field(name,off,width=32):
  text(name);e('8b45'+format(off,'02x'));j('e8','pci_hex'+str(width))
 c.label('xhci_inventory_init')
 e('505157bf00a0050031c0b900020000f348ab')
 e('48b853595341584843494889042500a00500')
 a('c70425',INFO+8,struct.pack('<I',1));e('5f5958c3')
 c.label('xhci_probe')
 e('53554154415541564157')
 a('ff0425',INFO+12);a('8b0425',INFO+16);e('83f810');j('0f83','xhci_full')
 e('c1e007488da840a00500');a('ff0425',INFO+16)
 e('4489e04409e8894504') # exact BDF encoding, before modifying R12/R13
 cfg(4);e('0fb7c0894534a902000000');j('0f84','xhci_error_2')
 cfg(12);e('c1e81083e07f');j('0f85','xhci_error_3')
 cfg(16);e('89c3a801');j('0f85','xhci_error_3')
 e('83e006');j('0f84','xhci_bar32')
 e('83f804');j('0f85','xhci_error_3')
 cfg(20);e('48c1e020');j('e9','xhci_bar_join')
 c.label('xhci_bar32');e('31c0')
 c.label('xhci_bar_join');e('83e3f04809d8488945084885c0');j('0f84','xhci_error_3')
 # Reject low legacy addresses, physical-width overflow and wraparound.
 e('483d00001000');j('0f82','xhci_error_3')
 e('b8000000800fa23d08000080');j('0f82','xhci_error_6')
 e('b8080000800fa20fb6c883f920');j('0f82','xhci_error_6')
 e('83f934');j('0f87','xhci_error_6')
 e('488b45084805ff1f0000');j('0f82','xhci_error_6')
 e('48d3e84885c0');j('0f85','xhci_error_6')
 a('833c25',0xd00c,b'\x01');j('0f85','xhci_error_4')
 a('488b0425',0xd028);e('4885c0');j('0f84','xhci_error_4')
 e('483d00002000');j('0f83','xhci_error_4')
 e('4989c04981c0f00f0000') # R8=&VMM PT[510]
 e('49833800');j('0f85','xhci_error_5')
 e('4983780800');j('0f85','xhci_error_5')
 e('4c894560488b4508482500f0ffff4883c819480fbae83f49890048894568')
 e('4805001000004989400848894570')
 e('b800e01f400f0138b800f01f400f0138')
 e('488b750881e6ff0f00004881c600e01f40') # RSI=window+BAR page offset
 # Validate CAPLENGTH/version before reading the other capability DWORDs.
 e('8b06894510c7453001000000')
 e('8b45100fb6c883f91c');j('0f82','xhci_invalid')
 e('f6c103');j('0f85','xhci_invalid')
 e('c1e8103d90000000');j('0f82','xhci_invalid')
 e('3d00020000');j('0f83','xhci_invalid')
 for i in range(1,7):e('8b56'+format(i*4,'02x')+'8955'+format(16+i*4,'02x'))
 e('c7453007000000')
 # HCCPARAMS2 exists only for xHCI >=1.1 and CAPLENGTH >=0x20.
 e('3d10010000');j('0f82','xhci_decode')
 e('83f920');j('0f82','xhci_invalid')
 e('8b461c89452cc7453008000000')
 c.label('xhci_decode')
 e('8b4514c1e81889453885c0');j('0f84','xhci_invalid')
 e('8b45140fb6c089453c85c0');j('0f84','xhci_invalid')
 e('8b4514c1e80825ff07000089454085c0');j('0f84','xhci_invalid')
 e('8b4520c1e80283e001c1e00583c020894544') # CSZ: bit2 ->32/64
 e('8b452083e001894548') # AC64
 e('8b4520c1e80383e00189454c') # PPC
 e('8b4520c1e810c1e002894550') # xECP DWORD units -> bytes, not dereferenced
 e('8b4518c1e81583e01fc1e00589c38b4518c1e81b83e01f09d8894554')
 e('c7450001000000');j('e9','xhci_unmap')
 c.label('xhci_invalid');e('c7450007000000')
 c.label('xhci_unmap')
 e('49c7000000000049c7400800000000')
 e('b800e01f400f0138b800f01f400f0138');j('e9','xhci_report')
 for n in (2,3,4,5,6):
  c.label('xhci_error_'+str(n));e('c74500'+struct.pack('<I',n).hex());j('e9','xhci_report')
 c.label('xhci_report')
 text('prefix');field('status',0,8);e('837d0001');j('0f85','xhci_report_end')
 text('version');e('8b4510c1e810');j('e8','pci_hex16');field('caplen',16,8);field('ports',56,8);field('slots',60,8);field('intrs',64,16);text('newline')
 text('prefix');field('hcs1',20);field('hcs2',24);field('hcs3',28);text('newline')
 text('prefix');field('hcc1',32);field('hcc2',44);field('ac64',72,8);field('context',68,8);field('ppc',76,8);text('newline')
 text('prefix');field('db',36);field('rt',40);field('ext',80);field('scratch',84,16)
 c.label('xhci_report_end');text('newline')
 e('415f415e415d415c5d5bc3')
 c.label('xhci_full');a('ff0425',INFO+20);text('full');e('415f415e415d415c5d5bc3')
 strings=dict(prefix='  xHCI',status=' status=',version=' version=',caplen=' len=',ports=' ports=',slots=' slots=',intrs=' intrs=',hcs1=' HCS1=',hcs2=' HCS2=',hcs3=' HCS3=',hcc1=' HCC1=',hcc2=' HCC2=',ac64=' AC64=',context=' ctx=',ppc=' PPC=',db=' DBOFF=',rt=' RTSOFF=',ext=' xECP=',scratch=' scratch=',newline='\n',full='  xHCI inventario lleno (omitido)\n')
 for name,s in strings.items():c.label('xhci_str_'+name);c.raw(s.encode('ascii')+b'\0','xHCI string')
