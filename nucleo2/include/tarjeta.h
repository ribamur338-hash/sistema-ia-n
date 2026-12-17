/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* The network card service TARJETA.MOD publishes as "tarjeta": raw Ethernet frames in and out.
 * The card is polled from the clock (every 2 ms); each received frame goes to the receiver set with
 * recibir(), from the clock interrupt: the receiver must be short and never wait. */
#ifndef NUCLEO2_TARJETA_H
#define NUCLEO2_TARJETA_H
#define TARJETA_MAGIC 0x4a525454u /* "TTRJ" */
typedef void (*Receptor)(const u8 *frame, u32 len);
struct Tarjeta {
	u32 magic, version;
	int (*enviar)(const u8 *frame, u64 len);   /* 14..1514 bytes; 1 = sent */
	int (*recibir)(Receptor r);                /* 0 removes it; 1 = set */
	int (*reiniciar)(void);                    /* the automatic repair: PHY power cycle (LANPHYPC) and start again */
	volatile u32 state, error, link, speed;    /* state 2 = running, 3 = stopped, 4 = broken; speed in Mb/s */
	u8 mac[8];
	volatile u64 tx, rx, drops, timeouts;
	int (*parar)(void);                        /* before restarting or powering off: the card's state must not survive */
};
#endif
