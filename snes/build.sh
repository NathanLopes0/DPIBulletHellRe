#!/bin/sh
# Monta a ROM: graficos e som (Python), C (cc65), assembly (ca65), link (ld65) e os bancos.
set -e
cd "$(dirname "$0")"
# os PNGs e WAVs vem do proprio jogo, na pasta Assets/ da raiz do repositorio
ORIG=${ORIG:-$(cd .. && pwd)/Assets}
mkdir -p build/gen build/obj
python3 tools/gfx.py "$ORIG" build/gen
python3 tools/spc.py "$ORIG/Sounds" build/gen
python3 tools/data.py build/gen
python3 tools/assets.py build/gen
for c in src/core.c src/main.c src/lucas.c src/andre.c build/gen/strings.c; do
  n=$(basename "$c" .c)
  cc65 -O -Oirs --cpu 65c02 -t none -I src -I build/gen "$c" -o build/obj/$n.s
  ca65 --cpu 65c02 build/obj/$n.s -o build/obj/$n.o
done
ca65 --cpu 65816 src/crt0.s -o build/obj/crt0.o
ca65 --cpu 65816 src/far.s -o build/obj/far.o
ca65 --cpu 65816 build/gen/tables.s -o build/obj/tables.o
ca65 --cpu 65816 build/gen/pal_fases.s -o build/obj/pal_fases.o
ca65 --cpu 65816 --bin-include-dir build build/gen/assets.s -o build/obj/assets.o
ld65 -C src/snes.cfg -m build/map.txt -Ln build/labels.txt -o build/dpibh.sfc \
  build/obj/crt0.o build/obj/far.o build/obj/core.o build/obj/main.o build/obj/lucas.o \
  build/obj/andre.o build/obj/strings.o build/obj/tables.o build/obj/pal_fases.o build/obj/assets.o \
  /usr/share/cc65/lib/none.lib
python3 tools/bancos.py build/dpibh.sfc 3
python3 tools/checksum.py build/dpibh.sfc
