# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""0.27: restricted secondary-master test device, native512-byte PIO only.
Primary ATA/FAT16 is never selected by this driver. No user syscall is exported.
"""
import struct
W=0x64000
IDENT=W+0x200
SOURCE=W+0x400
VERIFY=W+0x600
MARKER=W+0x800
LIMIT=100000
CAPACITY=2048
SERIAL=b'SYSAI027SCRATCH'.ljust(20,b' ')
MAGIC=b'SYSAI027-TEST!!!'

def ata_write(c, *, capacity=CAPACITY, serial_number=SERIAL, marker=MAGIC, marker_offset=0):
 def e(x,t='restricted native ATA PIO'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'write driver protected state')
 def put(addr,v):a('c70425',addr,struct.pack('<I',v))
 def out(port,v):e('66ba'+struct.pack('<H',port).hex()+'b0%02xee'%v)
 def wait(kind):e('41b8'+struct.pack('<I',kind).hex());j('e8','aw_wait');e('85c0');j('0f84','aw_return')
 def command(v):out(0x177,v);a('ff0425',W+24);j('e8','aw_delay')
 c.label('aw_init');e('53554154415541564157fc');put(W+8,0);put(W+12,0)
 j('e8','ata_controller_supported');e('85c0');j('0f84','aw_identity_bad')
 out(0x376,2);out(0x176,0xa0);j('e8','aw_delay');wait(0)
 for port in (0x172,0x173,0x174,0x175):out(port,0)
 command(0xec);wait(1)
 e('66ba7401ec84c0');j('0f85','aw_identity_bad');e('66ba7501ec84c0');j('0f85','aw_identity_bad')
 e('bf'+struct.pack('<I',IDENT).hex()+'b90001000066ba7001f3666d');j('e8','aw_delay');wait(2)
 a('66f70425',IDENT,struct.pack('<H',0x8000));j('0f85','aw_identity_bad')
 a('66f70425',IDENT+98,struct.pack('<H',0x200));j('0f84','aw_identity_bad')
 a('813c25',IDENT+120,struct.pack('<I',capacity));j('0f85','aw_identity_bad')
 # Valid sector geometry, when described, must remain256 words.
 a('0fb70425',IDENT+212);e('89c22500c000003d00400000');j('0f85','aw_geometry_ok')
 e('f7c200100000');j('0f84','aw_geometry_ok')
 a('813c25',IDENT+234,struct.pack('<I',256));j('0f85','aw_identity_bad')
 c.label('aw_geometry_ok')
 assert len(serial_number)==20 and len(marker)==16
 serial=b''.join(serial_number[i:i+2][::-1] for i in range(0,20,2))
 e('be'+struct.pack('<I',IDENT+20).hex());c.ref('488d3d','aw_expected_serial',4,'fixed test serial',True);e('b914000000f3a6');j('0f85','aw_identity_bad')
 put(W+16,capacity);e('4531e4');j('e8','aw_address');e('85c0');j('0f84','aw_return');command(0x20);wait(1)
 e('bf'+struct.pack('<I',MARKER).hex()+'b90001000066ba7001f3666d');j('e8','aw_delay');wait(2)
 e('be'+struct.pack('<I',MARKER+marker_offset).hex());c.ref('488d3d','aw_expected_marker',4,'test disk marker',True);e('b910000000f3a6');j('0f85','aw_identity_bad')
 put(W+8,1);put(W+12,0);e('b801000000');j('e9','aw_return')
 c.label('aw_write_sector');e('53554154415541564157fc4989fc');put(W+12,0)
 a('833c25',W+8,b'\x01');j('0f85','aw_not_ready')
 e('4881fe00020000');j('0f85','aw_bad_length')
 # LBA0 marker is immutable. Both28-bit bound and IDENTIFY capacity are enforced.
 e('4d85e4');j('0f84','aw_bad_lba');e('4981fc00000010');j('0f83','aw_bad_lba')
 e('4489e0');a('3b0425',W+16);j('0f83','aw_bad_lba');wait(0)
 j('e8','aw_address');e('85c0');j('0f84','aw_return');command(0x30);wait(1)
 e('be'+struct.pack('<I',SOURCE).hex()+'b90001000066ba7001f3666f','exactly256 OUTSW words on secondary channel')
 j('e8','aw_delay');wait(2)
 command(0xe7);wait(2)  # flush before verification; failures revoke readiness
 j('e8','aw_address');e('85c0');j('0f84','aw_return');command(0x20);wait(1)
 e('bf'+struct.pack('<I',VERIFY).hex()+'b90001000066ba7001f3666d');j('e8','aw_delay');wait(2)
 e('be'+struct.pack('<I',SOURCE).hex()+'bf'+struct.pack('<I',VERIFY).hex()+'b980000000f3a7');j('0f85','aw_mismatch')
 a('ff0425',W+20);e('b801000000');j('e9','aw_return')
 c.label('aw_read_sector');e('53554154415541564157fc4989fc');put(W+12,0)
 a('833c25',W+8,b'\x01');j('0f85','aw_not_ready')
 e('4981fc00000010');j('0f83','aw_bad_lba');e('4489e0');a('3b0425',W+16);j('0f83','aw_bad_lba');wait(0)
 j('e8','aw_address');e('85c0');j('0f84','aw_return');command(0x20);wait(1)
 e('bf'+struct.pack('<I',VERIFY).hex()+'b90001000066ba7001f3666d');j('e8','aw_delay');wait(2)
 e('b801000000');j('e9','aw_return')
 c.label('aw_address');e('4c89e048c1e818240f0ce066ba7601ee');j('e8','aw_delay');e('41b800000000');j('e8','aw_wait');e('85c0');j('0f84','aw_address_return')
 out(0x172,1)
 for shift,port in ((0,0x173),(8,0x174),(16,0x175)):
  e('4c89e0'+('48c1e8%02x'%shift if shift else '')+'66ba'+struct.pack('<H',port).hex()+'ee')
 e('b801000000');c.label('aw_address_return');e('c3')
 c.label('aw_identity_bad');put(W+12,5);j('e9','aw_revoke')
 c.label('aw_mismatch');put(W+12,8);j('e9','aw_revoke')
 for label,n in (('aw_not_ready',7),('aw_bad_length',9),('aw_bad_lba',6)):
  c.label(label);put(W+12,n);e('31c0');j('e9','aw_return')
 c.label('aw_revoke');put(W+8,0);e('31c0')
 c.label('aw_return');e('415f415e415d415c5d5bc3')
 c.label('aw_delay');e('5266ba7603ecececec5ac3')
 # Actual alternate-status polling. R8D0 idle,1 DRQ,2 completed. Stale ERR
 # is ignored only for idle/re-identification; command completion rejects ERR/DF.
 c.label('aw_wait');e('b9'+struct.pack('<I',LIMIT).hex());put(W+28,0);e('66ba7603')
 c.label('aw_poll');e('ec');a('880425',W+32);a('ff0425',W+28)
 e('3c00');j('0f84','aw_absent');e('3cff');j('0f84','aw_absent');e('a880');j('0f85','aw_again')
 e('4585c0');j('0f84','aw_idle');e('a821');j('0f85','aw_device_error');e('4183f801');j('0f85','aw_idle');e('a808');j('0f85','aw_wait_ok');j('e9','aw_again')
 c.label('aw_idle');e('a808');j('0f84','aw_wait_ok')
 c.label('aw_again');e('f390ffc9');j('0f85','aw_poll');put(W+12,3);j('e9','aw_wait_fail')
 c.label('aw_absent');put(W+12,2);j('e9','aw_wait_fail')
 c.label('aw_device_error');put(W+12,4);e('66ba7101ec');a('880425',W+33)
 c.label('aw_wait_fail');put(W+8,0);e('31c0c3')
 c.label('aw_wait_ok');e('b801000000c3')
 c.label('aw_expected_serial');c.raw(serial,'ATA word-swapped serial')
 c.label('aw_expected_marker');c.raw(marker,'immutable test marker')
