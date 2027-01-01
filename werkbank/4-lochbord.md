# Werkbank 4: Lochbord für Waage und Druckbrücke

[Übersicht](../WERKBANK.md) · [1 Aufbau](1-aufbau.md) · [2 Bedienung](2-bedienung.md) · [3 Wartung](3-wartung.md) · [4 Lochbord](4-lochbord.md) · [Einkaufsliste](einkaufsliste.md)

Statt fliegender Drähte sitzen Druckbrücke, Regler, Diode und Widerstand auf **einem Lochbord mit 50 × 70 mm**. Alle Module außen herum werden gesteckt und lassen sich einzeln tauschen. Elektrisch ist es dasselbe wie im [Verkabelungsplan](1-aufbau.md#so-hängt-alles-zusammen).

**Stand:** Der Plan ist am Rechner gegen den Verkabelungsplan geprüft, aber noch nicht aufgebaut.

## Das Lochbord prüfen

- **18 × 24 Löcher**, Abstand 2,54 mm. Hat deins eine andere Lochzahl, passen die Koordinaten nicht: erst abzählen, dann löten.
- **Aufdruck 01 bis 18 und A bis X:** Board so legen, dass 01 links und X oben ist. Dann ist die Zahl die Spalte, X ist Reihe 1 und A ist Reihe 24. Beim Umdrehen zum Löten ist links und rechts vertauscht, deshalb Reihe 1 / Spalte 1 auf beiden Seiten mit einem Stift markieren.
- **50 × 70 mm, 1,6 mm dick.** Die Eckbohrungen werden nicht gebraucht, zwei gedruckte Klemmen halten das Board.
- **Einzelne Lötpunkte**, keine durchgehenden Kupferstreifen. Streifen würden Nachbarn verbinden.

## Teile auf dem Board

| Teil | Menge | Platz (Spalte/Reihe) |
|---|---|---|
| Buchsenleiste, 15-polig, 2,54 mm | 2 | Reihe 3 und Reihe 13, Spalten 4 bis 18 |
| ESP32 mit 30 Pins (Druckbrücke) | 1 | steckt in den Buchsenleisten, USB-C nach links |
| Regler-Modul AMS1117-3.3 | 1 | Reihen 15 bis 19, Spalten 2 bis 11, aufgeklebt. Ein kleines Modul (etwa 9 × 12 mm) füllt nur einen Teil davon |
| Schottky-Diode 1N5819 | 1 | 6/1 bis 10/1, **Strich bei Spalte 10** |
| Widerstand 330 Ω | 1 | 13/16 bis 17/16 |
| Widerstand 220 Ω | 1 | 14/14 bis 18/14, nur mit Buzzer |
| JST-XH-Buchse, 2-polig | 2 | J1, J9 (nur mit Buzzer) |
| JST-XH-Buchse, 3-polig | 4 | J3, J6, J7, J8 |
| JST-XH-Buchse, 4-polig | 2 | J4, J5 |

Alles mit Links: [Einkaufsliste](einkaufsliste.md).

### Einfacher: ohne Buchsenleisten und ohne Diode

Beides lässt sich weglassen, Koordinaten und Drahtliste bleiben gleich.

**ESP32 direkt auflöten**

- **Vorher** die Firmware per USB aufspielen und die Druckbrücke einmal testen. Ausbauen ist danach mühsam.
- Reihenfolge: Widerstände ganz flach, dann den ESP32, dann Buchsen und Drähte. Der 220-Ω-Widerstand liegt halb unter dem ESP32.
- Die Stifte unten auf höchstens 3 mm kürzen. Die Drähte kommen an dieselben Lötpunkte.
- Messen: erst alles ohne Strom. Vor dem ersten Einschalten 5 V und GND **im Stecker** für J1 prüfen, bevor er ins Board kommt.

**Ohne Diode**

- An ihre Stelle kommt eine **Drahtbrücke von 6/1 nach 10/1**. Die Versorgungen 1 und 2 sind dann verbunden, das ist richtig so.
- **Nie das USB-Kabel an die Druckbrücke stecken, solange J1 steckt.** Sonst treffen zwei Stromquellen aufeinander, oder der Computer versorgt die ganze Waage mit. Updates über WLAN gehen normal.
- Die LEDs können flackern oder falsche Farben zeigen, weil sie dann volle 5 V bekommen. Hilft dann: Draht 3 (10/1 nach 13/1) durch eine gewöhnliche Diode 1N4001 bis 1N4007 ersetzen, Strich zu 13/1. Sie versorgt nur die LEDs.

## Bestückungsseite

![Lochbord von oben mit allen Bauteilen](../images/lochbord-bestueckung.svg)

## Lötseite

![Lochbord von unten mit allen Drähten](../images/lochbord-loetseite.svg)

## Drahtliste

Koordinaten sind immer **Spalte/Reihe von oben gesehen**. „Dick“ heißt 0,25 bis 0,35 mm² (24 bis 22 AWG), sonst reichen 0,14 mm² (26 AWG). Die Farbe ist nur ein Vorschlag.

| Nr. | Farbe | von | nach |
|---|---|---|---|
| 1 | rot, dick | J1 5V (4/1) | Diode ohne Strich (6/1) |
| 2 | rot, dick | Diode mit Strich (10/1) | ESP32 VIN (4/3) |
| 3 | rot, dick | Diode mit Strich (10/1) | J7 VIN (13/1) |
| 4 | schwarz, dick | J1 GND (3/1) | ESP32 GND (5/3) |
| 5 | schwarz, dick | ESP32 GND (5/3) | J7 GND (14/1) |
| 6 | schwarz, dick | ESP32 GND (5/3) | ESP32 GND (5/13) |
| 7 | schwarz, dick | ESP32 GND (5/13) | J5 GND (3/21) |
| 8 | schwarz | J5 GND (3/21) | J2 Ader 2 (4/24) |
| 9 | schwarz | J5 GND (3/21) | J6 GND (8/21) |
| 10 | schwarz | J6 GND (8/21) | J3 GND (13/21) |
| 11 | schwarz | J3 GND (13/21) | J4 GND (13/24) |
| 12 | schwarz | J3 GND (13/21) | J8 GND (17/21) |
| 13 | schwarz | Regler GND (3/20) | J5 GND (3/21) |
| 14 | rot | J2 Ader 1 (3/24) | Regler IN (10/20) |
| 15 | rot | Regler IN (10/20) | J4 5V (12/24) |
| 16 | orange | Regler OUT (2/20) | J5 3,3V (2/21) |
| 17 | orange | Regler OUT (2/20) | J6 3,3V (7/21) |
| 18 | gelb | J2 Ader 3 (5/24) | J4 SDA (14/24) |
| 19 | grün | J2 Ader 4 (6/24) | J4 SCL (15/24) |
| 20 | blau | J2 Ader 5 (7/24) | J5 SCK (4/21) |
| 21 | braun | J2 Ader 7 (9/24) | J5 DT (5/21) |
| 22 | weiß | J2 Ader 6 (8/24) | J6 TXD (9/21) |
| 23 | violett | J3 Pin 3 (11/21) | ESP32 RX2 (9/13) |
| 24 | türkis | J3 Pin 4 (12/21) | ESP32 TX2 (10/13) |
| 25 | orange | ESP32 3V3 (4/13) | J8 3V3 (15/21) |
| 26 | oliv | ESP32 D4 (8/13) | J8 DATA (16/21) |
| 27 | rosa | ESP32 D18 (12/13) | 330 Ω, links (13/16) |
| 28 | rosa | 330 Ω, rechts (17/16) | J7 D18 (15/1) |
| 29 | grau | ESP32 D19 (13/13) | 220 Ω, links (14/14) |
| 30 | grau | 220 Ω, rechts (18/14) | J9 D19 (18/18) |
| 31 | schwarz | J8 GND (17/21) | J9 GND (17/18) |

An den beiden **kurzen Kanten 3,8 mm frei lassen**, dort hält das Gehäuse das Board: kein Draht und kein Lot auf der Unterseite. Im Bild sind die Streifen grau.

Es gibt fünf getrennte Versorgungen. **Nie miteinander verbinden**, nur GND ist überall gleich:

1. 5 V vom Netzteil (J1, bis zur Diode)
2. VIN hinter der Diode (ESP32 und Statuslicht)
3. 5 V aus dem I/O-Kabel des Displays (J2 Ader 1: Regler und PN532)
4. 3,3 V aus dem Regler (HX711 und Scanner)
5. 3V3 des ESP32 (nur DHT11)

## Löten

1. **Buchsenleisten:** eine 40-polige Leiste auf zweimal 15 Pole kürzen. Beim Schneiden geht jeweils ein Kontakt verloren. Beide Leisten auf den ESP32 stecken, zusammen ins Board setzen und erst die Eckpins löten. So sitzen sie im richtigen Abstand. Dann den ESP32 **abziehen** und den Rest löten.
2. **Diode und Widerstände** flach einlöten. Der Strich der Diode zeigt zu Spalte 10.
3. **JST-XH-Buchsen** einlöten. Alle gleich herum, die Pinfolge steht in der Tabelle unten.
4. **GND zuerst** verdrahten (Nr. 4 bis 13 und 31), dann die 5 V und VIN (1 bis 3, 14, 15), dann die 3,3 V (16, 17, 25), zuletzt die Datenleitungen.
5. **Regler:** mit doppelseitigem Klebeband aufkleben, sodass keine Lötstelle das Board berührt. Drei kurze Drähte: OUT nach 2/20, GND nach 3/20, IN nach 10/20. Die Beschriftung auf dem Modul gilt, nicht die Lage im Bild. Module, die als Platte zusammenhängen, vorher auseinanderbrechen. An einem kleinen Modul mit drei Stiften (VIN, OUT, GND) kommen die Drähte an die Stifte. **VIN ist hier IN.**
6. **I/O-Kabel des Displays (J2):** die sieben Adern direkt einlöten und das Kabel mit einem Kabelbinder am Board sichern. Der Stecker am Display bleibt steckbar.
7. Der DHT11 **ohne eigene Platine** braucht noch 10 kΩ zwischen J8 DATA und J8 3V3, unten angelötet.

## Prüfen, bevor etwas eingesteckt wird

Ohne ESP32, ohne Module, ohne Strom, mit dem Durchgangsprüfer:

- [ ] Kein Durchgang zwischen GND und jeder der fünf Versorgungen.
- [ ] Kein Durchgang zwischen 5 V an J1 und Ader 1 an J2.
- [ ] Kein Durchgang zwischen dem 3,3-V-Pin an J5 und dem 3V3-Pin an J8.
- [ ] Jeder Draht der Liste hat Durchgang von Anfang bis Ende.

Dann mit Strom, immer noch ohne ESP32 und ohne Module:

- [ ] Netzteil an J1: an 4/3 (VIN) gegen GND etwa **4,6 bis 5 V**.
- [ ] Display an, I/O-Kabel gesteckt: am 3,3-V-Pin von J5 **3,2 bis 3,4 V**.
- [ ] Strom weg, ESP32 einstecken (**VIN bei 4/3, USB-C nach links**), dann Modul für Modul anstecken und wie in [1 Aufbau](1-aufbau.md#aufbau-in-stufen) testen.

## Stecker

Pin 1 ist von oben gesehen links.

| Stecker | Pin 1 | Pin 2 | Pin 3 | Pin 4 | geht an |
|---|---|---|---|---|---|
| J1 | GND | 5 V | | | USB-C-Einbaubuchse, vor dem Kabel zum Display abgezweigt |
| J3 | Pin 3 | Pin 4 | Pin 7 (GND) | | Debug-Buchse des Displays |
| J4 | 5 V | GND | SDA | SCL | PN532 |
| J5 | 3,3 V | GND | SCK | DT | HX711, sitzt nahe an der Wägezelle |
| J6 | 3,3 V | GND | TXD | | Scanner GM861 |
| J7 | VIN | GND | D18 | | erste LED: 5V, GND, DIN |
| J8 | 3V3 | DATA | GND | | DHT11 |
| J9 | GND | D19 | | | Buzzer: − und S, der mittlere Stift bleibt frei |

**Licht des Scanners über die Waage steuern (optional):** Dafür fehlt an J6 eine Leitung. Einen einzelnen Draht vom RXD des Scanners **direkt an Pin 8** der Erweiterungsbuchse am Display legen (GPIO 21), am Lochbord vorbei. In der Weboberfläche unter **Barcode-Scanner** RX 13 und TX 21 einstellen. Ohne diesen Draht TX auf „kein Pin“ (−1) stellen, das Scannen selbst geht trotzdem. An Pin 8 passt nur eins von beiden: dieser Draht oder der Reset-Draht des PN532.

**Umbau von einem Aufbau mit dem Scanner an der Debug-Buchse:** Diese Buchse braucht jetzt die Druckbrücke (J3). Der Scanner zieht deshalb an J6 um, und RX 44/TX 43 werden in der Weboberfläche zu RX 13/TX 21 (oder −1).

**J3, J6, J7 und J8 passen mechanisch auch vertauscht, ebenso J1 und J9.** Beide Hälften beschriften, sonst landen VIN oder 5 V am falschen Modul. Der Buzzer an J1 bekäme volle 5 V und könnte durchbrennen.

Vor dem Anlöten am Debug-Kabel nachmessen: Pin 1 hat etwa 5 V, Pin 2 etwa 3,3 V, Pin 7 ist GND.

## Flashen im Gehäuse

Die USB-C-Buchse des ESP32 zeigt zur linken Wand. Beim Flashen am Kabel immer **zuerst das Netzteil der Waage abziehen**. Updates gehen sonst über die Weboberfläche der Druckbrücke.
