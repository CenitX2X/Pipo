#!/usr/bin/env bash
# Pasa todas las pruebas en el ordenador, sin placas. Necesita g++.
# Las de voz necesitan antes: pip install espeakng-loader numpy && python3 voz/genera.py
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
B="-std=gnu++17 -w -I.. -Imock -I."
hace() { g++ $B $3 -o "build/$1" "$2"; echo "== $1"; "./build/$1" ${4:-} | grep -v '^>q'; }
hace simulador simulador.cpp "-O2"
hace cara cara.cpp "-O2"
hace movimiento movimiento.cpp "-O2"
S="-O1 -fsanitize=address,undefined"
hace placa_ojos placa_ojos.cpp "$S"
hace placa_ojos_ordenes placa_ojos_ordenes.cpp "$S"
hace placa_cuerpo_ensayo placa_cuerpo.cpp "$S"
hace placa_cuerpo placa_cuerpo.cpp "$S" x
hace placa_cuerpo_cerrado placa_cuerpo_cerrado.cpp "$S"
hace placa_cuerpo_tumbado placa_cuerpo_cerrado.cpp "$S" x
if [ -f voz/lista.txt ]; then hace palmadas palmadas.cpp "-O2"; hace placa_cabeza placa_cabeza.cpp "$S"; else echo "== Sin voces: me salto palmadas y placa_cabeza (mira el principio de este archivo)"; fi
