# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Minimal native SYSCALL/SYSRET ABI. Single CPU, fixed protected scratch, no SWAPGS.
New selectors40/48 kernel,53/5B user; old selectors and INT ABI remain available.
"""
import struct
from src.scheduler import PUSH,POP
S=0x5e000
CAPS=S+128
VERSION=0x1800
FMASK=0x47700

def fastcalls(c):
 def e(x,t='native fast syscall'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'protected fastcall state')
 def load(addr):a('488b0425',addr)
 def put(addr,value):a('c70425',addr,struct.pack('<I',value))
 def msr(index,low,high=0):e('b9'+struct.pack('<I',index).hex()+'b8'+struct.pack('<I',low).hex()+'ba'+struct.pack('<I',high).hex()+'0f30')
 c.label('fastcalls_init');e('53bf00e0050031c0b900020000f348ab')
 e('b8000000800fa23d01000080');j('0f82','fastcall_init_bad')
 e('b8010000800fa2f7c200080000');j('0f84','fastcall_init_bad')
 e('48b853595341494653544889042500e00500');put(S+8,0x00800001)
 for i in range(6):put(CAPS+i*8,3)
 msr(0xc0000081,0,0x00480040)
 e('b9820000c0');c.ref('b8','fastcall_entry',4,'LSTAR native entry');e('31d20f30')
 msr(0xc0000084,FMASK)
 e('b9800000c00f3283c8010f30','EFER.SCE, preserve NXE/LME')
 for index,offset in ((0xc0000080,64),(0xc0000081,72),(0xc0000082,80),(0xc0000084,88)):
  e('b9'+struct.pack('<I',index).hex()+'0f3248c1e2204809d0');a('48890425',S+offset)
 put(S+12,1);e('b8010000005bc3')
 c.label('fastcall_init_bad');e('31c05bc3')
 c.label('fastcalls_set_policy')
 a('833c25',0xe300,b'\x00');j('0f85','fastcall_policy_bad')
 e('4883ff06');j('0f83','fastcall_policy_bad')
 e('48f7c6f0ffffff');j('0f85','fastcall_policy_bad')
 e('488934fd80e00500b801000000c3')
 c.label('fastcall_policy_bad');e('31c0c3')
 c.label('fastcall_entry')
 a('48892425',S+56) # Must not touch user stack before replacing RSP.
 e('bc008009006a53');a('ff3425',S+56);e('41536a5b51'+PUSH+'fc4889e3','trusted synthetic return frame and GPR save')
 a('48ff0425',S+16)
 a('833c25',0xe300,b'\x01');j('0f85','fastcall_origin_bad')
 load(0xe308);e('4883f806');j('0f83','fastcall_origin_bad')
 e('4989c4','R12=authenticated module ID')
 e('488b4378');a('48890425',S+96)
 e('488b8390000000');a('48890425',S+104)
 # Canonical bounds and complete ownership checks precede every return/service.
 e('b80000008048394378');j('0f82','fastcall_bad_context')
 e('4c89e248c1e2094881c200f00600b80010008048833a00');j('0f84','fastcall_code_end_ready');e('8b420848c1e00cb9000000804801c8')
 c.label('fastcall_code_end_ready');e('48394378');j('0f83','fastcall_bad_context')
 e('488b7b78be0100000031d2');j('e8','sys_user_range');e('4885c0');j('0f84','fastcall_bad_context')
 e('4c89e048c1e0094883b800f0060000');j('0f84','fastcall_context_legacy')
 e('488b8390000000ba080004804839d0');j('0f82','fastcall_bad_context')
 e('4c89e248c1e2094881c200f00600483b4220');j('0f87','fastcall_bad_context')
 e('488d78f8be08000000ba01000000');j('e8','sys_user_range');e('4885c0');j('0f84','fastcall_bad_context');j('e9','fastcall_context_ready')
 c.label('fastcall_context_legacy')
 # The code range must remain effectively executable in all four levels.
 e('4c89e048c1e006488d9000e40000')
 for offset,entry in ((0,0),(8,16),(16,0),(24,0)):
  e('488b42'+format(offset,'02x')+'488b40'+format(entry,'02x')+'4885c0');j('0f88','fastcall_bad_context')
 e('a802');j('0f85','fastcall_bad_context')
 e('488b8390000000ba083000804839d0');j('0f82','fastcall_bad_context')
 e('ba004000804839d0');j('0f87','fastcall_bad_context')
 e('488d78f8be08000000ba01000000');j('e8','sys_user_range');e('4885c0');j('0f84','fastcall_bad_context')
 c.label('fastcall_context_ready');e('4e8b2ce580e00500488b4370','R13=caps, syscall number')
 e('4883f800');j('0f84','fastcall_version')
 e('4883f801');j('0f84','fastcall_exit')
 e('4883f802');j('0f84','fastbuffer_put')
 e('4883f803');j('0f84','fastbuffer_get')
 e('48c7c0daffffff');j('e9','fastcall_reject')
 c.label('fastcall_version');e('41f6c501');j('0f84','fastcall_eperm')
 e('48837b4000');j('0f85','fastcall_einval')
 e('48837b4800');j('0f85','fastcall_einval')
 e('48837b6000');j('0f85','fastcall_einval')
 e('b8'+struct.pack('<I',VERSION).hex());j('e9','fastcall_return')
 c.label('fastcall_exit');e('41f6c502');j('0f84','fastcall_eperm')
 e('48817b40ff000000');j('0f87','fastcall_einval')
 e('48837b4800');j('0f85','fastcall_einval')
 e('48837b6000');j('0f85','fastcall_einval')
 e('bf801000804c89e048c1e009480500f0060048833800');j('0f84','fastcall_exit_data_ready');e('488b78284881c780000000')
 c.label('fastcall_exit_data_ready');e('be08000000ba01000000');j('e8','sys_user_range');e('4885c0');j('0f84','fastcall_bad_context')
 e('4c89e048c1e006488b8010c10000488b534048899080000000','publish exit status only in own validated context')
 e('4a8914e500e20500','last exit status per authenticated ID')
 a('48ff0425',S+32);put(0xe320,0);j('e9','isolation_resume')
 c.label('fastcall_efault');e('48c7c0f2ffffff');j('e9','fastcall_reject')
 c.label('fastcall_enospc');e('48c7c0e4ffffff');j('e9','fastcall_reject')
 c.label('fastcall_eperm');e('48c7c0ffffffff');j('e9','fastcall_reject')
 c.label('fastcall_einval');e('48c7c0eaffffff')
 c.label('fastcall_reject');a('48ff0425',S+40)
 c.label('fastcall_return');e('48894370488b43204825d50c0000480d0202000048894320','sanitize user flags; always IOPL0 and IF1')
 a('48890425',S+120);a('48ff0425',S+24)
 e(POP+'488b642418480f07','validated user RSP, then SYSRETQ; no timer reset')
 c.label('fastcall_bad_context');a('48ff0425',S+48);put(0xe320,1);j('e9','isolation_resume')
 c.label('fastcall_origin_bad');a('48ff0425',S+112)
 c.label('fastcall_integrity_halt');e('faf4');j('e9','fastcall_integrity_halt')
