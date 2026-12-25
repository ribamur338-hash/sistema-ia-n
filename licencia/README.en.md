[Español](README.md) · **English** · [Français](README.fr.md) · [Deutsch](README.de.md)

# Sistema IA Ñ 1.0

An original operating system for x86-64 PCs: kernel in assembly, modules in C and built-in artificial intelligence.

The system itself is written in Spanish. Its screens can be switched to English, French, German, Italian, Portuguese, Russian or Chinese with the flags on the home screen; console commands stay in Spanish.

![Home screen](capturas/inicio.png)

![The "lamas" (slats): all the applications](capturas/lamas.png)

## What's new (25 December 2026)

- **Volume:** a loudspeaker with a slider on the home screen and at the foot of the lamas. One click on the loudspeaker mutes the sound and another brings it back. In the console, `volumen N`.
- **Temperature:** a new window in Herramientas (Tools) with the lowest, the highest and the last 10 minutes. In the console, `termico`.
- **Screen saver:** a clock on black that moves around after 5 minutes without use, without stopping your programs. In the console, `pantalla`.
- **Battery (tested laptop):** a warning with beeps and a notice at 20 %, and every 2 minutes from 10 % down, until it is plugged in. In the console, `bateria prueba`.
- **Voice:** the voice program and the AI each answer to their own name, Tomás and Lucía. Being tested.
- **AI that sees pictures:** it practises on its own, comparing what it describes with correct descriptions, and tries out rules of its own to improve. Being tested.
- **Programming AI:** level 14 of QBASIC exercises, and it remembers across restarts the ones it has not solved.
- **Browser:** changes to sound, video, keyboard and the minimise button.
- **Browser, pointer and scroll bar:** the pointer moves smoothly even while the page is busy, and the scroll bar no longer appears twice.

## Milestone: it now runs on two PCs (22 December 2026)

Sistema IA Ñ no longer depends on a single machine. It has been installed from a USB stick on a second PC, a current laptop, where its internal Wi-Fi, touchpad, sound, microphone, battery, browser and AI all work.

## Basics

- **Version:** 1.0, of 17 December 2026: the first one released under a free licence. The next ones will be 1.1, 1.2… for improvements and 2.0 for big changes.
- **Author:** Roberto Ibañez Murillo, with the help of Codex (OpenAI) and Claude (Anthropic). See `AUTORES.md`.
- **Licence:** GNU GPL version 3 or later. See `LICENSE`. Parts by other authors are listed in `TERCEROS.md`.
- **No warranty:** it is distributed as is, without any warranty.

## Building

You need Python 3 and clang (LLVM) for x86-64.

```
cd nucleo2
python build.py
```

The result is `SystemAI_NUCLEO2.img`, in the folder above `nucleo2`. You can write it to a USB stick or boot it in QEMU.

To install it on other PCs, then create the image with UEFI boot and installer:

```
python uefi/hacer_uefi.py
```

The result is `SystemAI_UEFI.img`. It boots through UEFI and BIOS, and does not contain the service key.

## Which machines it runs on

**Tested on two real PCs:**

- **HP desktop** with Intel Q87 chipset: BIOS boot, SATA disk, Intel I217-LM network, Intel HD Audio sound and a USB Wi-Fi adapter with a Realtek RTL8811CU chip.
- **HP 15-fc1002nsx laptop** (AMD Ryzen 5 7520U, 16 GB), with the image for other PCs (`SystemAI_UEFI.img`): UEFI boot, NVMe disk, Realtek RTL8852BT internal Wi-Fi, ELAN touchpad over I2C, sound, AMD internal microphone and battery level.

It is untested on any other machine. If you try it, tell us in Issues which machine it is and what happened.

**RTL8852BT internal Wi-Fi:** it needs Realtek's firmware, which is not in this package. Download `rtw89/rtw8852bt_fw.bin` from the linux-firmware project and put it in `nucleo2/otros_pc/wifi2/` before creating the image. Without that file the image is created all the same, but without that Wi-Fi.

**Battery:** for now it can only be read on that laptop model.

Besides the real machines, this is what has been tested in QEMU and what is written but untested:

| | Tested in QEMU | Written, untested |
|---|---|---|
| Boot | UEFI and BIOS | |
| Disks | SATA (AHCI) and NVMe | |
| Wired network | Intel e1000 and 82574L, Realtek 8139C+ | Intel 82579, I217-V, I218 and I219; Realtek RTL8111/8168 and RTL8125 |
| USB | Keyboard, mouse and storage over xHCI (USB 3) | |

**You need:** an x86-64 processor. For the AI and the voice, one with AVX2 (2013 or later) and plenty of memory for the model.

**Not working yet:** Secure Boot (it must be turned off), disks in RAID mode or with 4096-byte sectors, internal Wi-Fi with other chips, touchpads unlike the tested one and the USB ports of machines without xHCI.

## Installing on a disk

1. Write `SystemAI_UEFI.img` to a USB stick and boot the PC from it. Using it from the USB stick does not erase the PC's disk.
2. On the home screen press Esc to go to the console and type `instalar`: the PC's disks are listed.
3. Type `instalar` and the number of the disk. It asks you to type `BORRAR` (erase) before going on: **everything on that disk is lost**. If it already has Sistema IA Ñ, it asks for `ACTUALIZAR` (update) and keeps your files.

## AI models

The models are not in this package: they take several GB and are the work of other authors. All three are from Qwen (Alibaba), under the Apache 2.0 licence, and can be downloaded free from Hugging Face. Put them in the root of Sistema IA Ñ's data disk with the name shown in the table.

| What for | Download (Hugging Face) | Name on the data disk | Size |
|---|---|---|---|
| Main AI (loads by itself) | [Qwen/Qwen3-4B-GGUF](https://huggingface.co/Qwen/Qwen3-4B-GGUF), file `Qwen3-4B-Q4_K_M.gguf` | `qwen3-4b.gguf` | 2.5 GB |
| Main AI, cleverer and slower (optional) | [Qwen/Qwen3-8B-GGUF](https://huggingface.co/Qwen/Qwen3-8B-GGUF), file `Qwen3-8B-Q4_K_M.gguf` | `qwen3-8b.gguf` | 5 GB |
| Programming AI (optional) | [Qwen/Qwen2.5-Coder-7B-Instruct-GGUF](https://huggingface.co/Qwen/Qwen2.5-Coder-7B-Instruct-GGUF), file `qwen2.5-coder-7b-instruct-q4_k_m.gguf` (the whole file, not the two parts) | `qwen2.5-coder-7b.gguf` | 4.7 GB |

**How to put them on the data disk**, in either of these two ways:

- **With a USB stick:** copy the file, with its new name, to a USB stick and, in the console of Sistema IA Ñ (Esc key), type `pen traer qwen3-4b.gguf`. A FAT32 stick only takes files under 4 GB, so for the 8B and the programming model it must be formatted as exFAT.
- **Over the local network:** on another computer, in the file's folder, run `python -m http.server 8000`. Then, in Sistema IA Ñ, type `bajar http://IP-OF-THAT-COMPUTER:8000/qwen3-4b.gguf qwen3-4b.gguf`.

**How to use them:** the main AI loads `qwen3-4b.gguf` by itself. To switch to the 8B, type `ia cargar qwen3-8b.gguf`. The programming one is switched on with `ia encender coder` or with its button on the home screen.

## Service key

The network service signs its orders with a key that belongs to each machine, kept in `web5/servicio/clave.bin`. This package contains no key: the first build creates a random one. Do not share your key or the images built with it.
