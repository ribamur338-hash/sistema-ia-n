# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Pruebas nativas de las nuevas funciones PMM, ejecutadas una vez en el arranque.
No acceden al contenido de paginas sin mapeo: solo tocan una pagina si PA < 2 MiB.
La copia de estados agotados es evidencia de prueba, no parte de la API publica.
"""
import struct
from src.pmm import INFO,STATE,CAP,LIMIT
CASE_NAMES=[]
T=0x6300

def pmm_boot(c):
    CASE_NAMES.clear()
    def e(code,text):c.emit(code,text)
    def j(op,label):c.ref(op,label,4,op+' '+label,True)
    def a(op,addr,text,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,text)
    def load(addr):a('488b0425',addr,'mov rax,[%x]'%addr)
    def const(addr,val):a('c70425',addr,'set dword',struct.pack('<I',val))
    def arg(pa):c.raw(b'\x48\xbf'+struct.pack('<Q',pa),'mov rdi, physical address '+hex(pa))
    def record(name,expected=0,mode=0,expected_address=None,expected_reg=None):
        idx=len(CASE_NAMES);assert idx<64
        CASE_NAMES.append({'id':idx,'name':name,'comparison':'ne' if mode else 'eq'})
        e('b9'+struct.pack('<I',idx).hex(),'mov ecx, test id')
        e('41b8'+struct.pack('<I',mode).hex(),'mov r8d, comparison mode')
        if expected_address is not None:a('488b1425',expected_address,'expected from RAM')
        elif expected_reg is not None:e(expected_reg,'mov rdx, expected register')
        else:e('48ba'+struct.pack('<Q',expected).hex(),'mov rdx, expected')
        j('e8','pmm_test_record')
    def text(label):c.ref('488d35',label,4,'lea rsi, [rel '+label+']',True);j('e8','print_loop')
    c.label('pmm_boot')
    e('53554154415541564157574152','save nonvolatile registers and VGA cursor')
    j('e8','pmm_init');e('85c0','test initialized');j('0f84','pmm_boot_report')
    j('e8','pmm_run_tests')
    c.label('pmm_boot_report')
    e('415a5f415f415e415d415c5d5b','restore cursor and nonvolatile registers')
    a('f70425',INFO+12,'test ready',struct.pack('<I',1));j('0f84','pmm_unavailable')
    text('pmm_managed_text');load(INFO+24);e('48c1e00c','managed bytes');j('e8','print_u64')
    text('pmm_pages_text');load(INFO+24);j('e8','print_u64');text('pmm_pages_end')
    text('pmm_checks_text');a('8b0425',T+20,'passed');j('e8','print_u64')
    text('pmm_slash');a('8b0425',T+16,'total');j('e8','print_u64');text('pmm_checks_end')
    j('e9','pmm_ready_text')
    c.label('pmm_unavailable');text('pmm_missing_text')
    c.label('pmm_ready_text');text('pmm_done_text');e('c3','ret')
    c.label('pmm_run_tests')
    e('bf0063000031c0b900020000f3ab','clear test result area, 2048 bytes')
    e('48b8504d4d54455354314889042500630000','magic PMMTEST1')
    const(T+8,1);load(INFO+32);a('48890425',T+32,'initial free pages')
    e('41bb40630000','r11d=first test record')
    j('e8','pmm_query');record('query_structure_address',INFO)
    j('e8','pmm_alloc');e('4989c6','r14=page A');record('allocate_first_page',expected_address=INFO+120)
    j('e8','pmm_alloc');e('4989c7','r15=page B');record('allocate_second_nonzero',0,1)
    record('allocations_distinct',mode=1,expected_reg='4c89f2')
    e('4c89f7','rdi=A');j('e8','pmm_free');record('free_allocated_page',1)
    e('4c89f7','rdi=A');j('e8','pmm_free');record('reject_double_free',0)
    j('e8','pmm_alloc');record('reuse_freed_page',expected_reg='4c89f2')
    e('4c89f7','rdi=A');j('e8','pmm_reserve');record('reject_duplicate_specific_reservation',0)
    e('4c89f7','rdi=A');j('e8','pmm_free');record('free_reused_page',1)
    e('4c89f7','rdi=A');j('e8','pmm_reserve');record('reserve_specific_free_page',1)
    e('4c89f7','rdi=A');j('e8','pmm_reserve');record('reject_second_specific_reservation',0)
    e('4c89f7','rdi=A');j('e8','pmm_free');record('free_specific_reservation',1)
    e('4c89ff','rdi=B');j('e8','pmm_free');record('free_second_page',1)
    for name,pa in (('null',0),('page_tables',0x1000),('e820',0x5000),('hardware',0x6000),('kernel',0x8000),('page_states',0x10000),('test_snapshot',0x50000),('vga',0xb8000),('bios',0xf0000)):
        for api in ('reserve','free'):
            arg(pa);j('e8','pmm_'+api);record('reject_protected_'+name+'_'+api,0)
    for name,pa in (('unaligned',0x100001),('capacity_boundary',LIMIT),('high_address_64bit',0x100000000)):
        for api in ('reserve','free'):
            arg(pa);j('e8','pmm_'+api);record('reject_'+name+'_'+api,0)
    # Encontrar una reserva E820 real por encima del primer MiB (no hardcoded).
    e('4531f6be10500000','r14=0; E820 entries');a('0fb70c25',0x5004,'E820 count')
    c.label('pmm_find_reserved')
    e('837e1001','cmp type,1');j('0f84','pmm_find_reserved_next')
    e('f7461401000000','test enabled');j('0f84','pmm_find_reserved_next')
    e('488b06483d00001000','base>=1 MiB');j('0f82','pmm_find_reserved_next')
    e('483d00000040','base<capacity');j('0f83','pmm_find_reserved_next')
    e('4889c2480356084805ff0f00004825fff0ffff','end=base+length; align base up')
    e('488d98001000004839d3','rbx=aligned base+4096; cmp end');j('0f87','pmm_find_reserved_next')
    e('4989c6','r14=reserved physical page');j('e9','pmm_found_reserved')
    c.label('pmm_find_reserved_next');e('4883c618ffc9','next E820 entry');j('0f85','pmm_find_reserved')
    c.label('pmm_found_reserved');e('4c89f0','rax=reserved page');record('find_real_firmware_reservation_above_1mib',0,1)
    e('4c89f7','rdi=firmware reserved page');j('e8','pmm_reserve');record('reject_e820_reserved_page_reservation',0)
    e('4c89f7','rdi=firmware reserved page');j('e8','pmm_free');record('reject_e820_reserved_page_free',0)
    # Una pagina fisica devuelta se escribe solo cuando esta dentro del mapeo existente.
    j('e8','pmm_alloc');e('4989c6','r14=physical test page')
    e('4885c0','test nonzero');j('0f84','pmm_payload_unmapped')
    e('483d00002000','cmp physical page,2 MiB');j('0f83','pmm_payload_unmapped')
    e('4d8b2e48ba88776655443322114989164c89f0488b00','save original qword; store pattern; read it')
    record('write_read_mapped_allocated_page',0x1122334455667788)
    e('4d892e','restore original qword');j('e9','pmm_payload_done')
    c.label('pmm_payload_unmapped');e('31c0','unverified mapping: fail explicitly')
    # El mismo identificador de comprobacion que la rama normal, no dos registros.
    idx=len(CASE_NAMES)-1
    e('b9'+struct.pack('<I',idx).hex()+'4531c0','same id; equality')
    e('48ba8877665544332211','expected pattern');j('e8','pmm_test_record')
    c.label('pmm_payload_done')
    e('4c89f7','rdi=test page');j('e8','pmm_free');record('free_written_page',1)
    load(INFO+32);record('counts_restored_before_exhaustion',expected_address=T+32)
    # Agotar usando la API real. El limite impide un bucle infinito ante un fallo.
    e('4531e44531ed41be01000000','r12=count; r13=last PA; r14=monotonic flag')
    c.label('pmm_drain')
    j('e8','pmm_alloc');e('4885c0','test allocation');j('0f84','pmm_drained')
    e('4c39e8','cmp PA,last PA');j('0f87','pmm_drain_ordered')
    e('4531f6','monotonic=0')
    c.label('pmm_drain_ordered');e('4989c541ffc4','last PA=rax; ++count')
    e('4181fc00000400','cmp count,capacity');j('0f82','pmm_drain')
    e('4531f6','bound violation -> fail')
    c.label('pmm_drained')
    e('4c89e0','rax=drained count');a('48890425',T+40,'store drained count');record('exhaust_exact_available_count',expected_address=T+32)
    e('4c89f0','rax=monotonic');record('all_drain_allocations_unique_and_ordered',1)
    load(INFO+32);a('48890425',T+48,'free after exhaustion');record('free_zero_on_exhaustion',0)
    load(INFO+40);record('allocated_equals_capacity_on_exhaustion',expected_address=T+32)
    j('e8','pmm_alloc');record('reject_allocation_on_exhaustion',0)
    a('8b0425',INFO+84,'last error');record('exhaustion_error_code',7)
    # Snapshot para contrastar TODOS los estados contra E820 desde el anfitrion.
    e('be00000100bf00000500b900000400f3a4','copy exhausted states 0x10000 -> 0x50000')
    e('41bc000100004531ed','r12=first possible page; r13=failed frees')
    c.label('pmm_restore_loop')
    e('4180bc240000010002','cmp byte [r12+0x10000],ALLOCATED');j('0f85','pmm_restore_next')
    e('4c89e748c1e70c','rdi=index<<12');j('e8','pmm_free')
    e('85c0','test free succeeded');j('0f85','pmm_restore_next')
    e('41ffc5','inc failed frees')
    c.label('pmm_restore_next')
    e('41ffc44181fc00000400','++index; cmp capacity');j('0f82','pmm_restore_loop')
    e('4c89e8','failed frees');record('all_exhausted_pages_released',0)
    load(INFO+32);a('48890425',T+56,'store restored free');record('all_free_counts_restored',expected_address=T+32)
    load(INFO+40);record('allocated_zero_after_restore',0)
    j('e8','pmm_alloc');record('reuse_after_exhaustion',expected_address=INFO+120)
    e('4889c7','rdi=allocation');j('e8','pmm_free');record('release_after_exhaustion',1)
    const(T+12,1);e('c3','ret')
    # Record ABI: u16 id, u16 comparison, u32 pass, u64 actual, u64 expected.
    c.label('pmm_test_record')
    e('4839d0410f94c1450fb6c94531c1','r9d=(rax==rdx) XOR comparison')
    e('6641890b664589430245894b044989430849895310','store test entry')
    a('ff0425',T+16,'inc total')
    e('4585c9','test passed');j('0f84','pmm_test_failed')
    a('ff0425',T+20,'inc passed');j('e9','pmm_test_next')
    c.label('pmm_test_failed');a('480fab0c25',T+24,'bts failed mask,rcx')
    c.label('pmm_test_next');e('4983c318c3','advance record pointer; ret')
    for label,value in (
        ('pmm_managed_text',b'PMM administrable: '),('pmm_pages_text',b' bytes ('),
        ('pmm_pages_end',b' paginas de 4 KiB)\n'),('pmm_checks_text',b'PMM pruebas: '),
        ('pmm_slash',b'/'),('pmm_checks_end',b' correctas\n'),
        ('pmm_missing_text',b'PMM no disponible: E820/metadatos no validos\n'),
        ('pmm_done_text',b'Memoria lista.\n')):
        c.label(label);c.raw(value+b'\0',label)
