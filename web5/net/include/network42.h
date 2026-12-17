/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* SYSTEM AI native PCI network inventory v1; supervisor SysV x86-64. */
#ifndef SYSAI_NETWORK42_H
#define SYSAI_NETWORK42_H
#include <stdint.h>
#include <stddef.h>
#define SYSAI_NET42_ADDRESS 0x8f400u
#define SYSAI_NET42_BYTES 2944u
#define SYSAI_NET42_CAPACITY 16u
#define SYSAI_NET42_READY 1u
#define SYSAI_NET42_TRUNCATED 2u
#define SYSAI_NET42_CAPS_NONE 0u
#define SYSAI_NET42_CAPS_COMPLETE 1u
#define SYSAI_NET42_CAPS_MALFORMED 2u
#define SYSAI_NET42_CAPS_LIMIT 3u
#define SYSAI_NET42_CAPS_UNSUPPORTED_HEADER 4u
#define SYSAI_NET42_PM 1u
#define SYSAI_NET42_MSI 2u
#define SYSAI_NET42_MSIX 4u
#define SYSAI_NET42_PCIE 8u
#define SYSAI_NET42_VENDOR_CAP 16u
#define SYSAI_NET42_PCIX 32u
#define SYSAI_NET42_LINK_REGISTERS_VALID 1u
#define SYSAI_NET42_CAP_DETAIL_TRUNCATED 2u

typedef struct SysaiNet42Cap {uint8_t id,offset;} SysaiNet42Cap;
typedef struct SysaiNet42Device {
 uint32_t bdf; /* segment 0; bus<<8 | device<<3 | function */
 uint16_t vendor,device;
 uint8_t revision,progif,subclass,class_code;
 uint8_t header,irq_line,irq_pin,flags;
 uint16_t subvendor,subdevice,command,status;
 uint32_t bar_raw[6];
 uint32_t caps_mask,caps_state,caps_count,config_reads;
 uint8_t pm_offset,msi_offset,msix_offset,pcie_offset;
 uint16_t pm_caps,pm_csr,msi_control,msix_control,pcie_flags,device_control;
 uint32_t device_caps,link_caps;
 uint16_t link_control,link_status;
 uint32_t msix_table,msix_pba,vendor_caps,virtio_cfg_types,error_offset;
 SysaiNet42Cap caps[32]; /* first min(caps_count,32); mask may cover all 48 */
} SysaiNet42Device;

typedef struct SysaiNet42Info {
 char magic[8]; /* SYSAINET */
 uint16_t version,header_size; /* 1,128 */
 uint32_t status,count,total,dropped,capacity,record_size,cap_limit;
 uint64_t generation,config_reads,refresh_entry,info_entry;
 uint32_t saved_cf8,restored_cf8,cap_errors,flags;
 uint64_t records_address;
 uint8_t reserved96[32];
 SysaiNet42Device devices[SYSAI_NET42_CAPACITY];
} SysaiNet42Info;
typedef const SysaiNet42Info *(*SysaiNet42Query)(void);
typedef const SysaiNet42Info *(*SysaiNet42Refresh)(void);
_Static_assert(sizeof(SysaiNet42Device)==176,"network record size");
_Static_assert(offsetof(SysaiNet42Device,caps_mask)==48,"capability offset");
_Static_assert(offsetof(SysaiNet42Device,caps)==112,"capability detail offset");
_Static_assert(offsetof(SysaiNet42Info,devices)==128,"network header size");
_Static_assert(sizeof(SysaiNet42Info)==2944,"network inventory size");
_Static_assert(SYSAI_NET42_ADDRESS+sizeof(SysaiNet42Info)<=0x90000u,"inventory below IDT");
/* Boot initializes the inventory. Validate magic/version/status before use.
 * refresh_entry rescans and returns this snapshot; info_entry returns it unchanged.
 * Names shown in net are a small catalog; raw PCI IDs identify all detected NICs.
 * Pointers are borrowed and privileged. Copy before another refresh; no ring-3 API.
 * Only configuration <=0xff is available; no ECAM/extended capabilities or NIC I/O.
 */
#endif
