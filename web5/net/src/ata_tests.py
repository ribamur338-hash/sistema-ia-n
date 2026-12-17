# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Only0.23: native sector data-in, bounds, and real idle/no-DRQ timeout."""
import struct
from src.ata import A,BUFFER,POLL_LIMIT
T=0x63000
CASES=[]
def ata_tests(c):
 CASES.clear()
 def e(x,t='ATA0.23 focused test'):c.emit(x,t)
 def j(op,l):c.ref(op,l,4,op+' '+l,True)
 def a(op,addr,tail=b''):c.raw(bytes.fromhex(op)+struct.pack('<I',addr)+tail,'ATA test evidence')
 def load(addr):a('488b0425',addr)
 def record(name,expected=0):
  i=len(CASES);assert i<40;CASES.append(name);addr=T+128+i*24;a('48890425',addr)
  e('48ba'+struct.pack('<Q',expected&((1<<64)-1)).hex()+'4839d00f94c10fb6c9');a('48891425',addr+8);a('890c25',addr+16);a('48010c25',T+16)
 def read(lba,snapshot=None):
  e('48bf'+struct.pack('<Q',lba&((1<<64)-1)).hex());j('e8','ata_read_sector');record('read_'+str(lba),1 if snapshot else 0)
  if snapshot:e('be00240600bf'+struct.pack('<I',snapshot).hex()+'b940000000f348a5')
 c.label('ata_tests');e('53554154415541564157bf0030060031c0b900020000f348ab')
 e('48b841544132335453544889042500300600')
 j('e8','ata_identify');record('identify_real_ATA',1)
 load(A+16);record('sectors_from_IDENTIFY',16384)
 load(A+24);record('capacity_bytes',8388608)
 for lba,dest in ((0,0x64000),(7,0x65000),(16383,0x66000)):read(lba,dest)
 a('8b0425',A+32);a('48890425',T+32)
 for lba in (16384,0x10000000,0xffffffffffffffff):
  read(lba);a('8b0425',A+12);record('range_error_'+str(lba),6)
 a('8b0425',A+32);a('482b0425',T+32);record('invalid_LBAs_issue_no_commands')
 # This uses real alternate-status reads on a genuinely idle device (DRQ=0).
 # No command is outstanding: timeout can be tested safely without wedging a disk.
 e('41b801000000');j('e8','ata_wait');record('idle_without_DRQ_times_out')
 a('8b0425',A+12);record('timeout_error',3)
 a('8b0425',A+52);record('bounded_status_polls',POLL_LIMIT)
 a('8b0425',A+40);record('timeout_recorded',1)
 j('e8','ata_identify');record('identify_after_timeout',1)
 read(7,0x67000)
 a('8b0425',A+36);record('successful_sector_reads',4)
 e('b8'+struct.pack('<I',len(CASES)).hex());a('890425',T+8)
 e('b801000000');a('48890425',T+24);e('415f415e415d415c5d5bc3')
