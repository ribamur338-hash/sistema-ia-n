# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Pinned wolfSSL compiled for x86-64 ELF, with native platform hooks."""
from pathlib import Path
import os,subprocess,json,hashlib
R=Path(__file__).resolve().parent;V=R/'third_party/wolfssl-5.9.4';P=R/'src/tls_port';O=R/'native/tls';O.mkdir(exist_ok=True)
B=Path(os.environ.get('LLVM_BIN',r'C:\Users\User\Documents\Codex\herramientas-pitagorin\clang\llvm-mingw-20261006-ucrt-x86_64\bin'))
units=['src/ssl.c','src/tls.c','src/tls13.c','src/internal.c','src/keys.c','src/wolfio.c']+[f'wolfcrypt/src/{n}.c' for n in ('rsa','kdf','aes','asn','coding','ecc','hash','hmac','logging','memory','random','sha256','sha512','sp_int','sp_c32','wc_port','wolfmath','cryptocb')]

lock=json.loads((R/'third_party/wolfssl-5.9.4-lock.json').read_text());assert lock['commit']=='3c5eead44904df64e6a5a1f4ebdce377d35a849a'
assert all(hashlib.sha256((V/name).read_bytes()).hexdigest()==digest for name,digest in lock['sha256'].items()),'Upstream wolfSSL source changed'
flags=subprocess.check_output([str(B/'clang.exe'),'--target=x86_64-none-elf','-ffreestanding','-DWOLFSSL_USER_SETTINGS','-I'+str(P),'-I'+str(V),'-dM','-E','-x','c','-'],input='#include <wolfssl/ssl.h>\n',text=True)
macros={line.split()[1] for line in flags.splitlines() if line.startswith('#define ')}
for required in ('WOLFSSL_TLS13','HAVE_HKDF','WC_RSA_PSS','NO_OLD_TLS'):
 assert required in macros,('Missing TLS policy',required)
for bad in ('WOLFSSL_EARLY_DATA','NO_CERTS','NO_ASN','NO_ASN_TIME','NO_ASN_TIME_CHECK','WOLFSSL_NO_ASN_STRICT','WOLFSSL_TRUST_PEER_CERT','OPENSSL_COMPATIBLE_DEFAULTS','HAVE_ANON'):
 assert bad not in macros,('Unsafe TLS policy',bad)
(O/'effective-defines.txt').write_text(flags)

objects=[]
for n in units:
 obj=O/(n.replace('/','_')+'.o');objects.append(str(obj))
 cmd=[str(B/'clang.exe'),'--target=x86_64-none-elf','-Oz','-flto','-ffreestanding','-fno-pic','-fno-pie','-fno-stack-protector','-mno-red-zone','-mgeneral-regs-only','-ffunction-sections','-fdata-sections','-fstack-usage','-DWOLFSSL_USER_SETTINGS','-DBUILDING_WOLFSSL','-I'+str(P),'-I'+str(V),'-c',str(V/n),'-o',str(obj)]
 p=subprocess.run(cmd,capture_output=True,text=True)
 if p.returncode:print(n,p.stdout,p.stderr);raise SystemExit(p.returncode)
print('wolfSSL objects compiled',len(objects))
(O/'objects.json').write_text(json.dumps(objects,indent=2))

for name in ('tls_port/tls_runtime.c','tls49.c','trust52.c'):
 obj=O/(Path(name).stem+'.o');objects.append(str(obj))
 subprocess.run([str(B/'clang.exe'),'--target=x86_64-none-elf','-Oz','-flto','-ffreestanding','-fno-pic','-fno-pie','-fno-stack-protector','-mno-red-zone','-mgeneral-regs-only','-ffunction-sections','-fdata-sections','-fstack-usage','-DWOLFSSL_USER_SETTINGS','-I'+str(P),'-I'+str(V),'-c',str(R/'src'/name),'-o',str(obj)],check=True)
subprocess.run([str(B/'ld.lld.exe'),'-static','--gc-sections','--lto-O3','--plugin-opt=-stack-usage-file='+str(O/'lto.su'),'-T',str(R/'src/tls49.ld'),*objects,'-Map='+str(O/'tls49.map'),'-o',str(O/'tls49.elf')],check=True)
rel=subprocess.check_output([str(B/'llvm-readelf.exe'),'-r',str(O/'tls49.elf')],text=True);assert 'There are no relocations' in rel,rel
subprocess.run([str(B/'llvm-objcopy.exe'),'-O','binary',str(O/'tls49.elf'),str(O/'tls49.bin')],check=True)
syms=subprocess.check_output([str(B/'llvm-nm.exe'),'-n',str(O/'tls49.elf')],text=True);(O/'symbols.txt').write_text(syms)
end=int(next(line.split()[0] for line in syms.splitlines() if line.endswith(' __tls_end')),16)
data=(O/'tls49.bin').read_bytes().ljust(end-0x22a000,b'\0');(O/'tls49.bin').write_bytes(data)
writable=int(next(line.split()[0] for line in syms.splitlines() if line.endswith(' __tls_writable_start')),16)
meta=dict(writable_start=writable,base=0x22a000,end=end,bytes=len(data),sha256=hashlib.sha256(data).hexdigest(),wolfssl_commit='3c5eead44904df64e6a5a1f4ebdce377d35a849a')
(O/'manifest.json').write_text(json.dumps(meta,indent=2));print('TLS linked',meta)

source_list=['trust52.c','../include/trust52.h','tls49.c','tls49.ld','tls49.py','../include/tls49.h','../include/tls50.h','../include/net44.h','../include/tcp46.h','../include/entropy481.h','../include/utc482.h',*('tls_port/'+p.name for p in sorted(P.iterdir()) if p.is_file() and p.name not in ('trust49.h','trust51.h'))]
meta['sources']={name:hashlib.sha256((R/'src'/name).read_bytes()).hexdigest() for name in source_list}
meta['upstream_files_verified']=len(lock['sha256']);(O/'manifest.json').write_text(json.dumps(meta,indent=2))
frames=[]
for p in [O/'lto.su']:
 for line in p.read_text().splitlines():
  name,size,kind=line.split('\t');assert kind=='static',line;frames.append(dict(name=name,bytes=int(size)))
assert max(x['bytes'] for x in frames)<4096
(O/'stack-audit.json').write_text(json.dumps(dict(stack_bytes=65536,guard=0x1ef000,largest_frames=sorted(frames,key=lambda x:x['bytes'],reverse=True)[:20]),indent=2))

