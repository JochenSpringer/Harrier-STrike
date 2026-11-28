#!/bin/sh
# Erzeugt das Disketten-Image HARRIER.ST (720 KB) mit Programm, LIESMICH.TXT
# und dem Quelltext im Ordner QUELLE (Atari-Zeilenenden CR/LF).
# Braucht hmsa (aus Hatari) und mtools.
set -e
cd "$(dirname "$0")"
SRC=../src
rm -rf q HARRIER.ST
mkdir q
for f in build.sh gfx.h gfx.py horn.h horn.py link.ld main.c mkprg.py music.h music.py sys.s; do
  sed 's/\r$//;s/$/\r/' "$SRC/$f" > "q/$(echo "$f" | tr a-z A-Z)"
done
sed 's/\r$//;s/$/\r/' LIESMICH.TXT > q/LIESMICH.TXT
hmsa HARRIER.ST DS
export MTOOLS_SKIP_CHECK=1
mcopy -i HARRIER.ST "$SRC/HARRIER.PRG" q/LIESMICH.TXT ::/
mmd -i HARRIER.ST ::/QUELLE
for f in q/*; do [ "$f" = q/LIESMICH.TXT ] || mcopy -i HARRIER.ST "$f" ::/QUELLE/; done
rm -rf q
echo "HARRIER.ST erstellt"
