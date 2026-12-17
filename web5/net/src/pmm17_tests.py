# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Phase0.17 only: current boot integration, ownership and idempotent init."""
import struct
CASES=[]
T=0x5b000

def pmm17_tests(c):
 CASES.clear()
 def e(x,t='PMM0.17 focused test'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'test evidence')
 def load(addr):a('488b0425',addr)
 def record(name,expected=0,baseline=0,delta=0):
  index=len(CASES);assert index<40;CASES.append(name);addr=T+128+index*24
  a('48890425',addr)
  if baseline:
   a('488b1425',baseline)
   if delta:e('4881'+('c2' if delta>0 else 'ea')+struct.pack('<I',abs(delta)).hex())
  else:e('48ba'+struct.pack('<Q',expected&((1<<64)-1)).hex())
  e('4839d00f94c10fb6c9');a('48891425',addr+8);a('890c25',addr+16);a('48010c25',T+16)
 def address(op,n):e('bf'+struct.pack('<I',n).hex());j('e8',op)
 c.label('pmm17_tests');e('5341544155bf00b0050031c0b900020000f348ab')
 e('48b8504d4d31375453544889042500b00500')
 load(0x6120);a('48890425',T+32)
 load(0x6128);a('48890425',T+40)
 j('e8','pmm_alloc');e('4989c4');a('48890425',T+48)
 e('4885c00f95c00fb6c0');record('allocate_current_E820_page',1)
 j('e8','pmm_alloc');e('4989c5');a('48890425',T+56)
 e('4c39e00f95c00fb6c0');record('second_allocation_is_distinct',1)
 e('4c89ef');j('e8','pmm_free');record('free_second_page',1)
 e('4c89ef');j('e8','pmm_reserve');record('reserve_specific_page',1)
 e('4c89ef');j('e8','pmm_reserve');record('reject_duplicate_reservation')
 j('e8','pmm_init');record('reinitialization_is_idempotent',1)
 e('4c89e048c1e80c0fb68000000100');record('first_live_reservation_survives_init',2)
 e('4c89e848c1e80c0fb68000000100');record('specific_reservation_survives_init',2)
 load(0x6120);record('free_count_preserved_across_init',baseline=T+32,delta=-2)
 load(0x6128);record('allocated_count_preserved_across_init',baseline=T+40,delta=2)
 a('0fb60425',0x10100);record('high_kernel_pin_survives_init',6)
 load(0xd020);e('48c1e80c0fb68000000100');record('VMM_table_pin_survives_init',3)
 for name,op,pa in (('reserve_high_kernel_rejected','pmm_reserve',0x100000),('free_high_kernel_rejected','pmm_free',0x100000),('reserve_PCI_inventory_rejected','pmm_reserve',0x59000),('free_PCI_inventory_rejected','pmm_free',0x59000),('reserve_IPC_pool_rejected','pmm_reserve',0x58000)):
  address(op,pa);record(name)
 e('4c89e7');j('e8','pmm_free');record('free_first_page',1)
 e('4c89e7');j('e8','pmm_free');record('double_free_rejected')
 j('e8','pmm_alloc');e('4c39e00f94c00fb6c0');record('released_page_reused',1)
 e('4c89e7');j('e8','pmm_free');record('free_reused_page',1)
 e('4c89ef');j('e8','pmm_free');record('free_specific_reservation',1)
 load(0x6120);record('free_count_restored',baseline=T+32)
 load(0x6128);record('allocated_count_restored',baseline=T+40)
 e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',T+8)
 a('c70425',T+24,struct.pack('<I',1))
 e('415d415c5bc3')
