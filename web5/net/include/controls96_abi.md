# ABI gráfico de controles 0.96

Se conserva intacto GUI93 versión 1: dos descriptores inline. Versión 2: cabecera de 16 bytes (magic GUI93_MAGIC, version=2, sequence igual al Frame75, count actual) seguida de count registros Control93 de 40 bytes. No se suministra ningún puntero de usuario. La cabecera reside a +0x300 de la primera página propia RW/NX: GUI96_PUBLIC selecciona 80001300 para app76 o APP77_DATA_BASE+0x300 si previamente se incluye app77.h.

El conteo puede cambiar en cada publicación. Los IDs deben ser únicos, no nulos y <=65535; roles, flags, valor de toggle, etiquetas y geometría conservan la validación anterior. Los descriptores no son permisos. Datos inválidos invalidan todo el snapshot y liberan su tabla; no se usan metadatos parciales.

Para más de dos controles el SO asigna una página supervisora de tabla bajo demanda. Para dos o menos reutiliza el almacenamiento inline y libera la página. El cierre también la libera. controls96_limits.json configura max_controls_per_app (3–64, predeterminado 16) y max_table_bytes_total (4096–16384, múltiplo de 4096; predeterminado 16384). Compilar con compile_frame68.py, que valida la configuración y genera controls96_limits.h; después build.py. Un cambio sin recompilar se rechaza por los hashes de fuentes.

Frame75 sigue siendo de 64 bytes. El compositor dibuja los controles semánticos versión 2 dentro de su ventana usando los descriptores ya validados; el proceso CPL3 recibe los eventos y decide sus efectos. Las aplicaciones antiguas se dibujan como antes.

apps.list SLOT devuelve hasta tres registros en formato compacto G96. La continuación usa la misma herramienta con SLOT:OFFSET:REV:GEN. Un cambio de generación/revisión invalida la continuación. args de click/key no cambian: SLOT:ID:REV:GEN[:CARACTER]. El recibo de la acción incluye la página del control accionado; Qwen verifica su efecto y vuelve a descubrir los datos restantes antes de otra acción.

El proveedor no mezcla páginas de revisiones distintas y no permite acciones sobre un descubrimiento incompleto. Se conserva el límite de 16 herramientas y el contexto acotado: configurar muchos controles puede requerir dividir una tarea; nunca se informa como completado un descubrimiento parcial. No se añadieron herramientas, permisos ni capacidad de ejecutar en el host.
