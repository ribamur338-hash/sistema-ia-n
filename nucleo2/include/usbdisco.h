/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* A USB memory stick, as USB.MOD publishes it: k->find("usb.disco") (2026-11-19). Bulk-only SCSI, 512-byte
 * sectors, the first stick connected. Any buffer will do: the driver copies through its own. 1 = done. */
#ifndef NUCLEO2_USBDISCO_H
#define NUCLEO2_USBDISCO_H
#define USBDISCO_MAGIC 0x4b534455u /* "UDSK" */
struct UsbDisco {
	u32 magic, version;
	int (*abrir)(void);                                   /* finds the stick and reads its size; 1 = ready */
	int (*leer)(u64 lba, void *data, u32 sectors);
	int (*escribir)(u64 lba, const void *data, u32 sectors);
	int (*vaciar)(void);                                  /* the stick's own cache to flash (before pulling it out) */
	volatile u64 sectores;
	volatile u32 presente, conectadas;                 /* conectadas: sticks plugged in now (abrir not needed) */
	char nombre[40];                                      /* maker and model, from INQUIRY */
	char error[80];
};
#endif
