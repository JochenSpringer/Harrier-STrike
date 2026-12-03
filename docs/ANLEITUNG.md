# Harrier STrike – Version 1.3

Ein eigenes, horizontal scrollendes Flugspiel für den Atari ST (ST-Low 320×200, 16 Farben).
Du startest mit einem Harrier-Senkrechtstarter vom Flugzeugträger, fliegst über Meer, Küste,
Wälder, Gebirge und eine feindliche Stellung und landest am Ende auf dem zweiten Träger.

## Dateien
- `HARRIER.PRG` – das Programm (128 KB, braucht ca. 425 KB freien Speicher, also einen ST mit **1 MB RAM**, z. B. 1040 ST)
- `HARRIER.ST` – Disketten-Image 720 KB (doppelseitig) mit `HARRIER.PRG`, `LIESMICH.TXT` und dem Quelltext im Ordner `QUELLE` (Atari-Zeilenenden CR/LF)
- `quelltext/` – kompletter Quelltext: `main.c` (Spiel), `sys.s` (68000-Assembler: Start, Interrupts, Grafik, Tonzugriff), `gfx.py`/`gfx.h` (Grafiken), `music.py`/`music.h` (Titelmusik), `horn.py`/`horn.h` (Nebelhorn-Sample), `link.ld`, `mkprg.py` (PRG-Erzeugung), `build.sh`
- `screenshot-titel.png`, `screenshot-spiel.png`, `screenshot-zerstoerer.png`, `screenshot-schiff-sinkt.png`, `screenshot-gewitter.png`, `screenshot-traeger.png`, `screenshot-bruecke-stuerzt.png`, `screenshot-traeger-getroffen.png`, `screenshot-zerstoerer-beschaedigt.png`, `screenshot-stadt.png`, `screenshot-nacht.png`, `screenshot-nebel.png`, `screenshot-bestenliste.png`, `screenshot-landebahn.png`, `screenshot-tankstelle-zerstoert.png`, `screenshot-hochhaus-beschaedigt.png`, `screenshot-wal.png`, `screenshot-fontaene.png`, `screenshot-palast.png`, `screenshot-palast-beschaedigt.png`, `screenshot-burg.png`, `screenshot-burg-beschaedigt.png`, `screenshot-tankstelle.png`, `screenshot-uboot.png`, `screenshot-traeger-flak.png`, `screenshot-schlauchboot.png`, `screenshot-pilot-bruecke.png`, `screenshot-scheinwerfer.png`, `screenshot-blitz-tankstelle.png`, `screenshot-hafen.png`, `screenshot-hafen-zivilist.png`, `screenshot-mettbroetchen.png`, `screenshot-kaffee.png`, `screenshot-jet-rakete.png`, `screenshot-uboot-rakete.png`, `screenshot-seeschlacht.png`, `screenshot-feindtraeger.png`, `screenshot-feindtraeger-versenkt.png`
- `titelmusik.mp3` – Aufnahme der Titelmusik aus dem Emulator
- `fluggeraeusch.mp3`, `nebelhorn-im-spiel.mp3` – Aufnahmen des neuen Triebwerksgeräuschs und des Nebelhorns aus dem Emulator

Start: `HARRIER.PRG` auf dem Desktop doppelklicken. Das Spiel schaltet selbst auf niedrige Auflösung,
auch wenn der Desktop in mittlerer Auflösung läuft, und stellt beim Beenden (Esc auf dem Titelbild oder im Spiel) Auflösung, Farben und Maus wieder her.

## Steuerung
| Joystick (Port 1 oder 0) | Tastatur | Wirkung |
|---|---|---|
| hoch / runter | Cursor ↑ / ↓ | steigen / sinken |
| rechts / links | Cursor → / ← | Tempo: rückwärts, Schweben, Reiseflug, Vollgas (links bei Tempo 0 = rückwärts) |
| Feuer (1) | Control | Bordkanone |
| Feuer 2 | Space, B oder Alternate | Bombe |
| – | P | Pause |
| – | M | Titelmusik an/aus (auf dem Titelbild) |
| – | Esc | Ende / zurück zum Titel |

## Spielablauf
- Auf dem Träger nach oben drücken: der Harrier hebt senkrecht ab. Erst über die Brücke steigen, dann nach rechts beschleunigen.
- Panzer, Flakstellungen, Radar, Tanklager, Patrouillenboote, Hubschrauber und Abfangjäger abschießen oder bombardieren. Bunker halten nur Bomben aus (zwei Treffer).
- Treibstoff, Bomben (30) und Munition (240) sind begrenzt. Schweben verbraucht mehr Sprit als Reiseflug.
- Ungefähr in der Mitte liegt eine eigene Basis mit rot-weißer Landebahn und links davon einer Tankstelle: langsam (Tempo „>“ oder „--“) auf der Bahn aufsetzen, dann wird aufgetankt und aufmunitioniert. Mit „hoch“ wieder starten. Wer die Tankstelle vorher zerbombt, bekommt dort keinen Sprit mehr.
- Ziel: auf dem Deck des zweiten Trägers (vor der Brücke) landen. Bonus für Resttreibstoff und Bomben, danach beginnt die nächste, schwierigere Stufe.
- 5 Leben. Nach einem Absturz geht es kurz unverwundbar an derselben Stelle weiter.

## Neu in 1.3
- **Gleiches Tempo bei Nacht und Nebel:** Das Spiel rechnet jetzt in fester Spielzeit statt „ein Schritt je Bild“. Dauert ein Bild länger (Nebel, Nacht, viel los), werden einfach mehrere Spielschritte gerechnet. Damit laufen Harrier, Gegner, Raketen und Steigen/Sinken überall gleich schnell. Gemessen in Hatari, 8 Sekunden Vollgas: klar 600 Pixel, Nacht mit Nebel 604.
- **Bombe auf Feuer 2:** Bordkanone mit Feuer (Tastatur: Control), Bombe mit Feuer 2. Hatari meldet die zweite Taste eines Gamepads als Leertaste, deshalb wirft auch Space die Bombe (ebenso B und Alternate). „Feuer + runter“ wirft keine Bombe mehr.
- **Level 8 – Seeschlacht:** Vor dem eigenen Träger liegt eine feindliche Flotte und beschießt ihn. Treffer beschädigen den Träger (Rauch, Krater im Deck); erst wenn er sehr oft getroffen wird, sinkt er. Wer die Schiffe versenkt, schützt den Träger.
- **Level 12 – feindlicher Träger:** Vor dem eigenen Träger liegt ein feindlicher Träger, von dem laufend Jets starten. Landen kann man erst, wenn er versenkt ist (Bomben zählen doppelt, Kanonentreffer wenig; +5000 Punkte). Zwei befreundete Harrier starten vom eigenen Träger und jagen die Jets; sie halten einen Treffer aus und können abgeschossen werden.
- **Level 15 – beides:** Seeschlacht und feindlicher Träger zusammen, mit mehr Schiffen, robusterem Träger und mehr Jets.
- Level 8, 12 und 15 sind immer Tagesflüge ohne Nebel.
- **U-Boot-Abschuss: 1000 Punkte.**
- **BAR:** Im Rotlichtviertel heißt eine der Kneipen jetzt „BAR“ (CLUB, DISCO, BORDELL, BAR).
- Ab Level 10 zeigt die Anzeige oben die Levelnummer zweistellig (bisher blieb sie bei 9 stehen).

## Neu in 1.2
- **Volles Tempo auch bei Nebel:** Das Spiel misst jetzt, wie lange jedes Bild braucht, und gleicht die Fluggeschwindigkeit danach aus. Gemessen in Hatari über 8 Sekunden Vollgas: klar 624 Pixel, Nebel 611, Nacht mit Nebel 652. Der Harrier ist bei Nebel also so schnell wie bei klarem Wetter.
- **Feindliche Jets feuern Raketen:** Abfangjäger schießen bis zu zwei Raketen schräg auf die Stelle, an der der Harrier gerade ist. Die Raketen lenken nicht nach, steigen oder sinken lässt sie vorbeifliegen.
- **U-Boot-Raketen:** Sie steigen zuerst senkrecht aus dem Wasser und schwenken dann auf geradem Kurs auf den Harrier ein. Sie zielen einmal und lenken danach nicht mehr nach, ausweichen geht also weiterhin.
- **Kaffee bei Nacht:** Nachts bringt der Tankwart dem Piloten eine dampfende Tasse Kaffee statt eines Mettbrötchens („KAFFEE VOM TANKWART!“).
- **Rosarote Katze:** Größer und gleichmäßig rot-weiß gerastert, damit sie rosarot wirkt. Wer sie abschießt, verliert 500 Punkte („DIE ROSAROTE KATZE! -500“).
- **Leuchtreklamen im Hafen:** Die Kneipen tragen jetzt „CLUB“, „DISCO“ und „BORDELL“ (der Reihe nach), die Leuchtschrift flackert wie bisher.

## Neu in 1.1
- **Fehler in 1.0.1 behoben:** Ins Paket von 1.0.1 war versehentlich eine Testfassung geraten. Dort startete der Harrier schon in der Luft statt vom Träger und war die ganze Zeit unverwundbar. 1.1 ist wieder die normale Spielfassung: Start auf dem Deck des Trägers, Unverwundbarkeit nur kurz nach einem Abschuss.
- Damit das nicht wieder passiert, zeigt jede Testfassung im Titel „TESTBUILD“, und `src/mkrelease.sh` baut die Veröffentlichung immer ohne Testschalter und bricht ab, wenn doch eine Testfassung entsteht.
- Das Spiel ist generell für einen ST mit **1 MB RAM** gebaut. Eine 512-KB-Fassung gibt es nicht mehr.

## Neu in 1.0.1 (1 MB RAM)
- **Ziel ist jetzt ein ST mit 1 MB.** Auf einem 520 ST mit 512 KB meldet TOS „nicht genug Speicher“.
- Die Speichersparmaßnahmen sind zurückgenommen: Nebelhorn, Sonar und Walgesang laufen wieder mit voller Abtastrate (4915 Hz), der Walgesang ist dadurch auch heller und klarer, und sinkende Schiffe haben wieder 14 statt 6 Phasen (flüssiger).
- Versionsanzeige im Titel etwas nach links gerückt, damit „1.0.1“ passt.

## Neu in 1.0
- **Bombenkrater:** Eine Bombe, die nichts trifft, hinterlässt im Boden einen Krater: eine Mulde mit dunkel verbranntem Rand. Panzer und Jeeps müssen ihn umfahren. Auf Landebahn, Brücke, Träger und im Wasser entsteht kein Krater.
- **„LEVEL“ statt „STUFE“** in der Anzeige oben.
- **Sonar:** Taucht ein U-Boot auf oder ab, ertönt ein Sonar-Ping (Aufnahme von JS).
- **Walgesang:** Taucht ein Wal auf, hört man seinen Gesang (Aufnahme von JS).
- Die drei Aufnahmen (Nebelhorn, Sonar, Wal) laufen jetzt mit eigener Abtastrate: Nebelhorn und Sonar mit 3413 Hz, der tiefere Wal mit 2409 Hz. So passen alle drei zusammen mit dem Spiel in 512 KB.
- Neues Titelbild im Repository.

## Neu in 0.20
- **Kein Bremsen mehr bei Nacht und Nebel:** Das Spiel lief dort langsamer, weil Sterne und Nebelbänke viel Rechenzeit kosteten (bei Nebel rund 45 % mehr pro Bild). Die Sterne werden jetzt als einzelne Punkte gesetzt, die Nebelbänke mit einer eigenen schnellen Routine gezeichnet (nur noch drei, etwas flachere Bänke). Damit ist das Tempo bei Nacht und Nebel fast gleich wie bei klarem Wetter.
- **U-Boote besser sichtbar:** Sie lagen bisher oft direkt neben einem Schiff oder Zerstörer und waren kaum zu erkennen. Jetzt halten sie Abstand zu den Schiffen, tauchen kurz nach dem Erscheinen auf und feuern auch, wenn man mit Vollgas vorbeifliegt. Beim ersten Auftauchen im Level warnt „ACHTUNG: U-BOOT TAUCHT AUF!“.
- **Mettbrötchen:** Landet der Harrier an der Tankstelle, kommt der Tankwart aus dem Häuschen und bringt dem Piloten ein Mettbrötchen („METTBRÖTCHEN VOM TANKWART!“).
- **Rotlichtviertel im Hafen:** Vor den Kneipen stehen Frauen in Minirock, Top und Stiefeln unter den roten Laternen, Matrosen schlendern umher, und irgendwo streunt eine rosa Katze (eigene Figur). Wer jemanden trifft, verliert 300 Punkte.

## Neu in 0.19
- **Hubschrauber fliegen bodennah:** Sie folgen dem Gelände knapp über dem Boden (über einer Stadt etwas höher, über den Dächern). Jets bleiben dagegen weiter oben am Himmel.
- **Raketen abschießen:** Bomben und Kanone treffen jetzt auch feindliche Raketen, die geraden der Jets und Hubschrauber ebenso wie die Lenkraketen.
- **Neue Tankstelle:** rundes rot-weißes Schild mit kräftigem kursivem „NS“ (Nebelsoft) auf einem Mast, dazu ein rot-weißes Vordach mit zwei Zapfsäulen, Tank und Kassenhäuschen.
- **Hafen in Level 3, 7, 11 …:** Statt der Stadt liegt dort ein Hafen mit Kneipenviertel. Die Kneipen haben rote, flackernde Leuchtreklame („BAR“) und rote Laternen. Dazu kommen Lagerhäuser und zwei Hafenkräne an der Kaimauer. Auf der Straße schlendern Passanten. Wer einen Passanten trifft, verliert 300 Punkte („ZIVILIST GETROFFEN! -300“).
- Sinkende Schiffe haben jetzt 6 statt 8 Phasen, damit das Programm in 512 KB passt.

## Neu in 0.18
- **Eigentor:** Feindliche Lenkraketen zerstören auch feindliche Jets und Hubschrauber, wenn sie sie treffen („EIGENTOR! RAKETE TRIFFT FEIND“). Wer eine verfolgende Rakete geschickt an einem Gegner vorbeilockt, bekommt dessen Punkte.
- **Bomben auf gelandete Piloten:** Piloten, die schon am Boden laufen oder im Schlauchboot sitzen, werden jetzt von Bomben getroffen (100 Punkte).
- **Schloss statt Palast:** In Level 2 und 6 steht jetzt ein Märchenschloss im Stil der Romantik mit hellen Mauern, vielen schmalen Fenstern, steilen dunklen Dächern und spitzen Turmhelmen (eigene Gestaltung). Wie bisher hält es fünf Bombentreffer aus.
- **Blitz trifft Tankstelle:** Bei Gewitter zieht der Mast der Tankstelle Blitze an. Schlägt einer ein, explodiert die Tankstelle samt Krater in der Landebahn (ohne Punktabzug, man war es ja nicht selbst). Danach gibt es dort keinen Sprit mehr.
- **Landescheinwerfer:** Bei Nacht oder Nebel schaltet der Harrier im Schwebeflug und bei langsamem Flug dicht über dem Boden (unter etwa 50 Pixeln) einen Scheinwerfer ein. Ein Lichtkegel fällt nach unten und zeigt einen hellen Fleck auf dem Boden.

## Neu in 0.17
- **Träger-Flak trifft sicher:** Das Geschütz auf dem Träger steuert sein Geschoss jetzt der Lenkrakete hinterher und holt sie verlässlich herunter, sobald sie in Reichweite ist (auch etwas weiter links vom Träger als bisher). So kann man in Ruhe landen.
- **Piloten auf der Brücke:** Ein Fallschirmspringer, der auf der Brücke aufsetzt, landet dort und läuft über die Brücke nach links davon. Wird die Brücke unter ihm zerbombt, fällt er ins Wasser.
- **Schlauchboot:** Landet ein Pilot im Wasser (oder läuft ins Wasser), bläst sich ein gelbes Rettungs-Schlauchboot auf, mit dem er langsam nach links paddelt. Erreicht er Land, steigt er aus und läuft weiter.

## Neu in 0.16
- **Träger-Flak:** Beide Flugzeugträger haben vorn auf dem Deck ein eigenes kleines Flakgeschütz. Verfolgt eine Lenkrakete den Harrier bis in die Nähe eines Trägers, nimmt das Geschütz sie unter Feuer und schießt sie meist ab („TRÄGER-FLAK: RAKETE ABGESCHOSSEN“). Der Träger hilft also, wenn man mit einer Rakete im Nacken zur Landung anfliegt.
- **U-Boote ab Level 3:** Gelegentlich lauert ein U-Boot im Meer (am Anfang und kurz vor dem Ziel-Träger, ab Level 5 auch zwei am Anfang). Es taucht auf, feuert zwei Boden-Luft-Lenkraketen auf den Harrier und taucht wieder ab. Getaucht ist nur das Sehrohr zu sehen, dann ist das Boot mit Bomben und Kanone nicht zu treffen. Aufgetaucht reichen zwei Treffer (400 Punkte).

## Neu in 0.15
- **Schild auf der Tankstelle:** ein eigenes Schild im Stil der 80er Jahre, gelb mit grünem Rand und grünem „NS“ für Nebelsoft, auf einem Mast über dem Kassenhäuschen. Ein echtes Markenlogo (etwa BP) kommt bewusst nicht ins Spiel.

## Neu in 0.14
- **Rahmen flackert beim Abschuss:** Wird der Harrier abgeschossen oder stürzt ab, flackert der Bildschirmrand oben und unten (mit dem Hintergrund der Anzeige) gut eine Sekunde lang rot, gelb und weiß. Die seitlichen Ränder bleiben himmelfarben, weil sie auf dem ST dieselbe Farbe wie der Himmel benutzen.
- **Banderole „rike“** etwas weiter links.

## Neu in 0.13
- **Tempo wieder wie bis 0.11:** vier feste Stufen (rückwärts, Schweben „--“, Reiseflug „>“, Vollgas „>>“). Die stufenlose Beschleunigung aus 0.12 ruckelte bei hohem Tempo, und Bomben flogen fast waagerecht nach vorn. Beides ist damit wieder wie vorher.
- **Banderole im Titel** nur noch um 20 Grad geneigt, etwas weiter rechts, sodass das „T“ frei bleibt.

## Neu in 0.12
- **Titelbild:** „rike“ steht jetzt als gelbe Banderole, um 45 Grad gekippt, quer über der rechten unteren Ecke des „ST“. Der vorbeifliegende Harrier ist dafür nach unten gewandert.
- **Kürzere Pause nach „Mission erfüllt“** (knapp 3 statt 8 Sekunden), danach wird kurz „LEVEL x“ eingeblendet.
- **Tempo stufenlos und doppelt so hoch (in 0.13 wieder zurückgenommen):** Rechts halten beschleunigt gleichmäßig bis 8 Pixel je Bild (vorher 4), links halten bremst. Die Anzeige oben zeigt „>1“ bis „>8“, „--“ für Schweben und „<“ für rückwärts. Landen geht bis Tempo „>2“. Bei Vollgas braucht der ST etwas mehr Zeit je Bild, die Landschaft zieht deshalb gut 1,8-mal so schnell vorbei wie bisher, nicht ganz doppelt.
- **Wal und Hubschrauber** erst ab Level 2.
- **Stadt in Level 1, 5, 9 …, ab 0.19 ein Hafen in Level 3, 7, 11 ….** In Level 2, 6, 10 … steht dort ein **Märchenschloss** (helle Mauern, steile dunkle Dächer, spitze Türme; bis 0.17 ein Palast), in Level 4, 8 … eine **Burg** (Rundtürme mit roten Dächern, Bergfried, Tor).
  - Beide brauchen **5 Bombentreffer**. Treffer 1 bis 4 brechen nacheinander Teile ab (Minarett, Kuppel, Flügel bzw. Mauer, Türme, Bergfried), es brennt und raucht. Der 5. Treffer bringt das Gebäude ganz zum Einsturz. Die Kanone hinterlässt nur Funken.
  - Je Treffer 200 Punkte, für den Einsturz 2000.
- **Fallschirme:** Fliegt der Harrier durch einen Schirm, fällt er in sich zusammen und verschwindet (ohne Absturz). Landet ein Fallschirmspringer auf festem Boden, legt er den Schirm ab und läuft langsam nach links aus dem Bild. Auf ihn wird nicht geschossen. Im Wasser verschwindet er.
- Intern: kleinere Speicherersparnisse (Nebelhorn-Sample mit 16 statt 32 Lautstärkestufen, selten gebrauchte Teile platzsparend übersetzt), damit alles weiter in 512 KB passt.

## Neu in 0.11
- **Neues Titelbild:** „ST“ steht groß und tiefrot mittig unter „HARRIER“, „rike“ folgt klein, kursiv und hell rechts darunter. Es liest sich weiter als „STrike“. Oben links steht „NEBELSOFT forever“.
- **Namenseingabe für die Bestenliste** zeigt den Schriftzug jetzt genauso wie das Titelbild (vorher fehlten dort die roten Farben).
- **Bomben treffen auch Flugzeuge:** Fällt eine Bombe auf einen Abfangjäger oder Hubschrauber, ist er zerstört (gleiche Punkte wie mit der Kanone).
- **Wasserfontänen:** Bomben, die ins Meer fallen, lassen eine Fontäne hochspritzen, mit Platschgeräusch.
- **Wal:** Bei gutem Wetter (klar oder bewölkt, nicht nachts, nicht im Nebel, kein Gewitter) taucht über dem Meer ab und zu ein Wal auf. Er bläst zweimal eine Fontäne (Zischen) und blubbert beim Auf- und Abtauchen. Wer ihn mit Kanone oder Bombe trifft, verliert 300 Punkte.
- Speicher: Die Phasen beim Sinken der Schiffe sind jetzt halb so viele (gleiche Dauer), damit das Spiel trotz neuer Grafik weiter in 512 KB passt.

## Neu in 0.10
- **„ST“ im Titel jetzt tiefrot** (mit schwarzem Schatten).
- **Nebelhorn aus dem gelieferten Sample:** Es wird als echtes Sample über zwei Tonkanäle des YM2149 abgespielt (Timer-D-Interrupt, 4,9 kHz, 32 Lautstärkestufen), verdichtet und deutlich lauter als vorher. Währenddessen schweigen Triebwerk und Kanonenton kurz, Explosionen bleiben hörbar.
- **Grafikfehler am Träger behoben:** Beim Bombardieren des eigenen Trägers liefen helle Balken über den Rumpf. Ursache war der Neuaufbau des Geländes, der für einen Moment den rechten Rand jedes Streifens leer ließ. Der Rand bleibt jetzt erhalten (gilt auch für die Brücke).
- **Landebahn:** Die rot-weiße Bahn ist länger (104 statt 64 Pixel) und das Aufsetzen verzeiht mehr. Landen mit Tempo „--“ oder „>“ und langsam sinken, mit „hoch“ wieder starten.
- **Tankstelle** links der Landebahn: Nur solange sie steht, wird auf der Bahn Sprit nachgefüllt. Bomben darauf lassen sie heftig explodieren (−500 Punkte), und der linke Teil der Landebahn wird zum Krater. Wer auf dem Krater aufsetzt, stürzt ab. Der rechte Teil bleibt nutzbar, dort gibt es dann nur noch Bomben und Munition.
- **Hochhäuser:** Jeder Treffer (Kanone oder Bombe) zählt einmal. Der erste bricht die Ecke ab, der zweite reißt das obere Drittel weg, das Haus brennt und raucht. Der dritte Treffer sprengt es (je Beschädigung 50 Punkte, Sprengung 250).
- **Neues Fluggeräusch:** Das Triebwerk faucht jetzt (Ton und Rauschen gemischt) mit leichtem Turbinenflattern, dazu ein leises Pfeifen auf dem zweiten Kanal. Die Drehzahl gleitet beim Gasgeben hoch und runter. Im Schwebeflug ist es am lautesten, am Boden läuft es im Leerlauf.

## Neu in 0.9
- **Neuer Name: Harrier STrike.** Auf dem Titelbild ist das „ST“ groß, rot-gelb, mit Schatten und gelbem Balken hervorgehoben.
- **Bestenliste vor dem Spiel:** Das Titelbild zeigt zuerst die Bestenliste und wechselt dann alle paar Sekunden zur Anleitung.
- **Schiffe feuern öfter Lenkraketen:** Der Zerstörer feuert etwa doppelt so oft. Auch Patrouillenboote schießen jetzt bei etwa jedem zweiten Schuss eine Lenkrakete statt einer Granate.
- **Nacht und Nebel ab Stufe 2**, per Zufall (je etwa jede dritte Stufe, beides zusammen ist möglich).
  - **Nacht:** dunkler Himmel mit Mond und funkelnden Sternen, Landschaft abgedunkelt. Feuer, Fenster und gelbe Anzeigen bleiben hell.
  - **Nebel:** grauer Himmel, blasse Farben und gerasterte Nebelbänke, durch die Gegner nur halb zu sehen sind. Schiffe im Bild tröten ab und zu mit einem tiefen **Nebelhorn**.
- **Stadt vor dem Ziel:** Kurz vor der Küste liegt eine Stadt mit Häusern und Hochhäusern, dazu Jeeps, Panzer und Flak. Gebäude lassen sich beschießen. Ein Haus braucht 3 Kanonentreffer oder 1 Bombe (100 Punkte), ein Hochhaus 6 Treffer oder 2 Bomben (250 Punkte). Zurück bleibt ein Trümmerhaufen. Wer in ein Gebäude fliegt, stürzt ab.
- **30 Bomben** statt 16.

## Neu in 0.8
- **5 Leben** zu Beginn. Ab 5 Leben zeigt die Anzeige oben rechts ein Flugzeugsymbol mit Zahl, zum Beispiel „x5“.
- **Cheat:** Dreimal kurz hintereinander **L** drücken (innerhalb einer Sekunde) gibt 3 Extraleben. Das geht beliebig oft.
- **Brückeneinsturz ohne Ruckeln:** Das Gelände wird nicht mehr auf einen Schlag neu berechnet, sondern verteilt auf etwa eine halbe Sekunde. Die Explosionen decken den Umbau ab. Vorher stand das Spiel dabei fast eine Sekunde still.
- **Träger-Untergang schneller und ohne Ruckeln:** Der Träger wird beim vierten Treffer aus dem fertigen Gelände in Sprites kopiert und sinkt als Sprite, mit dem Bug voran. Das Neuberechnen in jedem Schritt entfällt. Vom vierten Treffer bis „Spiel vorbei“ vergehen jetzt etwa 2 bis 3 Sekunden statt rund 10.

## Neu in 0.7
- **Zerstörer:** Er feuert seine Lenkrakete, sobald er am rechten Bildrand auftaucht. Die Rakete startet schräg nach links oben und fliegt dann von rechts auf den Harrier zu. Nach einer Bombe (oder drei Kanonentreffern) ist er sichtbar beschädigt, mit Löchern, Brandflecken und Rauch. Nach zwei Bomben sinkt er.
- **Jeeps:** Sie flitzen schneller als Panzer herum, schießen nicht und bringen 100 Punkte.
- **Panzer** brauchen jetzt zwei Kanonentreffer. Eine Bombe reicht weiterhin.
- **Brücke:** Sie ist mehr als doppelt so lang (180 statt 80 Pixel). Ein Bombentreffer lässt sie komplett einstürzen, Trümmer fallen in den Fluss. Alle Fahrzeuge darauf werden zerstört. Den Grafikfehler beim Brückentreffer (Lücke bzw. fehlende Geländestücke rechts von der Trefferstelle) habe ich behoben.
- **Eigener Träger:** Bomben auf den eigenen Träger hinterlassen Brandstellen mit Rauch. Nach vier Treffern sinkt er, und das Spiel ist vorbei. Die beiden geparkten Harrier lassen sich zerbomben, das kostet jeweils 1000 Punkte.
- **Bonusleben** alle 10.000 Punkte.
- **Fallschirmspringer:** Bei etwa jedem dritten abgeschossenen Jet oder Hubschrauber springt der Pilot ab. Er fällt kurz, dann öffnet sich der Schirm, und er schwebt pendelnd zu Boden. Ein Kanonentreffer bringt 100 Punkte.

## Neu in 0.6
- **Wetter je Stufe:** Stufe 1 ist klar. Danach wechselt es zwischen bewölkt, dunkel mit Gewitter und Sturm mit vielen dunklen Wolken. Ab Stufe 9 gibt es noch häufiger Blitze.
- **Blitze:** Ein Blitz kündigt sich an, indem ein flackernder Blitzkanal von oben nach unten wächst (knapp eine Sekunde). Dann schlägt er mit hellem Aufleuchten in den Boden ein, kurz danach rollt der Donner. Wer beim Einschlag im Blitz steht, explodiert. Ausweichen geht durch Abbremsen, Schweben oder schnelles Vorbeifliegen.
- **Panzer fahren:** Sie fahren eine Weile, halten an, wenden manchmal und feuern dabei weiter. Am Wasser und am Landeplatz drehen sie um. Panzer können über Brücken fahren. Wer gerade auf dem getroffenen Stück steht, stürzt mit ab.
- **Schiffe sinken:** Getroffene Patrouillenboote und Zerstörer kippen über den Bug ab, das Heck hebt sich, und sie gehen mit Rauch unter.
- **Neuer Flugzeugträger** (eigene Gestaltung): flacheres Deck, schräger Bug mit Sprungschanze, schlanke Insel mit Mast und Radar, zwei geparkte Harrier vor der Insel. Gelandet wird wie bisher auf dem hinteren Teil des Decks.
- Die Brücke schließt jetzt auf beiden Seiten auf gleicher Höhe an das Ufer an.

## Neu in 0.5
- Längere Meeresstrecke am Anfang (etwa doppelt so lang) mit Patrouillenbooten und einem großen Zerstörer (ab Stufe 3 zwei).
- Der Zerstörer feuert in Abständen eine Lenkrakete mit Rauchspur. Sie steuert auf den Harrier zu, ist aber träge und kann nur langsam die Richtung ändern: Ein Haken nach oben oder unten reicht meist zum Ausweichen. Nach einigen Sekunden zerplatzt sie von selbst. Abschießen bringt 50 Punkte.
- Der Zerstörer hält mehrere Treffer aus (3 Bomben oder viele Kanonentreffer) und bringt 1000 Punkte.
- Brücken lassen sich mit Bomben zerstören (500 Punkte). Das getroffene Stück stürzt in den Fluss.
- Unter der Brücke ist jetzt der Fluss zu sehen (vorher Himmelsfarbe).
- Die Versionsnummer steht oben rechts auf dem Titelbild.

## Neu in 0.4
- Wolken liegen jetzt vor Gegnern, Geschossen und Minen: Feindflieger können sich dahinter verstecken. Der eigene Harrier bleibt vor den Wolken sichtbar.
- Neuer Gegner: Minenwerfer (graues Rohr auf hellem Sockel). Er schießt mit einem kurzen Knacken eine Luftmine ungefähr auf deine Flughöhe. Die Mine schwebt dort einige Sekunden blinkend und zerplatzt dann. Berührung kostet ein Leben; abschießen bringt 50 Punkte, den Werfer zu zerstören 150.
- Doppelt so viel Treibstoff, Tanken geht doppelt so schnell. Die Warnung kommt früher.

## Neu in 0.3
- Start aus mittlerer Auflösung: Das Spiel setzt die niedrige Auflösung jetzt zusätzlich direkt im Shifter und hält sie in jedem Bild fest; beim Beenden kommt die alte Auflösung zurück.
- Rückwärtsflug: Bei Tempo 0 nochmal links drücken, dann fliegt der Harrier langsam zurück (HUD zeigt „<“). Wer am Ende über den Träger hinausfliegt, kann so zurück und landen. Die Kamera bleibt dabei stehen, der Harrier fliegt nur bis zum linken Bildrand.
- Quelltext liegt jetzt auch auf der Diskette (Ordner `QUELLE`).
- Bei einem Monochrommonitor beendet sich das Programm sofort wieder, statt abzustürzen.

## Neu in 0.2
- Eigene Titelmusik (zweistimmig, A-Moll, 16 Takte im Kreis) auf dem YM2149; läuft auf dem Titelbild und bei der Namenseingabe, mit M abschaltbar.
- Bestenliste mit den 5 besten Ergebnissen. Das Titelbild wechselt alle 8 Sekunden zwischen Anleitung und Bestenliste.
- Bei einem neuen Rekord Namenseingabe (3 Zeichen): Joystick hoch/runter wählt den Buchstaben, Feuer oder rechts geht weiter, links zurück. Alternativ den Namen tippen und Return drücken.
- Die Liste wird beim Beenden (Esc auf dem Titelbild) als `HARRIER.HI` neben das Programm geschrieben und beim nächsten Start geladen. Auf Diskette also den Schreibschutz offen lassen.

## Technik
- C (m68k-gcc, freistehend) plus 68000-Assembler für Bildschirm, Gelände und Sprites; eigener PRG-Linker.
- Weiches Scrolling in 2-Pixel-Schritten über 8 vorgeschobene Gelände-Ringpuffer, Doppelpuffer, 25 Bilder/s.
- Himmel-Farbverlauf per Timer-B-Rasterinterrupt, Wolken mit Parallaxe, Sound direkt über den YM2149, Sample-Wiedergabe per Timer D.
- Eigene Tastatur-/Joystickroutine (IKBD); Zeichensatz kommt aus dem ROM (Line-A).

## Annahmen und Grenzen
- Getestet in Hatari 2.4.1 als ST mit 1 MB (bis 1.0: 512 KB) und EmuTOS 1.3 (deutsch), von Festplatte und vom Disketten-Image. Ein echtes TOS 1.04 bzw. echte Hardware habe ich nicht getestet; es werden nur dokumentierte TOS-Aufrufe und Standard-Hardware (Shifter, MFP, ACIA, YM2149) benutzt.
- Speicher: Programm und Daten belegen rund 425 KB. Das Spiel braucht einen ST mit 1 MB RAM.
- Nur Farbmonitor (niedrige Auflösung), kein SM124.
- Eine Levelkarte, die mit jeder Stufe dichter besetzt und schneller wird; vor dem Ziel wechseln Stadt, Schloss und Burg.
- Die Bestenliste wird nur beim Beenden über Esc gespeichert, nicht beim Ausschalten oder Reset.
- F1 blendet eine kleine Tempoanzeige (VBLs pro Bild) ein.

## Bauen
`quelltext/build.sh` (braucht `gcc-m68k-linux-gnu`, `binutils-m68k-linux-gnu`, Python 3).
