# ABI GUI93

Cabecera pública: include/controls93.h. Conservar la ABI Frame75 de 64 bytes y publicar Controls93 en GUI93_PUBLIC (0x80001300 de la página privada). magic=GUI93_MAGIC, version=1, sequence=Frame75.sequence, count<=GUI93_MAX. Control: id 1..65535 único, role BUTTON93/TOGGLE93/ENTRY93, flags ENABLED93/CONFIRM93, value uint32 (0/1 para toggle; último código recibido para entrada), geometría x/y/w/h dentro de 196x94, label ASCII alfanumérica/espacios/_/- de 1..12 bytes, reserved=0.

Actualizar el estado y publicar metadatos antes de app76_call(7, APP76_FRAME, 64). No se añade syscall ni se comparten punteros entre procesos. Los eventos usan las coordenadas del control y mensajes Mouse74/Key74 existentes. Una entrada recibe foco nativo en su propia ventana y un carácter imprimible, nunca teclas de sistema. La aplicación maneja sus propios widgets; la IA no implementa sus acciones.

Para nuevas aplicaciones, usar cualquier nombre válido 8.3 BIN e incluir el paquete en el volumen de aplicaciones. No añadir nombres o controles al planificador. Consultar apps/light93.c para un ejemplo mínimo independiente.
