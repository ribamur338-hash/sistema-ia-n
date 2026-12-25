**Español** · [English](README.en.md) · [Français](README.fr.md) · [Deutsch](README.de.md)

# Sistema IA Ñ 1.0

Sistema operativo propio para PC x86-64: núcleo en ensamblador, módulos en C e inteligencia artificial integrada.

![Pantalla de Inicio](capturas/inicio.png)

![Las lamas: todas las aplicaciones](capturas/lamas.png)

## Novedades (25 de diciembre de 2026)

- **Volumen:** altavoz con barra en Inicio y en el pie de las lamas. Un clic en el altavoz quita el sonido y otro lo devuelve. En la consola, `volumen N`.
- **Temperatura:** ventana nueva en Herramientas, con la mínima, la máxima y los últimos 10 minutos. En la consola, `termico`.
- **Salvapantallas:** un reloj sobre negro que cambia de sitio a los 5 minutos sin uso, sin parar los programas. En la consola, `pantalla`.
- **Batería (portátil probado):** aviso con pitidos y un cartel al llegar al 20 %, y cada 2 minutos desde el 10 %, hasta que se enchufa. En la consola, `bateria prueba`.
- **Voz:** el programa de voz y la IA atienden cada uno por su nombre, Tomás y Lucía. Está en pruebas.
- **IA que ve imágenes:** practica sola, comparando lo que describe con descripciones correctas, y prueba reglas propias para mejorar. Está en pruebas.
- **IA de programación:** nivel 14 de ejercicios de QBASIC, y recuerda entre reinicios los que no le han salido.
- **Navegador:** cambios en el sonido, el vídeo, el teclado y el botón de minimizar.
- **Navegador, puntero y barra:** el puntero se mueve con fluidez aunque la página esté trabajando, y ya no sale repetida la barra de desplazamiento.

## Nuevo hito: ya funciona en dos PC (22 de diciembre de 2026)

Sistema IA Ñ ya no depende de un solo equipo. Se ha instalado desde un USB en un segundo PC, un portátil actual, y allí funcionan su Wi-Fi interno, el panel táctil, el sonido, el micrófono, la batería, el navegador y la IA.

## Datos básicos

- **Versión:** 1.0, del 17 de diciembre de 2026: la primera que se reparte con licencia libre. Las siguientes serán 1.1, 1.2… para mejoras y 2.0 para cambios grandes.
- **Autor:** Roberto Ibañez Murillo, con la ayuda de Codex (OpenAI) y Claude (Anthropic). Ver `AUTORES.md`.
- **Licencia:** GNU GPL versión 3 o posterior. Ver `LICENSE`. Las piezas de otros autores, en `TERCEROS.md`.
- **Sin garantía:** se distribuye tal cual, sin ninguna garantía.

## Compilar

Hace falta Python 3 y clang (LLVM) para x86-64.

```
cd nucleo2
python build.py
```

El resultado es `SystemAI_NUCLEO2.img`, en la carpeta superior a `nucleo2`. Se puede grabar en un USB o arrancar en QEMU.

Para instalarlo en otros PC, crea después la imagen con arranque UEFI e instalador:

```
python uefi/hacer_uefi.py
```

El resultado es `SystemAI_UEFI.img`. Arranca por UEFI y por BIOS, y no lleva la clave de servicio.

## En qué equipos funciona

**Probado en dos PC reales:**

- **HP de sobremesa** con chipset Intel Q87: arranque por BIOS, disco SATA, red Intel I217-LM, sonido Intel HD Audio y un adaptador Wi-Fi USB con chip Realtek RTL8811CU.
- **Portátil HP 15-fc1002nsx** (AMD Ryzen 5 7520U, 16 GB), con la imagen para otros PC (`SystemAI_UEFI.img`): arranque UEFI, disco NVMe, Wi-Fi interno Realtek RTL8852BT, panel táctil ELAN por I2C, sonido, micrófono interno AMD y nivel de la batería.

En cualquier otro equipo está sin probar. Si lo pruebas, cuenta en Issues qué equipo es y qué ha pasado.

**Wi-Fi interno RTL8852BT:** necesita el firmware de Realtek, que no va en este paquete. Descarga `rtw89/rtw8852bt_fw.bin` del proyecto linux-firmware y ponlo en `nucleo2/otros_pc/wifi2/` antes de crear la imagen. Sin ese archivo, la imagen se crea igual, pero sin ese Wi-Fi.

**Batería:** de momento solo se lee en ese modelo de portátil.

Además del equipo real, esto es lo probado en QEMU y lo que está escrito pero sin probar:

| | Probado en QEMU | Escrito, sin probar |
|---|---|---|
| Arranque | UEFI y BIOS | |
| Discos | SATA (AHCI) y NVMe | |
| Red por cable | Intel e1000 y 82574L, Realtek 8139C+ | Intel 82579, I217-V, I218 e I219; Realtek RTL8111/8168 y RTL8125 |
| USB | Teclado, ratón y memorias por xHCI (USB 3) | |

**Hace falta:** un procesador x86-64. Para la IA y la voz, uno con AVX2 (2013 o posterior) y memoria de sobra para el modelo.

**No funciona todavía:** Secure Boot (hay que desactivarlo), discos en modo RAID o con sectores de 4096 bytes, la Wi-Fi interna con otros chips, los paneles táctiles que no sean como el probado y los puertos USB de equipos sin xHCI.

## Instalar en un disco

1. Graba `SystemAI_UEFI.img` en un USB y arranca el PC desde él. Usarlo desde el USB no borra el disco del PC.
2. En Inicio pulsa Esc para ir a la consola y escribe `instalar`: salen los discos del PC.
3. Escribe `instalar` y el número del disco. Pide que escribas `BORRAR` antes de seguir: **se pierde todo lo que haya en ese disco**. Si ya tiene Sistema IA Ñ, pide `ACTUALIZAR` y conserva tus archivos.

## Modelos de IA

Los modelos no vienen en este paquete: ocupan varios GB y son obra de otros autores. Los tres son de Qwen (Alibaba), con licencia Apache 2.0, y se descargan gratis de Hugging Face. Hay que ponerlos en la raíz del disco de datos de Sistema IA Ñ con el nombre que indica la tabla.

| Para qué | Descarga (Hugging Face) | Nombre en el disco de datos | Tamaño |
|---|---|---|---|
| IA principal (se carga sola) | [Qwen/Qwen3-4B-GGUF](https://huggingface.co/Qwen/Qwen3-4B-GGUF), archivo `Qwen3-4B-Q4_K_M.gguf` | `qwen3-4b.gguf` | 2,5 GB |
| IA principal, más lista y más lenta (opcional) | [Qwen/Qwen3-8B-GGUF](https://huggingface.co/Qwen/Qwen3-8B-GGUF), archivo `Qwen3-8B-Q4_K_M.gguf` | `qwen3-8b.gguf` | 5 GB |
| IA de programación (opcional) | [Qwen/Qwen2.5-Coder-7B-Instruct-GGUF](https://huggingface.co/Qwen/Qwen2.5-Coder-7B-Instruct-GGUF), archivo `qwen2.5-coder-7b-instruct-q4_k_m.gguf` (el archivo entero, no las dos partes) | `qwen2.5-coder-7b.gguf` | 4,7 GB |

**Cómo meterlos en el disco de datos**, de una de estas dos formas:

- **Con una memoria USB:** copia el archivo con su nuevo nombre en una memoria USB y, en la consola de Sistema IA Ñ (tecla Esc), escribe `pen traer qwen3-4b.gguf`. Si la memoria está en FAT32, solo admite archivos de menos de 4 GB, así que para el 8B y el de programación hay que formatearla en exFAT.
- **Por la red local:** en otro ordenador, dentro de la carpeta del archivo, ejecuta `python -m http.server 8000`. Después, en Sistema IA Ñ, escribe `bajar http://IP-DE-ESE-ORDENADOR:8000/qwen3-4b.gguf qwen3-4b.gguf`.

**Cómo usarlos:** la IA principal carga `qwen3-4b.gguf` sola. Para cambiar al 8B, escribe `ia cargar qwen3-8b.gguf`. La de programación se enciende con `ia encender coder` o con su botón en Inicio.

## Clave de servicio

El servicio por red firma sus órdenes con una clave propia de cada equipo, guardada en `web5/servicio/clave.bin`. Este paquete no trae ninguna clave: la primera compilación crea una al azar. No compartas tu clave ni las imágenes compiladas con ella.
