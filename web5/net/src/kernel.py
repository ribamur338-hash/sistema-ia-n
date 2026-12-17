# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
"""Nucleo nativo x86-64: VGA texto, salida diagnostica E9 y espera HLT."""
def kernel(c):
    c.label("entry64")
    c.emit("66b81000","bits 64; mov ax, 0x10")
    c.emit("8ed8","mov ds, ax");c.emit("8ec0","mov es, ax");c.emit("8ed0","mov ss, ax")
    c.emit("48c7c400700000","mov rsp, 0x7000")
    c.emit("fc","cld")
    c.ref("e8","exceptions_init",4,"call exceptions_init",True)
    c.emit("bf00800b00","mov edi, 0xb8000")
    c.emit("b9d0070000","mov ecx, 2000")
    c.emit("66b82007","mov ax, 0x0720")
    c.emit("f366ab","rep stosw ; limpia VGA 80x25")
    c.emit("bf00800b00","mov edi, 0xb8000")
    c.emit("41ba00800b00","mov r10d, 0xb8000 ; inicio de fila VGA")
    c.ref("488d35","message",4,"lea rsi, [rel message]",True)
    c.emit("b40f","mov ah, 0x0f")
    c.ref("e8","print_loop",4,"call print_loop",True)
    c.ref("e8","exception_test_dispatch",4,"call exception_test_dispatch (normal returns)",True)
    c.ref("0fb605","exception_test_mode",4,"focused smoke mode?",True)
    c.emit("83f801","cmp eax,1")
    c.ref("0f84","focused_boot_ready",4,"skip existing general selftests in focused mode",True)
    c.ref("e8","detect_hardware",4,"call detect_hardware",True)
    c.ref("e8","pci_enumerate",4,"enumerate read-only PCI config",True)
    c.ref("e8","pmm_init",4,"initialize PMM without old suites",True)
    c.ref("e8","boot_reserve_kernel",4,"pin high kernel before any allocation",True)
    c.ref("e8","roots52_reserve",4,"pin root store pages before allocator clients",True)
    c.ref("e8","vmm_init",4,"initialize VMM without old suites",True)
    c.ref("e8","services_init",4,"initialize resident service manager",True)
    c.ref("e8","isolation_init",4,"configure isolated module transitions",True)
    c.ref("e8","scheduler_init",4,"initialize PIT/PIC and context switching",True)
    c.emit("4885c0","scheduler ready?")
    c.ref("0f84","isolation_integrity_halt",4,"fail closed on missing scheduler",True)
    c.ref("e8","syscalls_init",4,"install validated syscall ABI",True)
    c.ref("e8","ipc_init",4,"initialize bounded IPC",True)
    c.ref("e8","fastcalls_init",4,"configure native SYSCALL/SYSRET",True)
    c.emit("4885c0","fastcall init succeeded?")
    c.ref("0f84","isolation_integrity_halt",4,"fail closed on unsupported setup",True)
    c.ref("e8","ata_init",4,"initialize read-only ATA state",True)
    c.ref("e8","fat_init",4,"initialize protected FAT state",True)
    c.ref('e8','pfs_init',4,'restore primary FAT backend',True)
    c.ref('0fb605','exception_test_mode',4,'new persistence test modes',True)
    c.emit('83f825','mode37')
    c.ref('0f84','pfs_boot_tests',4,'first process create',True)
    c.emit('83f826','mode38')
    c.ref('0f85','pfs_skip_tests',4,'normal boot',True)
    c.label('pfs_boot_tests')
    c.ref('e8','persist_tests',4,'only new persistence cases',True)
    c.ref('e9','service_boot_done',4,'finish new tests',True)
    c.label('pfs_skip_tests')
    c.ref('0fb605','exception_test_mode',4,'write test mode',True)
    c.emit('83f824','mode36 only new write tests')
    c.ref('0f85','aw_skip_tests',4,'normal boot cannot write',True)
    c.ref('e8','aw_tests',4,'new controlled ATA checks only',True)
    c.ref('e9','service_boot_done',4,'finish write checks',True)
    c.label('aw_skip_tests')
    c.ref("0fb605","exception_test_mode",4,"FAT focused mode",True)
    c.emit("83f823","mode35")
    c.ref("0f85","fat_tests_skip",4,"no FAT tests on normal boot",True)
    c.ref("e8","fat_tests",4,"only FAT validations",True)
    c.ref("e9","service_boot_done",4,"finish FAT tests",True)
    c.label("fat_tests_skip")
    c.ref("0fb605","exception_test_mode",4,"ATA focused test mode",True)
    c.emit("83f822","mode34")
    c.ref("0f85","ata_tests_skip",4,"no storage selftest on normal boot",True)
    c.ref("e8","ata_tests",4,"only new ATA checks",True)
    c.ref("e9","service_boot_done",4,"finish ATA tests",True)
    c.label("ata_tests_skip")
    c.ref("0fb605","exception_test_mode",4,"fast syscall test mode",True)
    c.emit("83f821","mode33 buffers")
    c.ref("0f85","buffer_tests_skip",4,"other test mode",True)
    c.ref("e8","buffer_tests",4,"only new buffer transfer tests",True)
    c.ref("e9","service_boot_done",4,"finish focused tests",True)
    c.label("buffer_tests_skip")
    c.emit("83f820","mode32")
    c.ref("0f85","fastcall_tests_skip",4,"normal startup",True)
    c.ref("e8","fastcall_tests",4,"only new native SYSCALL tests",True)
    c.ref("e9","service_boot_done",4,"finish focused tests",True)
    c.label("fastcall_tests_skip")
    c.ref("0fb605","exception_test_mode",4,"new exception diagnostics",True)
    c.emit("83f81d","first diagnostic mode29")
    c.ref("0f82","exceptions19_skip",4,"normal or older mode",True)
    c.emit("83f81f","last diagnostic mode31")
    c.ref("0f87","exceptions19_skip",4,"other mode",True)
    c.ref("e8","exceptions19_dispatch",4,"only new diagnostic fixtures",True)
    c.ref("e9","service_boot_done",4,"finish contained user fault",True)
    c.label("exceptions19_skip")
    c.ref("0fb605","exception_test_mode",4,"VMM permission test mode",True)
    c.emit("83f819","first VMM mode25")
    c.ref("0f82","vmm18_skip",4,"normal or historical mode",True)
    c.emit("83f81c","last VMM mode28")
    c.ref("0f87","vmm18_skip",4,"other modes",True)
    c.ref("e8","vmm18_dispatch",4,"only new permission checks",True)
    c.ref("e9","service_boot_done",4,"finish healthy permission checks",True)
    c.label("vmm18_skip")
    c.ref("0fb605","exception_test_mode",4,"focused PMM integration mode",True)
    c.emit("83f818","mode24")
    c.ref("0f85","pmm17_skip",4,"normal startup",True)
    c.ref("e8","pmm17_tests",4,"only new PMM integration checks",True)
    c.ref("e9","service_boot_done",4,"finish focused checks",True)
    c.label("pmm17_skip")
    c.ref("0fb605","exception_test_mode",4,"IPC tests mode",True)
    c.emit("83f817","mode23")
    c.ref("0f85","service_boot_done",4,"normal idle",True)
    c.ref("e8","ipc_tests",4,"only new IPC tests",True)
    c.label("service_boot_done")
    c.ref("e8","hw39_init",4,"initialize independent hardware inventory",True)
    c.ref("e8","net42_refresh",4,"initialize read-only network inventory",True)
    c.ref("e8","e1000_prepare",4,"publish inert e1000 API, no device activation",True)
    c.ref("e8","net44_prepare",4,"publish unconfigured protocol API",True)
    c.ref("e8","entropy481_prepare",4,"publish inert entropy API",True)
    c.ref("e8","utc482_prepare",4,"publish independent UTC API",True)
    c.ref("e8","tls49_prepare",4,"publish native TLS client",True)
    c.emit("488b3c25289005004c8b142530900500","restore bounded PCI console cursor")
    c.ref("488d35","services_ready_text",4,"service ready message",True)
    c.ref("e8","print_loop",4,"display resident manager",True)
    c.label("focused_boot_ready")
    c.ref("e8","exceptions_ready",4,"call exceptions_ready",True)
    c.ref("0fb605","exception_test_mode",4,"normal interactive boot?",True)
    c.emit("85c0","mode0 only")
    c.ref("0f84","console_start",4,"normal interactive boot",True)
    c.emit('83f825','persistence first process console')
    c.ref('0f84','console_start',4,'new test console',True)
    c.emit('83f826','persistence restart console')
    c.ref('0f84','console_start',4,'new restart console',True)
    c.emit("83f823","FAT focused mode enters console")
    c.ref("0f84","console_start",4,"FAT test console",True)
    c.emit("83f822","ATA focused mode also enters console")
    c.ref("0f85","halt",4,"other historical modes halt",True)
    c.ref("e9","console_start",4,"native interactive console",True)
    c.label("print_loop")
    c.emit("ac","lodsb");c.emit("84c0","test al, al")
    c.ref("74","print_return",1,"jz print_return",True)
    c.emit("3c0a","cmp al, 10")
    c.ref("74","newline",1,"je newline",True)
    c.emit("b40f","mov ah, 0x0f")
    c.emit("66ab","stosw ; caracter y atributo VGA")
    c.emit("e6e9","out 0xe9, al ; espejo para prueba")
    c.ref("eb","print_loop",1,"jmp print_loop",True)
    c.label("newline")
    c.emit("4181c2a0000000","add r10d, 160 ; siguiente fila VGA")
    c.emit("4489d7","mov edi, r10d")
    c.emit("e6e9","out 0xe9, al")
    c.ref("eb","print_loop",1,"jmp print_loop",True)
    c.label("print_return");c.emit("c3","ret")
    c.label("halt");c.emit("fa","cli")
    c.label("sleep");c.emit("f4","hlt")
    c.ref("eb","sleep",1,"jmp sleep",True)
    c.label("message")
    c.raw(b"SYSTEM AI 1.00 APPS\nNucleo x86-64 arrancado correctamente.\n\0","mensajes ASCII terminados en cero")

    from src.hardware import detect_hardware
    detect_hardware(c)

    from src.pmm import pmm
    pmm(c)

    from src.vmm import vmm
    vmm(c)

    from src.exceptions import exceptions
    exceptions(c)

    from src.tss import tss
    tss(c)

    from src.stack_guards import stack_guards
    stack_guards(c)

    from src.services import services
    services(c)

    from src.isolation import isolation
    isolation(c)

    from src.scheduler import scheduler
    scheduler(c)

    from src.syscalls import syscalls
    syscalls(c)
    from src.ipc import ipc
    ipc(c)
    from src.ipc_tests import ipc_tests
    ipc_tests(c)

    from src.boot_contract import boot_contract
    boot_contract(c)

    from src.pci import pci
    pci(c)

    from src.pmm17_tests import pmm17_tests
    pmm17_tests(c)

    from src.vmm18_tests import vmm18_tests
    vmm18_tests(c)

    from src.exceptions19_tests import exceptions19_tests
    exceptions19_tests(c)

    from src.fastcalls import fastcalls
    fastcalls(c)

    from src.fastcall_tests import fastcall_tests
    fastcall_tests(c)

    from src.fastbuffers import fastbuffers
    fastbuffers(c)
    from src.buffer_tests import buffer_tests
    buffer_tests(c)

    from src.console import console
    console(c)

    from src.ata import ata
    ata(c)
    from src.ata_tests import ata_tests
    ata_tests(c)

    from src.fat16 import fat16
    fat16(c)
    from src.fat_tests import fat_tests
    fat_tests(c)



    from src.ata_write import ata_write
    ata_write(c,capacity=16384,serial_number=b'SYSAI028FATTEST'.ljust(20,b' '),marker=b'SYSAI028-FATTEST',marker_offset=416)
    from src.ata_write_tests import ata_write_tests
    ata_write_tests(c)

    from src.persist import persist
    persist(c)
    from src.persist_tests import persist_tests
    persist_tests(c)

    from src.delete import delete
    delete(c)

    from src.usb_pci import usb_pci
    usb_pci(c)

    from src.xhci import xhci
    xhci(c)

    from pathlib import Path
    import os,hashlib,json
    root=Path(__file__).resolve().parents[1]
    blob=root/'native'/('xecp_test.bin' if os.environ.get('XEC_TEST') else 'xecp_release.bin')
    data=blob.read_bytes();hashes=json.loads((root/'native/sha256.json').read_text())
    if hashlib.sha256(data).hexdigest()!=hashes[blob.name]:raise ValueError('xECP binary hash mismatch')
    if any(hashlib.sha256((root/'src'/name).read_bytes()).hexdigest()!=digest for name,digest in hashes['sources'].items()):raise ValueError('Rebuild xECP native module with compile_xecp.py')
    c.label('xecp_native');c.raw(data,'position-independent xECP parser')

    from src.hardware39 import hardware39
    hardware39(c)

    from src.hardware39_console import hardware39_console
    hardware39_console(c)

    from src.cpu40 import cpu40
    cpu40(c)
    if os.environ.get("CPU40_TEST"):
        from src.cpu40_tests import cpu40_tests
        cpu40_tests(c)

    from src.ram41 import ram41
    ram41(c)
    if os.environ.get('RAM41_TEST'):
        from src.ram41_tests import ram41_tests
        ram41_tests(c)

    from src.net42 import net42
    net42(c)
    from src.e1000 import e1000
    e1000(c)
    from src.net44 import net44
    net44(c)

    from src.entropy481 import entropy481
    entropy481(c)

    from src.utc482 import utc482
    utc482(c)

    from src.tls49 import tls49
    tls49(c)

    from src.storage65 import storage65
    storage65(c)
    from src.console import console85
    console85(c)
    from src.console import console86
    console86(c)

    from src.mouse66 import mouse66
    mouse66(c)

    from src.frame68 import frame68
    frame68(c)

    from src.gfx75 import gfx75
    gfx75(c)
    from src.app76 import app76
    app76(c)
    from src.memory77 import memory77
    memory77(c)
    from src.events80 import events80
    events80(c)

    from src.run import run
    run(c)
