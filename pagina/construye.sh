#!/usr/bin/env bash
# Rehace ojos y nombre dentro de sus páginas. Necesita: pip install ziglang
set -euo pipefail
cd "$(dirname "$0")"; mkdir -p build
for p in "ojos ojos" "nombre llama_a_pipo"; do set -- $p
  python3 -m ziglang c++ -target wasm32-wasi -mexec-model=reactor -O2 -fno-exceptions -fno-rtti -s -I.. -o build/$1.wasm $1.cpp
  python3 -c "import base64,sys;w=base64.b64encode(open('build/$1.wasm','rb').read()).decode();open('build/$2.html','w',encoding='utf-8').write(open('$2.html',encoding='utf-8').read().replace('@@W@@',w))"
  echo "hecho: pagina/build/$2.html"
done
