# ROOTS53 — capacidad configurable, formato de disco v2

## Operaciones y límites

`roots` / `roots load`: muestran cuenta, generación, capacidad y disk_max, y listan huellas por plaza. `roots capacity N`: cambia la capacidad activa sin recompilar. `roots add ARCHIVO.DER` y `roots del N`: altas/bajas; N admite varias cifras, con comprobación de desbordamiento. No se compactan ni renumeran las plazas. No se permite reducir por debajo de la última plaza ocupada, incluso si la cuenta total cabría. Repetir la capacidad actual no escribe ni incrementa la generación. Cero, negativos y valores fuera del disco se rechazan.

No hay una constante de ocho plazas ni un número de plazas ligado a un array de bancos. El máximo físico se deriva de IDENTIFY y de los dos bancos: bank_sectors=(disk_sectors-1)/2, disk_max=floor((bank_sectors-1)/5). La capacidad activa debe cumplir 1<=N<=disk_max. La entrega usa inicialmente 32 y reserva disco para 256; ambos son parámetros de preparación, no límites del ejecutable. Se han probado otras geometrías con la misma imagen.

La memoria persistente del módulo sigue siendo 44 KiB, independientemente de N. Los bancos se procesan por sectores. Se reserva temporalmente count*32 bytes en el heap TLS para detectar huellas duplicadas; count se valida frente a la capacidad y la geometría antes de reservar memoria. El contexto wolfSSL también consume memoria por autoridad. Se aplican el heap acotado y las restricciones criptográficas anteriores. Un fallo de recursos termina de forma cerrada; no se ignoran autoridades para hacerlas caber. No se promete capacidad ilimitada.

Se mantiene DER exacto de hasta 2048 bytes por raíz, CA=true, keyCertSign, vigencia UTC, autofirma válida, exclusión durante TLS y consola supervisora. Perfil TLS 1.2 ECDHE-RSA/ECDHE-ECDSA de 0.51. No se cambia la función de admisión de raíces de 0.52 ni se añade confianza de Windows/Linux. La aplicación de confianza valida y carga raíces durante una única pasada, y no permite negociar hasta verificar el hash completo del banco. No hay degradación a HTTP ni fallback de raíces.

## Disco

Disco dedicado, serie SYSAI052ROOTS, esclavo IDE secundario. IDENTIFY exige ATA LBA, sectores lógicos de 512 bytes, número impar de sectores >=13 y rango LBA28. La dirección PIO transmite los cuatro fragmentos LBA28; no se limita al byte bajo. La capacidad declarada debe coincidir exactamente con la identificada.

Selector de 512 bytes en LBA0: magic ASCII de 16 bytes SYSAI053ROOTSTOR; u32 versión=2 en +16, sectores totales +20, banco activo +24, capacidad +28; u64 generación +32; SHA256 del banco activo +40; u32 bank_sectors +72; ceros +76..479; SHA256 del selector +480. Todos los enteros son little-endian. Se valida toda la geometría y el rango con aritmética de 64 bits antes de calcular tamaños o acceder a datos.

Los bancos tienen posiciones fijas, LBA1 y LBA(1+bank_sectors). Solo se utiliza y autentica 1+5*N sectores por banco; el resto es reserva sin autoridad. La cabecera de banco tiene magic SYSAIRT3 (8 bytes), generación u64+8, cuenta u32+16, capacidad u32+20 y ceros hasta +512. Cada plaza ocupa cinco sectores: metadatos de 512 bytes (longitud u32, reservado u32, SHA256 en +8, resto ceros), seguidos de 2048 bytes DER/relleno. Las plazas vacías son enteramente cero. Cuenta, huellas, unicidad, relleno y SHA256 se verifican antes de publicar ready.

## Persistencia y fallos

Una mutación transmite una copia del banco confirmado al banco inactivo, aplicando solo el cambio solicitado. La ampliación escribe ceros en todas las plazas nuevas: no recupera datos históricos de un banco anterior. La reducción exige que los sectores retirados sigan vacíos. Al copiar se vuelve a calcular el hash del banco original; el selector se relee y se compara antes de publicarlo, para detectar cambios durante la operación.

Cada sector escrito exige fin de transferencia, FLUSH CACHE y lectura/comparación. Solo después se publica el selector con capacidad, generación y hash nuevos, y se vuelve a verificar el almacén. Un fallo invalida la caché y no anuncia éxito. Un banco no publicado se ignora. Si el seleccionado está corrupto, no se busca uno anterior sano: se rechaza TLS.

Se conservan 100000 consultas máximas por espera ATA. Las operaciones del almacén tienen además un presupuesto de 2000 ticks PIT (20 s a 100 Hz); durante TLS se respeta el menor plazo de la sesión. Las interrupciones PIT pueden avanzar durante comandos de raíces. Una geometría enorme, lentitud o falta de memoria puede ser rechazada como fallo de recurso/I/O/integridad; nunca se trunca el conjunto de confianza.

Root52Info conserva sus primeros 64 bytes en 0x88c00; versión 2, tamaño 80, con capacity u32+64, max_capacity +68, bank_sectors +72, disk_sectors +76. Se conservan puente FAT, RAM/páginas supervisor RW/NX, descriptores TLS y arena anteriores. Error nuevo 12: capacidad no admisible. Otros errores conservan su significado general de 0.52.

## Preparación y migración

`python prepare_roots53.py --migrate RUTA/ANTIGUO.IMG --output disks/nuevo.img --capacity 64 --reserve 512` crea únicamente un disco nuevo. La utilidad verifica selector y banco seleccionado de formato 0.52 o 0.53; conserva certificados activos, huecos, plazas y generación, sin restaurar retiradas del banco inactivo. Rechaza corrupción, duplicados, capacidad insuficiente y sobrescritura. La reserva se materializa en la geometría del archivo; ampliar la reserva física exige un disco nuevo, no recompilar el núcleo. El hash de archivo se calcula por bloques y la lectura de migración accede al banco seleccionado.

El arranque usa `python run_qemu.py --roots-disk disks/nuevo.img`; en run.bat puede usarse SYSTEMAI_ROOTS_DISK. No se ejecuta un sembrado automático al faltar un almacén. El disco 0.52 original permanece en disks/tls-roots.img; el migrado de entrega está en disks/tls-roots53.img.

## Validación incremental

160 comprobaciones QEMU en diez casos: más de ocho raíces, plaza 12 con HTTPS, altas/bajas de varias cifras, ampliación/reducción/idempotencia, huecos ocupados fuera del rango, valores inválidos/desbordados, exclusión TLS, arranque completo con persistencia, capacidad 96 en otra geometría, migración con retiradas, banco no publicado, corrupción y errores inyectados de escritura de banco/selector. Se verifica la misma imagen sin recompilación entre configuraciones, junto a memoria, pila y medios de importación. Seis comprobaciones adicionales de herramientas verifican migración, ampliación de reserva y rechazo de sobrescritura/corrupción. No se repiten suites históricas.
