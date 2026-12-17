# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""The 44 cards of 2026-12-02 (salida/manual_1.txt, left as it is) as ordinary notes of the library (user, 2026-12-03:
"sin alterar nada, como si fueran biblioteca"). Same text; only the title changes: not "Manual: ", which the IA.MOD of
the HP keeps out of the notes, and with the long name, because the notes are searched by words of 4 letters or more.
Usage: python manuales_biblioteca.py  ->  salida/manual_2.txt, sent as IA/Programacion/manual_2.txt"""
from pathlib import Path
S = Path(__file__).with_name('salida')
LONG = {
    'BIOS MBR': 'Master Boot Record', 'ACPI firmware': '', 'PCI': 'Peripheral Component Interconnect',
    'MSI': 'Message Signaled Interrupts', 'GDT TSS': 'Global Descriptor Table, Task State Segment',
    'IDT': 'Interrupt Descriptor Table', 'MSR rdmsr wrmsr': 'Model Specific Registers', 'VBE VESA': 'BIOS Extensions',
    'PIC 8259': 'Programmable Interrupt Controller', 'PIT 8253 8254': 'Programmable Interval Timer',
    'RTC CMOS': 'Real Time Clock', 'PS2 8042': 'controlador 8042', 'USB HID': 'Human Interface Device',
    'HDA': 'High Definition Audio', 'DMA MMIO': 'Direct Memory Access', 'ELF': 'Executable Linkable Format',
    'PE COFF EXE': 'Portable Executable', 'GPT': 'GUID Partition Table', 'ARP': 'Address Resolution Protocol',
    'IPv4 ICMP UDP': 'User Datagram Protocol', 'TCP': 'Transmission Control Protocol', 'DNS': 'Domain Name System',
    'TLS': 'Transport Layer Security', 'ABI': 'Application Binary Interface', 'EFER LME': 'long mode'}
out, used = [], set()
for e in (S / 'manual_1.txt').read_text(encoding='ascii').split('\x01')[1:]:
    head, body = e.split('\n', 1)
    title, source = head.split('\t')
    assert title.startswith('Manual: ')
    name = title[8:].split(' (')[0]
    long = LONG.get(name, '')
    used.add(name)
    t = 'Ficha tecnica: ' + title[8:] + (f' {long}' if long else '')
    if len(t) + len(body) > 1185 and long:
        print('sin nombre largo:', name)
        t = 'Ficha tecnica: ' + title[8:]
    assert len(t) + len(body) <= 1190, (t, len(t) + len(body))   # prog_notes cuts a longer one
    out.append(f'\x01{t}\t{source}\n{body}')
assert not set(LONG) - used, set(LONG) - used
(S / 'manual_2.txt').write_text(''.join(out), encoding='ascii', newline='\n')
print(len(out), 'fichas,', (S / 'manual_2.txt').stat().st_size, 'bytes')
