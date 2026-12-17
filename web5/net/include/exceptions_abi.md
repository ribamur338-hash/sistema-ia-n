# IDT y diagnóstico de excepciones — SYSTEM AI 0.19

Se conserva la IDT nativa x86-64 previa:4096 bytes en0x90000, IDTR con límite4095 y puertas de16 bytes. Los vectores0..31 apuntan a stubs propios con selector0x18, DPL0 y puerta de interrupción0x8E. El vector8 mantiene IST1 y la TSS cargada por LTR; el resto conserva IST0. IRQ0/vector32 y las puertas de usuario INT0x80/0x81 siguen reservadas para sus usos anteriores. No se incorporan IRQ nuevas de dispositivos ni se reprograma el temporizador.

## Marco y actuación

Los stubs normalizan vector/error/RIP/CS/RFLAGS/RSP/SS. En excepciones con código hardware se utiliza ese valor; en las demás el stub añade un cero sintético y el registro indica has_error=0. La máscara arquitectónica existente se conserva:8,10,11,12,13,14,17,21,29,30. Las excepciones específicas de extensiones dependen de que la CPU las implemente; no se provocaron todas.

El registro crítico de128 bytes en0xE200 mantiene firma/layout SYSAIEXC v1 (include/exception_record.h). Conserva vector, presencia y código de error, RIP/CS/RFLAGS, CR2 válido para #PF y campos de pila/estado. No cambia su ABI. Los demás vectores no convierten un CR2 antiguo en dirección de causa: se muestra RIP y solo se presenta CR2 para #PF.

Una excepción del núcleo entra en diagnóstico y termina con CLI/HLT, sin intentar reanudar un estado inseguro. #DF sigue usando la pila IST1; la ruta crítica anidada conserva su parada mínima. Una excepción contenible de CPL3 con instancia activa conserva la ruta de aislamiento: termina solo esa instancia, retira trabajos y libera recursos; NMI/#DF/#MC mantienen tratamiento crítico. No se añade recuperación de instrucciones arbitrarias ni reanudación del RIP fallido.

## Ampliación de 0.19

Antes el número de vector solo estaba en el registro estructurado y varios vectores imprimían un nombre genérico. Ahora todos los diagnósticos críticos muestran **VECTOR hexadecimal**, incluido el vector0; se añaden nombres #DE y #NP y se conservan los anteriores. El número se imprime en la misma línea del título para mantener el área de diagnóstico dentro de las nueve filas VGA existentes.

La ruta de usuario antes solo mostraba un mensaje genérico. Ahora exception_user_diagnose imprime vector, RIP, código hardware o la indicación explícita de ausencia, y CR2 exclusivamente para #PF. Recibe un puntero al marco de CPU en la pila de núcleo, nunca una estructura o puntero proporcionado por usuario. No accede al contenido de RIP/CR2: los formatea como números. Preserva los registros callee-saved que utiliza. La ruta se ejecuta serializada en una CPU, con IRQ deshabilitadas.

No se sobrescribe el registro de pánico del núcleo para simular un fallo crítico al abortar un módulo. El registro de aislamiento anterior en0xE600 sigue recogiendo la excepción del módulo; su formato y límite se conservan. La salida detallada se escribe en la consola VGA existente y se duplica en E9.

## Evidencia nueva y límites

Tres ejecuciones QEMU: #DE real mediante DIV por cero en CPL0; #NP real al cargar DS con un descriptor no presente; y #PF real por lectura de una guarda CPL3. No se usan INT artificiales para sustituir errores que la CPU debe generar. La prueba #NP altera únicamente el bit Present del descriptor de datos de usuario en esa VM de prueba, manteniendo presentes los selectores del núcleo y el de su handler; después se detiene sin reanudar.

Los modos de prueba29/30/31 se habilitan solo en una copia de la imagen con checksum actualizado. El modo31 utiliza un fixture del núcleo en una página de código propiedad del módulo y evidencia en [0x5D000,0x5E000), separada de otros bloques. La imagen normal lleva selector0. Las protecciones RX, PMM, guardas, TSS/IST y puertas de syscall siguen activas.

No se repiten #UD/#GP, las pruebas de permisos PF de0.18, doble fallo ni IRQ0, ya validadas. Tampoco se declara una prueba exhaustiva de los32 vectores: sus32 puertas sí se contrastan con la IDT real de las tres VMs. NMI, machine-check, excepciones opcionales y errores anidados no se provocaron. No se introduce SMP, debugger, señales, nuevas IRQ ni controladores.

Fuente arquitectónica: [Intel SDM, excepciones y códigos de error](https://cdrdv2-public.intel.com/835781/325462-sdm-vol-1-2abcd-3abcd-4.pdf). Esta referencia describe la arquitectura; los resultados corresponden a las pruebas específicas del proyecto.
