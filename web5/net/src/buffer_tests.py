# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only0.21: real user buffer calls, full-range rejection, private slots, cleanup."""
import struct
CASES=[]
USER_CASES=[]
T=0x60000
PATTERN=bytes((i*37+11)&255 for i in range(256))
TAIL=b'CODETAIL'
HEAD=b'DATAHEAD'
SHARED=b'SHARED21'
STACK=b'STACK-BUFFER-021'

def fixtures():
 USER_CASES.clear();images=[]
 for mid in range(3):
  b=bytearray();specs=[]
  def imm(op,x):b.extend(bytes.fromhex(op)+struct.pack('<Q',x&((1<<64)-1)))
  def store(off):b.extend(bytes.fromhex('41ba')+struct.pack('<I',0x80001000+off)+bytes.fromhex('498902'))
  def call(name,n,ptr=0x80001800,length=16,reserved=0,expected=0):
   for op,x in (('48b8',n),('48bf',ptr),('48be',length),('48ba',reserved)):imm(op,x)
   b.extend(bytes.fromhex('0f05'));store(0x100+len(specs)*8)
   specs.append(dict(name=name,expected=expected&((1<<64)-1)))
  def snapshot(src,dest):
   b.extend(bytes.fromhex('41ba')+struct.pack('<I',src)+bytes.fromhex('498b02'));store(dest)
  if mid==0:
   call('empty_private_buffer',3,0x80001a00,256)
   call('put_max_binary_payload',2,length=256,expected=256)
   call('short_output_capacity',3,0x80001a00,8,expected=-28)
   snapshot(0x80001a00,0x700)
   for name,ptr,length in (('null',0,16),('kernel',0x100000,16),('supervisor_pool',0x5e400,16),('noncanonical',0x0000800000000000,16),('addition_overflow',0xfffffffffffffff0,32),('guard',0x80002000,16),('cross_into_guard',0x80001ff8,16),('outside_user_end',0x80006000,16)):
    call('put_'+name,2,ptr,length,expected=-14)
    call('get_'+name,3,ptr,length,expected=-14)
   for name,length in (('zero',0),('over_max',257),('huge',0xffffffffffffffff)):
    call('put_length_'+name,2,length=length,expected=-22)
    call('get_length_'+name,3,0x80001a00,length,expected=-22)
   call('put_reserved_argument',2,reserved=1,expected=-22)
   call('get_reserved_argument',3,0x80001a00,reserved=1,expected=-22)
   call('pattern_survives_rejected_puts',3,0x80001a00,256,expected=256)
   call('exact_end_output',3,0x80001f00,256,expected=256)
   call('exact_end_input',2,0x80001f00,256,expected=256)
   call('read_across_RX_and_RW_pages',2,0x80000ff8,16,expected=16)
   call('cross_page_result',3,0x80001b00,16,expected=16)
   call('write_code_rejected',3,0x80000000,16,expected=-14)
   call('write_cross_RX_RW_rejected',3,0x80000ff8,16,expected=-14)
   call('partial_output_rejected',3,0x80001ff8,16,expected=-14)
   snapshot(0x80001ff8,0x708)
   call('partial_input_rejected',2,0x80001ff8,16,expected=-14)
   call('cross_payload_survives_failure',3,0x80001b60,16,expected=16)
   call('read_private_stack',2,0x80003000,16,expected=16)
   call('stack_result',3,0x80001b20,16,expected=16)
   call('read_explicit_shared_RO',2,0x80005000,8,expected=8)
   call('shared_result',3,0x80001b40,8,expected=8)
   call('write_explicit_shared_RO_rejected',3,0x80005000,8,expected=-14)
   call('shared_payload_unchanged',3,0x80001b80,8,expected=8)
  elif mid==1:
   call('put_without_capability',2,expected=-1)
   call('get_without_capability',3,expected=-1)
  else:
   call('different_module_starts_empty',3,0x80001a00,256)
   call('shared_without_grant_read',2,0x80005000,8,expected=-14)
   call('shared_without_grant_write',3,0x80005000,8,expected=-14)
   call('own_distinct_input',2,length=16,expected=16)
   call('own_distinct_output',3,0x80001a00,16,expected=16)
  for op,x in (('48b8',1),('48bf',0),('48be',0),('48ba',0)):imm(op,x)
  b.extend(bytes.fromhex('0f050f0b'))
  assert len(b)<=4088,(mid,len(b))
  b.extend(b'\x90'*(4088-len(b)));b.extend(TAIL)
  images.append(bytes(b));USER_CASES.append(specs)
 # A new instance of ID0 must not receive its predecessor's bytes.
 b=bytes.fromhex('b803000000bf001a0080be0001000031d20f0541ba00110080498902cd800f0b')
 images.append(b)
 return images

def buffer_tests(c):
 CASES.clear();images=fixtures()
 def e(x,t='buffer0.21 integration'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'test evidence')
 def load(addr):a('488b0425',addr)
 def record(name,expected=0,baseline=False):
  i=len(CASES);assert i<48;CASES.append(name);addr=T+128+i*24;a('48890425',addr)
  if baseline:a('488b1425',T+32)
  else:e('48ba'+struct.pack('<Q',expected&((1<<64)-1)).hex())
  e('4839d00f94c10fb6c9');a('48891425',addr+8);a('890c25',addr+16);a('48010c25',T+16)
 def submit(i,token):e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',token).hex()+'31d2');j('e8','services_submit')
 def install(i,image):
  load(0xe420+i*64);e('4889c7');c.ref('488d35','buffer_fixture_'+str(image),4,'trusted user test image',True);e('b9'+struct.pack('<I',len(images[image])).hex()+'f3a4')
 def snapshot(i):load(0xc110+i*64);e('4889c6bf'+struct.pack('<I',0x50000+i*4096).hex()+'b900020000f348a5')
 c.label('buffer_tests');e('534154415541564157bf0000060031c0b900020000f348ab')
 e('48b842554632315453544889042500000600')
 load(0x6120);a('48890425',T+32)
 for i in (0,2):
  e('bf'+struct.pack('<I',i).hex()+'be0f000000');j('e8','fastcalls_set_policy');record('grant_buffer_caps_'+str(i),1)
 e('bf03000000be10000000');j('e8','fastcalls_set_policy');record('reject_unknown_capability_bits')
 e('31ffbe01000000');j('e8','isolation_grant');record('explicit_shared_read_only_grant',1)
 load(0xe338);e('4889c7');c.ref('488d35','buffer_shared_pattern',4,'shared test bytes',True);e('b908000000f3a4')
 for phase in range(3):
  for i in range(3):submit(i,0x2100+phase*16+i)
 e('bf03000000');j('e8','scheduler_run');record('prepare_three_native_modules',3)
 for i in range(3):
  install(i,i)
  load(0xc110+i*64);e('4889c748b8'+HEAD.hex()+'4889074881c700080000')
  c.ref('488d35','buffer_pattern'+str(i),4,'binary source test pattern',True);e('b900010000f3a4')
  load(0xc110+i*64);e('488d80000a00004889c7b0ccb900010000f3aa')
 load(0xe428);e('4889c7');c.ref('488d35','buffer_stack_pattern',4,'stack bytes',True);e('b910000000f3a4')
 e('bf03000000');j('e8','scheduler_run');record('three_buffer_fixtures_completed',3)
 for i in range(3):snapshot(i)
 e('be00e40500bf00080600b980000000f348a5','snapshot private kernel buffer slots before unload')
 for i in range(3):
  load(0x5e300+i*8);a('48890425',T+64+i*8)
 for i in range(3):
  e('bf'+struct.pack('<I',i).hex());j('e8','scheduler_cancel');record('unload_and_wipe_'+str(i),1)
 # Fourth slot is unused; require every payload and length to be zero.
 e('31c0bf00e40500b980000000f348af0f94c00fb6c0');record('all_private_payloads_wiped',1)
 e('31c0bf00e30500b904000000f348af0f94c00fb6c0');record('all_lengths_wiped',1)
 load(0xe338);e('488b00');a('48890425',T+88)
 e('31ff31f6');j('e8','isolation_grant');record('release_shared_grant',1)
 # Fresh incarnation of ID0, with same policies but no retained payload.
 submit(0,0x2180);submit(0,0x2181);submit(0,0x2182)
 j('e8','services_run_one');install(0,3);j('e8','services_run_one');record('new_instance_query_completed',1)
 load(0xc110);e('488b8000010000');record('new_instance_observes_empty_buffer')
 e('31ff');j('e8','scheduler_cancel');record('fresh_instance_reclaimed',1)
 load(0xc020);record('no_pending_jobs')
 load(0xc060);record('no_optional_pages')
 load(0x6120);record('physical_free_count_restored',baseline=True)
 load(0xe350);record('no_CPU_exception_from_invalid_buffers')
 e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',T+8)
 e('b801000000');a('48890425',T+24);e('415f415e415d415c5bc3')
 for i,b in enumerate(images):c.label('buffer_fixture_'+str(i));c.raw(b,'user SYSCALL buffer test')
 for i in range(3):c.label('buffer_pattern'+str(i));c.raw(PATTERN if i!=2 else bytes(x^0x5a for x in PATTERN),'binary payload')
 c.label('buffer_shared_pattern');c.raw(SHARED,'shared RO payload')
 c.label('buffer_stack_pattern');c.raw(STACK.ljust(16,b'!'),'private stack payload')
