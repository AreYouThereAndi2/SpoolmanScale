# Druckbrücke

Ein kleines ESP32-Board neben dem Etikettendrucker. Es nimmt Druckaufträge über das WLAN an und gibt sie per Bluetooth Classic an einen **TYPONOS PM240** weiter.

> [!WARNING]
> Version 0.2.0 ist gebaut und auf dem PC getestet, aber noch nicht an einem echten Drucker. Version 0.1.0 lief auf einem echten Board: Kopplung und Übertragung klappen, der PM240 druckt `BITMAP`, aber kein `TEXT`. Rückmeldungen mit dem seriellen Log (115200 Baud) helfen.

## Was und warum

Der PM240 druckt nur über **Bluetooth Classic (SPP)**. Das hat ein Mitschnitt der Hersteller-App Labelife gezeigt: Sie öffnet eine serielle Bluetooth-Verbindung (RFCOMM, Dienst „JL_SPP“) und schickt reinen TSPL-Text. Der Drucker bietet zwar auch Bluetooth Low Energy an, druckt darüber aber nichts.

Die SpoolmanScale (ESP32-S3) und Browser (Web Bluetooth) können nur Bluetooth Low Energy. Die Druckbrücke schließt diese Lücke:

```
Waage / filament_to_bambuddy / CUPS  --WLAN-->  Druckbrücke (ESP32)  --Bluetooth Classic-->  PM240
```

Seit Version 0.2.0 kennt sie die eingelegte **Rolle** (Etikettengröße oder Kassenrolle) und nimmt außer fertigem TSPL auch **Bilder** (PBM) und **Dokumente** (Text mit Umlauten und €, Spalten, Linien, QR-Codes, Code 128, EAN-13) an. Sie dreht das Bild passend zur Rolle und baut den TSPL-Auftrag selbst. Absender müssen also nichts mehr über den Drucker wissen, nur die Layoutgröße der Rolle.

## Was kaufen

- **ESP32-WROOM-32 DevKit** (das „originale“ ESP32, z. B. „ESP32 DevKitC V4“ oder „ESP32-WROOM-32 NodeMCU“), am besten mit USB-C, 4 MB Flash. PSRAM ist nicht nötig.
- **Nicht** ESP32-S3, ESP32-C3, ESP32-C6 oder ESP32-H2: Diese Chips haben kein Bluetooth Classic, die Druckbrücke läuft darauf nicht.
- Ein USB-Netzteil (5 V, 1 A reicht) und ein Kabel. Ein Gehäuse ist optional.

Das Board steht am besten in Bluetooth-Reichweite des Druckers (wenige Meter) und im WLAN-Empfang.

## Flashen

**Mit esptool** (Image aus dem GitHub-Release, Tag `bridge-v…`):

```
esptool.py --chip esp32 --baud 460800 write_flash 0x0 Druckbruecke.bin
```

`Druckbruecke.bin` ist das komplette Image (Bootloader, Partitionstabelle, Anwendung) und gehört an Adresse **0x0**.

**Selbst bauen** (PlatformIO 6.2 oder neuer):

```
pio run -d bridge -t upload
pio device monitor -b 115200
```

**Im Browser** (ESP Web Tools): `bridge/manifest.json` ist dafür vorbereitet. Eine eigene Flasher-Seite gibt es noch nicht (siehe [Offen](#offen)).

Manche Boards gehen nur in den Flash-Modus, wenn man beim Verbinden die Taste **BOOT** gedrückt hält.

## WLAN einrichten

Drei Wege, der erste passende genügt:

1. **Direkt nach dem Flashen im Browser:** ESP Web Tools fragt über die USB-Verbindung nach dem WLAN (Improv Serial). Netzwerk wählen, Passwort eingeben, fertig. Danach zeigt der Flasher den Link zur Weboberfläche.
2. **Einrichtungs-WLAN:** Ohne gespeichertes WLAN öffnet die Druckbrücke ein offenes WLAN **`Druckbruecke-XXXX`**. Mit dem Handy verbinden; die Einrichtungsseite öffnet sich meist von selbst, sonst `http://192.168.4.1/` aufrufen. Unter **WLAN** „Netzwerke suchen“, Netz antippen, Passwort eingeben, „Verbinden“. Die neue Adresse erscheint oben unter **Status**.
3. **Später ändern:** Auf der Weboberfläche unter **WLAN**.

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

- **Eingelegte Rolle:** welche Rolle gerade im Drucker steckt, ihre Einstellungen, „Rolle einmessen“ (schickt TSPL `GAPDETECT`; ob der PM240 das kann, ist offen) und „Testdruck“.
- **Rollen verwalten:** eigene Rollen anlegen, ändern, löschen (bis zu 16); eingebaute ändern und zurücksetzen.

Aufträge, die ausdrücklich eine andere als die eingelegte Rolle nennen, lehnt die Druckbrücke ab (`409 media mismatch`). So kommt kein Kassenbon auf ein Etikett.

## API-Schlüssel

Unter **API-Schlüssel** lassen sich bis zu zehn Schlüssel anlegen, jeder mit einem Namen und dem Recht **Drucken** (`print`) oder **alles** (`admin`). Der Schlüssel wird nur beim Anlegen einmal angezeigt (Knopf „Kopieren“); die Druckbrücke speichert nur einen Hash davon. Der erste Schlüssel muss ein Admin-Schlüssel sein; der Browser, der ihn anlegt, merkt ihn sich. Ohne Schlüssel ist die Druckbrücke offen – jeder im WLAN kann drucken und alles einstellen.

Ein Schlüssel aus Version 0.1.0 wird beim Update zum Admin-Schlüssel „Standard“ mit demselben Wert.

## Wer sie benutzt

- **SpoolmanScale:** Druckermodell „PM240 über WLAN-Brücke“ wählen, als Adresse `printbridge.local` (oder die IP) und gegebenenfalls einen API-Schlüssel (Recht `print`) eintragen.
- **filament_to_bambuddy:** Die Seite läuft über https und darf die Druckbrücke (http) nicht direkt aufrufen. Der Server von filament_to_bambuddy reicht die Aufträge durch. Die Adresse kommt aus `PRINT_BRIDGE_URL` (z. B. `http://printbridge.local`), der Schlüssel aus `PRINT_BRIDGE_KEY`; beides lässt sich in den Einstellungen der Seite unter *Mehr* überschreiben.
- **Eigene Programme:** Bild oder Dokument an die API schicken, siehe [API-Beschreibung](../docs/druckbruecke-api.md) mit Beispielen für curl und Python (auch ein Kassenbon und wie man mit Pillow ein PBM baut).
- **CUPS und andere Programme:** Rohdaten (TSPL) an TCP-Port **9100** (JetDirect / AppSocket), z. B. `socket://printbridge.local:9100`. Was bis zum Schließen der Verbindung kommt, ist ein Auftrag.

## API

Vollständig beschrieben in **[docs/druckbruecke-api.md](../docs/druckbruecke-api.md)**, maschinenlesbar in [`openapi.yaml`](openapi.yaml) (OpenAPI 3.1). Die Druckbrücke zeigt unter `http://printbridge.local/api` eine Kurzübersicht und liefert die OpenAPI-Datei unter `/api/openapi.yaml`.

| Aufruf | Zweck | Recht |
|---|---|---|
| `GET /api/status` | Zustand, eingelegte Rolle | offen |
| `GET /api/media`, `GET /api/media/{id}` | Rollen | print |
| `POST /api/print/bitmap?media=&copies=` | 1-Bit-Bild (PBM P4 oder roh) in Leserichtung drucken | print |
| `POST /api/print/document` | Dokument (JSON) setzen und drucken, `?preview=1` liefert ein PBM | print |
| `POST /api/preview/document` | nur Vorschau | print |
| `POST /api/print` | fertiges TSPL wie in v0.1.0 | print |
| `POST /api/test?media=` | Testetikett | print |
| `POST /api/media`, `PUT`/`DELETE /api/media/{id}`, `POST /api/media/{id}/reset`, `POST /api/media/{id}/calibrate`, `POST /api/media/loaded` | Rollen verwalten | admin |
| `GET`/`POST /api/keys`, `PUT`/`DELETE /api/keys/{id}` | Schlüssel | admin |
| `GET /api/scan`, `POST /api/printer`, `POST /api/settings`, `GET /api/wifi/scan`, `POST /api/wifi`, `POST /update` | Gerät | admin |

Beispiel mit curl:

```
curl -H "X-Api-Key: geheim" -H "Content-Type: application/json" \
     -d '{"items":[{"type":"text","text":"PLA Weiß – 19,99 €","size":2,"align":"center"}]}' \
     http://printbridge.local/api/print/document
```

## Update

Weboberfläche → **Firmware aktualisieren** → `Druckbruecke_app.bin` aus dem Release wählen → „Hochladen“. Die Druckbrücke startet danach neu; WLAN, Drucker und Einstellungen bleiben erhalten. (`Druckbruecke.bin` ist das Image zum Erst-Flashen und wird hier abgelehnt.)

## Fehlersuche

Das serielle Log (USB, 115200 Baud) zeigt jeden Schritt: WLAN, Bluetooth-Verbindung, gefundene Dienste des Druckers, jeden Auftrag mit Bytes und Dauer, und alles, was der Drucker zurückschickt (als Hex).

- **„printer not ready“:** Der Drucker meldet beim Status-Abfragen nicht „bereit“ (Papier leer, Deckel offen?). Das Byte steht im Log und in der Antwort (`printer_status`). Zum Ausprobieren lässt sich die Abfrage je Rolle abschalten („Status vor jedem Auftrag abfragen“).
- **„connect failed“:** Drucker an? Nicht mit dem Handy verbunden? Näher heranstellen. Bei Kopplungsproblemen „Drucker vergessen“ und neu wählen.
- **Seite nicht erreichbar unter `.local`:** Manche Android-Geräte und Windows ohne Bonjour lösen `.local` nicht auf; dann die IP-Adresse nehmen.
- **Schlüssel vergessen:** Neu flashen mit „Gerät löschen“ setzt alles zurück.

## Technik

- PlatformIO-Projekt in diesem Ordner, Umgebung `esp32dev`, Arduino-Core 3.3.12 (pioarduino, wie die Waage). Partitionen: `min_spiffs.csv`, zwei App-Slots à 1,9 MB für Updates.
- Bluetooth: `BluetoothSerial` als SPP-Master, BLE abgeschaltet (spart Speicher). Kanal per SDP (bevorzugt der Dienst mit „SPP“ im Namen), zuerst mit Authentifizierung und PIN, sonst ohne.
- Nach dem Verbinden fragt die Druckbrücke `BATTERY?` und `CONFIG?` (nur fürs Log), vor jedem Auftrag `ESC ! ?` (Status, 00 = bereit) und `ESC ! o`, wie die Hersteller-App. Der PM240 antwortet auf `BATTERY?` mit `BATTERY u…`; was das Byte bedeutet, ist unbekannt, der Akku steht deshalb auf „unbekannt“.
- Aufträge baut die Druckbrücke wie Labelife: `SIZE 50.0 mm,30.0 mm`, `GAP`, `DIRECTION`, `DENSITY`, `CLS`, `BITMAP x,0,Bytes,Zeilen,1,…`, `PRINT n` und eine Leerzeile.
- Speicher: Das Board hat mit WLAN und Bluetooth nur etwa 30 kB freien Arbeitsspeicher, der größte freie Block schrumpft auf etwa 10 kB. Deshalb fließt alles zeilen- oder bandweise: Bilder und Dokumente gehen Zeile für Zeile zum Drucker, keine Speicheranforderung ist größer als etwa 4 kB. Ein Etikett, das gedreht werden muss, und der Body eines Dokuments landen in der sonst ungenutzten 128-kB-Partition `spiffs` (ohne Dateisystem, als Ringpuffer) und werden von dort gelesen. Das Log zeigt den freien Speicher vor und nach jedem Auftrag.
- Schrift: DejaVu Sans als 1-Bit-Bitmap (24 Punkte Zeilenhöhe, Latin-1 und €, 6 kB), erzeugt mit `tools/make_font.py`; größer durch Vervielfachen, fett durch Doppeldruck. QR-Codes mit [qrcodegen](https://www.nayuki.io/page/qr-code-generator-library) von Project Nayuki (MIT), Code 128 und EAN-13 selbst.
- `tools/prebuild.py` packt beim Bauen `web/index.html`, `web/api.html` und `openapi.yaml` gzip-komprimiert in die Firmware und legt in `lib/WebServer` eine Kopie der WebServer-Bibliothek an, die auch bei gestreamten Bodies die Query-Parameter liest (`?media=`).
- Antworten gehen in Stücken von einem TCP-Segment hinaus; ein Client, der 3 s lang nichts abnimmt (z. B. ein Handy, das das Einrichtungs-WLAN verlassen hat), wird getrennt, statt die Druckbrücke zu blockieren.
- Ein Auftrag zur Zeit (HTTP und Port 9100 teilen sich die Verbindung).
- Tests auf dem PC: `python3 test/test_bridge_raster.py` (Rollengrößen, Drehungen, PBM, UTF-8, Schrift, Umbruch, Code 128, EAN-13, Dokumente, TSPL).

## Offen

- Version 0.2.0 noch nicht am echten PM240 getestet: gedrehte Etiketten (Drehrichtung, Versatz), Endlospapier in Seiten (fügen sie sich lückenlos aneinander?), `GAPDETECT`, `DIRECTION 1` für Drehung 180 auf Endlospapier.
- Format der Akku-Antwort.
- Flasher-Seite im Browser: `manifest.json` erwartet das Image unter `bridge/webflasher/Druckbruecke.bin` auf GitHub Pages; der Workflow legt es bisher nur ins Release.
