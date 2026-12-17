# WEB.MOD: Internet fuera del núcleo

Decidido por el usuario el 2026-11-11: seguir con el navegador propio y mejorarlo, sacando HTTP/HTTPS del núcleo («el núcleo es el director del resto»). Este documento es el plan de trabajo. Lo puede seguir cualquiera (Claude, Fable o el usuario).

## Por qué

Límites de hoy, todos dentro del núcleo, que está lleno (frame 609580 de 609596 bytes):

| Límite | Dónde | Efecto |
|---|---|---|
| URL de 192 bytes | `BrowserRequest.url`, Http47Info.url | Rechaza la redirección de búsqueda de Google |
| Cookies de 128 bytes por petición | `BrowserRequest.cookie` | Milanuncios, Google y otros piden más |
| Petición HTTP de 384 bytes | HTTP47+444 (`browser_native.h`) | Cabeceras y cookies no caben |
| Cabeceras de respuesta de 1024 bytes a NAV | `browser_result` | Las `Set-Cookie` largas llegan cortadas |
| TCP46: una conexión, MSS 512, un segmento en vuelo, RX 2 KB | `tcp46` | Páginas lentas (~1 s por imagen) |
| TLS49: solo TLS 1.3, ligado a TCP46 | wolfSSL en 0x22a000 | Marca, El País (solo TLS 1.2) fallan |

## Piezas que ya existen fuera del núcleo

- **RED.MOD** (`red/red.c`): TCP propio con ventana de 4 MiB, MSS 1460, SACK y ACK duplicado inmediato. Se engancha al observador de recepción de la tarjeta (0x88a00) mientras trabaja y le devuelve al núcleo lo que no es suyo. En el HP llegó a 73 MiB/s.
- **DNS45** del núcleo (UDP), que se puede seguir usando por su API.
- **Entropía**: RDRAND (el HP la tiene). **Hora**: Utc482.
- **ROOTS.BIN** (raíces, módulo) y **JS.BIN** (página RX de usuario de 2 MiB, que sirve de «biblioteca» de NAV).

## Diseño

WEB.MOD, módulo CPL0 del paquete:

1. **TCP**: el de RED.MOD, pasado a biblioteca y con varias conexiones (al menos 4: página e imágenes en paralelo).
2. **TLS**: wolfSSL compilado como parte del módulo (o como `TLS.BIN` aparte si no cabe), con TLS 1.2 y 1.3. Suites ECDHE con RSA/ECDSA, AES-GCM y ChaCha20, SHA-256/384. Verificación con ROOTS.BIN y SNI. Necesita memoria propia en la región compartida, no las 128 páginas fijas de TLS49.
3. **HTTP/1.1**: URL hasta 2 KB, petición hasta 8 KB, cabeceras de respuesta completas, chunked, gzip más adelante, redirecciones seguidas por el propio módulo y conexiones reutilizadas.
4. **Cookies**: tarro en la región compartida (decenas de cookies, de 4 KB cada una), con Domain/Path/Secure/Expires y visible para JS (`document.cookie`, `navigator.cookieEnabled`). Persistencia en disco solo si el usuario la pide.

### Cómo se enchufa sin tocar el núcleo (fase 1)

- **`Http47Info.start_api` / `info_api`** (puntero en RAM): WEB.MOD pone el suyo. El servicio del navegador del núcleo (`browser_service`) lo llama igual que antes y lee `state`, `status`, `flags`, `header_length`, `body_length` y `generation` de una Http47Info que WEB.MOD mantiene al día. El cuerpo va a BIG_SINK como hoy.
- **Petición larga**: NAV deja la URL completa y las cookies en una página de la región compartida, con su `token`. Por el ipc 22 pasa solo una URL corta (el núcleo exige 192); WEB.MOD usa la larga si el `token` coincide.
- **Cabeceras completas**: WEB.MOD las escribe en la región compartida. NAV las lee de ahí en lugar de los 1024 bytes de `BrowserResponse`.
- **Latido**: envolver `Net44 poll_api` (puntero en RAM) para que WEB.MOD avance en cada servicio, como hace hoy el núcleo con HTTP47.
- **Compatibilidad**: la IA (`ia/web.h`) usa la misma Http47Info y debe seguir funcionando. Si WEB.MOD falta o falla, se restauran los punteros originales.
- **NAV** está a 6,5 KB de su límite (49150). La lógica nueva (tarro de cookies, URL largas) va en la página RX de JS.BIN, que NAV ya puede llamar.

### Fases

1. **1a**: WEB.MOD solo con http://, el TCP de RED.MOD y el enganche de `start_api`. Probar con el servidor del Lenovo, el navegador y la IA.
2. **1b**: tarro de cookies y URL largas (NAV + biblioteca en JS.BIN), con `document.cookie`.
3. **2**: TLS propio (1.2 + 1.3) dentro de WEB.MOD; https deja de pasar por el núcleo.
4. **3** (USB): quitar HTTP47/HTTPS58/TLS49 y TCP46 del núcleo, que queda como director.

## Pruebas

- QEMU, con un servidor local que pide cookies grandes y redirige con URL largas, y un HTTPS local con TLS 1.2 y con TLS 1.3.
- El navegador, la IA (Wikipedia) y `red bajar`.
- Después, en el HP.
