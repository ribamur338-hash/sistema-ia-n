/* Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
 * Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
 * Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
 * Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE. */
/* A laptop's battery, as BATERIA.MOD publishes it ("bateria"), read again every 10 s. */
#ifndef NUCLEO2_BATERIA_H
#define NUCLEO2_BATERIA_H
#define BATERIA_MAGIC 0x31544142u /* "BAT1" */
struct Bateria {
	u32 magic, version;
	volatile u32 lista;                /* 1 = the numbers are good */
	volatile u32 puesta, enchufado, cargando, porcentaje;
	volatile u32 queda, maxima, diseno;   /* mAh */
	volatile u32 corriente, voltios;      /* mA, mV */
	volatile u32 minutos;              /* left at this pace, unplugged; 0 = not known */
	volatile u32 probar;               /* version 2: 1 = give the low battery alarm once, to hear it ("bateria prueba") */
};
#endif
