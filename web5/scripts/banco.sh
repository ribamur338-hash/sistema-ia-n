#!/bin/sh
# Sistema IA Ñ. Copyright (C) 2026 Roberto Ibañez Murillo.
# Programado con la ayuda de Codex (OpenAI) y Claude (Anthropic).
# Software libre: puedes redistribuirlo y modificarlo bajo la Licencia Pública General de GNU, versión 3 o (a tu elección) cualquier versión posterior.
# Se distribuye SIN NINGUNA GARANTÍA. Texto completo en el archivo LICENSE.
# The browser's test bench (user's choice, 2026-11-12): each site laid out on the Lenovo with the same engine.
#   sh scripts/banco.sh SALIDA_DIR [ALTO]
P=/c/Users/User/AppData/Roaming/uv/python/cpython-3.14.10-windows-x86_64-none/python.exe
D=$1; H=${2:-1600}; cd "$(dirname "$0")/.."
for u in lavanguardia:https://www.lavanguardia.com elmundo:https://www.elmundo.es fotocasa:https://www.fotocasa.es/es/ wikipedia:https://es.wikipedia.org/wiki/Gato; do
  n=${u%%:*}; url=${u#*:}; echo "$n: $($P -B scripts/maqueta_host.py $url $D/$n 1268 $H 2>&1 | tail -1 | grep -o "hojas.*\]")"
done
