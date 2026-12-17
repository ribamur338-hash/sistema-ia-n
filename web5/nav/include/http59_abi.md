# SYSTEM AI 0.59 — retirada automática de HTTPS58.MOD

El servicio residente llama al tick del módulo y solo tras su retorno comprueba la inactividad. Exige state=2, busy=0, ausencia de estados HTTP DNS..CLOSING, TLS active/busy=0, claimed=0, tls_owned=0 y download.active=0. No hay temporizador de caché: el siguiente turno del servicio retira el código si no queda uso activo. Las consultas que requieren código pueden cargarlo y se retira de nuevo al regresar al servicio. `http module` consulta sin cargar.

Antes de liberar se invalidan entry/client_get_api y se mantienen los puentes públicos residentes. release58 cambia cada página a RW/NX, borra sus 4096 bytes, restaura su PTE original y la devuelve a PMM. El módulo ocupa cuatro páginas (16 KiB). Una liberación fallida deja state=3/error=4; el cargador rechaza una nueva carga si owned no es cero. Nunca se retira desde una función alojada en el módulo.

La retirada automática conserva la página HTTP: estado final, contadores, cabeceras, cuerpo y diagnóstico de streaming siguen consultables. Al recargar, http47_init vuelve a publicar sus entradas privadas sin reinicializar esos datos. El residente captura la entrada privada y repone inmediatamente los puentes públicos. La siguiente solicitud utiliza el reinicio normal del cliente. `http unload` mantiene el reinicio explícito del historial de 0.58.

Se conserva ABI1 del módulo y el control de 192 bytes, las direcciones, el nombre HTTPS58.MOD y su autenticación SHA256 antes y después de copiar. La pareja núcleo/módulo debe actualizarse conjuntamente: recompilar el pequeño cambio de inicialización cambia la huella. El medio generado sigue llamándose disks/tls-import58.img por compatibilidad. build.bat reconstruye la pareja y el medio.

No se modifica transporte, decodificador HTTP, escritor de descarga, proveedor TLS ni política de certificados/raíces. Las comparaciones se guardan en docs/preservacion-0.59.json. La prueba dirigida es test_module59.py; utiliza exclusivamente medios desechables y servidores locales, con RTC de laboratorio fijo. No se ejecutan suites históricas ni pruebas públicas.
