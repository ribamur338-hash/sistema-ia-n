# TLS 0.51 — ampliación del perfil 0.50

Las APIs Http47Info, Tls49Info y Tls50Api, direcciones, límites, plazos y cancelación conservan su contrato. Los transportes HTTP y HTTPS y el analizador HTTP no cambian.

Lista explícita TLS 1.2: ECDHE-ECDSA-AES128-GCM-SHA256 y ECDHE-RSA-AES128-GCM-SHA256, en ese orden. ECC P-256; RSA con claves de 2048, 3072 y 4096 bits y verificación de firmas PKCS#1 v1.5/SHA-256. Mínimo RSA explícito 2048 bits. No se habilitan TLS 1.3, RSA estático, RSA-PSS, clientes con certificado ni nuevos algoritmos de cifrado. RSA es solo verificación; los intercambios siguen siendo ECDHE.

VERIFY_PEER, validación X.509, vigencia UTC, nombre DNS/IP SAN y SNI permanecen obligatorios. Un fallo termina la petición sin enviar GET en claro. La CA ECDSA anterior se conserva byte a byte. Se añade una CA RSA explícita de laboratorio en trust/tls51/ca.der, fijada por SHA256; su clave privada no se conserva ni entra en el invitado. Las claves de los servidores de prueba están solo en tests/tls51-server-fixtures. No es un almacén general de confianza de Internet; OCSP/CRL permanecen fuera del perfil.

wolfSSL conserva los 754 archivos originales del commit fijado. Se añade rsa.c y se compila el módulo con -Oz, manteniendo su base, capacidad de carga, arena, pila y protección de memoria. La compilación verifica los hashes de ambas CA y de sus cabeceras generadas.

Prueba específica: python test_tls51.py. Once conexiones locales en una sesión QEMU: RSA 2048/3072/4096, ECDSA, cuatro certificados RSA inválidos, rechazo de RSA estático, IP sin SAN y recuperación RSA. Se registran la suite negociada, contenido binario, limpieza de PMM/PTE, ausencia de GET ante rechazos, Host/SNI y metadatos/pila. No se repiten las suites históricas.

Referencia de configuración SP: https://www.wolfssl.com/documentation/manuals/wolfssl/chapter02.html
