# Network inventory v1 — supervisor API

Dedicated inventory at **0x8f400**, size **2944 bytes**, little endian. It is separate from the hardware 0.41 structure: CPU/RAM offsets, flags, versions and pointers do not change. The first 128 bytes describe up to 16 records of 176 bytes. The region ends at 0x8ff80, below the IDT 0x90000 and after the CPU/RAM private areas.

## API entry points and lifetime

The kernel initializes the inventory once after hardware initialization. Validate magic `SYSAINET`, version 1, header_size 128 and status before use. `refresh_entry` is a native SysV x86-64 no-argument function returning a pointer to the updated inventory. It scans the supported PCI configuration space, preserves IF/RFLAGS and RBX/RBP/R12–R15, and may change caller-saved registers. `info_entry` has the same return type but returns the last snapshot without scanning or changing the generation. The record array is at records_address and header+128.

The inventory and pointers are borrowed: copy the header and `count` records before another refresh. No heap ownership, retain/release or ring-3 syscall is provided. Calls require supervisor execution and the existing identity mapping. The raw identifiers are the authoritative manufacturer/device/class identity, including uncatalogued models; descriptive names in the console are a small built-in table.

## Header offsets (decimal)

| Offset | Field |
|---|---|
| 0 | magic[8] = SYSAINET |
| 8,10 | version u16=1, header_size u16=128 |
| 12 | status u32: 0 not initialized/in progress, 1 scan complete, 2 scan complete but inventory truncated |
| 16,20,24 | count stored, total found, dropped u32 |
| 28,32,36 | capacity u32=16, record_size u32=176, capability scan limit u32=48 |
| 40 | generation u64, increments each refresh, modulo 2^64 |
| 48 | config_reads u64: DWORD reads through configuration data port |
| 56,64 | refresh_entry, info_entry u64 |
| 72,76 | original and restored CF8 selector u32 |
| 80 | cap_errors u32: functions with incomplete/unsupported capability analysis |
| 84 | flags u32: bit0 read-only configuration data, bit1 complete segment scan, bit2 standard 256-byte configuration only; normally 7 |
| 88 | records_address u64 = 0x8f480 |
| 96..127 | reserved, zero |
| 128..2943 | 16 device records |

An empty status=1/count=0 inventory is a valid observation. status=2 preserves the first 16 records while total/dropped expose omitted adapters. Capability errors do not invalidate the basic identity: inspect caps_state per record. The entire scan is bounded to 65536 conventional functions; class 02 includes all network subclasses, not just Ethernet.

## Device record offsets (decimal)

| Offset | Field |
|---|---|
| 0 | bdf u32 = bus<<8 \| device<<3 \| function; segment 0 |
| 4,6 | vendor, device IDs u16 |
| 8..11 | revision, programming interface, subclass, base class u8 |
| 12..15 | raw header type, IRQ line, IRQ pin, record flags u8 |
| 16,18 | subsystem vendor/device IDs u16 |
| 20,22 | COMMAND, STATUS u16, observed and unchanged |
| 24..47 | six raw BAR DWORDs, no sizing probe or device access |
| 48 | caps_mask u32: PM=1, MSI=2, MSI-X=4, PCIe=8, vendor-specific=16, PCI-X=32 |
| 52 | caps_state u32; table below |
| 56,60 | number of capability nodes seen, per-function configuration reads u32 |
| 64..67 | PM/MSI/MSI-X/PCIe offsets u8; zero if unavailable |
| 68,70 | PM capabilities and PMCSR u16 |
| 72,74 | MSI control and MSI-X control u16 |
| 76,78 | PCIe capability flags and device control u16 |
| 80,84 | PCIe device capabilities and link capabilities u32 |
| 88,90 | PCIe link control/status u16 |
| 92,96 | MSI-X table and pending-bit-array descriptors u32, not dereferenced |
| 100,104 | vendor-capability count and advertised VirtIO configuration type bitset u32 |
| 108 | malformed/limit offset u32; zero for no error |
| 112..175 | first 32 capability pairs: id u8, offset u8 |

Header-dependent resource fields (subsystem IDs, BARs, IRQ) are collected only for normal header type 0. For other header types they remain zero/unavailable, not proof of absent resources. Basic vendor/device/class/header identity remains available. Record flags: bit0 means PCIe link registers are implemented/read; bit1 means the pair list exceeded 32 entries. The complete mask/count may cover up to 48 nodes even if detail is truncated.

caps_state:

- 0: STATUS does not advertise a capability list; known conventional list absent.
- 1: conventional linked list completely traversed, including unknown IDs.
- 2: malformed pointer, cycle, all-ones header, duplicate known singleton, or known payload outside the 256-byte window. A zero head with CAP_LIST set is malformed at 0x34.
- 3: traversal budget reached with a nonzero next pointer.
- 4: nonstandard function header; capability/resource analysis unsupported.

For states 2/3/4, masks and fields are partial observations. Positive capabilities already read may be useful; an unset mask bit is **not** evidence that the capability is absent. The console marks the list incomplete instead of rendering negative availability. Unknown capability IDs are retained in the pair list without speculative payload reads.

## Interpreting availability

MSI support is separate from `msi_control & 1` (currently enabled). MSI-X vector capacity is `(msix_control & 0x7ff)+1`; enabled is bit15 and function mask bit14. These are advertised capability/control values, not allocated interrupt vectors. PM and device-control data are snapshots, never programmed.

When record flags bit0 is set, link maximum width is link_caps[9:4] and maximum speed code link_caps[3:0]; observed width/speed come from link_status[9:4]/[3:0]. Codes 1..6 correspond to 2.5, 5, 8, 16, 32 and 64 GT/s. Unsupported codes remain raw and display as undetermined. This is **PCIe transport**, not Ethernet speed or network link state. Integrated endpoints without implemented link registers do not get the link-valid flag.

VirtIO bits identify vendor-specific configuration capability types 1..5 when valid metadata is present. They do not report negotiated VirtIO network features. No common/device BAR registers, queues, features, MAC address or network offloads are read or negotiated. BARs/MSI-X descriptors are only raw configuration values; future installation requires separate validation and ownership.

## Read-only boundary and limits

The detector requires x86 PC PCI configuration mechanism 1. It writes **only CF8 selector**, reads CFC and restores the previous selector on completion, including capability errors and inventory truncation. There are no writes to PCI configuration data, BAR sizing probes, COMMAND changes, MSI/MSI-X setup, PCIe control writes, NIC register accesses, memory mapping, queue publication or PMM allocation. Existing I/O/MEM/BusMaster enable bits are observed, not enabled or disabled.

The adapter excludes IRQ around exploration, serializing the shared selector on the current single-CPU model. It does not establish SMP locking or hotplug atomicity. Buses must already be numbered/routed by firmware. Only segment 0 and conventional function numbers 0..7 are scanned; no ECAM, PCIe extended configuration >=0x100, ARI, SR-IOV/AER enumeration, driver operation or packet handling is added. Extended capabilities are unobserved, not claimed absent. Long IRQ exclusion retains the CPU sampler's existing timing limitations.

## Test-only fixture

NET42_TEST=1 links `nett`, which invokes the same parser on synthetic configuration arrays and tests capacity in scratch 0x78000. Results at 0x8d000: magic NET42TST (8 bytes); count/passed/failed u32 at +8/+12/+16; reserved +20; per-case u32 at +24 (1=pass). No fixture writes live PCI configuration or modifies the live network inventory. Scratch is cleared after use. The normal image has no test entry or synthetic configuration backend.

References: [standard PCI register definitions](https://github.com/torvalds/linux/blob/master/include/uapi/linux/pci_regs.h), [QEMU PCI identifiers](https://www.qemu.org/docs/master/specs/pci-ids.html). These are protocol references, not runtime dependencies.
