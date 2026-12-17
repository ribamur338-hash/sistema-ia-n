# Contrato gráfico ABI1 de SYSTEM AI 0.76

Paquete: cabecera de 32 bytes `<8sHH5I>`: magic `SYSAIAPP`, versión 1, cabecera 32, bytes de código 1..4094, entrada 0, FNV32 del código, flags 1 (aplicación gráfica), reservado 0. Extensión BIN. Se valida el archivo completo antes de crear la instancia. El cargador CLI `run` continúa rechazando esos flags: la ruta gráfica es explícita.

Dos instancias, asociadas a los huecos de ventana 0/1 y servicios 2/3. Se reutilizan FAT16, PMM, isolation_prepare, servicios y scheduler. Código RX en 0x80000000, datos RW-NX en 0x80001000, guarda en 0x80002000 y pila RW-NX en 0x80003000. La entrada recibe datos y pila recién inicializados. Se niegan capacidades opcionales SYSCALL, IPC general y solicitudes de otros servicios; INT81 conserva consulta de identidad/estadísticas propias y las operaciones gráficas autorizadas.

INT81: 6 recibe Event75 de 40 bytes; 7 publica Frame75 de 64 bytes; 8 cede ejecución. INT80 finaliza. Se conserva el formato de mensajes 0.75. El origen se autentica por proceso, contexto y generación; los argumentos se validan contra sus propias páginas. El validador recibe el estado de la instancia autenticada y no un estado gráfico global compartido. El compositor copia los datos, valida secuencia, tamaño, geometría y acciones, y aplica las acciones únicamente a la ventana del emisor.

Carga bajo demanda, sin bytes de aplicaciones en el catálogo del núcleo. Cola acotada de ocho eventos por aplicación y hasta ocho despachos por pasada. Un bucle sin cesión sigue siendo preemptible. El cierre normal, la cancelación y las excepciones liberan sus ocho páginas privadas, eliminan su ventana e invalidan cola, contexto, generación, frame y scratch. Una página supervisora del gestor se conserva para reutilización y diagnóstico; no se acumula por reinicio. Otras aplicaciones y referencias continúan operativas.

No hay SMP ni IPC gráfico entre aplicaciones. El ABI de dibujo mantiene dos rectángulos y texto de hasta 19 caracteres dentro de un contenido de 196x94. Límites deliberados de esta infraestructura inicial, no un toolkit completo. Los fallos y rechazos se consultan con `app`.
