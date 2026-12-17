# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Native0.30 FAT16 deletion, authorized secondary test volume only."""
import struct
from src.persist import P
from src.fat16 import F,ROOT
from src.ata_write import SOURCE

def delete(c):
 def e(x,t='native FAT16 delete'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'protected deletion state')
 def put(addr,v):a('c70425',addr,struct.pack('<I',v))
 c.label('pfs_delete');e('535541544155415641579cfafc');put(P,1);put(P+4,0);put(P+112,0)
 # Existing loader validates name, BPB, complete chain, size, cycles and both FATs.
 j('e8','fat_load');e('85c0');j('0f85','pfs_delete_loaded')
 a('833c25',F+12,b'\x03');j('0f84','pfs_missing');j('e9','pfs_io_error')
 c.label('pfs_delete_loaded')
 for addr,val in ((F+24,1),(F+32,1),(F+40,64),(F+48,2),(F+64,512),(F+16,16384)):
  a('813c25',addr,struct.pack('<I',val));j('0f85','pfs_format_error')
 # Empty files have no chain. Nonempty chains are preflighted by fat_load.
 put(P+96,0);put(P+100,0);a('48833c25',F+96,b'\x00');j('0f84','pfs_delete_find')
 a('488b0425',F+112);a('48890425',P+96)
 c.label('pfs_delete_find');e('41bc00b0060041bd00020000')
 c.label('pfs_delete_find_loop');e('41803c2400');j('0f84','pfs_missing')
 e('41803c24e5');j('0f84','pfs_delete_find_next')
 e('4c89e6bf80800600b90b000000f3a6');j('0f84','pfs_delete_found')
 c.label('pfs_delete_find_next');e('4983c42041ffcd');j('0f85','pfs_delete_find_loop');j('e9','pfs_missing')
 c.label('pfs_delete_found');e('41f644240b19');j('0f85','pfs_format_error');a('4c892425',P+8)
 # Check other root chains against the victim's visited bitmap before freeing.
 # This root-only writer rejects directories/oversized owners rather than
 # freeing data whose ownership cannot be validated with the existing ABI.
 e('bb00b0060041bc00020000')
 c.label('pfs_delete_owners');e('803b00');j('0f84','pfs_delete_mark')
 a('483b1c25',P+8);j('0f84','pfs_delete_owner_next')
 e('803be5');j('0f84','pfs_delete_owner_next');e('f6430b08');j('0f85','pfs_delete_owner_next')
 e('f6430b10');j('0f85','pfs_format_error');e('8b431c85c0');j('0f84','pfs_delete_owner_next')
 e('3d00000100');j('0f87','pfs_format_error');e('4805ff01000048c1e8094989c6440fb76b1a')
 c.label('pfs_delete_owner_chain');e('4c89ef');j('e8','fat_next');e('3d00000100');j('0f84','pfs_format_error')
 e('4989c74c89e8480fa3042500900600');j('0f82','pfs_format_error')
 e('49ffce');j('0f84','pfs_delete_owner_last');e('4d89fd');j('e9','pfs_delete_owner_chain')
 c.label('pfs_delete_owner_last');e('4981fff8ff0000');j('0f82','pfs_format_error');e('4981ffffff0000');j('0f87','pfs_format_error')
 c.label('pfs_delete_owner_next');e('4883c32041ffcc');j('0f85','pfs_delete_owners')
 c.label('pfs_delete_mark');a('4c8b2425',P+8);e('41c60424e5')
 e('4c89e64881e600feffffbf'+struct.pack('<I',SOURCE).hex()+'b940000000f348a5')
 e('4c89e74881ef00b0060048c1ef09');a('48033c25',F+56);e('be00020000')
 j('e8','aw_write_sector');e('85c0');j('0f84','pfs_io_error')
 put(P+112,1);put(P+56,0);e('4531e4')
 c.label('pfs_delete_free');a('4c3b2425',P+96);j('0f83','pfs_delete_done')
 e('4c89e048d1e00fb78000880600');a('890425',P+16)
 j('e8','pfs_set_cluster');e('85c0');j('0f84','pfs_cleanup_error')
 e('49ffc4');j('e9','pfs_delete_free')
 c.label('pfs_delete_done');put(P+112,2);j('e9','pfs_success')
