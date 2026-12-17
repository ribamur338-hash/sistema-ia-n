# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Build the on-demand native HTTP/download module, with no relocations."""
from pathlib import Path
import hashlib,json,os,struct,subprocess
R=Path(__file__).resolve().parent;O=R/'native/http58';O.mkdir(exist_ok=True)
B=Path(os.environ.get('LLVM_BIN',r'C:\Users\User\Documents\Codex\herramientas-pitagorin\clang\llvm-mingw-20261006-ucrt-x86_64\bin'))
units=('http58_entry','http47','http47_parse','download57');objects=[]
for unit in units:
 obj=O/(unit+'.o');objects.append(str(obj))
 subprocess.run([str(B/'clang.exe'),'--target=x86_64-none-elf','-Oz','-ffreestanding','-fpie','-fvisibility=hidden','-fno-stack-protector','-mno-red-zone','-mgeneral-regs-only','-fno-jump-tables','-fno-asynchronous-unwind-tables','-fno-unwind-tables','-fstack-usage','-Wall','-Wextra','-Werror','-c',str(R/'src'/f'{unit}.c'),'-o',str(obj)],check=True)
ld=R/'src/http58.ld'
subprocess.run([str(B/'ld.lld.exe'),'-static','-T',str(ld),*objects,'-o',str(O/'http58.elf')],check=True)
rel=subprocess.check_output([str(B/'llvm-readelf.exe'),'-r',str(O/'http58.elf')],text=True);assert 'There are no relocations' in rel
sections=subprocess.check_output([str(B/'llvm-readelf.exe'),'-S',str(O/'http58.elf')],text=True)
assert all(x not in sections for x in ('.bss','.data','.got')),sections
subprocess.run([str(B/'llvm-objcopy.exe'),'-O','binary','--only-section=.text',str(O/'http58.elf'),str(O/'http58.bin')],check=True)
code=(O/'http58.bin').read_bytes();assert 0<len(code)<=16849,('NO CABE',len(code));print('Codigo real',len(code));code=code.ljust(16849,b'\xcc');(O/'http58.bin').write_bytes(code)
symbols=subprocess.check_output([str(B/'llvm-nm.exe'),'-n',str(O/'http58.elf')],text=True);entry=int(next(x.split()[0] for x in symbols.splitlines() if x.endswith(' http58_run')),16);assert entry==0
head=struct.pack('<8sIIII',b'SYSAIH58',1,len(code)+64,len(code),entry).ljust(64,b'\0');package=head+code
(R/'modules').mkdir(exist_ok=True);(R/'modules/HTTPS58.MOD').write_bytes(package)
file_hash=hashlib.sha256(package).digest();code_hash=hashlib.sha256(code).digest()
def arr(name,b):return 'static const unsigned char '+name+'[32]={'+','.join(str(x) for x in b)+'};\n'
(R/'src/http58_expected.h').write_text('#define HTTP58_FILE_BYTES '+str(len(package))+'u\n#define HTTP58_CODE_BYTES '+str(len(code))+'u\n'+arr('http58_file_hash',file_hash)+arr('http58_code_hash',code_hash))
sources=[*(u+'.c' for u in units),'kernel_buffer.h','http47_internal.h','download61_wait.h','download62_internal.h','net44_internal.h','net45_stack.h','http58.ld','../include/http47.h','../include/http58.h','../include/tls50.h','../include/tcp46.h','../include/net44.h']
meta=dict(file_bytes=len(package),code_bytes=len(code),entry=entry,pages=(len(code)+4095)//4096,file_sha256=file_hash.hex(),code_sha256=code_hash.hex(),sources={n:hashlib.sha256((R/'src'/n).read_bytes()).hexdigest() for n in sources})
(O/'manifest.json').write_text(json.dumps(meta,indent=2));print('HTTPS58.MOD:',len(package),'bytes,',meta['pages'],'pages')
frames=[]
for unit in units:
 for line in (O/(unit+'.su')).read_text().splitlines():
  name,size,kind=line.split('\t');assert kind=='static';frames.append(dict(name=name,bytes=int(size)))
(O/'stack.json').write_text(json.dumps(dict(frames=frames,largest_frame=max(x['bytes'] for x in frames)),indent=2))
