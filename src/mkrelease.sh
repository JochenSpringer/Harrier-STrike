#!/bin/sh
# Baut die Release-Fassung von HARRIER.PRG garantiert ohne Testschalter
# und bricht ab, falls doch eine Testversion entstanden ist.
set -e
cd "$(dirname "$0")"
CFLAGS= sh build.sh
if grep -q "HS-TESTBUILD" HARRIER.PRG; then echo "FEHLER: Testversion, nicht veroeffentlichen" >&2; exit 1; fi
echo "Release-Build OK"
