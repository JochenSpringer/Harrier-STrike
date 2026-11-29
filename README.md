# Harrier STrike

Ein eigenes, horizontal scrollendes Flugspiel für den **Atari ST** (ST-Low 320×200, 16 Farben, ab Version 1.0.1 mindestens 1 MB RAM (z. B. 1040 ST), TOS 1.04 oder EmuTOS).
Du startest mit einem Harrier-Senkrechtstarter vom eigenen Flugzeugträger. Dann fliegst du über Meer, Küste, Wälder,
Gebirge, eine feindliche Stellung und eine Stadt, einen Hafen, ein Schloss oder eine Burg und landest am Ende auf dem zweiten Träger.

![Titelbild](docs/screenshots/screenshot-titel.png)

## Spielen

Die fertigen Dateien der aktuellen Version liegen im Ordner [`release/v1.0.1`](release/v1.0.1) (ältere Versionen daneben):

- `HARRIER.PRG`: das Programm. Doppelklick im Desktop genügt, es schaltet selbst auf niedrige Auflösung.
- `HARRIER.ST`: Disketten-Image (720 KB) mit Programm, `LIESMICH.TXT` und Quelltext im Ordner `QUELLE`.
- `HARRIER-STRIKE-v1.0.1.zip`: alles zusammen mit Anleitung, Bildern und Tonaufnahmen.

Steuerung: Joystick (Port 1 oder 0) oder Cursortasten.

| Eingabe | Wirkung |
|---|---|
| Hoch / Runter | steigen / sinken |
| Rechts / Links | Tempo; bei Tempo 0 nochmal links = rückwärts |
| Feuer / Space | Bordkanone |
| Feuer + Runter, B oder Alt | Bombe |
| P / Esc / M | Pause / Ende / Titelmusik an–aus |

Die ausführliche Anleitung mit allen Änderungen je Version steht in [docs/ANLEITUNG.md](docs/ANLEITUNG.md).

## Bauen

Gebaut wird unter Linux mit einem m68k-Cross-Compiler, ohne Atari-Bibliotheken: freistehendes C plus 68000-Assembler.

Benötigt: `m68k-linux-gnu-gcc` und binutils (Debian/Ubuntu: `gcc-m68k-linux-gnu`) sowie Python 3.
Für das Disketten-Image kommen `hmsa` (aus Hatari) und `mtools` dazu.

```sh
sh src/build.sh          # erzeugt src/HARRIER.PRG
python3 src/horn.py      # nur nötig, wenn das Nebelhorn-Sample neu gewandelt werden soll (braucht ffmpeg)
sh disk/mkdisk.sh        # erzeugt disk/HARRIER.ST
```

Testschalter, zum Beispiel: `CFLAGS="-DTESTSTART=3250 -DTESTSPEED=1" sh src/build.sh` startet direkt an Weltposition 3250.
Weitere Schalter sind `TESTLEVEL`, `TESTSCORE`, `TESTWEATHER`, `TESTNIGHT`, `TESTFOG`, `TESTBOLT`, `TESTKEYS` und `TESTPERF`.

## Aufbau

| Datei | Inhalt |
|---|---|
| `src/main.c` | Spiel: Gelände, Objekte, Wetter, Anzeige, Titel, Bestenliste |
| `src/sys.s` | 68000-Assembler: Start, Interrupts (VBL, Timer B, Timer D für Samples, IKBD), Grafikroutinen, GEMDOS, Division |
| `src/gfx.py` → `gfx.h` | Grafiken als ASCII-Bilder und prozedural erzeugt |
| `src/music.py` → `music.h` | Titelmusik für den YM2149 |
| `src/horn.py` → `horn.h` | Samples für Nebelhorn, Sonar und Wal (aus `music/nebelhorn.mp3`, `music/sonar.mp3`, `music/wal.mp3`) für die Wiedergabe über zwei YM-Kanäle |
| `src/link.ld`, `src/mkprg.py` | Linken bei Basis 0 und 65536, Relocation-Tabelle aus dem Unterschied, TOS-PRG schreiben |
| `disk/` | `LIESMICH.TXT` und Skript für das Disketten-Image |
| `music/titelmusik.mp3` | Aufnahme der Titelmusik aus dem Emulator |
| `music/nebelhorn.mp3`, `music/sonar.mp3`, `music/wal.mp3` | Ausgangs-Samples (von JS) für Nebelhorn, U-Boot-Sonar und Walgesang |
| `music/fluggeraeusch.mp3`, `music/nebelhorn-im-spiel.mp3` | Aufnahmen von Triebwerk und Nebelhorn aus dem Emulator |

Getestet in Hatari 2.4 mit EmuTOS 1.3. Auf echter Hardware mit TOS 1.04 ist das Spiel noch nicht getestet.

Harrier STrike ist ein eigenständiges Spiel mit eigener Grafik, eigenen Levels und eigener Musik.

## Bilder

| | |
|---|---|
| ![Stadt](docs/screenshots/screenshot-stadt.png) | ![Gewitter](docs/screenshots/screenshot-gewitter.png) |
| ![Nacht](docs/screenshots/screenshot-nacht.png) | ![Nebel](docs/screenshots/screenshot-nebel.png) |
| ![Brücke](docs/screenshots/screenshot-bruecke-stuerzt.png) | ![Träger](docs/screenshots/screenshot-traeger.png) |
| ![Landebahn](docs/screenshots/screenshot-landebahn.png) | ![Tankstelle zerstört](docs/screenshots/screenshot-tankstelle-zerstoert.png) |
| ![Hochhaus beschädigt](docs/screenshots/screenshot-hochhaus-beschaedigt.png) | ![Bestenliste](docs/screenshots/screenshot-bestenliste.png) |
| ![Wal](docs/screenshots/screenshot-wal.png) | ![Fontäne](docs/screenshots/screenshot-fontaene.png) |
| ![Schloss](docs/screenshots/screenshot-palast.png) | ![Burg](docs/screenshots/screenshot-burg-beschaedigt.png) |
| ![U-Boot](docs/screenshots/screenshot-uboot.png) | ![Träger-Flak](docs/screenshots/screenshot-traeger-flak.png) |
| ![Schlauchboot](docs/screenshots/screenshot-schlauchboot.png) | ![Pilot auf der Brücke](docs/screenshots/screenshot-pilot-bruecke.png) |
| ![Landescheinwerfer](docs/screenshots/screenshot-scheinwerfer.png) | ![Blitz trifft Tankstelle](docs/screenshots/screenshot-blitz-tankstelle.png) |
| ![Hafen](docs/screenshots/screenshot-hafen.png) | ![Tankstelle](docs/screenshots/screenshot-tankstelle.png) |
| ![Mettbrötchen](docs/screenshots/screenshot-mettbroetchen.png) | ![Scheinwerfer](docs/screenshots/screenshot-scheinwerfer.png) |
