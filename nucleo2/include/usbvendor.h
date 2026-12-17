/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* A vendor-class USB device (class 0xff with bulk endpoints), as USB.MOD publishes it: k->find("usb.vendor")
 * (2026-11-23, for the Wi-Fi adapter: Realtek RTL8811CU, 0bda:c811). The first such device connected.
 * ctrl waits (not from the clock); enviar, recibir and devolver never wait and may be called from the clock.
 * Received data come in RX_N buffers of RX_SIZE bytes, in order: recibir gives the next one filled, devolver
 * gives it back to the device. 1 = done. */
#ifndef NUCLEO2_USBVENDOR_H
#define NUCLEO2_USBVENDOR_H
#define USBVENDOR_MAGIC 0x4e445655u /* "UVDN" */
#define USBVENDOR_RX_N 8u
#define USBVENDOR_RX_SIZE 32768u
#define USBVENDOR_TX_N 32u
#define USBVENDOR_TX_SIZE 8192u
struct UsbVendor {
	u32 magic, version;
	volatile u32 presente;                 /* 1 while connected and set up; a new connection changes generacion */
	volatile u32 generacion;
	volatile u32 vid, pid, nout;           /* nout: bulk OUT endpoints (pipes 0..nout-1, in descriptor order) */
	u8 out_ep[4], in_ep, pad[3];
	/* A control transfer on endpoint 0 (reqtype bit 7 = in), at most 512 bytes. */
	int (*ctrl)(u8 reqtype, u8 request, u32 value, u32 index, void *data, u32 len);
	int (*arrancar)(void);                 /* posts the receive buffers (once, after the device is ready) */
	int (*enviar)(u32 pipe, const void *data, u32 len);   /* queued; 0 = no free slot or too big */
	int (*recibir)(const u8 **data, u32 *len);           /* the next buffer filled; 0 = none yet */
	void (*devolver)(void);                               /* the buffer recibir gave, back to the device */
	volatile u64 tx, rx, tx_errors, rx_errors;
	volatile u32 error;                    /* the controller's last code, for the log */
	volatile u32 tx_libres;                /* free transmit slots */
};
#endif
