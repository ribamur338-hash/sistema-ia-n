# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""New phase only: real PIT preemption of an endless CPL3 loop, resume, fault, cancel."""
import struct
CASES=[]
SEED=0x123456789abcdef0

def loop_image():
    b=bytearray(bytes.fromhex('48ff879000000048bb')+struct.pack('<Q',SEED)+bytes.fromhex('49bc')+struct.pack('<Q',SEED)+bytes.fromhex('66480f6ec3'))
    loop=len(b);b+=bytes.fromhex('49ffc04c89878000000066480f7ec04839d8')
    b+=b'\x0f\x85';one=len(b);b+=bytes(4)
    b+=bytes.fromhex('4939dc0f85');two=len(b);b+=bytes(4)
    b+=b'\xe9';at=len(b);b+=struct.pack('<i',loop-(at+4))
    fail=len(b);b+=bytes.fromhex('0f0b')
    b[one:one+4]=struct.pack('<i',fail-(one+4));b[two:two+4]=struct.pack('<i',fail-(two+4))
    return bytes(b)

def scheduler_tests(c):
    CASES.clear()
    def e(x,t='new preemption test'):c.emit(x,t)
    def j(op,l):c.ref(op,l,4,op+' '+l,True)
    def a(op,addr,t='',tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,t)
    def load(addr):a('488b0425',addr)
    def record(name,expected=0,baseline=False):
        i=len(CASES);assert i<40;CASES.append(name);addr=0xc800+i*24
        a('48890425',addr)
        if baseline:load(0xc620);e('4889c2');a('488b0425',addr)
        else:e('48ba'+struct.pack('<Q',expected).hex())
        a('48891425',addr+8);e('4839d00f94c10fb6c9');a('890c25',addr+16);a('48010c25',0xc610)
    def submit(i,t,p):
        e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',t).hex()+'ba'+struct.pack('<I',p).hex());j('e8','services_submit')
    def run():j('e8','services_run_one')
    def pump(budget):e('bf'+struct.pack('<I',budget).hex());j('e8','scheduler_run')
    def write_rdi(raw):
        raw=raw.ljust((len(raw)+7)//8*8,b'\x90')
        for n in range(0,len(raw),8):
            e('48b8'+raw[n:n+8].hex());e('488907' if n==0 else '488947%02x'%n)
    def catalog(i,code):
        c.ref('bf','service_images',4,'trusted fixture catalog');e('4883c7%02x'%(i*16));write_rdi(bytes.fromhex(code).ljust(16,b'\x90'))
    def snapshot(dest):
        load(0xe430);e('4889c6bf'+struct.pack('<I',dest).hex()+'b900020000f348a5')
    c.label('scheduler_tests')
    e('bf00c6000031c0b9c0000000f348ab','clear only C600..CC00 evidence')
    e('48b850524531305453544889042500c60000','PRE10TST')
    load(0x6120);a('48890425',0xc620)
    submit(0,1,1);submit(0,2,2)
    run();record('finite_bootstrap_completes',1)
    load(0xe420);e('4889c7');write_rdi(loop_image())
    catalog(1,'31db4531e4660fefc089b780000000c3')
    submit(1,3,77)
    run();record('infinite_loop_preempted_by_timer',2)
    load(0xc028);record('paused_module_stays_resident',1)
    snapshot(0x50000)
    load(0xc110);e('488b8080000000');a('48890425',0xc628)
    load(0xc500);a('48890425',0xc650,'first hardware tick count')
    for n in range(7):
        load(0xe400+n*8);a('48890425',0xc680+n*8,'live owned frames')
    load(0xc110);a('48890425',0xc6b8,'owned user data frame')
    pump(4);record('bounded_scheduler_runs_four_dispatches',4)
    load(0xc170);record('other_module_finishes_while_loop_pending',77)
    load(0xc128);record('loop_not_falsely_marked_completed',1)
    load(0xc108);record('loop_still_pending_not_lost',1)
    load(0xc110);e('488b8090000000');record('resumes_dont_restart_entry',1)
    load(0xc110);e('488b8080000000');a('48890425',0xc630)
    a('483b0425',0xc628);e('0f97c00fb6c0');record('saved_progress_increases_after_resume',1)
    snapshot(0x51000)
    load(0xe418);e('4889c6bf00200500b900020000f348a5','snapshot authorized user PT')
    load(0xc110);e('4889c6bf00300500b900020000f348a5','snapshot user data before cancel')
    catalog(1,'4831b780000000c3')
    catalog(2,'b800c00000488930c3')
    submit(2,4,99);pump(3);record('scheduler_continues_after_isolated_fault',3)
    load(0xe350);record('one_fault_from_malicious_neighbor',1)
    load(0xc110);e('488b8090000000');record('survivor_not_restarted_after_neighbor_fault',1)
    e('31ff');j('e8','scheduler_cancel');record('kernel_cancels_paused_infinite_instance',1)
    catalog(2,'48ff8780000000c3')
    submit(3,5,88);pump(2);record('healthy_job_executes_after_cancel',1)
    load(0xc1f0);record('healthy_job_result',88)
    load(0xc020);record('all_pending_work_removed')
    load(0xc028);record('all_optional_instances_unloaded')
    load(0xc060);record('all_context_and_page_table_frames_freed')
    load(0x6120);record('free_ram_restored',baseline=True)
    load(0xc538);record('timer_disarmed_at_idle')
    load(0xc528);record('no_kernel_preemptions')
    load(0xc518);e('4883f8020f93c00fb6c0');record('at_least_two_context_resumptions',1)
    load(0xc508);e('4883f8020f93c00fb6c0');record('at_least_two_real_timer_preemptions',1)
    e('0f20d8');record('kernel_cr3_restored',0x1000)
    e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',0xc608)
    e('b801000000');a('48890425',0xc618)
    e('bf00870b0041ba00870b00c3')
