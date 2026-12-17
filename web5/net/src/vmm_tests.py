# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Pruebas VMM en CPU invitada. Nunca se accede a una PTE ausente.
RO/NX se verifican por PTE/CR0/EFER; NO se intenta una escritura/ejecucion prohibida.
"""
import struct
from src.vmm import V,BASE,END
T=0xd100
CASE_NAMES=[]

def vmm_boot(c):
    CASE_NAMES.clear()
    def e(x,t):c.emit(x,t)
    def j(op,l):c.ref(op,l,4,op+' '+l,True)
    def a(op,addr,t,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,t)
    def load(addr):a('488b0425',addr,'load qword')
    def arg(va,pa=None,flags=2):
        c.raw(b'\x48\xbf'+struct.pack('<Q',va),'RDI=VA')
        if pa is not None:c.raw(b'\x48\xbe'+struct.pack('<Q',pa),'RSI=PA');e('ba'+struct.pack('<I',flags).hex(),'EDX=flags')
    def record(name,value=0,mode=0):
        ident=len(CASE_NAMES);assert ident<64
        CASE_NAMES.append({'id':ident,'name':name,'comparison':'ne' if mode else 'eq'})
        e('b9'+struct.pack('<I',ident).hex()+'41b8'+struct.pack('<I',mode).hex(),'test id/mode')
        c.raw(b'\x48\xba'+struct.pack('<Q',value),'expected value');j('e8','vmm_record')
    def guard():e('4885c0','check map/alloc result before any access');j('0f84','vmm_test_abort')
    def map_test(name,va,pa,flags=2,success=1):
        arg(va,pa,flags);j('e8','vmm_map');record(name,success)
        if success:guard()
    def unmap(name,va,pa=0):arg(va);j('e8','vmm_unmap');record(name,pa)
    def text(label):c.ref('488d35',label,4,'lea rsi,message',True);j('e8','print_loop')
    c.label('vmm_boot');e('53554154415541564157574152','save registers and VGA cursor')
    j('e8','vmm_init');e('85c0','initialized?');j('0f84','vmm_report')
    j('e8','vmm_run_tests')
    c.label('vmm_report');e('415a5f415f415e415d415c5d5b','restore registers')
    text('vmm_capacity_text');e('b800002000','tested window bytes');j('e8','print_u64');text('vmm_capacity_end')
    text('vmm_results_text');a('8b0425',T+20,'passed');j('e8','print_u64')
    text('vmm_slash');a('8b0425',T+16,'total');j('e8','print_u64');text('vmm_results_end')
    text('vmm_done_text');e('c3','ret')
    c.label('vmm_run_tests')
    e('bf00d1000031c0b900040000f3ab','clear test data 4096 bytes')
    e('48b8564d4d54455354314889042500d10000','magic VMMTEST1')
    a('c70425',T+8,'version 1',struct.pack('<I',1));e('41bb40d10000','test record pointer')
    j('e8','vmm_info');record('info_pointer',V)
    for pa in (0x300000,0x301000):
        arg(pa);j('e8','pmm_reserve');record('reserve_physical_'+hex(pa),1);guard()
    map_test('map_rw_page_above_identity_window',BASE,0x300000)
    e('48b88877665544332211488907','write A through virtual address')
    e('488b07','read A');record('read_written_virtual_page',0x1122334455667788)
    arg(BASE);j('e8','vmm_query');record('translate_page_base_without_pte_flags',0x300000)
    arg(BASE+123);j('e8','vmm_query');record('translate_byte_offset',0x300000+123)
    map_test('reject_duplicate_va',BASE,0x301000,success=0)
    map_test('reject_physical_alias',BASE+4096,0x300000,success=0)
    arg(0x300000);j('e8','pmm_free');record('reject_pmm_free_while_mapped',0)
    for name,va,pa,flags in (
        ('kernel_va',0x8000,0x301000,2),('boot_va',0x1000,0x301000,2),
        ('kernel_pa',BASE+4096,0x8000,2),('firmware_pa',BASE+4096,0xf0000,2),
        ('free_physical_page',BASE+4096,0x302000,2),
        ('user_permission',BASE+4096,0x301000,4),('unknown_permissions',BASE+4096,0x301000,7),
        ('unaligned_va',BASE+1,0x301000,2),('unaligned_pa',BASE+4096,0x301001,2),
        ('noncanonical_va',0x0000800000000000,0x301000,2),('out_of_arena',END,0x301000,2)):
        map_test('reject_'+name,va,pa,flags,success=0)
    # Las dos tablas son reservas del PMM, no paginas que el cliente pueda mapear/liberar.
    for off,name in ((32,'pd'),(40,'pt')):
        a('488b3425',V+off,'RSI=table PA');arg(BASE+4096);e('ba02000000','RW');j('e8','vmm_map');record('reject_mapping_'+name+'_table',0)
        load(V+off);e('4889c7','RDI=table PA');j('e8','pmm_free');record('reject_free_'+name+'_table',0)
    unmap('reject_unmap_protected_kernel',0x8000)
    unmap('unmap_A_keeps_physical_ownership',BASE,0x300000)
    unmap('reject_double_unmap',BASE)
    arg(BASE);j('e8','vmm_query');record('query_absent_without_accessing_it',0)
    # Cambio del mismo VA a otra PA y comprobacion de que la pagina A no fue alterada.
    map_test('reuse_va_with_different_physical_page',BASE,0x301000)
    e('48b81122334455667788488907','write B after remapping same VA')
    map_test('map_original_A_elsewhere',BASE+4096,0x300000)
    e('488b07','read A at new VA');record('tlb_remap_did_not_overwrite_A',0x1122334455667788)
    arg(BASE);e('488b07','read B');record('tlb_remap_reads_B',0x8877665544332211)
    unmap('unmap_B',BASE,0x301000);unmap('unmap_A_alias',BASE+4096,0x300000)
    map_test('map_readonly_supervisor_nx',BASE,0x300000,flags=0)
    e('488b07','read only, never write to RO page');record('read_readonly_page',0x1122334455667788)
    arg(BASE);j('e8','vmm_query');e('4889d083e007','PTE P/RW/US bits');record('readonly_supervisor_bits',1)
    arg(BASE);j('e8','vmm_query');e('4889d048c1e83f','NX bit');record('nx_bit_is_set',1)
    unmap('unmap_readonly',BASE,0x300000)
    for pa in (0x300000,0x301000):
        arg(pa);j('e8','pmm_free');record('free_after_unmap_'+hex(pa),1)
    arg(0x300000);j('e8','pmm_free');record('reject_double_physical_free',0)
    # Llenar la ventana completa con paginas PMM distintas y escribir sus 2 MiB.
    e('4531e4','r12=index')
    c.label('vmm_fill')
    j('e8','pmm_alloc');guard();e('4889c64c89e748c1e70c4881c700000040ba02000000','RSI=PA; RDI=VA; RW')
    j('e8','vmm_map');guard()
    e('48b800000001020304054c01e0b900020000f348ab','fill 512 qwords per mapped page; pattern+index')
    e('41ffc44181fc00020000','++index; cmp 512');j('0f82','vmm_fill')
    e('4c89e0','mapped count');a('48890425',T+32,'full window count');record('map_all_512_pages',512)
    load(V+48);record('mapped_counter_at_capacity',512)
    # Leer toda la ventana; no solo el primer byte de cada pagina.
    e('4531e441be01000000','index=0; success=1')
    c.label('vmm_read_full')
    e('4c89e748c1e70c4881c70000004048b800000001020304054c01e0b900020000f348af','repe scasq over a PRESENT page')
    j('0f84','vmm_full_next');e('4531f6','read mismatch')
    c.label('vmm_full_next');e('41ffc44181fc00020000','next page');j('0f82','vmm_read_full')
    e('4c89f0','all bytes verified');record('read_back_every_qword_in_two_mib',1)
    e('4c89f048c1e015','tested bytes if success');a('48890425',T+40,'store verified bytes')
    # Captura de las PTE realmente usadas, conservando A/D para el comprobador externo.
    a('488b3425',V+40,'source PT');e('bf00f00000b900020000f348a5','snapshot full PT to 0xf000')
    j('e8','pmm_alloc');guard();e('4989c7','r15=extra physical page')
    e('4889c6','RSI=extra PA');arg(END);e('ba02000000','RW');j('e8','vmm_map');record('reject_mapping_past_full_window',0)
    e('4c89fe','RSI=extra PA');arg(BASE);e('ba02000000','RW');j('e8','vmm_map');record('reject_replace_when_window_full',0)
    e('4c89ff','RDI=extra PA');j('e8','pmm_free');record('failed_map_keeps_extra_page_releasable',1)
    e('4531e4','index=0')
    c.label('vmm_empty')
    e('4c89e748c1e70c4881c700000040','RDI=VA')
    j('e8','vmm_unmap');guard();e('4889c7','RDI=unmapped PA');j('e8','pmm_free');guard()
    e('41ffc44181fc00020000','next');j('0f82','vmm_empty')
    load(V+48);record('mapped_zero_after_full_release',0)
    load(0x6128);record('only_two_table_pages_remain_reserved',2)
    arg(BASE);j('e8','vmm_query');record('window_absent_after_release',0)
    a('c70425',T+12,'complete',struct.pack('<I',1));e('c3','ret')
    c.label('vmm_test_abort');a('c70425',T+12,'abort, do not access absent page',struct.pack('<I',2));e('c3','ret')
    c.label('vmm_record')
    e('4839d0410f94c1450fb6c94531c16641890b664589430245894b044989430849895310','host-readable comparison record')
    a('ff0425',T+16,'inc total');e('4585c9','passed?');j('0f84','vmm_record_failed')
    a('ff0425',T+20,'inc passed');j('e9','vmm_record_next')
    c.label('vmm_record_failed');a('480fab0c25',T+24,'failed bit')
    c.label('vmm_record_next');e('4983c318c3','next record; ret')
    for label,value in (
        ('vmm_capacity_text',b'VMM ventana: '),('vmm_capacity_end',b' bytes / paginas 4 KiB\n'),
        ('vmm_results_text',b'VMM pruebas: '),('vmm_slash',b'/'),('vmm_results_end',b' correctas\n'),
        ('vmm_done_text',b'VMM fin.\n')):
        c.label(label);c.raw(value+b'\0',label)
