# Sistema IA Ñ 1.0

Sistema operativo propio para PC x86-64: núcleo en ensamblador, módulos en C e inteligencia artificial integrada.

![Pantalla de Inicio](capturas/inicio.png)

![Las lamas: todas las aplicaciones](capturas/lamas.png)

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

## Clave de servicio

El servicio por red firma sus órdenes con una clave propia de cada equipo, guardada en `web5/servicio/clave.bin`. Este paquete no trae ninguna clave: la primera compilación crea una al azar. No compartas tu clave ni las imágenes compiladas con ella.
