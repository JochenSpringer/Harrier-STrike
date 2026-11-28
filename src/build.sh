#!/bin/sh
set -e
cd "$(dirname "$0")"
python3 gfx.py
python3 music.py
m68k-linux-gnu-as -m68000 -o sys.o sys.s
m68k-linux-gnu-gcc -m68000 -O2 -fomit-frame-pointer -ffreestanding -fno-builtin -fno-pie -fno-pic -fno-asynchronous-unwind-tables -fno-store-merging --param=min-pagesize=0 -Wall -Wno-unused-function $CFLAGS -c -o main.o main.c
for b in 0 65536; do
  sed "s/BASE/$b/" link.ld > l$b.ld
  m68k-linux-gnu-ld -T l$b.ld -o g$b.elf sys.o main.o
  m68k-linux-gnu-objcopy -O binary -j .text g$b.elf g$b.bin
done
python3 mkprg.py g0.elf g0.bin g65536.bin HARRIER.PRG
