# Druckbrücke

Ein kleines ESP32-Board neben dem Etikettendrucker. Es nimmt Druckaufträge über das WLAN an und gibt sie per Bluetooth Classic an einen **TYPONOS PM240** weiter.

> [!NOTE]
> Am echten Board mit PM240 geprüft: Kopplung und Übertragung über Bluetooth Classic klappen, der PM240 druckt `BITMAP`-Aufträge, aber kein `TEXT`, und braucht vor dem Auftrag keine Statusabfrage. Noch nicht alles ist am Drucker ausprobiert (siehe [Offen](#offen)); Rückmeldungen mit dem seriellen Log (115200 Baud) helfen.

## Änderungen in 0.5.1

- **Rolle einstellen:** Unter Druckdichte, Geschwindigkeit, Drehung, Versatz und Vorschub steht jetzt, in welche Richtung die Zahl wirkt, zum Beispiel „1 = langsamer → 15 = schneller“.

## Änderungen in 0.5.0

- **Töne:** Ein passiver Buzzer an D19 (über 220 Ω) spielt die Töne der Waage: Spule erkannt, gespeichert, Hinweis, Fehler. Dafür braucht die Waage v0.10.25. Anschluss: [Werkbank, Stufe 7](../werkbank/1-aufbau.md#stufe-7-druckbrücke-im-gehäuse-mit-statuslicht-und-dht11-optional-ab-v01018).
- Ohne Buzzer ist alles wie vorher.

## Änderungen in 0.4.0

- **Statuslicht mit vier LEDs:** Läuft am 3D-Drucker ein Druck, zeigen sie den Fortschritt in Vierteln. Dafür braucht die Waage v0.10.20. Mit drei LEDs geht es weiter wie bisher, das letzte Viertel fehlt dann.

## Änderungen in 0.3.0

- **Kabel zur Waage:** Sitzt die Druckbrücke im Gehäuse der Waage, nimmt sie deren Aufträge über drei Drähte an (RX2, TX2, GND), ohne WLAN und ohne API-Schlüssel. Alles andere läuft weiter über das WLAN. Anschluss: [Werkbank, Stufe 7](../werkbank/1-aufbau.md#stufe-7-druckbrücke-im-gehäuse-mit-statuslicht-und-dht11-optional-ab-v01018).
- **Statuslicht:** bis zu drei WS2812B an D18. Violett, solange gedruckt wird; die übrigen Farben gibt die Waage über das Kabel vor.
- **DHT11 an D4:** Temperatur und Luftfeuchte gehen über das Kabel an die Waage.
- Nichts davon muss eingeschaltet werden. Ohne Kabel, LEDs und Sensor ist alles wie vorher.
- Auf Boards mit **ESP32-WROVER** sind GPIO 16 und 17 vom PSRAM belegt; das Kabel geht dort nicht.

## Änderungen in 0.2.9

- **Lange Bons mit Drehung 180 richtig herum:** Der Drucker drehte jede 100-mm-Seite einzeln, ein längerer Bon kam dadurch mit vertauschten Seiten heraus. Jetzt dreht die Druckbrücke den ganzen Auftrag, bis 25,6 cm Länge; längere lehnt sie mit `400 too large` ab. Ohne Drehung bleibt es bei 2 m.
- **Testdruck auf Endlosrollen** ist jetzt rund 11 cm lang, mit durchgehenden Seitenlinien und einem Strich alle 10 mm. So sieht man, ob sich die Druckseiten ohne Lücke aneinanderreihen und ob die Länge stimmt.
- **Flashen im Browser:** eigene Seite mit Installieren-Knopf (siehe [Flashen](#flashen)).

## Änderungen in 0.2.8

- **Passwort statt Schlüssel merken:** Die Weboberfläche und alle Einstellungen lassen sich mit einem selbst gewählten Passwort schützen (siehe [Passwort](#passwort)). Der Browser fragt danach und kann es sich merken.
- **Eigene Schlüssel:** Beim Anlegen eines API-Schlüssels kann man den Wert selbst festlegen; bestehende Schlüssel lassen sich auf einen neuen Wert ändern.
- **Schlüssel/Passwort vergessen:** BOOT-Taste 10 s halten löscht alle Schlüssel und das Passwort; alles andere bleibt (siehe [unten](#schlüsselpasswort-vergessen)).
- Bestehende Schlüssel gelten weiter. Ohne Passwort funktioniert die Seite wie bisher mit dem im Browser gespeicherten Admin-Schlüssel und weist auf das Passwort hin.

## Änderungen in 0.2.6

- **Mehr Arbeitsspeicher.** Die Firmware wird jetzt mit einer eigenen ESP-IDF-Konfiguration gebaut (`custom_sdkconfig` in `platformio.ini`): nur Bluetooth Classic mit SPP, eine Verbindung, kein BLE, kein BLE Mesh, keine Audio-Profile, kein PSRAM-Treiber, die beiden Bluedroid-Tasks mit 4 kB statt 8 kB Stack, weniger WLAN-Puffer, keine WLAN-Aggregation. Fest belegt sind damit rund 12,6 kB weniger (`.data` + `.bss` 58,7 statt 71,4 kB), der Bluetooth-Controller reserviert 2 kB weniger, und beim Start fehlen rund 19 kB an Task-Stacks und WLAN-Puffern, die vorher belegt wurden. Bisher blieben beim Start etwa 30 kB frei, nach einem Druck nur ein 6-kB-Block, bis Bluedroid mitten im Verbindungsaufbau keinen Speicher mehr bekam und abstürzte. `firmware.bin` ist 477 kB kleiner (1,39 statt 1,87 MB).
- Freier Speicher im Log und in `/api/status` zählt nur noch, was für Daten nutzbar ist. Vorher war der übrige IRAM (nur 32-Bit-Zugriffe) mitgezählt; er ist jetzt etwa 33 statt 6 kB groß und steht im Log beim Start getrennt. Das Log zeigt den Speicher auch nach jedem Verbindungsaufbau und jeder Trennung.
- **Absturz nach dem Web-Update behoben** (`assert failed: xEventGroupWaitBits`): Nach dem Abschalten von Bluetooth für das Update ruft nichts mehr in `BluetoothSerial`.
- **Rolle einmessen entfernt.** Der PM240 ignoriert TSPL `GAPDETECT`. Stattdessen nach dem Einlegen einer neuen Rolle die Vorschubtaste des Druckers doppelt drücken.
- **Schwarze Markierung:** Etikettenrollen haben die Einstellung „Erkennung“ (Lücke oder schwarze Markierung, `sensor` in der API). Gespeicherte Rollen werden übernommen und bleiben bei „Lücke“.
- Umlaute in großer und fetter Schrift: Die beiden Punkte von ä, ö, ü, Ä, Ö, Ü liefen zu einem Strich zusammen; sie stehen jetzt zwei Punkte auseinander.
- Der erste Build baut ESP-IDF selbst (gut 3 Minuten auf 4 Kernen, mit Internet für die ESP-IDF-Pakete); danach geht es so schnell wie vorher. Die Partitionstabelle liegt jetzt als `min_spiffs.csv` in diesem Ordner (unverändert).

## Änderungen in 0.2.2

Aufräumen, damit die Firmware kleiner wird (`firmware.bin` rund 21 kB kleiner), ohne die Funktionen, die gebraucht werden:

- Weg sind der TCP-Port 9100 (rohes TSPL geht weiter über `POST /api/print`), Improv Serial (WLAN über das Einrichtungs-WLAN), die Statusabfrage vor jedem Auftrag samt Schalter je Rolle und „printer not ready“, die Abfragen `BATTERY?`/`CONFIG?` samt Akku-Anzeige, das alte `TEXT`-Testetikett (`/api/test?text=1`) und die API-Übersicht samt `openapi.yaml` im Flash. `/api` leitet jetzt auf die [API-Beschreibung](../docs/druckbruecke-api.md) auf GitHub weiter.
- Gespeicherte Rollen, Schlüssel, WLAN und Drucker bleiben beim Update erhalten. Clients, die bei Rollen noch `handshake` schicken, bekommen keinen Fehler; das Feld wird ignoriert.
- Gebaut wird jetzt mit Link-Time-Optimierung für den eigenen Code, ArduinoJson mit `float` statt `double`, und die Weboberfläche wird vor dem Packen verkleinert.

## Was und warum

Der PM240 druckt nur über **Bluetooth Classic (SPP)**. Das hat ein Mitschnitt der Hersteller-App Labelife gezeigt: Sie öffnet eine serielle Bluetooth-Verbindung (RFCOMM, Dienst „JL_SPP“) und schickt reinen TSPL-Text. Der Drucker bietet zwar auch Bluetooth Low Energy an, druckt darüber aber nichts.

Die SpoolmanScale (ESP32-S3) und Browser (Web Bluetooth) können nur Bluetooth Low Energy. Die Druckbrücke schließt diese Lücke:

```
Waage / filament_to_bambuddy / eigene Programme  --WLAN-->  Druckbrücke (ESP32)  --Bluetooth Classic-->  PM240
```

Seit Version 0.2.0 kennt sie die eingelegte **Rolle** (Etikettengröße oder Kassenrolle) und nimmt außer fertigem TSPL auch **Bilder** (PBM) und **Dokumente** (Text mit Umlauten und €, Spalten, Linien, QR-Codes, Code 128, EAN-13) an. Sie dreht das Bild passend zur Rolle und baut den TSPL-Auftrag selbst. Absender müssen also nichts mehr über den Drucker wissen, nur die Layoutgröße der Rolle.

## Was kaufen

- **ESP32-WROOM-32 DevKit** (das „originale“ ESP32, z. B. „ESP32 DevKitC V4“ oder „ESP32-WROOM-32 NodeMCU“), am besten mit USB-C, 4 MB Flash. PSRAM ist nicht nötig.
- **Nicht** ESP32-S3, ESP32-C3, ESP32-C6 oder ESP32-H2: Diese Chips haben kein Bluetooth Classic, die Druckbrücke läuft darauf nicht.
- Ein USB-Netzteil (5 V, 1 A reicht) und ein Kabel. Ein Gehäuse ist optional.

Das Board steht am besten in Bluetooth-Reichweite des Druckers (wenige Meter) und im WLAN-Empfang.

## Flashen

**Im Browser** (am einfachsten): **[areyouthereandi2.github.io/SpoolmanScale/bridge](https://areyouthereandi2.github.io/SpoolmanScale/bridge/)** am Computer in Chrome oder Edge öffnen, Board per USB anschließen, „Installieren“. Die Seite bietet immer die Firmware des neuesten Releases ab 0.2.9 an.

**Mit esptool** (Image aus dem GitHub-Release, Tag `bridge-v…`):

```
esptool.py --chip esp32 --baud 460800 write_flash 0x0 Druckbruecke.bin
```

`Druckbruecke.bin` ist das komplette Image (Bootloader, Partitionstabelle, Anwendung) und gehört an Adresse **0x0**. Es überschreibt auch die Einstellungen (WLAN, Drucker, Rollen, Schlüssel); die Browser-Seite lässt sie stehen, wenn der Haken zum Löschen nicht gesetzt ist.

**Selbst bauen** (PlatformIO 6.2 oder neuer):

```
pio run -d bridge -t upload
pio device monitor -b 115200
```

Manche Boards gehen nur in den Flash-Modus, wenn man beim Verbinden die Taste **BOOT** gedrückt hält.

## WLAN einrichten

1. **Einrichtungs-WLAN:** Ohne gespeichertes WLAN öffnet die Druckbrücke ein offenes WLAN **`Druckbruecke-XXXX`**. Mit dem Handy verbinden; die Einrichtungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1/` aufrufen. Unter **WLAN** „Netzwerke suchen“, Netz antippen, Passwort eingeben, „Verbinden“. Die neue Adresse erscheint oben unter **Status**.
2. **Später ändern:** Auf der Weboberfläche unter **WLAN**.

Klappt die Verbindung 30 Sekunden lang nicht (Passwort geändert, Router getauscht), geht das Einrichtungs-WLAN zusätzlich wieder auf. Die Druckbrücke versucht es weiter mit dem gespeicherten Netz, solange niemand im Einrichtungs-WLAN ist.

Danach ist sie unter **`http://printbridge.local/`** erreichbar (oder über die IP-Adresse aus dem Router). Der Name lässt sich unter **Einstellungen** ändern.

## PM240 koppeln

1. Drucker einschalten und neben die Druckbrücke stellen. Die Hersteller-App am Handy schließen oder Bluetooth am Handy ausschalten: Der Drucker nimmt nur eine Verbindung an.
2. Weboberfläche öffnen, unter **Drucker wählen** auf „Drucker suchen“ tippen (dauert etwa 10 Sekunden).
3. Den PM240 in der Liste antippen. Die **PIN** bleibt `0000`, wenn der Drucker keine andere verlangt. „Speichern“.
4. Unter **Eingelegte Rolle** die Rolle wählen, die im Drucker steckt, und „Testdruck“ antippen. Die Druckbrücke verbindet sich, koppelt beim ersten Mal und druckt ein Etikett mit „Druckbrücke OK“, Rolle, IP-Adresse und einem Rahmen um den bedruckbaren Bereich. Sitzt der Rahmen schief oder ist abgeschnitten, unter **Eingelegte Rolle** Versatz oder Drehung anpassen.

Die Verbindung wird bei jedem Auftrag aufgebaut und nach einer Minute ohne Auftrag wieder getrennt, damit der Akku des Druckers geschont wird. Der erste Auftrag danach braucht deshalb ein paar Sekunden länger.

„Drucker vergessen“ löscht Adresse und Kopplung.

## Rollen

Eine Rolle beschreibt das eingelegte Papier: Breite, Länge, Lücke, Druckdichte, Drehung (wie das Etikett gelesen wird) und den Versatz auf dem 384 Punkte breiten Druckkopf. Eingebaut sind:

| Rolle | Größe | Layout (Punkte, Leserichtung) |
|---|---|---|
| TYPONOS 50 × 30 | 50 × 30 mm | 384 × 240 |
| Dymo 99012 | 36 × 89 mm, quer gelesen | 712 × 288 |
| Dymo 99015 | 54 × 70 mm | 384 × 560 |
| Kassenrolle 50 mm | 50 mm endlos | 384 × beliebig |

Auf der Weboberfläche:

- **Eingelegte Rolle:** welche Rolle gerade im Drucker steckt, ihre Einstellungen und „Testdruck“. Unter „Erkennung“ steht, wie der Drucker das nächste Etikett findet: an der **Lücke** (Standard) oder an einer **schwarzen Markierung** auf der Rückseite (dann mit Höhe der Markierung und Vorschub danach; TSPL `BLINE` statt `GAP`, am PM240 noch nicht ausprobiert). Die Dymo-Rollen haben beides; mit Lücke druckten sie schon richtig.
- **Neue Rolle eingelegt:** die Vorschubtaste des Druckers **doppelt drücken**. Der PM240 misst die Lücke dann selbst ein, druckt eine Selbsttestseite (mit Bluetooth-Adresse und Firmware) und hält genau an der Lücke. Ein Einmessen über die Druckbrücke gibt es nicht mehr: TSPL `GAPDETECT` ignoriert der PM240.
- **Rollen verwalten:** eigene Rollen anlegen, ändern, löschen (bis zu 16); eingebaute ändern und zurücksetzen.

Aufträge, die ausdrücklich eine andere als die eingelegte Rolle nennen, lehnt die Druckbrücke ab (`409 media mismatch`). So kommt kein Kassenbon auf ein Etikett.

## Passwort

Unter **Passwort** lässt sich ein Passwort festlegen (mindestens 8 Zeichen). Danach fragt der Browser beim Öffnen der Seite mit seinem eigenen Anmeldefenster danach – Benutzername **admin** – und kann es wie jedes andere Passwort speichern. Das Passwort darf alles, was ein Admin-Schlüssel darf; die Druckbrücke speichert nur einen gesalzenen Hash davon.

- **Ändern** oder **entfernen** geht nur mit dem aktuellen Passwort (oder einem Admin-Schlüssel). Nach dem Ändern lädt die Seite neu und der Browser fragt nach dem neuen Passwort.
- Mit Passwort ist die Druckbrücke nicht mehr offen, auch ohne Schlüssel: **Waage und filament_to_bambuddy brauchen dann einen Schlüssel mit dem Recht „drucken“**. Wer schon Schlüssel benutzt, muss nichts ändern.
- Nach einem falschen Passwort zählt der nächste Versuch erst nach 1 s, nach jedem weiteren doppelt so lange (höchstens 30 s). Fehlversuche stehen mit der IP-Adresse im seriellen Log.
- Wer schon Schlüssel hat, aber noch kein Passwort: Die Seite läuft weiter mit dem im Browser gespeicherten Admin-Schlüssel und zeigt den Hinweis, ein Passwort festzulegen.
- Die Druckbrücke spricht nur HTTP. Im eigenen WLAN ist das üblich, aber Passwort und Schlüssel gehen unverschlüsselt durchs Netz – also kein Passwort nehmen, das woanders auch benutzt wird.

## API-Schlüssel

Unter **API-Schlüssel** lassen sich bis zu zehn Schlüssel anlegen, jeder mit einem Namen und dem Recht **Drucken** (`print`) oder **alles** (`admin`). Den Wert kann man selbst festlegen (Feld „Eigener Schlüssel“, 12–64 Zeichen ohne Leerzeichen und Umlaute) oder leer lassen, dann würfelt die Druckbrücke 32 Zeichen aus. Ein zufälliger Schlüssel wird nur beim Anlegen einmal angezeigt (Knopf „Kopieren“); die Druckbrücke speichert nur einen Hash davon. Mit „Wert ändern“ bekommt ein bestehender Schlüssel einen neuen Wert. Ohne Passwort muss der erste Schlüssel ein Admin-Schlüssel sein; der Browser, der ihn anlegt, merkt ihn sich. Ohne Schlüssel und ohne Passwort ist die Druckbrücke offen – jeder im WLAN kann drucken und alles einstellen.

Ein Schlüssel aus Version 0.1.0 wird beim Update zum Admin-Schlüssel „Standard“ mit demselben Wert.

## Wer sie benutzt

- **SpoolmanScale:** Druckermodell „PM240 über WLAN-Brücke“ wählen, als Adresse `printbridge.local` (oder die IP) und gegebenenfalls einen API-Schlüssel (Recht `print`) eintragen.
- **filament_to_bambuddy:** Die Seite läuft über https und darf die Druckbrücke (http) nicht direkt aufrufen. Der Server von filament_to_bambuddy reicht die Aufträge durch. Die Adresse kommt aus `PRINT_BRIDGE_URL` (z. B. `http://printbridge.local`), der Schlüssel aus `PRINT_BRIDGE_KEY`; beides lässt sich in den Einstellungen der Seite unter *Mehr* überschreiben.
- **Eigene Programme:** Bild oder Dokument an die API schicken, siehe [API-Beschreibung](../docs/druckbruecke-api.md) mit Beispielen für curl und Python (auch ein Kassenbon und wie man mit Pillow ein PBM baut).
- **Fertiges TSPL:** `POST /api/print` mit dem Auftrag als Body (der TCP-Port 9100 von 0.2.1 ist seit 0.2.2 entfallen).

## API

Vollständig beschrieben in **[docs/druckbruecke-api.md](../docs/druckbruecke-api.md)**, maschinenlesbar in [`openapi.yaml`](openapi.yaml) (OpenAPI 3.1). `http://printbridge.local/api` leitet dorthin weiter; im Flash der Druckbrücke liegt keine eigene Beschreibung.

| Aufruf | Zweck | Recht |
|---|---|---|
| `GET /api/status` | Zustand, eingelegte Rolle | offen |
| `GET /api/media`, `GET /api/media/{id}` | Rollen | print |
| `POST /api/print/bitmap?media=&copies=` | 1-Bit-Bild (PBM P4 oder roh) in Leserichtung drucken | print |
| `POST /api/print/document` | Dokument (JSON) setzen und drucken, `?preview=1` liefert ein PBM | print |
| `POST /api/preview/document` | nur Vorschau | print |
| `POST /api/print` | fertiges TSPL wie in v0.1.0 | print |
| `POST /api/test?media=` | Testetikett | print |
| `POST /api/media`, `PUT`/`DELETE /api/media/{id}`, `POST /api/media/{id}/reset`, `POST /api/media/loaded` | Rollen verwalten | admin |
| `GET`/`POST /api/keys`, `PUT`/`DELETE /api/keys/{id}` | Schlüssel | admin |
| `POST /api/password` | Passwort setzen, ändern, entfernen | admin |
| `GET /api/scan`, `POST /api/printer`, `POST /api/settings`, `GET /api/wifi/scan`, `POST /api/wifi`, `POST /update` | Gerät | admin |

„admin“ heißt: ein Admin-Schlüssel (`X-Api-Key`) oder das Passwort (`curl -u admin:Passwort`).

Beispiel mit curl:

```
curl -H "X-Api-Key: geheim" -H "Content-Type: application/json" \
     -d '{"items":[{"type":"text","text":"PLA Weiß – 19,99 €","size":2,"align":"center"}]}' \
     http://printbridge.local/api/print/document
```

## Update

Weboberfläche → **Firmware aktualisieren** → `Druckbruecke_app.bin` aus dem Release wählen → „Hochladen“. Die Druckbrücke startet danach neu; WLAN, Drucker und Einstellungen bleiben erhalten. (`Druckbruecke.bin` ist das Image zum Erst-Flashen und wird hier abgelehnt.)

## Fehlersuche

Das serielle Log (USB, 115200 Baud) zeigt jeden Schritt: WLAN, Bluetooth-Verbindung, gefundene Dienste des Druckers, jeden Auftrag mit Bytes, Dauer und freiem Speicher, und die Antwort des Druckers beim Einmessen (als Hex).

- **„connect failed“:** Drucker an? Nicht mit dem Handy verbunden? Näher heranstellen. Bei Kopplungsproblemen „Drucker vergessen“ und neu wählen.
- **Seite nicht erreichbar unter `.local`:** Manche Android-Geräte und Windows ohne Bonjour lösen `.local` nicht auf; dann die IP-Adresse nehmen.
- **Schlüssel oder Passwort vergessen:** siehe [unten](#schlüsselpasswort-vergessen); neu flashen ist nicht nötig.

## Schlüssel/Passwort vergessen

Die **BOOT-Taste** auf dem Board (neben dem USB-Anschluss, oft „BOOT“ oder „IO0“) bei laufender Druckbrücke **10 Sekunden gedrückt halten**:

1. Die blaue LED blinkt schnell, solange gezählt wird. Wer vorher loslässt, ändert nichts.
2. Nach 10 s leuchtet die LED 2 s lang: Alle API-Schlüssel und das Passwort sind gelöscht.
3. Die Druckbrücke startet neu und ist danach offen. Auf der Seite ein neues Passwort festlegen und neue Schlüssel anlegen (der Waage und filament_to_bambuddy den neuen Druck-Schlüssel eintragen).

Die LED an GPIO2 haben die meisten „NodeMCU“-Boards; das ESP32-DevKitC hat nur eine Betriebs-LED. Dann einfach gut 10 s halten – den Neustart sieht man daran, dass die Seite kurz nicht erreichbar ist.

**Erhalten bleiben** WLAN, gewählter Drucker samt Kopplung, Rollen, eingelegte Rolle und Hostname.

Wichtig: Die Taste erst drücken, wenn die Druckbrücke läuft (ein paar Sekunden nach dem Einstecken). Wird sie beim Einstecken oder beim Drücken von EN/RESET gehalten, startet der ESP32 seinen Flash-Lader statt der Firmware; dann loslassen und kurz EN drücken bzw. neu einstecken. Das serielle Log zeigt jeden Schritt („BOOT button: …“).

Alles zurücksetzen (auch WLAN und Drucker) geht weiterhin durch neues Flashen mit „Gerät löschen“.

## Technik

- PlatformIO-Projekt in diesem Ordner, Umgebung `esp32dev`, Arduino-Core 3.3.12 (pioarduino, wie die Waage). Partitionen: `min_spiffs.csv`, zwei App-Slots à 1,9 MB für Updates.
- Bluetooth: `BluetoothSerial` als SPP-Master, BLE abgeschaltet (spart Speicher). Kanal per SDP (bevorzugt der Dienst mit „SPP“ im Namen), zuerst mit Authentifizierung und PIN, sonst ohne.
- Nach dem Verbinden geht der Auftrag sofort hinaus. Die Abfragen der Hersteller-App (`BATTERY?`, `CONFIG?`, `ESC ! ?`, `ESC ! o`) braucht der PM240 nicht; die Antwort auf `BATTERY?` (`BATTERY u…`) ist ohnehin nicht als Prozentzahl lesbar.
- Aufträge baut die Druckbrücke wie Labelife: `SIZE 50.0 mm,30.0 mm`, `GAP`, `DIRECTION`, `DENSITY`, `CLS`, `BITMAP x,0,Bytes,Zeilen,1,…`, `PRINT n` und eine Leerzeile.
- Speicher: Ohne PSRAM ist der Arbeitsspeicher knapp, auch mit der schlanken ESP-IDF-Konfiguration seit 0.2.6 (siehe oben). Deshalb fließt alles zeilen- oder bandweise: Bilder und Dokumente gehen Zeile für Zeile zum Drucker, keine Speicheranforderung ist größer als etwa 4 kB. Ein Etikett, das gedreht werden muss, und der Body eines Dokuments landen in der sonst ungenutzten 128-kB-Partition `spiffs` (ohne Dateisystem, als Ringpuffer) und werden von dort gelesen. Das Log zeigt den freien Speicher vor und nach jedem Auftrag.
- Schrift: DejaVu Sans als 1-Bit-Bitmap (24 Punkte Zeilenhöhe, Latin-1 und €, 6 kB), erzeugt mit `tools/make_font.py`; größer durch Vervielfachen, fett durch Doppeldruck. QR-Codes mit [qrcodegen](https://www.nayuki.io/page/qr-code-generator-library) von Project Nayuki (MIT), Code 128 und EAN-13 selbst.
- `tools/prebuild.py` packt beim Bauen `web/index.html` verkleinert und gzip-komprimiert in die Firmware und legt in `lib/WebServer` eine Kopie der WebServer-Bibliothek an, die auch bei gestreamten Bodies die Query-Parameter liest (`?media=`).
- Antworten gehen in Stücken von einem TCP-Segment hinaus; ein Client, der 3 s lang nichts abnimmt (z. B. ein Handy, das das Einrichtungs-WLAN verlassen hat), wird getrennt, statt die Druckbrücke zu blockieren.
- Ein Auftrag zur Zeit; eine Bluetooth-Suche sperrt die Verbindung ebenso.
- Größe: Von den rund 1,39 MB der Firmware sind etwa 110 kB eigener Code (mit Weboberfläche, Schrift, QR-Code und ArduinoJson); der Rest sind WLAN, Bluetooth (Bluedroid), lwIP, mbedTLS und das übrige ESP-IDF. Seit 0.2.6 wird ESP-IDF mit eigener Konfiguration gebaut (bis 0.2.5: 1,87 MB).
- Kabel zur Waage: 460800 Baud, Blöcke bis 512 Byte mit Prüfsumme und Quittung (`shared/wire_frame.h`, von beiden Firmwares benutzt). Die Quittung bremst die Waage auf das Tempo des Druckers; verlorene Blöcke werden wiederholt.
- Tests auf dem PC: `python3 test/test_bridge_wire.py` (Kabelprotokoll, DHT11) und `python3 test/test_bridge_raster.py` (Rollengrößen, Drehungen, PBM, UTF-8, Schrift, Umbruch, Code 128, EAN-13, Dokumente, TSPL).

## Offen

Am echten PM240 noch nicht ausprobiert. Für jeden Punkt reicht ein **Testdruck** mit der passenden Rolle:

| Was | So testen | Richtig ist |
|---|---|---|
| Gedrehte Etiketten | Dymo 99012 einlegen und als eingelegte Rolle wählen, „Testdruck“ | Der Rahmen ist an allen vier Seiten ganz drauf, der Text ist quer lesbar |
| Endlospapier in Seiten | Kassenrolle, „Testdruck“ | Die Linien links und rechts laufen ohne Lücke durch, die Striche haben überall 10 mm Abstand |
| Endlospapier mit Drehung 180 | Kassenrolle, Drehung 180, „Testdruck“ | wie oben, der ganze Abschnitt steht auf dem Kopf |
| Schwarze Markierung (`BLINE`) | Rolle mit Markierung, Erkennung „schwarze Markierung“, zweimal „Testdruck“ | Beide Etiketten sitzen gleich, es wird keins übersprungen |
