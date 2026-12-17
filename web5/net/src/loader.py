# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Stage2 BIOS/real16 -> protected32 -> long64. All BIOS reads precede long mode.
Manifest at 8F00, handoff 6200, 512-byte BIOS bounce at 20000; kernel 200000..300000.
"""
import struct
STAGE2_BASE=0x8000
STAGE2_SIZE=4096
HEADER=0x8f00
INFO=0x6200
KERNEL_BASE=0x200000
STAGING=0x20000
MAX_KERNEL=0x100000

def fnv32(data):
 value=0x811c9dc5
 for b in data:value=((value^b)*0x01000193)&0xffffffff
 return value

def stage2(c):
 def e(x,t='stage2 instruction'):c.emit(x,t)
 def j(op,l):c.ref(op,l,2,op+' '+l,True)
 def j32(op,l):c.ref(op,l,4,op+' '+l,True)
 def immediate16(op,label):c.ref(op,label,2,'real16 variable')
 c.label('stage2_entry');e('fa31c08ed88ec08ed0bc0070fc')
 immediate16('8816','loader_drive')
 e('bf006231c0b94000f3abbe008fbf0062b92000f3a5','zero handoff and copy manifest')
 # Fixed current-format contract, all arithmetic bounded before any kernel read.
 for addr,value in ((INFO,0x41535953),(INFO+4,0x32544249),(INFO+8,0x00400002),(INFO+12,9),(INFO+24,KERNEL_BASE),(INFO+28,KERNEL_BASE),(INFO+36,STAGING)):
  e('66813e'+struct.pack('<HI',addr,value).hex());j('0f85','loader_header_bad')
 e('66a110626685c0');j('0f84','loader_header_bad')
 e('663d00001000');j('0f87','loader_header_bad')
 e('6689c26605ff0f0000662500f0ffff663b062062');j('0f85','loader_header_bad')
 e('6689d06605ff01000066c1e809663b062862');j('0f85','loader_header_bad')
 e('66c706406201000000','header validated')
 j('e8','read_e820')
 e('833e065001');j('0f85','loader_map_bad')
 e('833e045000');j('0f84','loader_map_bad')
 e('813e04508000');j('0f87','loader_map_bad')
 # Check every written low reservation and the complete high page-rounded kernel.
 for first,last in ((0x500,0x501),(0x1000,0xc000),(0x10000,0x9f000),(0x100000,0x101000)):
  e('66b8'+struct.pack('<I',first).hex()+'66ba'+struct.pack('<I',last).hex());j('e8','loader_range')
 e('66b800002000668b1620626681c200002000');j('e8','loader_range')
 e('66c706406202000000')
 j('e8','loader_vbe68')
 # Each BIOS read uses the same 512-byte bounce buffer below 1 MiB.
 # A bounded protected-mode copy follows; no whole-image conventional staging.
 e('e4920c0224fee692','fast A20 enable before the first high-memory copy')
 immediate16('c706','loader_lba');e('0900')
 c.label('loader_read_loop');e('b800208ec0')
 immediate16('a1','loader_lba');e('31d2b91200f7f188d1fec188c680e601d1e888c531dbb80102','CHS from LBA, single sector ES:0')
 immediate16('8a16','loader_drive');e('fbcd13');j('0f82','loader_disk_bad')
 e('fa66c706406203000000')
 immediate16('0f0116','loader_gdtr')
 e('0f20c06683c8010f22c0');c.ref('66ea','loader_pm32',4,'protected32 bounce copy');e('0800')
 c.label('loader_real_resume');e('fa31c08ed88ec08ed0bc0070fc')
 immediate16('ff06','loader_lba');j('e9','loader_read_loop')
 c.label('loader_range')
 # EAX=start EDX=end. Accept one complete usable entry; reject any overlapping reserved entry.
 e('6689c76689d56631f666be10500000660fb70e04506631db','EDI=start EBP=end EBX=found')
 c.label('loader_range_loop')
 e('6766f7461401000000');j('0f84','loader_range_next')
 e('6766837e0400');j('0f85','loader_range_next')
 e('67668b066639e8');j('0f83','loader_range_next')
 e('67668b56086766837e0c00');j('0f85','loader_range_large')
 e('6685d2');j('0f84','loader_range_next')
 e('6601c2');j('0f83','loader_range_end')
 c.label('loader_range_large');e('66baffffffff')
 c.label('loader_range_end');e('6639fa');j('0f86','loader_range_next')
 e('6766837e1001');j('0f85','loader_map_bad')
 e('6639f8');j('0f87','loader_range_next')
 e('6639ea');j('0f82','loader_range_next')
 e('66bb01000000')
 c.label('loader_range_next');e('6683c6186649');j('0f85','loader_range_loop')
 e('6685db');j('0f84','loader_map_bad');e('c3')
 for label,letter in (('loader_header_bad','H'),('loader_map_bad','E'),('loader_disk_bad','D')):
  c.label(label);e('b0'+format(ord(letter),'02x'));j('e9','loader_fail16')
 c.label('loader_fail16');e('faa24c6250');immediate16('be','loader_error_text')
 c.label('loader_error16_loop');e('ac84c0');j('0f84','loader_error16_end');e('e6e9');j('e9','loader_error16_loop')
 c.label('loader_error16_end');e('58e6e9b00ae6e9')
 c.label('loader_halt16');e('faf4');j('e9','loader_halt16')
 from src.firmware import read_e820
 read_e820(c)
 c.label('loader_pm32')
 e('66b810008ed88ec08ed0bc00700000fc')
 e('8b1d5062000085db');j32('0f85','loader_copy_chunk')
 # Verify A20 without leaving changed memory; BIOS has completed the first read.
 e('8a1d000500008a3d00051000c6050005000000c60500051000ff803d0005000000')
 e('883d00051000881d00050000');j32('0f85','loader_a20_bad')
 e('bf0000200031c08b0d20620000c1e902f3ab','zero destination including page padding')
 e('31db')
 c.label('loader_copy_chunk')
 e('8b0d1062000029d981f900020000');j32('0f86','loader_chunk_length');e('b900020000')
 c.label('loader_chunk_length');e('89cabe000002008dbb00002000f3a401d3891d506200003b1d10620000');j32('0f84','loader_verify')
 c.ref('ea','loader_pm16',4,'return via 16-bit protected code');e('2000')
 c.label('loader_pm16')
 e('0f20c06683e0fe0f22c0');c.ref('ea','loader_real_resume',2,'real-mode CS reset');e('0000')
 c.label('loader_verify')
 e('be000020008b0d10620000b8c59d1c81')
 c.label('loader_checksum_loop');e('0fb61631d069c09301000146')
 e('49');j32('0f85','loader_checksum_loop')
 e('a3446200003b0514620000');j32('0f85','loader_checksum_bad')
 e('c7054062000004000000')
 c.ref('be','loader_ok_text',4,'success text')
 c.label('loader_ok_loop');e('ac84c0');j32('0f84','loader_paging');e('e6e9');j32('e9','loader_ok_loop')
 c.label('loader_paging')
 e('31c0bf00100000b9000c0000f3ab')
 e('c7050010000003200000c7050020000003300000c7050030000083000000c7050830000003a00000','identity low2MiB + kernel PT at A000')
 e('31c0bf00a00000b900040000f3ab','clear high PT')
 e('bf00a00000b8030020008b0d20620000c1e90c','map exactly page-rounded kernel only')
 c.label('loader_high_pt');e('ab31d2891783c704050010000049');j32('0f85','loader_high_pt')
 e('0f20e083c8200f22e0b8001000000f22d8')
 e('b9800000c00f320d000100000f300f20c00d000000800f22c0')
 e('ea000020001800','native kernel entry at 2MiB')
 for label,letter in (('loader_a20_bad','A'),('loader_checksum_bad','C')):
  c.label(label);e('b0'+format(ord(letter),'02x'));j32('e9','loader_fail32')
 c.label('loader_fail32');e('faa24c62000050');c.ref('be','loader_error_text',4,'error text')
 c.label('loader_error32_loop');e('ac84c0');j32('0f84','loader_error32_end');e('e6e9');j32('e9','loader_error32_loop')
 c.label('loader_error32_end');e('58e6e9b00ae6e9')
 c.label('loader_halt32');e('faf4');j32('e9','loader_halt32')
 c.label('loader_gdt');c.raw(bytes.fromhex('0000000000000000ffff0000009acf00ffff00000092cf00ffff0000009aaf00ffff0000009a0000'),'GDT32/data/64')
 c.label('loader_gdtr');e('2700');c.ref('','loader_gdt',4,'GDT base')
 c.label('loader_drive');e('00')
 c.label('loader_lba');e('0000')
 c.label('loader_remaining');e('0000')
 c.label('loader_error_text');c.raw(b'LOADER ERROR \0','error classes H/E/D/A/C')
 c.label('loader_ok_text');c.raw(b'LOADER OK\n\0','integrity verified before execution')

 c.label('loader_vbe68')
 from pathlib import Path
 import json,hashlib
 r=Path(__file__).resolve().parents[1];m=json.loads((r/'native/vbe68-sha256.json').read_text());data=(r/'native/vbe68.bin').read_bytes()
 assert hashlib.sha256(data).hexdigest()==m['binary'] and hashlib.sha256((r/'src/vbe68.S').read_bytes()).hexdigest()==m['source']
 c.raw(data,'VBE BIOS mode selection and font capture before long mode')
