# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only IPC CPL3 messages, rejection atomicity, fairness and lifecycle."""
import struct
CASES=[]
USER_CASES=[]
MASK=(1<<64)-1
CANARY=0x1122334455667788

def images():
 USER_CASES.clear();out=[]
 for module in range(3):
  b=bytearray();index=0
  def q(op,x):
   if 0<=x<=0xffffffff:b.extend(bytes.fromhex({'48b8':'b8','48bf':'bf','48be':'be','48ba':'ba','49bb':'41bb'}[op])+struct.pack('<I',x))
   else:b.extend(bytes.fromhex(op)+struct.pack('<Q',x&MASK))
  def call(n,x=0,y=0,z=0):
   for op,value in (('48b8',n),('48bf',x),('48be',y),('48ba',z)):q(op,value)
   b.extend(bytes.fromhex('cd81'))
  def case(name,n,x=0,y=0,z=0,expected=0):
   nonlocal index
   call(n,x,y,z);q('49bb',0x80001100+index*8);b.extend(bytes.fromhex('498903'))
   USER_CASES.append(dict(module=module,index=index,name=name,expected=expected&MASK));index+=1
  def mark(offset,value):q('49bb',0x80001000+offset);q('48b8',value);b.extend(bytes.fromhex('498903'))
  def jump(target):b.extend(b'\xe9'+struct.pack('<i',target-len(b)-5))
  if module==0:
   case('empty_receive_nonblocking',5,0x80001800,80,expected=-11)
   case('unauthorized_destination',4,2,0x80001600,1,expected=-1)
   case('missing_reciprocal_receive_permission',4,0,0x80001600,1,expected=-1)
   case('absent_peer_not_started_implicitly',4,3,0x80001600,1,expected=-107)
   case('out_of_range_peer',4,4,0x80001600,1,expected=-22)
   case('zero_payload',4,1,0x80001600,0,expected=-22)
   case('oversize_payload',4,1,0x80001600,65,expected=-22)
   for name,ptr,size in (('null',0,1),('kernel',0xc000,1),('noncanonical',0x800000000000,1),('overflow',MASK-15,32),('guard',0x80002000,1),('cross_guard',0x80001ff8,16)):
    case('send_reject_'+name,4,1,ptr,size,expected=-14)
   case('binary_maximum_send',4,1,0x80001600,64,expected=0)
   case('per_sender_quota_does_not_overwrite',4,1,0x80001600,1,expected=-11)
   # Change original after enqueue; receiver must retain copied bytes.
   mark(0x600,0xeeeeeeeeeeeeeeee)
   ackloop=len(b);call(5,0x80001800,80);b.extend(bytes.fromhex('4883f818'))
   b.extend(b'\x0f\x85'+struct.pack('<i',ackloop-len(b)-6))
   mark(0xa0,1);storm=len(b);call(4,1,0x80001600,1)
   q('49bb',0x800010a8);b.extend(bytes.fromhex('49ff03'));jump(storm)
  elif module==1:
   case('receive_capacity_below_header',5,0x80001800,15,expected=-22)
   case('receive_capacity_above_maximum',5,0x80001800,81,expected=-22)
   case('short_buffer_retains_message',5,0x80001800,16,expected=-90)
   for name,ptr in (('null',0),('kernel',0xc000),('rx',0x80000000),('guard',0x80002000),('cross_guard',0x80001ff0),('noncanonical',0x800000000000)):
    case('receive_reject_'+name,5,ptr,80,expected=-14)
   case('receive_authenticated_sender_and_64_bytes',5,0x80001800,80,expected=80)
   case('reply_to_authorized_sender',4,0,0x80001600,8,expected=0)
   loop=len(b);call(5,0x80001900,80);b.extend(bytes.fromhex('4883f818'))
   b.extend(b'\x0f\x85'+struct.pack('<i',loop-len(b)-6))
   q('49bb',0x80001900);b.extend(bytes.fromhex('49833b02'))
   b.extend(b'\x0f\x85'+struct.pack('<i',loop-len(b)-6))
   mark(0xa0,1);forever=len(b);call(0);jump(forever)
  else:
   case('second_sender_keeps_independent_slot',4,1,0x80001600,8,expected=0)
   loop=len(b);call(0);jump(loop)
  assert len(b)<4096;out.append(bytes(b))
 return out

def ipc_tests(c):
 CASES.clear();fixtures=images()
 def e(x,t='IPC test'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'evidence')
 def load(addr):a('488b0425',addr)
 def record(name,expected=0,baseline=False):
  i=len(CASES);assert i<40;CASES.append(name);addr=0xeb00+i*24
  a('48890425',addr)
  if baseline:load(0xea20);e('4889c2');a('488b0425',addr)
  else:e('48ba'+struct.pack('<Q',expected&MASK).hex())
  a('48891425',addr+8);e('4839d00f94c10fb6c9');a('890c25',addr+16);a('48010c25',0xea10)
 def submit(i,t):e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',t).hex()+'31d2');j('e8','services_submit')
 def run(n):e('bf'+struct.pack('<I',n).hex());j('e8','scheduler_run')
 def install(i,label,size):
  load(0xe420+i*64);e('4889c7');c.ref('488d35',label,4,'trusted IPC test fixture',True);e('b9'+struct.pack('<I',size).hex()+'f3a4')
 def snapshot(i):load(0xc110+i*64);e('4889c6bf'+struct.pack('<I',0x50000+i*4096).hex()+'b900020000f348a5')
 c.label('ipc_tests');e('bf00ea000031c0b9c0000000f348ab')
 e('48b849504331325453544889042500ea0000','IPC12TST')
 load(0x6120);a('48890425',0xea20)
 # Explicit reciprocal rights; default policies were all zero.
 load(0x58080);record('default_ipc_permissions_denied')
 for i,send,recv in ((0,11,2),(1,1,5),(2,2,0),(3,0,1)):
  e('bf'+struct.pack('<I',i).hex()+'be'+struct.pack('<I',send).hex()+'ba'+struct.pack('<I',recv).hex());j('e8','ipc_set_policy')
 for i in range(3):submit(i,i+1)
 for i in range(3):submit(i,i+4)
 run(3);record('bootstrap_three_live_isolated_instances',3)
 for i,fixture in enumerate(fixtures):install(i,'ipc_fixture_'+str(i),len(fixture))
 for i in range(3):
  load(0xc110+i*64);e('4889c7');e('4881c700060000')
  raw=bytes(range(64)) if i==0 else (b'ACK-IP12' if i==1 else b'SECOND!!')
  for offset in range(0,len(raw),8):e('48b8'+raw[offset:offset+8].hex()+'4889074883c708')
 load(0xc150);e('48b9'+struct.pack('<Q',CANARY).hex()+'488988f00f0000488988f80f0000')
 run(12);record('bounded_dispatch_during_ipc_storm',12)
 for i in range(3):snapshot(i)
 load(0xc110);e('488b80a0000000');record('sender_receives_reply_and_storms',1)
 load(0xc150);e('488b80a0000000');record('other_sender_delivered_despite_storm',1)
 load(0xe350);record('invalid_buffers_never_fault_kernel')
 load(0xc508);e('4883f8030f93c00fb6c0');record('IPC_loops_remain_preemptible',1)
 e('be00800500bf00400500b900010000f348a5','snapshot occupied IPC pool')
 e('bf01000000');j('e8','scheduler_cancel');record('receiver_exit_purges_undelivered_incoming_message',1)
 e('31ff31f631d2');j('e8','ipc_set_policy');record('kernel_revokes_IPC_permissions',1)
 load(0x58028);record('revoked_messages_not_retained')
 for i in range(3):e('bf'+struct.pack('<I',i).hex());j('e8','scheduler_cancel')
 load(0xc060);record('cancel_reclaims_all_dynamic_frames')
 # Reactivate new lifetimes. Sender finishes normally immediately after send.
 e('31ffbe02000000ba02000000');j('e8','ipc_set_policy')
 for i in range(2):submit(i,10+i)
 for i in range(2):submit(i,12+i)
 run(2)
 install(0,'ipc_finish_fixture',len(FINISH));install(1,'ipc_empty_fixture',len(EMPTY))
 run(2);record('new_lifetimes_complete_normally',2)
 load(0xc130);record('pair_slot_reused_successfully')
 load(0xc170);record('normal_sender_exit_removes_undelivered_message',-11)
 load(0x58028);record('no_ipc_message_leaks')
 load(0xc020);record('no_pending_jobs')
 load(0xc060);record('no_dynamic_frame_leaks')
 load(0x6120);record('physical_free_count_restored',baseline=True)
 e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',0xea08)
 e('b801000000');a('48890425',0xea18);e('bf00870b0041ba00870b00c3')
 for i,fixture in enumerate(fixtures):c.label('ipc_fixture_'+str(i));c.raw(fixture,'real CPL3 IPC client')
 c.label('ipc_finish_fixture');c.raw(FINISH,'send then terminate, release must purge outgoing')
 c.label('ipc_empty_fixture');c.raw(EMPTY,'new lifetime has no stale message')

FINISH=bytes.fromhex('b804000000bf01000000be00160080ba01000000cd81bf0010008048898780000000cd80')
EMPTY=bytes.fromhex('b805000000bf00180080be50000000cd81bf0010008048898780000000cd80')
