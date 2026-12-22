# Piezas de terceros

Estas piezas no son de Sistema IA Ñ. Van incluidas sin cambios en sus avisos y conservan su licencia y a sus autores. Todas se pueden repartir junto con un programa GPL v3.

| Pieza | Carpeta | Licencia | Uso en Sistema IA Ñ |
|---|---|---|---|
| wolfSSL | `web5/js/red/` | GPL v3 o posterior (algunos archivos, GPL v2 o posterior) | TLS (HTTPS) del navegador |
| QuickJS (Fabrice Bellard y Charlie Gordon) | `web5/js/descargas/quickjs/` | MIT | Motor de JavaScript del navegador |
| Partes de musl | `web5/js/descargas/` | MIT | Funciones de la mini libc |
| rtw88 (Realtek) | `nucleo2/modulos/wifi/` (los archivos con aviso SPDX) | GPL-2.0 o BSD-3-Clause; aquí se usa como BSD-3-Clause | Controlador Wi-Fi RTL8811CU |
| rtw89 (Realtek) | `nucleo2/otros_pc/wifi2/rtw89/` | GPL-2.0 o BSD-3-Clause; aquí se usa como BSD-3-Clause | Controlador Wi-Fi RTL8852BT (Wi-Fi interno de portátiles). El firmware de Realtek no va incluido |
| Mbed TLS | `linux/libs/` | Apache-2.0 o GPL-2.0 o posterior; aquí se usa como Apache-2.0 | TLS de NetSurf |
| curl | `linux/libs/` | Licencia curl (tipo MIT) | Descargas de NetSurf |
| Duktape | `linux/ns_gen/` | MIT | JavaScript de NetSurf |
| nsgenbind (archivos generados con Bison) | `linux/ns_host/` | MIT; la parte de Bison, GPL con excepción especial | Enlaces de JavaScript de NetSurf |
| Datos Unihan (Unicode, Inc.) | `nucleo2/idiomas/unihan/` | Licencia de Unicode v3 | Lecturas de los caracteres chinos |
| Letras Noto Sans y Noto Sans SC (Google) | se usaron para dibujar las letras rusas y chinas | SIL Open Font License 1.1 | Archivos de letras de los idiomas |
| Letras VGA de 8x16 (paquete fntcol16 de Joseph Gil, tomadas de SeaBIOS) | `nucleo2/uefi/fuente8x16.txt` | Dominio público | Letras de la consola al arrancar por UEFI |
| Tiny C Compiler | `linux/tcc_disco/` | LGPL 2.1 o posterior | Compilador de C dentro del sistema |

## Programas aparte, que se ejecutan dentro de Sistema IA Ñ

Estos programas no forman parte del código de Sistema IA Ñ: son programas independientes que el sistema ejecuta. Quien los reparta junto con el sistema tiene que dar también su código fuente o indicar de dónde descargar esa misma versión.

| Programa | Licencia | Nota |
|---|---|---|
| NetSurf | GPL v2 | Solo GPL v2. Por eso `linux/nsfb_systemai.c`, que se compila dentro de NetSurf, va con «GPL v2 o posterior». |
| WPE WebKit y sus librerías (Alpine Linux 3.21) | LGPL 2 y BSD, según la librería | |
| OpenJDK (Java) | GPL v2 con la excepción Classpath | |
| Mesa | MIT | |
| Piper (voz) y sus voces | MIT; cada voz tiene su propia licencia | Revisar la licencia de cada voz antes de repartirla |
| Modelo de voz a texto Whisper (OpenAI) | MIT | No va en este paquete |
| Modelos de IA (Qwen, DeepSeek…) | La de cada modelo | No van en este paquete; revisar cada licencia antes de repartirlos |
