#!/bin/sh
# Monta a ROM: graficos e som (Python), C (cc65), assembly (ca65), link (ld65) e os bancos.
set -e
cd "$(dirname "$0")"
# os PNGs e WAVs vem do proprio jogo, na pasta Assets/ da raiz do repositorio
ORIG=${ORIG:-$(cd .. && pwd)/Assets}
CHEFES=$(python3 -B -c 'import sys; sys.path.insert(0, "tools"); import chefes; print(*[c[0] for c in chefes.CHEFES])')
mkdir -p build/gen build/obj
python3 tools/gfx.py "$ORIG" build/gen
python3 tools/spc.py "$ORIG/Sounds" build/gen
python3 tools/data.py build/gen "$ORIG"
python3 tools/assets.py build/gen
python3 tools/liga.py build/gen
OBJS=
for n in core main $CHEFES semestre fasefinal; do
  python3 tools/texto.py src/$n.c build/gen/$n.c
done
for n in core main strings $CHEFES semestre fasefinal; do
  cc65 -O -Oirs --cpu 65c02 -t none -I src -I build/gen build/gen/$n.c -o build/obj/$n.s
  ca65 --cpu 65c02 build/obj/$n.s -o build/obj/$n.o
  OBJS="$OBJS build/obj/$n.o"
done
for s in src/crt0 src/far build/gen/entradas build/gen/tables build/gen/pal_fases build/gen/assets; do
  ca65 --cpu 65816 --bin-include-dir build $s.s -o build/obj/$(basename $s).o
  OBJS="$OBJS build/obj/$(basename $s).o"
done
ld65 -C build/gen/snes.cfg -m build/map.txt -Ln build/labels.txt -o build/dpibh.sfc \
  $OBJS /usr/share/cc65/lib/none.lib
python3 tools/bancos.py build/dpibh.sfc $(cat build/gen/bancos.txt)
python3 tools/checksum.py build/dpibh.sfc
