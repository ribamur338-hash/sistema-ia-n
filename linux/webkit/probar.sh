# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# QEMU run of wk with all its libraries: probar.sh URL SEGUNDOS [más opciones del arnés]
SP=C:/Users/User/AppData/Local/Temp/claude/s/039904131108/scratchpad; cd "$(dirname "$0")"
mapfile -t A < <(tr -d "\r" < lista.txt); u=$1; s=$2; shift 2
C:/Users/User/herramientas_systemai/python/python.exe C:/Users/User/AppData/Local/Temp/claude/s/594307962898/scratchpad/${ARNES:-prueba_linux}.py "linux $PRE wk2 $u" "${A[@]}" --s $s "$@" > $SP/wk_run.txt 2>&1
grep -a "" ../prueba/e9.log | grep -av "open /lib/\|open /usr/local/lib/\|^$" | sed -n '/teclado si/,$p' | tail -${N:-40}
