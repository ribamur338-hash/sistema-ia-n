# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""0.24 native BPB parser tests on a copied real boot sector; never writes disk."""
import struct
from src.fat16 import F,BPB,SAVE,RESTORE
T=0x63000
CASES=[]
def fat_tests(c):
 CASES.clear()
 def e(x,t='FAT0.24 focused test'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'FAT test evidence')
 def load(addr):a('488b0425',addr)
 def record(name,expected=0):
  i=len(CASES);assert i<48;CASES.append(name);addr=T+128+i*24;a('48890425',addr)
  e('48ba'+struct.pack('<Q',expected).hex()+'4839d00f94c10fb6c9');a('48891425',addr+8);a('890c25',addr+16);a('48010c25',T+16)
 def restore():e('be00380600bf00820600b940000000f348a5')
 c.label('fat_tests');e(SAVE+'bf0030060031c0b900020000f348ab48b846415432345453544889042500300600')
 j('e8','fat_mount');record('mount_real_FAT16_volume',1)
 load(F+88);record('derived_cluster_count',16223)
 load(F+56);record('derived_root_start',129)
 load(F+80);record('derived_data_start',161)
 e('be00820600bf00380600b940000000f348a5')
 a('8b0425',0x62020);a('48890425',T+32)
 specs=[('signature',510,2,0),('bytes_per_sector',11,2,4096),('cluster_zero',13,1,0),('cluster_non_power_two',13,1,3),('cluster_unsupported',13,1,128),('reserved_zero',14,2,0),('FAT_count_zero',16,1,0),('FAT_count_three',16,1,3),('root_zero',17,2,0),('root_too_large',17,2,528),('root_unaligned',17,2,17),('FAT_size_zero',22,2,0),('FAT_capacity_too_small',22,2,1),('volume_beyond_disk',19,2,65535),('hidden_sectors_nonzero',28,4,1),('conflicting_total_fields',32,4,0xffffffff),('FAT12_cluster_count',19,2,4096),('regions_exceed_volume',14,2,16384),('invalid_jump',0,1,0)]
 for name,off,width,value in specs:
  restore();a({1:'c60425',2:'66c70425',4:'c70425'}[width],BPB+off,value.to_bytes(width,'little'))
  j('e8','fat_validate_bpb');record('reject_'+name)
 a('8b0425',0x62020);a('482b0425',T+32);record('invalid_BPB_parser_issues_no_disk_IO')
 restore();j('e8','fat_mount');record('mount_after_rejections',1)
 e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',T+8);e('b801000000');a('48890425',T+24);e(RESTORE)
