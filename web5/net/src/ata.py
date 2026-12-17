# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""0.23: native primary-master ATA PIO data-in, 512-byte logical sectors, LBA28.
No data-out, DMA, BIOS, reset, writes or arbitrary destination pointers.
"""
import struct
A=0x62000
IDENT=A+0x200
BUFFER=A+0x400
SCRATCH=A+0x600
POLL_LIMIT=100000

def ata(c):
 def e(x,t='native read-only ATA PIO'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'protected ATA state')
 def put(addr,v):a('c70425',addr,struct.pack('<I',v))
 def load(addr):a('488b0425',addr)
 def wait(kind):e('41b8'+struct.pack('<I',kind).hex());j('e8','ata_wait');e('85c0');j('0f84','ata_hardware_fail')
 def out(port,value):e('66ba'+struct.pack('<H',port).hex()+'b0'+format(value,'02x')+'ee')
 c.label('ata_init');e('fc bf00200600 31c0 b900020000 f348ab'.replace(' ',''))
 e('48b853595341494154414889042500200600');put(A+48,POLL_LIMIT);e('c3')
 # Inspect existing PCI inventory only; never enable a controller or its bus mastering.
 c.label('ata_controller_supported');e('be409005008b0c250c90050081f980000000');j('0f87','ata_controller_no')
 c.label('ata_controller_scan');e('85c9');j('0f84','ata_controller_no')
 e('66817e0a0101');j('0f85','ata_controller_next')
 e('f6460901');j('0f85','ata_controller_next')
 e('f6460c01');j('0f85','ata_controller_yes')
 c.label('ata_controller_next');e('4883c610ffc9');j('e9','ata_controller_scan')
 c.label('ata_controller_no');e('31c0c3')
 c.label('ata_controller_yes');e('b801000000c3')
 c.label('ata_identify');e('53554154415541564157fc');put(A+8,0);put(A+12,0)
 e('bf4020060031c0b90a000000f348ab','erase model/serial before every probe')
 e('bf0022060031c0b9c0000000f348ab','erase identify, public buffer and scratch')
 e('31c0');a('48890425',A+16);a('48890425',A+24)
 j('e8','ata_controller_supported');e('85c0');j('0f84','ata_no_controller')
 out(0x3f6,2);out(0x1f6,0xa0);j('e8','ata_delay');wait(0)
 for port in (0x1f2,0x1f3,0x1f4,0x1f5):out(port,0)
 out(0x1f7,0xec);a('ff0425',A+32);j('e8','ata_delay');wait(1)
 e('66baf401ec84c0');j('0f85','ata_unsupported')
 e('66baf501ec84c0');j('0f85','ata_unsupported')
 e('bf00220600b90001000066baf001f3666d','IDENTIFY: exactly 256 INSW words')
 j('e8','ata_delay');wait(2)
 a('66f70425',IDENT,struct.pack('<H',0x8000));j('0f85','ata_unsupported')
 a('66f70425',IDENT+98,struct.pack('<H',0x200));j('0f84','ata_unsupported')
 # Word106 valid? Reject logical sectors longer than 256 words.
 a('0fb70425',IDENT+212);e('89c22500c000003d00400000');j('0f85','ata_sector_ok')
 e('f7c200100000');j('0f84','ata_sector_ok')
 a('813c25',IDENT+234,struct.pack('<I',256));j('0f85','ata_unsupported')
 c.label('ata_sector_ok');a('8b0425',IDENT+120);e('85c0');j('0f84','ata_unsupported')
 e('3d00000010');j('0f87','ata_unsupported');e('4989c4')
 a('0fb70425',IDENT+166);e('2500c400003d00440000');j('0f85','ata_capacity_ready')
 load(IDENT+200);e('4885c0');j('0f84','ata_unsupported')
 e('4889c248c1ea30');j('0f85','ata_unsupported')
 e('4c39e0');j('0f82','ata_unsupported');e('4989c4')
 c.label('ata_capacity_ready');e('4c89e0');a('48890425',A+16);e('48c1e009');a('48890425',A+24)
 for src,dst,words in ((IDENT+54,A+64,20),(IDENT+20,A+112,10)):
  e('be'+struct.pack('<I',src).hex()+'bf'+struct.pack('<I',dst).hex()+'b9'+struct.pack('<I',words).hex());j('e8','ata_ascii')
 put(A+8,1);put(A+12,0);e('b801000000');j('e9','ata_return')
 c.label('ata_read_sector');e('53554154415541564157fc4989fc');put(A+12,0)
 a('833c25',A+8,b'\x01');j('0f85','ata_not_ready')
 e('4981fc00000010');j('0f83','ata_bad_lba')
 load(A+16);e('4939c4');j('0f83','ata_bad_lba')
 a('4c892425',A+56)
 e('bf0024060031c0b980000000f348ab','zero public buffer and scratch before hardware operation')
 wait(0)
 e('4c89e048c1e818240f0ce066baf601ee');j('e8','ata_delay');wait(0)
 out(0x1f2,1)
 for shift,port in ((0,0x1f3),(8,0x1f4),(16,0x1f5)):
  e('4c89e0'+('48c1e8'+format(shift,'02x') if shift else '')+'66ba'+struct.pack('<H',port).hex()+'ee')
 out(0x1f7,0x20);a('ff0425',A+32);j('e8','ata_delay');wait(1)
 e('bf00260600b90001000066baf001f3666d','READ SECTORS count1: exactly 256 INSW words into scratch')
 j('e8','ata_delay');wait(2)
 e('be00260600bf00240600b940000000f348a5','publish one full sector only after successful completion')
 a('ff0425',A+36);e('b801000000');j('e9','ata_return')
 c.label('ata_no_controller');put(A+12,1);j('e9','ata_failed_return')
 c.label('ata_unsupported');put(A+12,5);j('e9','ata_failed_return')
 c.label('ata_bad_lba');put(A+12,6);e('31c0');j('e9','ata_return')
 c.label('ata_not_ready');put(A+12,7);e('31c0');j('e9','ata_return')
 c.label('ata_hardware_fail')
 c.label('ata_failed_return');put(A+8,0);e('bf0024060031c0b980000000f348ab31c0')
 c.label('ata_return');e('415f415e415d415c5d5bc3')
 c.label('ata_delay');e('5266baf603ecececec5ac3','four alternate status reads; no data-out')
 # R8D:0 idle ignores stale ERR;1 DRQ required;2 completion forbids DRQ.
 c.label('ata_wait');e('b9'+struct.pack('<I',POLL_LIMIT).hex());put(A+52,0);e('66baf603')
 c.label('ata_wait_loop');e('ec');a('880425',A+44);a('ff0425',A+52)
 e('3c00');j('0f84','ata_wait_absent');e('3cff');j('0f84','ata_wait_absent')
 e('a880');j('0f85','ata_wait_again')
 e('4585c0');j('0f84','ata_wait_idle')
 e('a821');j('0f85','ata_wait_error')
 e('4183f801');j('0f85','ata_wait_idle')
 e('a808');j('0f85','ata_wait_ok');j('e9','ata_wait_again')
 c.label('ata_wait_idle');e('a808');j('0f84','ata_wait_ok')
 c.label('ata_wait_again');e('f390ffc9');j('0f85','ata_wait_loop')
 put(A+12,3);a('ff0425',A+40);e('31c0c3')
 c.label('ata_wait_absent');put(A+12,2);e('31c0c3')
 c.label('ata_wait_error');put(A+12,4);e('66baf101ec');a('880425',A+45);e('31c0c3')
 c.label('ata_wait_ok');e('b801000000c3')
 c.label('ata_ascii');e('66ad86c4','swap ATA string word bytes')
 for shift in (False,True):
  if shift:e('c1e808')
  e('3c20');j('0f82','ata_ascii_dot_'+str(shift));e('3c7e');j('0f86','ata_ascii_store_'+str(shift))
  c.label('ata_ascii_dot_'+str(shift));e('b02e')
  c.label('ata_ascii_store_'+str(shift));e('aa')
 e('ffc9');j('0f85','ata_ascii');e('c60700c3')
