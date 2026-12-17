# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only0.20: true user SYSCALL/SYSRET, policy, exit, preemption, unsafe return rejection."""
import struct
CASES=[]
USER_CASES=[]
T=0x5f000

def fixtures():
 USER_CASES.clear();b=bytearray()
 def imm(op,x):
  b.extend(bytes.fromhex(op)+struct.pack('<Q',x&((1<<64)-1)))
 def store(offset):b.extend(bytes.fromhex('41ba')+struct.pack('<I',0x80001000+offset)+bytes.fromhex('498902'))
 def call(name,n,arg=0,extra=0,expected=0):
  imm('48b8',n);imm('48bf',arg);imm('48be',extra);imm('48ba',0);b.extend(bytes.fromhex('0f05'))
  USER_CASES.append(dict(name=name,expected=expected&((1<<64)-1),return_rip=0x80000000+len(b)));store(0x100+(len(USER_CASES)-1)*8)
 for op,x in (('48bb',0x1122334455667788),('49bc',0x2233445566778899),('49bf',0x33445566778899aa),('49b8',0x445566778899aabb)):imm(op,x)
 call('get_version',0,expected=0x1400)
 for code,offset in (('31c08cc8',0x180),('31c08cd0',0x188),('4889e0',0x198),('4889d8',0x1a0),('4c89e0',0x1a8),('4c89f8',0x1b0),('4c89c0',0x1b8),('4889c8',0x1c0)):
  b.extend(bytes.fromhex(code));store(offset)
 call('invalid_version_ABI_argument',0,1,expected=-22)
 call('pointer_as_scalar_rejected_without_dereference',0,0x100000,expected=-22)
 call('reserved_argument_rejected',0,extra=1,expected=-22)
 call('unknown_number',99,expected=-38)
 call('exit_status_out_of_range',1,256,expected=-22)
 call('exit_reserved_argument',1,7,1,expected=-22)
 b.extend(bytes.fromhex('fd'));call('DF_safe_version',0,expected=0x1400);b.extend(bytes.fromhex('9c58'));store(0x190);b.extend(bytes.fromhex('fc'))
 b.extend(bytes.fromhex('b801000000'));store(0xa0)
 loop=len(b);b.extend(bytes.fromhex('31c031ff31f631d20f0541ba8010008049ff02'));b.extend(b'\xe9'+struct.pack('<i',loop-len(b)-5))
 def terminating(denied,status):
  expected=-1 if denied else 0x1400
  return bytes.fromhex('31c031ff31f631d20f05483d')+struct.pack('<i',expected)+bytes.fromhex('bf63000000ba')+struct.pack('<I',status)+bytes.fromhex('0f44fa31d2b8010000000f050f0b')
 bad_stack=bytes.fromhex('31c031ff31f631d248bc')+struct.pack('<Q',0x0000800000000000)+bytes.fromhex('0f050f0b')
 bad_rip=bytearray(bytes.fromhex('31c031ff31f631d2'));bad_rip.extend(b'\xe9'+struct.pack('<i',4094-len(bad_rip)-5));bad_rip.extend(b'\x90'*(4094-len(bad_rip)));bad_rip.extend(bytes.fromhex('0f05'))
 return [bytes(b),terminating(True,7),terminating(False,42),bad_stack,bytes(bad_rip)]

def fastcall_tests(c):
 CASES.clear();images=fixtures()
 def e(x,t='fastcall0.20 integration'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'test evidence')
 def load(addr):a('488b0425',addr)
 def record(name,expected=0,baseline=False):
  i=len(CASES);assert i<40;CASES.append(name);addr=T+128+i*24;a('48890425',addr)
  if baseline:a('488b1425',T+32)
  else:e('48ba'+struct.pack('<Q',expected&((1<<64)-1)).hex())
  e('4839d00f94c10fb6c9');a('48891425',addr+8);a('890c25',addr+16);a('48010c25',T+16)
 def submit(i,token):e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',token).hex()+'31d2');j('e8','services_submit')
 def install(i,image):
  load(0xe420+i*64);e('4889c7');c.ref('488d35','fastcall_fixture_'+str(image),4,'trusted CPL3 fixture',True);e('b9'+struct.pack('<I',len(images[image])).hex()+'f3a4')
 c.label('fastcall_tests');e('534154415541564157bf00f0050031c0b900020000f348ab')
 e('48b846535432305453544889042500f00500')
 load(0x6120);a('48890425',T+32)
 e('bf01000000be02000000');j('e8','fastcalls_set_policy');record('kernel_can_deny_version_only',1)
 for i in range(3):submit(i,0x2000+i)
 for i in range(3):submit(i,0x2010+i)
 e('bf03000000');j('e8','scheduler_run');record('bootstrap_live_native_modules',3)
 for i in range(3):install(i,i)
 e('bf06000000');j('e8','scheduler_run');record('bounded_scheduler_progress_during_SYSCALL_loop',6)
 load(0xc110);e('488b80a0000000');record('SYSRET_user_prefix_completed',1)
 load(0xc170);record('denied_version_returns_EPERM_then_exit7',7)
 load(0xc1b0);record('authorized_query_then_exit42',42)
 load(0xc508);e('4883f8020f93c00fb6c0');record('SYSCALL_loop_does_not_reset_timer',1)
 load(0xc110);e('4889c6bf00000500b900020000f348a5','snapshot actual user results')
 e('31ff');j('e8','scheduler_cancel');record('cancel_infinite_user_loop',1)
 load(0x6120);record('resources_reclaimed_after_normal_exits_and_cancel',baseline=True)
 for image in (3,4):
  submit(3,0x2020+image);submit(3,0x2030+image);j('e8','services_run_one')
  install(3,image);j('e8','services_run_one');record('unsafe_'+('stack' if image==3 else 'return_RIP')+'_aborts_only_module')
  load(0x5e030);record('bad_context_count_'+str(image),image-2)
  if image==3:load(0x5e068);a('48890425',T+64)
 load(0x5e060);record('out_of_code_return_address_detected',0x80001000)
 load(0xc020);record('no_pending_jobs')
 load(0xc060);record('no_optional_pages_retained')
 load(0x6120);record('physical_free_count_restored',baseline=True)
 load(0xe350);record('no_hardware_exception_from_bad_return_context')
 e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',T+8)
 e('b801000000');a('48890425',T+24);e('415f415e415d415c5bc3')
 for i,b in enumerate(images):c.label('fastcall_fixture_'+str(i));c.raw(b,'true user-mode SYSCALL instruction')
