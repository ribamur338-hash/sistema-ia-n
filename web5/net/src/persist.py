# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""0.29 create and copy-on-write replacement on the authorized secondary volume.
Reuses FAT validation/name/chain/reading and ATA verified writes. Primary read-only.
"""
import struct
from src.fat16 import F,ROOT,FILE
from src.ata_write import SOURCE,VERIFY
P=0x65f00
INPUT=0x67000

def persist(c):
 def e(x,t='native persistent FAT16'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'persistent filesystem supervisor state')
 def put(addr,v):a('c70425',addr,struct.pack('<I',v))
 def call(l):j('e8',l);e('85c0');j('0f84','pfs_io_error')
 # Backend routing is supervisor-only, restored on all public API returns.
 c.label('pfs_init');put(P,0);put(P+4,0);e('c3')
 c.label('fat_storage_identify');a('833c25',P,b'\x01');j('0f84','pfs_identify');j('e9','ata_identify')
 c.label('pfs_identify');j('e8','aw_init');e('85c0');j('0f84','pfs_backend_return')
 put(0x62010,16384);put(0x62014,0);put(0x62018,8388608);put(0x6201c,0);e('b801000000')
 c.label('pfs_backend_return');e('c3')
 c.label('fat_storage_read');a('833c25',P,b'\x01');j('0f84','pfs_sector_read');j('e9','ata_read_sector')
 c.label('pfs_sector_read');j('e8','aw_read_sector');e('85c0');j('0f84','pfs_backend_return')
 e('be'+struct.pack('<I',VERIFY).hex()+'bf00240600b940000000f348a5b801000000c3')
 c.label('pfs_load');e('535541544155415641579cfa');put(P,1);put(P+4,0)
 j('e8','fat_load');e('85c0');j('0f84','pfs_io_error');j('e9','pfs_success')
 # Both APIs preserve caller flags/registers; replacement never creates a name.
 c.label('pfs_create');e('535541544155415641579cfafc4989ff4989f6');put(P+32,0);j('e9','pfs_write_begin')
 c.label('pfs_overwrite');e('535541544155415641579cfafc4989ff4989f6');put(P+32,1)
 c.label('pfs_write_begin');put(P,1);put(P+4,0);put(P+40,0);put(P+44,0)
 e('4981fe00020000');j('0f87','pfs_size_error');a('4c893425',P+24)
 call('fat_mount')
 # Limit writer to this simple format; reader remains the existing FAT16 reader.
 for addr,val in ((F+24,1),(F+32,1),(F+40,64),(F+48,2),(F+64,512),(F+16,16384)):
  a('813c25',addr,struct.pack('<I',val));j('0f85','pfs_format_error')
 call('fat_name');put(P+8,0);put(P+12,0);e('41bc00b0060041bd00020000')
 c.label('pfs_directory_scan');e('41803c2400');j('0f84','pfs_directory_end')
 e('41803c24e5');j('0f84','pfs_free_entry')
 e('4c89e6bf80800600b90b000000f3a6');j('0f84','pfs_name_exists');j('e9','pfs_directory_next')
 c.label('pfs_free_entry');a('48833c25',P+8,b'\x00');j('0f85','pfs_directory_next');a('4c892425',P+8)
 c.label('pfs_directory_next');e('4983c42041ffcd');j('0f85','pfs_directory_scan');j('e9','pfs_find_cluster')
 c.label('pfs_directory_end');a('48833c25',P+8,b'\x00');j('0f85','pfs_find_cluster');a('4c892425',P+8);j('e9','pfs_find_cluster')
 c.label('pfs_name_exists');a('833c25',P+32,b'\x01');j('0f85','pfs_exists')
 # Reject directories, volume labels, read-only files and unsupported old chains.
 e('41f644240b19');j('0f85','pfs_format_error')
 e('41817c241c00020000');j('0f87','pfs_format_error')
 a('4c892425',P+8);e('410fb77c241a');a('48893c25',P+40)
 e('41837c241c00');j('0f84','pfs_old_validated')
 j('e8','fat_next');e('3df8ff0000');j('0f82','pfs_format_error');e('3dffff0000');j('0f87','pfs_format_error')
 # Guard against a second root entry pointing at the same owned cluster.
 e('bb00b0060041bd00020000')
 c.label('pfs_alias_scan');e('48803b00');j('0f84','pfs_old_validated');e('4c39e3');j('0f84','pfs_alias_next')
 e('803be5');j('0f84','pfs_alias_next');e('0fb7431a');a('3b0425',P+40);j('0f84','pfs_format_error')
 c.label('pfs_alias_next');e('4883c32041ffcd');j('0f85','pfs_alias_scan')
 c.label('pfs_old_validated');j('e9','pfs_find_cluster_ready')
 c.label('pfs_find_cluster');a('833c25',P+32,b'\x01');j('0f84','pfs_missing')
 c.label('pfs_find_cluster_ready');a('48833c25',P+8,b'\x00');j('0f84','pfs_full')
 put(P+16,0);a('48833c25',P+24,b'\x00');j('0f84','pfs_publish')
 e('41bc02000000')
 c.label('pfs_cluster_scan');e('4c89e7');j('e8','fat_next');e('3d00000100');j('0f84','pfs_io_error')
 e('85c0');j('0f84','pfs_cluster_found');e('49ffc4');a('488b0425',F+88);e('48ffc04939c4');j('0f86','pfs_cluster_scan');j('e9','pfs_full')
 c.label('pfs_cluster_found');a('44892425',P+16)
 # Data first, then both FAT copies, directory entry last. All writes read back.
 e('bf'+struct.pack('<I',SOURCE).hex()+'31c0b940000000f348ab')
 e('be'+struct.pack('<I',INPUT).hex()+'bf'+struct.pack('<I',SOURCE).hex());a('8b0c25',P+24);e('f3a4')
 e('498d7c24fe');a('48033c25',F+80);e('be00020000');call('aw_write_sector')
 put(P+56,0xffff);call('pfs_set_cluster')
 c.label('pfs_publish');a('488b3c25',P+8);e('4989fc')
 a('833c25',P+32,b'\x01');j('0f84','pfs_publish_fields')
 e('31c0b904000000f348ab')
 e('4c89e7be80800600b90b000000f3a4')
 e('41c644240b20')
 c.label('pfs_publish_fields');a('8b0425',P+16);e('66418944241a');a('8b0425',P+24);e('418944241c')
 e('4c89e64881e600feffffbf'+struct.pack('<I',SOURCE).hex()+'b940000000f348a5')
 e('4c89e74881ef00b0060048c1ef09');a('48033c25',F+56);e('be00020000');call('aw_write_sector')
 # Publication succeeded and read back. Only now release the old allocation.
 a('48833c25',P+40,b'\x00');j('0f84','pfs_success')
 a('8b0425',P+40);a('890425',P+16);put(P+56,0)
 j('e8','pfs_set_cluster');e('85c0');j('0f84','pfs_cleanup_error')
 c.label('pfs_success');e('b801000000');j('e9','pfs_return')
 for label,error in (('pfs_io_error',1),('pfs_size_error',2),('pfs_exists',3),('pfs_full',4),('pfs_format_error',5),('pfs_missing',6),('pfs_cleanup_error',7)):
  c.label(label);put(P+4,error);e('31c0');j('e9','pfs_return')
 c.label('pfs_return');put(P,0);e('9d415f415e415d415c5d5bc3')
 # Shared FAT-sector update for creation, replacement allocation and reclamation.
 # Separate return path: failures must unwind this helper before public API frames.
 c.label('pfs_set_cluster');e('4531ed')
 c.label('pfs_fat_copies');a('8b0425',P+16);e('01c0c1e809');a('48030425',F+32);e('4c89ea48c1e2064801d04989c74889c7')
 j('e8','aw_read_sector');e('85c0');j('0f84','pfs_set_fail')
 e('be'+struct.pack('<I',VERIFY).hex()+'bf'+struct.pack('<I',SOURCE).hex()+'b940000000f348a5')
 a('8b0425',P+16);e('01c025ff010000');a('8b1425',P+56);e('668990'+struct.pack('<I',SOURCE).hex())
 e('4c89ffbe00020000');j('e8','aw_write_sector');e('85c0');j('0f84','pfs_set_fail')
 e('49ffc54983fd02');j('0f82','pfs_fat_copies');e('b801000000c3')
 c.label('pfs_set_fail');e('31c0c3')
