# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""0.21: bounded private supervisor buffers. Reuses sys_user_range full preflight.
Single CPU, IF masked during calls; no allocations and no user pointer retention.
"""
import struct
BASE=0x5e000
LENGTHS=BASE+0x300
DATA=BASE+0x400
CAPACITY=256

def fastbuffers(c):
 def e(x,t='native bounded user/kernel copy'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr):c.raw(bytes.fromhex(op)+struct.pack('<I',addr),'protected buffer state')
 # RDI authenticated ending ID; services_release calls only outside execution.
 c.label('fastbuffers_release')
 e('4883ff06');j('0f83','isolation_integrity_halt')
 e('4889f848c1e008480500e4050048c704fd00e30500000000004889c731c0b920000000f348abc3','wipe length and full private slot')
 c.label('fastbuffer_put')
 e('41f6c504');j('0f84','fastcall_eperm')
 e('4531f6');j('e9','fastbuffer_arguments')
 c.label('fastbuffer_get')
 e('41f6c508');j('0f84','fastcall_eperm')
 e('41be01000000')
 c.label('fastbuffer_arguments')
 e('48837b6000');j('0f85','fastcall_einval')
 e('488b73484885f6');j('0f84','fastcall_einval')
 e('4881fe00010000');j('0f87','fastcall_einval')
 e('488b7b404c89f2');j('e8','sys_user_range')
 e('4885c0');j('0f84','fastcall_efault')
 # sys_user_range preserves RBX/R12..R15. No preemption/mapping changes until copy.
 e('4d85f6');j('0f85','fastbuffer_copy_out')
 e('4c89e048c1e008488d9000e405004989d7','R15=own kernel slot')
 e('4c89ff31c0b920000000f348ab','erase old tail only after full input validation')
 e('4c89ff488b7340488b4b48f3a4','copy bounded validated user input')
 e('488b43484a8904e500e30500','publish committed length')
 a('48ff0425',BASE+0x280);j('e9','fastcall_return')
 c.label('fastbuffer_copy_out')
 e('4e8b3ce500e305004c397b48');j('0f82','fastcall_enospc')
 e('4c89e048c1e008488db000e40500488b7b404c89f9f3a44c89f8','write only committed bytes after full output capacity validation')
 a('48ff0425',BASE+0x288);j('e9','fastcall_return')
