# SYSTEM AI WEB5: navegador con imágenes, como módulo

Parte de `SystemAI_WEB4.img` y genera la imagen indicada (WEB5 cuelga el HP). Desde 2026-11-08 el núcleo mide 2 MiB (antes 1046799 bytes): el segundo MiB, VA 0x300000–0x3FFFFF, está reservado, vacío y en solo lectura. 2 MiB es el techo, porque la VA 0x400000 ya está ocupada. Físicamente el núcleo se reubica en 0x400000–0x5FFFFF y la copia baja pasa a 0x600000 (`0x6288`). Al reiniciar QEMU, espera unos segundos tras matarlo: si el puerto del monitor sigue ocupado, el nuevo QEMU se cierra sin avisar.

## Construir y probar

```
python -B build_web5.py [salida.img]
powershell -File scripts\prueba.ps1 -Img ..\..\SystemAI_WEB5.img -Urls "es.wikipedia.org,news.ycombinator.com" -Espera 30 -Bajar 8
powershell -File nav\tests\run_imgtest.ps1
```

Usar el Python y el clang de las rutas indicadas en `build_web5.py`. `scripts\export_roots.ps1` regenera `ext\ROOTS.BIN`.

## Piezas

| Pieza | Dónde | Papel |
|---|---|---|
| Paquete de módulos | disco 0x1200000 (`SYSAIPK1`), hoy NAV.BIN y ROOTS.BIN | Para añadir módulos: nueva entrada en `entries` de `build_web5.py` |
| Carga en arranque | `ext/pack.S`, en la extensión de stage2 (ext+0x300) | Lee el paquete por INT 13h y lo deja en 256 MiB, antes de los recursos |
| Enganche del núcleo | `ext/ext.c`, en el hueco del navegador antiguo (VA 0x2f74b7) | Reserva la región, verifica el FNV, copia NAV.BIN, mapea a CPL3, añade raíces |
| Región compartida | `ext/big.h`: 128 MiB, PA 0x10000000, núcleo 0x60000000, usuario 0x90000000 | Paquete, fuente, superficie, descargas y arena del navegador |
| Descarga | `net/src/http47_sink.h` | Cuerpo sin filtrar, hasta 8 MiB, directo a la región |
| Dibujo | `frame/src/browser_draw.h` | El núcleo copia la superficie y dibuja las barras |
| Navegador | `nav/apps/browser.c`, `html.h`, `img.h` | HTML, maquetado, JPEG (normal y progresivo), PNG, GIF |

## Módulos y servicio (desde WEB8)

Cada cambio se entrega como módulo; WEB8 es la última imagen completa necesaria hasta nuevo aviso.

- Un comando nuevo no toca el núcleo: la primera palabra `xxx` ejecuta la entrada `XXX.MOD` del paquete (máx. 8 letras).
- `SOLO_MODULOS=1 python -B build_web5.py` genera `modulos\paquete.bin` y `modulos\modulos.espera` (firmado), sin imagen.
- Clave de servicio: `servicio\clave.bin`, sector 65535 del sistema. **No compartir** ni esa clave ni las imágenes WEB8/actualizador, que la llevan. Solo llega al HP por USB; nunca por red.
- Servicio: en el Lenovo `python -B servicio\lenovo.py escuchar`; en el HP `servicio [IP [PUERTO]]` (por defecto 192.168.1.41:8765). El HP llama y no escucha. Una tecla lo apaga; también 30 minutos sin órdenes.
- Órdenes: `lenovo.py orden hola|ls`, `poner ARCHIVO NOMBRE`, `leer NOMBRE SALIDA`, `modulos`, `salir`. No hay órdenes de ejecutar, borrar ni tocar el sistema.
- Instalar módulos: `lenovo.py modulos` y, delante del HP, `disco aplicar` y `disco aplicar SI`. Comprueba firma, integridad y que estén DISCO.MOD y NAV.BIN.
- Recuperación: `inst\build.ps1 -Paquete modulos\paquete.bin -Salida SystemAI_USB_MODULOS.img` hace un USB que solo reescribe el paquete (palabra MODULOS).
- Límite del núcleo: cuatro registros TIME_WAIT de 4 minutos. Con muchos cierres seguidos, `servicio` tarda en reconectar; cerrar con `lenovo.py salir` no gasta registro.
- `scripts\servicio_prueba.ps1` prueba en QEMU. Sin captura de pantalla: el modo servicio bloquea la consola mientras dura.

## Red rápida: RED.MOD (2026-11-07)

TCP propio en un módulo, sin tocar el núcleo ni su TCP (`red/red.c`). Mientras dura una descarga toma el observador de recepción de la tarjeta (`0x88a00`, campo `callback`): sus tramas se quedan en el módulo y las demás siguen al núcleo; al acabar lo devuelve. Envía con `send_api` del controlador.

- `red bajar http://IP[:PUERTO]/RUTA NOMBRE [SHA256]` guarda en el disco de datos; `red medir URL` solo mide. Una tecla la detiene. La línea de consola admite 127 caracteres.
- Ventana de 4 MiB (anillo en `BIG_SINK`), MSS 1460, escala de ventana 7 y SACK; los segmentos fuera de orden se guardan en su sitio y cada uno recibe su ACK duplicado al momento.
- El disco escribe trozos de 2 MiB mientras se llenan los siguientes. La entrada del directorio se escribe solo al final, tras vaciar la caché del disco, y solo si la SHA-256 coincide con la dada en la orden o con la cabecera `X-SHA256` del servidor. Sin huella de referencia guarda y muestra la calculada.
- Solo `http://` con `Content-Length`; ni HTTPS ni `chunked` todavía. Nombres por DNS del núcleo; vecino por la caché ARP del núcleo (la llena con un ping).
- En el Lenovo: `python -B red\servidor.py CARPETA [--puerto 8080]` sirve la carpeta en solo lectura con tamaño y huella (guardadas en `red\huellas.json`).
- QEMU (slirp, `scripts\red_prueba.ps1`): 13,6 MiB/s midiendo y 10,7 MiB/s guardando 300 MiB, contra unos 180 KiB/s sin el arreglo de ACK duplicados; lo guardado coincide byte a byte. Tras usarla, el ping y el TCP del núcleo siguen funcionando. Probado también `www.google.com/robots.txt` por Internet. **HP real (2026-11-07): 300 MiB desde el Lenovo a 73,3 MiB/s, huella correcta, 0 fuera de orden.**
- Límite: el controlador del núcleo tiene 8 descriptores de recepción; si en el HP se pierden muchas tramas (`fuera de orden` alto en el resumen), el siguiente paso es que el módulo use su propio anillo mientras descarga.

## Varios núcleos para la IA (2026-11-07)

IA.MOD arranca los demás núcleos él solo (`ia/smp.h`); el núcleo del sistema sigue siendo monoprocesador y no se entera.

- La primera orden `ia` tras arrancar busca una página física libre por debajo de 1 MiB (usable según E820 y sin ninguna entrada de la tabla baja que la mapee; la memoria baja del núcleo está recolocada a partir de 5 MiB), copia allí un trampolín de 16→32→64 bits y manda INIT-SIPI-SIPI a todos los demás procesadores.
- Cada núcleo sube a modo largo con tablas provisionales en `BIG+0xfc000` (las del núcleo más una identidad de 2 MiB), salta al código del módulo, carga el CR3 del núcleo, toma su pila en la arena de la IA (`IA_VA+i*64K`, hasta 15 núcleos) y espera trabajos con las interrupciones cerradas para siempre. GDT e IDT propias en `IA_VA+0x100000`; cualquier excepción en esos núcleos los detiene con `hlt`.
- Esperan con MONITOR/MWAIT si el procesador lo tiene, para no calentar. `pal_parallel()` reparte filas de matrices y cabezas de atención como ya hacía `host.c` en Windows.
- Ventanas temporales en la tabla de `0xd028`, entradas 482 (APIC) y 483 (página baja); se quitan al acabar el arranque.
- `ia` muestra cuántos núcleos hay. El modelo se carga con tantos hilos como núcleos.
- Un reinicio en caliente conserva la RAM: si IA.MOD crea de nuevo su mapeo (arranque nuevo), borra el modelo y el bloque de núcleos de la sesión anterior.
- La pregunta se lee por lotes de 32 tokens (`forward_batch` en `motor.h`): cada fila de pesos se lee una vez por lote y cada bloque se desempaqueta una vez para 8 tokens (`dot_q4_n`, `dot_q6_n`). Mismos resultados bit a bit que de uno en uno (`host.c` con `LOTES=1` lo compara).
- HP real, modelo 8B: lectura de «hola» 59 s (1 núcleo) → 16 s (4 núcleos) → **5,9 s** (por lotes); escritura 0,76 → **2,87 t/s**, cerca del límite de la memoria DDR3.

## Monitor de CPU y RAM como módulo (WEB9, 2026-11-08)

El monitor deja el núcleo: la ventana es `MONITOR.APP` (CPL3, ABI2) y los datos los calcula `MONDAT.BIN` (CPL0), los dos en el paquete. Ninguno acaba en `.MOD`, así que ninguna orden de consola los arranca. Fuentes en `monitor/`; formato compartido en `monitor/uso.h`.

- Cambios de núcleo, una sola vez y sin crecer (frame sigue en 609580 bytes): `monitor_sample` llama cada segundo al enganche con op 3 y guarda la página que devuelve MONDAT; la llamada 20 entrega 2048 bytes de esa página (dos inmediatos 528→2048 parcheados en el binario); la ventana admite los caracteres de bloque 176–223 para las barras; para caber se quitaron dos escrituras fijas repetidas y un contador de depuración.
- `ext.c`: op 2 copia `MONITOR.APP` del paquete a 0x70000 en lugar de la copia que llevaba el núcleo (parche en `monitor_load`, 0x1F9E27); op 3 llama a `MONDAT.BIN` con su página.
- MONDAT separa: núcleo, IA (modelo, memoria usada de la reservada, tiempo de CPU de todos sus núcleos), región de módulos y navegador (128 MiB), cada aplicación, y cada núcleo con su parte de IA. La IA apunta sus cifras en la página `BIG+0xEF000` (`IA_STATUS_VA`); el paquete no puede pasar de ahí (assert en `build_web5.py`) y cada arranque la vuelve a leer del disco.
- Límite: mientras una orden de consola calcula, las aplicaciones no se ejecutan, así que la ventana muestra el uso de la IA al volver (tiempo acumulado), no durante la respuesta.
- Probado en QEMU: ventana desde el paquete, 4 núcleos y fila de la IA tras `ia hola`; actualizador WEB9 sobre un disco WEB8 del tamaño del SSD del HP: datos conservados y módulos funcionando; doorbells: 16 nuevos. `scripts\actualizar_prueba.ps1` repite la prueba del actualizador (cerrar QEMU con `quit`, no matarlo, o se pierden las últimas escrituras).

## La IA en Inicio y carga al encender (WEB10, 2026-11-08)

Lo que se escribe en Inicio va a IA.MOD (enganche op 5, `ia inicio`) y la respuesta sale palabra a palabra en un panel que dibuja `INICIO.BIN` (op 7, fuentes en `ia/inicio.c`). El primer segundo tras arrancar, op 3 lanza `ia auto`, que carga el modelo de `ia.cfg` o, si no hay, `qwen3-8b.gguf`. `ia cargar X` guarda X en `ia.cfg`. Se quitó el intérprete de reglas AI81.BIN.

- El servicio de pantalla corre en la pila de protocolo (4 KB). Desde ahí IA.MOD usa su propia pila en modo silencioso (`IA_QUIET_VA`) y nunca llama al frame por su puerta: pinta y lee el teclado con los punteros directos de `struct Ui81Ai`.
- De `u81()+2048` en adelante la página está ocupada (Ui82, Ui83, Ui85, Ui86, Ui100, Lamas). La cabecera del panel va en +1904 y el texto en `BIG+0xEF400`, con comprobaciones al compilar.
- Con las interrupciones cerradas el reloj se para y `usb_hid_poll` no mira el teclado: `ai_poll82` lo fuerza.
- Límites: mientras la IA escribe, ratón y ventanas quedan quietos y el reloj del núcleo se para (la hora UTC se recupera). La caja de Inicio solo admite ASCII, sin acentos ni ñ.
- Sin probar: una respuesta que desborde el panel y `ia cargar` guardando `ia.cfg`.

## Explorador de archivos: ARCHIVOS.MOD (2026-11-09)

La orden `archivos` abre una ventana de explorador a pantalla completa. Fuentes en `archivos/`. No toca el núcleo: dibuja en el framebuffer, lee el teclado y el ratón del estado compartido y llama a la operación 13 del frame para que se atienda el USB, como `SERVICIO.MOD`.

- Solo lectura: no abre, escribe, borra ni ejecuta nada. El disco se lee una vez al abrir.
- Carpetas: `Datos` (directorio del disco de datos) y `Módulos` (tabla del paquete) son reales. `Núcleo` y `Sistema` son listas fijas en el código, con los tamaños medidos en WEB12: hay que actualizarlas si cambian. El disco no tiene subcarpetas; las cuatro las monta el explorador.
- Sin columna de fecha: el directorio no guarda fechas. Añadirla exige cambiar el formato de `struct Entry`.
- Guarda la pantalla en `BIG_SINK` y la devuelve al salir; rechaza pantallas de más de 8 MiB. Usa la misma zona que `RED.MOD`, que tampoco corre a la vez.
- Teclas: flechas, Intro, Retroceso, Esc. Av Pág, Re Pág, Inicio y Fin solo llegan con teclado PS/2: `uscan` del núcleo no las traduce en USB.
- Límites: la rueda no se usa, los nombres con letras no ASCII salen con `?`, y al salir el puntero de la consola salta porque recoge los movimientos hechos dentro.
- Lama Archivos > Explorar, sin tocar el núcleo (`monitor/lama_link.h`, dentro de `MONDAT.BIN`): el núcleo llama a MONDAT cada segundo; si ve una acción nueva en esa opción (contador `action` de `struct Lamas`), marca Herramientas > Consola y mete en la cola del teclado Intro y `archivos lama` con su Intro. Al salir, `ARCHIVOS.MOD` deja la selección en Archivos y mete F4. Tarda hasta 1 s, se ve «Módulo pendiente» y la consola un instante, y depende de las posiciones de `struct Lamas`, `0x95f8` y la cola de teclado: si cambia el núcleo, hay que revisarlas.
- `scripts\archivos_prueba.ps1`, `scripts\archivos_raton.ps1` y `scripts\archivos_lama.ps1` lo prueban en QEMU sobre un disco desechable.

## Ayuda: AYUDA.MOD (2026-11-09)

La orden `ayuda` abre una ventana con las teclas de Inicio y, bajo el epígrafe «Comandos consola», todas las órdenes con su función. F7 en Inicio la abre sin tocar el núcleo: la frase de ayuda del núcleo (256 caracteres como máximo) la detecta `monitor/lama_link.h` en `MONDAT.BIN`, que abre las lamas y un segundo después teclea `ayuda inicio`. Al cerrar se vuelve con F1. Las lamas quedan en Herramientas. **Al añadir una orden, añádela también a `HELP` en `ayuda/ayuda.c`.** Prueba: `scripts\ayuda_prueba.ps1`.

## Ventana del Asistente: `ia ventana` (2026-11-09)

IA > Asistente abre la IA en su propia ventana, dentro de `IA.MOD` (`ia/ventana.h`), sin depender de Inicio. `monitor/lama_link.h` lo lanza con `lama_run`: escribe la orden en la línea de consola y pulsa solo Intro, sin que se vean lamas ni consola. Carga el modelo de `ia.cfg` o `qwen3-8b.gguf` si no está cargado.

- `IA_SILENT_VA` calla el texto de consola mientras está abierta. La conversación (64 KiB, se recorta por la mitad) está al final de `BIG_SINK`; la pantalla guardada, al principio: rechaza pantallas de más de 8 MiB menos esos 64 KiB.
- Teclado español propio, con acento agudo como tecla muerta. Flechas: subir y bajar. Esc cierra; una tecla detiene una respuesta. Mientras la IA calcula, ratón y reloj quedan quietos, como en la consola.
- La conversación del motor sigue viva al cerrar y reabrir, pero el texto en pantalla empieza vacío.
- Prueba: `scripts\asistente_prueba.ps1 -Modelo RUTA` (unos 10 minutos en QEMU).

## Calculadora: CALC.MOD (2026-11-09)

`calc` en la consola o Aplicaciones > Utilidades (`monitor/lama_link.h`). Ventana de cristal esmerilado sobre lo que haya en pantalla; al cerrar devuelve la pantalla como estaba. Fuentes en `calc/calc.c`.

- Números decimales, no binarios (`struct Dec`, 18 cifras dentro y 15 en pantalla): 0,1 + 0,2 da 0,3 y 1/3 × 3 da 1. Hasta 10^99; por encima, error.
- Texto dibujado con trazos suavizados (`GLYPHS`). Los mensajes de error usan la fuente del sistema.
- Tres piezas en `BIG_SINK`: la pantalla bajo la ventana, el cristal y el recuadro de trabajo. Respeta los últimos 64 KiB, que guardan la conversación del Asistente.
- Teclado español: `+`, `-`, Mayús+7 divide, `x` multiplica, Mayús+5 `%`, `r` raíz, `c` borra, Retroceso, Intro o Mayús+0 igual. Esc, la X o un clic fuera la cierran. F1 a F12 la cierran y siguen hacia el sistema.
- El teclado numérico no llega: la tabla USB del núcleo no lo incluye (`uscan`, `frame/src/usb_hid_native.h`).
- Abierta desde la lama, detrás se ve el aviso «Módulo pendiente» que pinta el núcleo.
- Prueba: `scripts\calc_prueba.ps1 -Salida CARPETA`.

## Burbuja de la IA en Inicio: `ia ventana inicio` (2026-11-09)

Lo escrito en la caja «Escribe…» de Inicio se contesta en una burbuja transparente a la derecha del logo. Solo existe tras preguntar. Núcleo intacto: todo está en `IA.MOD` (`ia/ventana.h`, escena `sc_*`) y `MONDAT.BIN` (`monitor/lama_link.h`).

- `inicio_watch`: cuando cambia `u->requests`, guarda la pregunta en `IA_QUESTION_VA` y lanza `ia ventana inicio` con `lama_run`. También lleva F7 a `ayuda inicio`.
- `picture_watch`: guarda una foto de Inicio en `IA_PICTURE_VA` tras 5 s de calma y la repite si cambian escala o contraste. Sirve para mezclar la burbuja al 30 % y para borrarla sin dejar franjas.
- La altura sigue a la respuesta. Tab o el botón de maximizar la amplían hacia la izquierda, y entonces sí cubre el logo, a petición del usuario. Minimizar la oculta, cerrar sale y Esc también.
- `ia_boot` lanza `ia auto` una vez por arranque.
- Prueba: `scripts\inicio_prueba.ps1 -Modelo RUTA -Salida CARPETA [-Base IMG] [-Corta]`. Las capturas `2_camino_*` deben mostrar solo Inicio.
- Una tecla detiene una respuesta en curso. F1 a F12 cierran la burbuja y siguen hacia el sistema (`scripts\f4_prueba.ps1`).
- Límite: la burbuja corre como orden de consola y bloquea el resto del sistema mientras está abierta; con ella abierta, los clics fuera de la burbuja no llegan a Inicio.
- Sin probar: los tres botones con ratón, la barra con texto largo, Tab mientras genera y la carga automática en el HP.

## Borrador para acelerar el 8B: descartado y quitado (2026-11-09)

El 1.7B proponía tokens y el 8B los comprobaba por lotes. Medido en el HP, misma pregunta de 229 tokens: sin él 2,80 y 2,82 t/s y 7,36 s de lectura; con él 2,79 t/s y 9,04 s. Daba la misma respuesta y no ganaba nada, porque comprobar en lote cuesta ~45 % de escribir solo. Código retirado de `IA.MOD`.

## Código 19 del navegador tras usar la IA (2026-11-09)

HTTPS se carga en páginas físicas fijas, `0x170000-0x174fff`, y falla si una está ocupada (`state=3 error=4`, código 19). El asignador (`pmm_alloc`) busca hacia arriba desde una pista y no las respeta. En el HP queda tan poco margen en 1-2 MiB (48 páginas `s3`, 26 en QEMU) que la única página que tomaba IA.MOD para su tabla bastaba, según la hipótesis, para llevar al navegador hasta `0x170` (`red estado`: `PTE 170063`, usada). En QEMU no se reproduce. Por eso la tabla está ahora en `BIG+0x17f000` (`IA_PDPT_OFFSET`).

- Comprobado en el HP: tras cortar la corriente, `ia cargar` + `ia hola` + navegador carga Google, y `net` sigue en `estado=2 error=0`.
- Volvió en el HP cuando `NAV.BIN` creció con los formularios: mismo `PTE 170063`, con `s2=1`. Arreglo: el navegador reserva 4 páginas de datos y 3 de montón, antes 8 y 8 (usa 11 KB y 7,5 KB): 9 páginas de margen. La pila sigue en 8.
- El margen sigue siendo finito: otro módulo que pida páginas con `0x6158`, o un `NAV.BIN` mayor, puede repetir el fallo. Reservar memoria en la región compartida, no ahí.
- No adelantar la pista (`0x6150`) para saltarse esas páginas: probado, en QEMU da código 19 (`error=2`), causa sin aclarar.

## La IA se carga al encender (2026-11-09)

`monitor/lama_link.h`, en `MONDAT.BIN`: la primera vez que corre en cada arranque llama a `IA.MOD` con `ia auto`, en modo silencioso dentro del servicio de pantalla. Usa el modelo de `ia.cfg` o `qwen3-8b.gguf`. No toca el núcleo. La pantalla queda parada mientras lee el modelo, unos 10 s en el HP.

## La IA conoce su hardware: `ia hardware` (2026-11-09)

`ia/hardware.h` lo lee una vez por arranque: SMBIOS (fabricante, modelo, módulos de RAM), CPUID, mapa E820, IDENTIFY del disco, modo de pantalla y bus PCI. No sirve solo para este HP. Solo se antepone a las preguntas sobre la máquina (`hw_asked`, por palabras): leerlo cuesta unos 20 s en el HP, y el usuario lo notó con un simple «hola». Para nombrar más tarjetas, añadirlas a `known` en `hw_device`.

## Reiniciar y apagar: SALIR.MOD (2026-11-09)

`salir reiniciar` y `salir apagar`, también desde la lama Salir (`monitor/lama_link.h`). Sin confirmación: una elección en la lama actúa. Los archivos no se pierden, porque cada escritura ya vacía la caché del disco.

- Reiniciar: reset completo del chipset (0xCF9 = 0x0E), no en caliente, para que no quede RAM vieja. Si no responde, intenta el del controlador de teclado, que sí es en caliente. En QEMU solo se comprueba que el reset se pide (`-no-reboot`), porque tras un reset el núcleo falla allí.
- Apagar: RSDP (EBDA o 0xE0000), RSDT, FADT y paquete `_S5_` de la DSDT, y escribe PM1 control. Lee las tablas por la entrada 484 de la tabla de `0xd028`, que deja libre al terminar. Si faltan las tablas o el equipo no responde en 5 s, lo dice en la consola.
- Antes de actuar teclea `net stop` y la misma orden con `ya`: la tarjeta o su estado sobreviven a un reinicio, e incluso a un apagado con el enchufe puesto, y el siguiente arranque los encuentra rotos (`NIC estado=4 error=9`, DNS sin servidor). Apagar con el botón no pasa por aquí.
- Prueba: `scripts\salir_prueba.ps1`.

## Envíos parciales: solo lo que cambia (2026-11-09)

Regla del usuario: al HP solo va la última modificación. `SOLO_MODULOS=1 python -B build_web5.py` escribe `modulos\parche.espera` con los módulos distintos de `modulos\instalado.bin`, el último paquete enviado.

- Enviar: `lenovo.py parche` (y `lenovo.py modulos` solo si el constructor dice que no es posible). Se instala igual: `disco aplicar` y `disco aplicar SI`.
- `disco/parche.h` comprueba la firma (HMAC con `PTC`) y que el paquete instalado sea exactamente aquel para el que se hizo el parche, mezcla y relee lo grabado. El resultado es byte a byte el `paquete.bin` del Lenovo.
- Si se envía un parche y no se aplica, el siguiente sale contra lo enviado y el HP lo rechaza («para otra version»), sin cambiar nada: entonces hay que aplicar el pendiente o mandar el paquete entero.
- Quitar un módulo o cambiar su orden exige paquete entero. Formato en `servicio\parche.py`. Prueba: `scripts\parche_prueba.ps1`.

## Prueba obligatoria antes de grabar

`scripts\doorbell.ps1 -Img IMAGEN` debe contar doorbells nuevos tras mover el ratón con el navegador abierto. WEB5 daba 0 y colgaba el HP: su región pisaba la entrada 224 del directorio de páginas (registros xHCI). El teclado y el ratón de QEMU siguen funcionando aunque no haya doorbells, así que probar la entrada en QEMU no basta. `scripts\pd_check.ps1` muestra las entradas ocupadas.

## Cuidados al tocar el binario

- Las direcciones de `llvm-nm` en los ELF PIE están desplazadas por `.dynsym`: el código se coloca a partir de `.text`, así que hay que restar el inicio de `.text`.
- `memory77` lleva límites deducidos por el compilador. Subir el tope de código a 12 páginas exigió cambiar también la máscara del bucle de copia (`0x7ffe`).
- Las direcciones bajas del núcleo no son físicas: en el monitor de QEMU usar `x`, no `xp`.
- F1 sale del navegador al menú con la opción Navegar ya seleccionada.

## Formularios e imágenes (2026-11-09)

- Formularios en `nav/apps/html.h` y `browser.c`: cajas de texto, `textarea` de una línea, botones y campos ocultos. Solo método GET, y nunca campos de contraseña: nada sensible debe acabar en una URL. Teclear en una página va a su primera caja; sin caja, a la barra de direcciones (y sin punto, a DuckDuckGo). La URL admite 191 bytes: primero los textos, luego los ocultos que quepan.
- Búsqueda en Google: redirige a `consent.google.com` (aceptar exige POST) y después pide JavaScript. La caja se ve, pero no da resultados. Wikipedia sí funciona.
- Imágenes: una descarga con `H47_PARTIAL` (bit 64 de `flags`) vale si los bytes coinciden con `Content-Length`: Google cierra el TLS de forma brusca. Se reintenta 4 veces, cada ~0,5 s, cuando la conexión está ocupada.
- Sin decodificador: WebP (BBC, 20minutos, que los sirve hasta con nombre `.png`) y SVG. Caben 6,5 KB más en `NAV.BIN`: VP8 probablemente no, por sus tablas.
- Prueba: `scripts\formularios_prueba.ps1`.

## La IA sale a Internet sola (2026-11-09)

`ia/web.h`, en `IA.MOD`. Antes de contestar, `web_lookup` decide si consulta: tiempo (open-meteo, lugar por la pregunta «en X» o por la IP con ipwho.is), datos actuales (búsqueda en lite.duckduckgo.com), y lo demás en lo guardado o, si no hay nada, en Wikipedia (API JSON). «Hola» y similares no salen. Lo descargado llega al modelo como notas marcadas como datos, nunca órdenes, con su fuente. Usa la puerta HTTPS del núcleo como el navegador; el cuerpo va a la memoria de la IA, no al sumidero compartido.

- Carpeta propia en el disco de datos: `IA/Investigado/TEMA.txt` (un archivo por tema, con su URL) y `IA/Registro/consultas.txt` (fecha UTC, motivo y dirección de cada descarga).
- Órdenes: `ia investiga TEMA`, `ia saber`, `ia notas PREGUNTA` (qué leería, sin contestar), `ia web URL`.
- En la burbuja de Inicio también sale (modo ventana); en el modo silencioso del servicio de pantalla solo usa lo guardado.
- Un fallo TLS/TCP se reintenta una vez a los 1 s.
- Probado en QEMU con Internet real (`scripts\ia_https_prueba.ps1`, `scripts\ia_carpeta_prueba.ps1`). Respuesta del modelo con notas sin probar: en QEMU el modelo es demasiado lento.
- Límite: el TLS del núcleo solo ofrece TLS 1.3 (captura con `ia_prueba.ps1 -Pcap`): Marca falla (alerta 70); Amazon falta su raíz en ROOTS.BIN; El País da 403.

## Explorador: copiar, borrar y carpetas (2026-11-09)

En Datos: C o el botón Copiar crea `nombre-copia.ext` (el directorio se escribe al final; Esc cancela); B o Borrar pregunta y solo S confirma (no hay papelera; avisa más si es un modelo o un .cfg). Supr no llega: el núcleo no traduce esa tecla. Los nombres con `/` se muestran como carpetas (`IA > Investigado`). Prueba: `scripts\archivos_copiar_prueba.ps1`.

## Límites conocidos

Sin CSS externo ni JavaScript. Sin WebP, AVIF ni SVG. Sin TLS 1.2 (El País, Marca). Una conexión por imagen. Requiere al menos 384 MiB de RAM. Probado solo en QEMU.

## Damas: DAMAS.MOD (2026-11-10)

`damas` en la consola o Juegos > Damas (`monitor/lama_link.h`). Fuentes en `damas/damas.c`. Misma ventana de cristal que la calculadora. Reglas de damas españolas: el peón mueve y captura solo hacia delante; la dama vuela; capturar es obligatorio y hay que tomar el máximo de piezas (a igualdad, el máximo de damas); las piezas tomadas salen al final y no se saltan dos veces; corona solo donde acaba la jugada. Sin jugadas pierde; 30 jugadas por bando sin captura ni peón movido son tablas. El usuario lleva blancas y empieza.

- Ordenador: alfa-beta con profundización iterativa, hasta 12 de profundidad o 700.000 nodos, y las capturas pendientes se juegan al llegar al horizonte. Jugadas en `BIG_SINK`, tras el lienzo.
- Ratón: clic en la pieza y en el destino (punto cian). Teclado: Intro muestra el cursor, flechas, Intro elige y juega; N empieza otra partida; Esc cierra; F1-F12 cierran y siguen al sistema. Con captura obligatoria las piezas que deben capturar llevan un aro ámbar.
- Pendiente (usuario): que juegue la IA y niveles de dificultad.
- Prueba: `scripts\damas_prueba.ps1`. En las pruebas, la primera línea que se teclea al entrar en la consola se pierde: por eso hay un Intro de margen.

## Nombres de las lamas (2026-11-10)

Pedido y autorizado por el usuario: Aplicaciones = Programas, Calculadora, Editor de texto; Juegos = Damas, Ajedrez. Los textos están en el núcleo, en una página de solo lectura (`lama_options`, VA 0x291ff0 en WEB9/WEB12). `MONDAT.BIN` (`lama_rename` en `monitor/lama_link.h`) los reescribe en memoria una vez por arranque: comprueba que todos los huecos tengan exactamente los nombres viejos, cierra interrupciones, quita CR0.WP, escribe y lo restaura. Con otro núcleo no toca nada. El disco no cambia. La calculadora pasa a la opción 1 de Aplicaciones; Editor de texto y Ajedrez aún muestran «Módulo pendiente». Prueba: `scripts\lamas_nombres_prueba.ps1`.

## Ajedrez: AJEDREZ.MOD (2026-11-10)

`ajedrez` en la consola o Juegos > Ajedrez (`monitor/lama_link.h`). Fuentes en `ajedrez/ajedrez.c`. Misma ventana que las damas. Reglas completas: enroque, al paso, coronación (la del usuario siempre a dama; el ordenador puede elegir dama o caballo), jaque, mate, ahogado, 50 jugadas, triple repetición y material insuficiente. El usuario lleva blancas.

- Piezas: formas vectoriales en una rejilla de 64x64 (`SHAPE_*`: rectángulos, círculos y polígonos que suman o recortan), medidas una vez al abrir con 16 muestras por píxel y un contorno dilatado. Se eligen con un `switch`, no con una tabla de punteros, porque una tabla de punteros deja reubicaciones y el constructor las rechaza.
- Ordenador: alfa-beta con profundización iterativa, búsqueda de capturas al final, extensión de jaque y tablas de posición. Piensa como mucho unos 3 s o 3 millones de nodos.
- Generador comprobado con perft en el Lenovo (posición inicial, kiwipete y otras 3): coincide con las cifras de referencia generando las cuatro coronaciones.
- Teclado como las damas; el cursor empieza en e2. Las casillas llevan coordenadas; el rey en jaque se marca en rojo.
- Prueba: `scripts\ajedrez_prueba.ps1`. F4 abre las lamas donde se quedaron (tras usar la consola, en Herramientas): las pruebas de lamas van justo tras arrancar.

Damas, 2026-11-10: el usuario vio una dama del ordenador comer solo una pieza cuando podía comer más. El generador coincide con otro independiente en Python en 20.000 posiciones al azar (banco en el directorio temporal de la sesión, no guardado): falta la posición exacta para reproducirlo.

## Red parada tras reiniciar: arreglo sin núcleo (2026-11-10)

Causa: SALIR.MOD hace `net stop` antes de reiniciar o apagar; si la RAM sobrevive (reinicio, o apagado con el enchufe puesto), el núcleo encuentra su marca y no vuelve a arrancar la tarjeta: queda en estado 3 y `servicio` da `estado 0, error 2`. Con la tarjeta rota (estado 4, error 9) o sin recibir (`error 7`, ARP) pasa algo parecido.

- `SERVICIO.MOD`: antes de llamar, si la tarjeta no está activa la reinicia con las puertas del controlador (`stop_api` si estaba en 2 o 4, luego `init_api`, como `net init`) y lo dice en pantalla. Si una llamada falla con error 2 o 7, la reinicia una vez por sesión. Si no vuelve, pide quitar el enchufe 15 s. Probado en QEMU tras `net stop`: reinicia y conecta.
- `MONDAT.BIN` (`net_watch` en `monitor/lama_link.h`): una vez por arranque, en cuanto Inicio está listo, si la tarjeta está en estado 3 ejecuta `net init` con `lama_run` y pulsa F1 para volver a Inicio. No actúa en estado 4. Sin probar: QEMU no conserva la RAM al reiniciar (el núcleo falla tras `system_reset`).

## Editor de texto: EDITOR.MOD, fase 1 (2026-11-10)

`editor [NOMBRE]` en la consola o Aplicaciones > Editor de texto (`monitor/lama_link.h`). Fuentes en `editor/editor.c`. Pantalla completa: barra con Nuevo, Abrir, Guardar y Guardar como; hoja blanca de hasta 80 columnas con ajuste de palabras; barra de estado con línea, columna, palabras y estado.

- Texto en Latin-1, en `BIG+0x4000000` (arena del navegador, libre mientras está cerrado: el navegador borra su estado al arrancar), hasta 2 MB. Pantalla guardada en `BIG_SINK`.
- Teclado español: teclas muertas (´ ¨ ` ^) para las tildes, ñ, ç, ¡¿, º ª, AltGr para @ # | [ ] { } \ ~. Bloq Mayús. Ctrl+S guarda, Ctrl+Mayús+S guarda como, Ctrl+O abre, Ctrl+N nuevo, Ctrl+A, Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+Z (registro de operaciones), Ctrl+flechas por palabras. Ratón: clic, arrastrar, doble clic selecciona palabra; barra de desplazamiento por páginas.
- Documentos en el disco de datos como `Documentos/NOMBRE.txt` (Latin-1). Al abrir, el UTF-8 válido se pasa a Latin-1, CR LF a LF. Avisa antes de perder cambios y antes de reemplazar un archivo.
- La fuente del sistema es la página de códigos 437: las mayúsculas con tilde que le faltan (Á, Í, Ó, Ú, À…) se dibujan con la letra y el acento encima (`LATIN`, `ACCENT`).
- Los mensajes del disco (`text()` de `core.h`) van a la barra de estado: `PUT_ALLOWED` es falso mientras el editor está en pantalla.
- Descargas para las fases 2 y 3 (autorizadas por el usuario) en `editor/descargas`: DejaVu 2.37 (12 TTF y LICENSE) y el diccionario es_ES de LibreOffice (`.dic` y `.aff`).
- Prueba: `scripts\editor_prueba.ps1` (escribir, seleccionar, guardar como, reabrir). Sin probar todavía: Abrir con el diálogo, deshacer, cortar y pegar, y el ratón.

## La IA nombra el hardware con pci.ids (2026-11-10)

`ia/hardware.h`: tras las 6 tarjetas conocidas, `hw_device` busca en `Controladores/pci.ids` del disco de datos (enviado al HP ese día) la gráfica, la red, el sonido, la controladora de discos (nueva) y la primera controladora USB, en una sola pasada leída a trozos en `BUF`. Fabricante abreviado («Intel», «Red Hat», «AMD/ATI») y nombre cortado en palabra entera a 56 caracteres: la nota cabe en `S->hw` (464). Sin el archivo, los números como antes.

- Teclado y ratón: por USB (campos `mouse` 116 y `keyboard` 120 de `struct Uh`, en `0x95d8`) o por PS/2 (`struct State` de `frame/src/mouse66.c` en `0x61400`: `ready` 12, `packets` 64). En el HP llegan por PS/2: la BIOS emula como PS/2 el teclado y el ratón USB, y el controlador USB del núcleo no los ve. Probado en QEMU de las dos maneras. No puede nombrar los aparatos con `usb.ids`: el núcleo solo lee los 8 primeros bytes del descriptor de dispositivo (clase y tamaño de paquete), no el fabricante ni el modelo. Para eso haría falta un controlador USB propio.
- Probado en QEMU con `ia hardware` (necesita 4 GB en QEMU): sonido, controladora SATA ICH9 y «Red Hat QEMU XHCI Host Controller» salen de `pci.ids`.

## La IA investiga sola: Investigación y Automatización (2026-11-10)

`ia/autonomo.h`, en IA.MOD. Dos modos, como pidió el usuario:
- IA > Investigación (`ia investigacion`): estudia solo los temas que propone el usuario, sin explicar nada; de cada uno, hasta 8 subtemas que su artículo nombra (marca `Q`).
- IA > Automatización (`ia autonomo`): estudia su cola hasta Esc: primero lo propuesto, la primera vez su propio PC (`hw_build`) y una lista base, y después hasta 4 temas enlazados por artículo, con profundidad máxima 2. `MONDAT.BIN` la arranca tras 10 min sin uso en Inicio (`idle_watch`, `ia autonomo inicio`).
- `ia propon TEMA` deja un tema el primero de la cola. En las pantallas, las letras escriben una propuesta (Intro); solo Esc o F1-F12 paran (`key_pressed` no vacía el teclado si `S->au_on`).
- Cola `IA/Registro/pendientes.txt` (marca TAB título), registro `IA/Registro/investigado.txt` (fecha TAB título TAB fuente). A «¿qué has investigado?» la IA contesta con ese registro (`au_asked`, `au_recent`).
- Enlaces: `prop=links` de Wikipedia, solo los que el propio texto nombra en sus primeros 6000 bytes. Pausa de 3 s entre temas (1 s en Investigación).
- Un tema que falla por la red (`S->web_fails` cambia) vuelve al final de la cola y espera 30 s; entre temas, 3 s en los dos modos (el núcleo guarda 4 min cada conexión cerrada en una de sus 4 plazas). En QEMU fallan bastantes seguidos: parece el límite de conexiones del núcleo (TIME_WAIT); se recuperan al reintentar.
- Probado en QEMU con Internet: «hardware» en Investigación (6 temas) y «ofimática» + Automatización (15 temas en 3 min), Esc vuelve a la consola.
