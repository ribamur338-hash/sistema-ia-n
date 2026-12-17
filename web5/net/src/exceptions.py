# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""IDT nativa: excepciones CPU 0..31, interrupt gates DPL0. IRQ0 instalado por scheduler; otros IRQ enmascarados.
Fallos del nucleo se registran y detienen. Fallos de un modulo activo en CPL3
se entregan a isolation_fault para terminar solo su instancia.
DF usa IST1 por hardware; las otras excepciones conservan su pila de diagnostico.
"""
import struct
IDT=0x90000
IDTR=0xe180
RECORD=0xe200
GUARD=0xe280
PANIC_TOP=0x98000
ERROR_VECTORS={8,10,11,12,13,14,17,21,29,30}

def exceptions(c):
    def e(x,t='exception diagnostic'):c.emit(x,t)
    def j(op,l):c.ref(op,l,4,op+' '+l,True)
    def a(op,addr,t,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,t)
    def const(addr,value):a('c70425',addr,'store dword',struct.pack('<I',value))
    def load(addr):a('488b0425',addr,'load recorded qword')
    def text(label):c.ref('488d35',label,4,'lea rsi,diagnostic',True);j('e8','print_loop')
    def rawdebug(value):
        for byte in value:e('b0%02xe6e9'%byte,'diagnostic E9 byte')
    c.label('exceptions_init')
    e('fa','cli; no device interrupts')
    e('bf00e2000031c0b910000000f348ab','clear 128-byte exception record')
    e('48b853595341494558434889042500e20000','magic SYSAIEXC')
    const(RECORD+8,0x00800001);const(GUARD,0)
    # IDT y pila de emergencia no deben pisar firmware/EBDA.
    a('66833c25',0x5006,'E820 complete?',b'\x01');j('0f85','idt_init_failed')
    a('0fb70c25',0x5004,'E820 count');e('85c9','nonempty?');j('0f84','idt_init_failed')
    e('81f980000000','count<=128');j('0f87','idt_init_failed')
    e('be10500000','E820 entries')
    c.label('idt_check_memory')
    e('837e1001','type 1');j('0f85','idt_memory_next')
    e('f7461401000000','enabled');j('0f84','idt_memory_next')
    e('48813e00000900','base<=0x90000');j('0f87','idt_memory_next')
    e('488b0648034608','base+length');j('0f82','idt_memory_next')
    e('483d00f00900','end>=0x9F000 including IST2/NMI-MC emergency stack');j('0f83','idt_memory_ready')
    c.label('idt_memory_next');e('4883c618ffc9','next');j('0f85','idt_check_memory')
    j('e9','idt_init_failed')
    c.label('idt_memory_ready');j('e8','tss_init')
    e('bf0000090031c0b900020000f348ab','zero full 4096-byte IDT')
    c.ref('488d35','isr_addresses',4,'RSI=handler addresses',True)
    e('bf00000900b920000000','RDI=IDT; ECX=32 CPU gates')
    c.label('idt_gate_loop')
    e('48ad66890766c74702180066c74704008e','handler offset low; selector 0x18; IST0; P/DPL0/interrupt gate')
    e('48c1e8106689470648c1e810894708','offset middle/high; reserved already zero')
    e('4883c710ffc9','next 16-byte gate');j('0f85','idt_gate_loop')
    a('c60425',IDT+8*16+4,'DF exclusively uses IST1',b'\x01')
    for vector in (2,18):a('c60425',IDT+vector*16+4,'NMI/MC use IST2 across SYSCALL stack transitions',b'\x02')
    a('66c70425',IDTR,'IDTR limit',struct.pack('<H',4095))
    e('b800000900','IDT base');a('48890425',IDTR+2,'IDTR base')
    a('0f011c25',IDTR,'lidt [IDTR]')
    j('e8','stack_guards_init')
    const(RECORD+28,1);const(RECORD+88,IDT);const(RECORD+96,4095);e('c3','ret; IDT active')
    c.label('idt_init_failed');rawdebug(b'IDT ERROR: memoria de firmware no valida\n')
    c.label('idt_failure_halt');e('faf4','cli; hlt');j('e9','idt_failure_halt')
    # Cada stub normaliza [vector,error,RIP,CS,RFLAGS] en la pila.
    for vector in range(32):
        c.label('isr_'+str(vector))
        if vector not in ERROR_VECTORS:e('6a00','synthetic error=0; CPU did not push an error')
        e('6a%02x'%vector,'push vector '+str(vector));j('e9','exception_common')
    c.label('exception_common');e('fafc','cli; cld')
    e('f644241803','fault originated in ring3?');j('0f84','exception_kernel_path')
    a('833c25',0xe300,'active isolated module?',b'\x01');j('0f85','exception_kernel_path')
    for vector in (2,8,18):
        e('833c24%02x'%vector,'system critical exception?');j('0f84','exception_kernel_path')
    j('e9','isolation_fault')
    c.label('exception_kernel_path')
    a('833c25',GUARD,'nested exception?',b'\x00');j('0f85','exception_nested')
    const(GUARD,1)
    e('4889e60f20d04989c1','RSI=normalized frame; R9=CR2 before diagnostics')
    const(RECORD+12,1);a('ff0425',RECORD+16,'increment exception count')
    e('8b0e','ECX=vector');a('890c25',RECORD+20,'record vector')
    mask=sum(1<<n for n in ERROR_VECTORS)
    e('b8'+struct.pack('<I',mask).hex()+'0fa3c80f92c00fb6c0','has CPU error from vector mask')
    a('890425',RECORD+24,'record has_error')
    for offset,source in ((32,8),(40,16),(48,24),(56,32)):
        e('488b46%02x'%source,'load normalized interrupt frame');a('48890425',RECORD+offset,'store exception field')
    e('31c083f90e','CR2 only for PF');j('0f85','exception_cr2_ready')
    e('4c89c8','RAX=captured CR2')
    c.label('exception_cr2_ready');a('48890425',RECORD+64,'record CR2')
    a('48893425',RECORD+72,'record original normalized frame address')
    e('488b4628','CPU interrupted RSP');a('48890425',RECORD+104,'record interrupted RSP')
    e('4c89c8','captured CR2, including DF delivery fault');a('48890425',RECORD+112,'observed CR2')
    e('31c0660f00c8','STR AX');a('48890425',RECORD+120,'record real TR selector')
    e('83f908','DF must stay on hardware IST1');j('0f84','exception_stack_ready')
    e('bc00800900','switch ordinary faults to software diagnostic stack')
    c.label('exception_stack_ready')
    a('48892425',RECORD+80,'record diagnostic stack top')
    # Consola acotada: filas 16..24; no depende del cursor interrumpido.
    e('bf008a0b00b9d002000066b82007f366ab','clear nine diagnostic rows')
    e('bf008a0b0041ba008a0b00','reset VGA cursor to row 16')
    a('8b0425',RECORD+20,'vector for diagnostic')
    e('83f800','DE?');j('0f84','exception_name_de')
    e('83f80b','NP?');j('0f84','exception_name_np')
    e('83f808','DF?');j('0f84','exception_name_df')
    e('83f80e','PF?');j('0f84','exception_name_pf')
    e('83f80d','GP?');j('0f84','exception_name_gp')
    e('83f806','UD?');j('0f84','exception_name_ud')
    text('exception_other_text');j('e9','exception_fields')
    c.label('exception_name_de');text('exception_de_text');j('e9','exception_fields')
    c.label('exception_name_np');text('exception_np_text');j('e9','exception_fields')
    c.label('exception_name_pf');text('exception_pf_text');j('e9','exception_fields')
    c.label('exception_name_gp');text('exception_gp_text');j('e9','exception_fields')
    c.label('exception_name_ud');text('exception_ud_text');j('e9','exception_fields')
    c.label('exception_name_df');text('exception_df_text')
    c.label('exception_fields')
    text('exception_vector_text');load(RECORD+20);e('89c0','vector uint32');j('e8','exception_print_hex')
    text('exception_rip_text');load(RECORD+40);j('e8','exception_print_hex')
    a('833c25',RECORD+24,'CPU error exists?',b'\x00');j('0f84','exception_no_error')
    text('exception_error_text');load(RECORD+32);j('e8','exception_print_hex');j('e9','exception_maybe_cr2')
    c.label('exception_no_error');text('exception_no_error_text')
    c.label('exception_maybe_cr2')
    a('833c25',RECORD+20,'PF?',b'\x0e');j('0f85','exception_finish')
    text('exception_cr2_text');load(RECORD+64);j('e8','exception_print_hex');j('e8','pf_diagnose')
    c.label('exception_finish');text('exception_stop_text')
    const(RECORD+12,2);text('exception_halt_text')
    e('fa','cli')
    c.label('exception_halt');e('f4','hlt; never return to faulting code');j('e9','exception_halt')
    c.label('exception_nested');const(RECORD+12,3);rawdebug(b'PANIC ANIDADO\n')
    c.label('exception_nested_halt');e('faf4','cli; hlt');j('e9','exception_nested_halt')
    c.label('exception_print_hex')
    e('4883ec2066c704243078c644241200488d742411b910000000','buffer 0x + 16 hex digits')
    c.label('exception_hex_loop')
    e('4889c283e20f80c23080fa39','digit nibble+ASCII zero')
    j('0f86','exception_hex_digit')
    e('80c207','A..F')
    c.label('exception_hex_digit')
    e('881648ffce48c1e804ffc9','store digit; shift value');j('0f85','exception_hex_loop')
    e('4889e6','RSI=hex string');j('e8','print_loop');e('4883c420c3','restore stack; ret')
    c.label('exception_user_diagnose')
    e('5341544889f30f20d04989c4','preserve RBX/R12; RBX=trusted normalized CPU frame, R12=CR2')
    text('exception_vector_text');e('8b03');j('e8','exception_print_hex')
    text('exception_rip_text');e('488b4310');j('e8','exception_print_hex')
    e('8b0bb8'+struct.pack('<I',sum(1<<n for n in ERROR_VECTORS)).hex()+'0fa3c8','error-code presence follows architectural vector mask')
    j('0f83','exception_user_no_error')
    text('exception_error_text');e('488b4308');j('e8','exception_print_hex');j('e9','exception_user_address')
    c.label('exception_user_no_error');text('exception_no_error_text')
    c.label('exception_user_address');e('833b0e');j('0f85','exception_user_end')
    text('exception_cr2_text');e('4c89e0');j('e8','exception_print_hex')
    c.label('exception_user_end');text('exception_line_end');e('415c5bc3')
    c.label('pf_diagnose')
    text('pf_details')
    for bit,zero,one in ((0,'pf_absent','pf_protection'),(1,'pf_read','pf_write'),(2,'pf_supervisor','pf_user'),(3,'pf_reserved0','pf_reserved1'),(4,'pf_fetch0','pf_fetch1')):
        load(RECORD+32);e('a9'+struct.pack('<I',1<<bit).hex(),'test PF error bit')
        j('0f85','pf_bit_one_'+str(bit));text(zero);j('e9','pf_bit_done_'+str(bit))
        c.label('pf_bit_one_'+str(bit));text(one);c.label('pf_bit_done_'+str(bit))
    load(RECORD+64);e('482500f0ffff','page-align CR2')
    e('483d00800900','IST1 guard?');j('0f84','pf_guard_ist')
    e('483d00300900','diagnostic stack guard?');j('0f84','pf_guard_panic')
    text('pf_no_guard');j('e9','pf_guard_done')
    c.label('pf_guard_ist');text('pf_ist_guard');j('e9','pf_guard_done')
    c.label('pf_guard_panic');text('pf_panic_guard')
    c.label('pf_guard_done');text('pf_rsp');load(RECORD+104);j('e8','exception_print_hex');e('c3','ret')
    # Selector de una imagen de prueba; la imagen normal contiene 0.
    c.label('exception_test_dispatch')
    c.ref('0fb605','exception_test_mode',4,'read build-time test byte',True)
    e('83f80f','IST1 guard test?');j('0f84','exception_test_guard_setup')
    e('83f810','RO protection test?');j('0f84','exception_test_ro_setup')
    e('83f811','panic guard stack overflow?');j('0f84','exception_test_stackdf_setup')
    e('83f808','DF test?');j('0f84','exception_test_df_setup')
    e('83f80e','PF test?');j('0f84','exception_test_pf_setup')
    e('83f80d','GP test?');j('0f84','exception_test_gp_setup')
    e('83f806','UD test?');j('0f84','exception_trigger_ud')
    e('c3','normal: no fault injection')
    c.label('exception_test_guard_setup');e('b800800900','IST1 lower guard VA')
    c.label('exception_trigger_guard');e('c60001','write to absent guard, PF error 2');j('e9','exception_unexpected_return')
    c.label('exception_test_ro_setup')
    a('48832425',0x4000+0x9c*8,'clear RW on unused test page',b'\xfd')
    e('b800c009000f01380f20c00d000001000f22c0b800c00900','invalidate test VA; CR0.WP=1; target RO')
    c.label('exception_trigger_ro');e('c60001','supervisor write RO, PF error 3');j('e9','exception_unexpected_return')
    c.label('exception_test_stackdf_setup');e('bc00400900','stack at bottom of diagnostic stack')
    c.label('exception_trigger_stackdf');e('50','push enters 0x93ff8 guard; failed PF delivery becomes DF');j('e9','exception_unexpected_return')
    c.label('exception_test_df_setup')
    e('bc00100040b800000040','RSP=unmapped 0x40001000; RAX=unmapped 0x40000000')
    c.label('exception_trigger_df');e('488b00','real PF; delivery on absent stack raises second PF then DF')
    j('e9','exception_unexpected_return')
    c.label('exception_test_pf_setup');e('b800000040','unmapped VA, before VMM initialization')
    c.label('exception_trigger_pf');e('488b00','read absent page, real PF')
    j('e9','exception_unexpected_return')
    c.label('exception_test_gp_setup');e('66b82000','system TSS selector 0x20 invalid for DS')
    c.label('exception_trigger_gp');e('8ed8','load DS with invalid selector, real GP(0x20)')
    j('e9','exception_unexpected_return')
    c.label('exception_trigger_ud');e('0f0b','UD2, real invalid-opcode exception')
    c.label('exception_unexpected_return');e('faf4','unexpected continuation: stop');j('e9','exception_unexpected_return')
    c.label('exceptions_ready');text('exceptions_ready_text');e('c3','ret')
    c.label('exception_test_mode');c.raw(b'\0','normal image: no intentional exception')
    c.label('isr_addresses')
    for vector in range(32):c.ref('','isr_'+str(vector),8,'64-bit ISR address')
    for label,value in (
        ('exception_vector_text',b' VECTOR: '),('exception_line_end',b'\n'),
        ('exception_de_text',b'EXCEPCION #DE (division)'),('exception_np_text',b'EXCEPCION #NP (segmento no presente)'),
        ('exception_df_text',b'EXCEPCION #DF (doble fallo, IST1)'),
        ('exception_pf_text',b'EXCEPCION #PF (fallo de pagina)'),
        ('exception_gp_text',b'EXCEPCION #GP (proteccion general)'),
        ('exception_ud_text',b'EXCEPCION #UD (instruccion invalida)'),
        ('exception_other_text',b'EXCEPCION CPU critica'),
        ('exception_rip_text',b'\nRIP: '),('exception_error_text',b'\nERROR: '),
        ('exception_no_error_text',b'\nERROR: no aplica (sin codigo CPU)'),
        ('exception_cr2_text',b'\nCR2: '),
        ('pf_details',b'\nPF: '),('pf_absent',b'ausente '),('pf_protection',b'proteccion '),
        ('pf_read',b'lectura '),('pf_write',b'escritura '),('pf_supervisor',b'supervisor '),('pf_user',b'usuario '),
        ('pf_reserved0',b'RSVD=0 '),('pf_reserved1',b'RSVD=1 '),('pf_fetch0',b'FETCH=0'),('pf_fetch1',b'FETCH=1'),
        ('pf_no_guard',b'\nGUARDA: ninguna'),('pf_ist_guard',b'\nGUARDA: IST1'),('pf_panic_guard',b'\nGUARDA: diagnostico'),('pf_rsp',b'\nRSP previo: '),
        ('exception_stop_text',b'\nNUCLEO DETENIDO. Sin reanudar.\n'),
        ('exception_halt_text',b'PANIC HALT\n'),
        ('exceptions_ready_text',b'Excepciones listas.\n')):
        c.label(label);c.raw(value+b'\0',label)
