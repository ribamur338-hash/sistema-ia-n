# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Solo aislamiento: accesos autorizados, compartidos y violaciones reales CPL3."""
import struct
CASES=[]
def isolation_tests(c):
    CASES.clear()
    def e(x,t='native test instruction'):c.emit(x,t)
    def j(op,l):c.ref(op,l,4,op+' '+l,True)
    def a(op,addr,t='',tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,t)
    def load(addr):a('488b0425',addr,'observed qword')
    def record(name,expected=0,baseline=False):
        i=len(CASES);assert i<42;CASES.append(name);addr=0xeb00+i*24
        a('48890425',addr,'actual')
        if baseline:load(0xea20);e('4889c2');a('488b0425',addr)
        else:e('48ba'+struct.pack('<Q',expected).hex(),'expected')
        a('48891425',addr+8);e('4839d00f94c10fb6c9');a('890c25',addr+16);a('48010c25',0xea10)
    def submit(i,token,payload):
        e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',token).hex()+'ba'+struct.pack('<I',payload).hex());j('e8','services_submit')
    def run():j('e8','services_run_one')
    def grant(i,p):e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',p).hex());j('e8','isolation_grant')
    def patch(i,code):
        load(0xe420+i*64);e('4889c7','code page alias, supervisor only')
        raw=bytes.fromhex(code).ljust(16,b'\x90');assert len(raw)==16
        for off in (0,8):
            e('48b8'+raw[off:off+8].hex());e('488907' if off==0 else '48894708','test-only code injection before CPL3 entry')
    def attack(name,code,token):
        submit(0,token,1);submit(0,token+1,7);run();patch(0,code);run();record(name)
    c.label('isolation_tests')
    e('bf00ea000031c0b9c0000000f348ab','clear EA00..F000 test metadata only')
    e('48b849534f39544553544889042500ea0000','ISO9TEST')
    load(0x6120);a('48890425',0xea20,'baseline free frames')
    grant(0,2);record('explicit_shared_rw_grant',1)
    grant(1,1);record('explicit_shared_ro_grant',1)
    load(0xe338);a('48890425',0xeab0,'shared PA evidence');e('4889c7');j('e8','pmm_free');record('shared_page_pinned_against_free')
    submit(0,10,7);submit(0,11,777);run();record('authorized_module_executes_ring3',1)
    patch(0,'b800500080488930c3');run();load(0xe338);e('488b00');record('shared_rw_access',777)
    submit(1,12,3);submit(1,13,0);run();patch(1,'b800500080488b0048898780000000c3');run();load(0xc170);record('shared_ro_read',777)
    submit(1,14,1);submit(1,15,9);run();patch(1,'b800500080488930c3');run();record('shared_ro_write_contained')
    load(0xe338);e('488b00');record('shared_content_unchanged_after_fault',777)
    submit(0,20,5);submit(1,21,55);submit(0,22,9);submit(1,23,2);run();run()
    load(0xe400);a('483b0425',0xe440,'distinct roots');e('0f95c00fb6c0');record('distinct_cr3_for_two_live_instances',1)
    for mid in (0,1):
        for n in range(6):
            load(0xe400+mid*64+n*8);a('48890425',0xea40+mid*56+n*8,'save allocated frame PA')
        load(0xc110+mid*64);a('48890425',0xea40+mid*56+48,'context PA')
        for n in range(4):
            load(0xe400+mid*64+n*8);e('4889c6bf'+struct.pack('<I',0x50000+mid*0x4000+n*4096).hex()+'b900020000f348a5','snapshot 4 live page-table levels')
    load(0xe420);e('4889c7c607b8','patch module0: MOV EAX,foreign PA')
    load(0xc150);e('0580000000894701c74705488930c3','foreign context+128; store RSI; RET')
    run();record('foreign_module_write_contained')
    load(0xc150);e('488b8080000000');record('victim_context_intact',55)
    run();load(0xc170);record('victim_continues_after_attacker_terminated',53)
    attack('kernel_write_contained','b800c00000488930c3',30)
    load(0xc000);record('kernel_manager_signature_intact',int.from_bytes(b'SYSAISVC','little'))
    attack('kernel_read_contained','b800800000488b00c3',32)
    submit(0,34,1);submit(0,35,2);run()
    load(0xe420);e('4889c7c607b8');load(0xe400);e('894701c74705488930c3','attempt to write own private PML4')
    run();record('page_table_write_contained')
    attack('user_code_write_contained','b800000080488930c3',36)
    attack('nx_data_execution_contained','b800100080ffe0',38)
    attack('user_stack_guard_write_contained','b800200080488930c3',40)
    submit(0,42,1);submit(0,43,2);run();grant(0,0);record('live_mapping_revoked_explicitly',1)
    patch(0,'b800500080488b00c3');run();record('revoked_shared_access_contained')
    attack('privileged_cr3_change_contained','31c00f22d8c3',46)
    grant(1,0);record('last_grant_releases_shared_page',1)
    submit(2,44,99);run();record('healthy_service_runs_after_all_faults',1)
    load(0xe350);record('ten_real_module_faults_recorded',10)
    load(0xc020);record('no_jobs_left')
    load(0xc028);record('no_resident_instances')
    load(0xc060);record('no_dynamic_isolation_pages_left')
    load(0x6120);record('free_memory_restored',baseline=True)
    e('0f20d8');record('kernel_cr3_restored',0x1000)
    e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',0xea08)
    e('b801000000');a('48890425',0xea18,'done')
    e('bf00870b0041ba00870b00c3','reset safe cursor row11; ret')
