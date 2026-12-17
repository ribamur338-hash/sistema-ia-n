# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Read-only native PCI USB discovery. No BAR probing, activation or USB access.

Scan segment 0 conventional PCI config, including secondary buses and functions.
Only CF8 is written; its previous selector is restored. Bases are firmware
assignments, not mapped or sized. PCI command decode bits are shown separately.
"""
import struct

def usb_pci(c):
 def e(h): c.emit(h,'USB PCI native x86-64')
 def j(op,l): c.ref(op,l,4,'USB '+l,True)
 def text(l): c.ref('488d35','usb_str_'+l,4,'USB text',True);j('e8','pci_text')
 def ch(s): e('b0'+format(ord(s),'02x'));j('e8','pci_putc')
 def cfg(n):
  e('4489e04409e8c1e0080d'+struct.pack('<I',0x80000000|n).hex());j('e8','usb_cfg')
 c.label('usb_scan')
 e('53554154415541564157')
 e('66baf80ced50') # saved selector on stack
 # Dedicated visible inventory; E9 retains the preceding full PCI inventory.
 e('bf00800b00b9d007000066b82007f366ab')
 e('bf00800b0041ba00800b004531ff')
 j('e8','xhci_inventory_init');text('intro');e('4531e4')
 c.label('usb_slot');e('4531ed')
 c.label('usb_function');cfg(0);e('663dffff');j('0f84','usb_next')
 e('89c5');cfg(8);e('89c3c1e810663d030c');j('0f85','usb_next')
 e('41ffc7');text('prefix')
 e('4489e0c1e808');j('e8','pci_hex8');ch(':')
 e('4489e0c1e80383e01f');j('e8','pci_hex8');ch('.')
 e('4489e8');j('e8','pci_hex8');ch(' ')
 e('89e8');j('e8','pci_hex16');ch(':');e('89e8c1e810');j('e8','pci_hex16');ch(' ')
 e('89d8c1e8080fb6c0')
 for n,name in ((0,'uhci'),(16,'ohci'),(32,'ehci'),(48,'xhci')):
  e('3d'+struct.pack('<I',n).hex());j('0f84','usb_kind_'+name)
 text('unknown');j('e9','usb_kind_done')
 for name in ('uhci','ohci','ehci','xhci'):
  c.label('usb_kind_'+name);text(name);j('e9','usb_kind_done')
 c.label('usb_kind_done');text('pi');e('89d8c1e808');j('e8','pci_hex8')
 text('cmd');cfg(4);j('e8','pci_hex16')
 text('irq');cfg(60);e('89c3');j('e8','pci_hex8');ch('/');e('89d8c1e808');j('e8','pci_hex8');ch('\n')
 cfg(8);e('c1e8083d30030c00');j('0f85','usb_skip_xhci');j('e8','xhci_probe')
 c.label('usb_skip_xhci')
 cfg(12);e('c1e81083e07f');j('0f85','usb_bad_header')
 e('41be10000000') # BAR offset, conventional header 0 only
 c.label('usb_bar')
 e('4489e04409e8c1e0084409f00d00000080');j('e8','usb_cfg')
 e('89c385c0');j('0f84','usb_bar_next');e('83f8ff');j('0f84','usb_bar_next')
 text('bar');e('4489f083e810c1e802');j('e8','pci_hex8')
 e('f6c301');j('0f85','usb_io')
 e('89d883e00683f804');j('0f84','usb_mem64')
 e('85c0');j('0f85','usb_reserved')
 text('mem32');e('89d883e0f0');j('e8','pci_hex32');j('e9','usb_bar_end')
 c.label('usb_mem64');e('4183fe24');j('0f84','usb_reserved')
 text('mem64');e('4183c6044489e04409e8c1e0084409f00d00000080');j('e8','usb_cfg');j('e8','pci_hex32')
 e('89d883e0f0');j('e8','pci_hex32');j('e9','usb_bar_end')
 c.label('usb_io');text('io');e('89d883e0fc');j('e8','pci_hex32');j('e9','usb_bar_end')
 c.label('usb_reserved');text('reserved');e('89d8');j('e8','pci_hex32')
 c.label('usb_bar_end');text('raw');e('89d8');j('e8','pci_hex32');ch('\n')
 c.label('usb_bar_next');e('4183c6044183fe28');j('0f82','usb_bar');j('e9','usb_next')
 c.label('usb_bad_header');text('bad_header')
 c.label('usb_next');e('41ffc54183fd08');j('0f82','usb_function')
 e('4183c4084181fc00000100');j('0f82','usb_slot')
 e('4981fa208d0b00');j('0f82','usb_summary');e('41ba808c0b004489d7b820070000b950000000f366ab4489d7')
 c.label('usb_summary');text('total');e('4489f8');j('e8','pci_hex32');text('end')
 e('5866baf80cef')
 # Resume normal console after inventory, using the established boot ABI.
 e('48893c25289005004c89142530900500')
 e('415f415e415d415c5d5bc3')
 c.label('usb_cfg');e('5266baf80cef66bafc0ced5ac3')
 strings=dict(intro='SYSTEM AI 0.38 - USB PCI (solo lectura)\n',prefix='USB ',uhci='UHCI',ohci='OHCI',ehci='EHCI',xhci='xHCI',unknown='desconocido',pi=' PI=',cmd=' CMD=',irq=' IRQ(line/pin)=',bar='  BAR',mem32=' MMIO32=',mem64=' MMIO64=',io=' IO=',reserved=' reservado/malformado=',raw=' raw=',bad_header='  header no convencional; BAR omitidos\n',total='USB total=',end=' (hex; lista completa E9)\n')
 for l,s in strings.items():c.label('usb_str_'+l);c.raw(s.encode('ascii')+b'\0','USB diagnostic')
