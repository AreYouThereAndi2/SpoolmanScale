# Druckbrücke – API (Version 0.2)

Die Druckbrücke ist ein ESP32 neben dem Etikettendrucker **TYPONOS PM240**. Sie nimmt Druckaufträge über WLAN an und schickt sie per Bluetooth Classic an den Drucker. Ab Version 0.2.0 kennt sie **Rollen** (Etikettengrößen, Kassenrolle), druckt **Bilder** und baut **Dokumente** (Text, Spalten, QR-Codes, Barcodes) selbst.

Diese Seite beschreibt jeden Aufruf. Die maschinenlesbare Fassung ist [`bridge/openapi.yaml`](../bridge/openapi.yaml) (OpenAPI 3.1). Beide liegen nur hier im Repository; `GET /api` auf der Druckbrücke leitet auf diese Seite weiter. Einrichtung, Flashen und Kopplung stehen in [`bridge/README.md`](../bridge/README.md).

> [!NOTE]
> Am echten PM240 geprüft: Er druckt `BITMAP`-Aufträge über Bluetooth Classic (SPP), ignoriert aber `TEXT` mit den eingebauten Schriften. Deshalb geht jeder Druck (auch das Testetikett) als Bitmap hinaus. Eine Statusabfrage vor dem Auftrag braucht er nicht.

## Inhalt

- [Grundlagen](#grundlagen)
- [Schlüssel, Passwort und Rechte](#schlüssel-passwort-und-rechte)
- [Fehler](#fehler)
- [Rollen (Medienprofile)](#rollen-medienprofile)
- [Aufrufe](#aufrufe)
  - [Status](#get-apistatus), [Rollen](#rollen-verwalten), [Bild drucken](#post-apiprintbitmap), [Dokument drucken](#post-apiprintdocument), [Vorschau](#vorschau), [Testetikett](#post-apitest), [Roh-TSPL](#post-apiprint), [Schlüssel](#schlüssel-verwalten), [Passwort](#post-apipassword), [Drucker, WLAN, Einstellungen, Update](#gerät)
- [Beispiel: Kassenbon](#beispiel-kassenbon)
- [PBM-Bilder erzeugen](#pbm-bilder-erzeugen)
- [Was die Druckbrücke an den Drucker schickt](#was-die-druckbrücke-an-den-drucker-schickt)
- [Unterschiede zu v0.1.0](#unterschiede-zu-v010)
- [Änderungen in 0.2.2](#änderungen-in-022), [0.2.6](#änderungen-in-026), [0.2.8](#änderungen-in-028)

## Grundlagen

- Adresse: `http://printbridge.local` (Name änderbar) oder die IP-Adresse. Nur HTTP, Port 80 (den TCP-Port 9100 von 0.2.1 gibt es seit 0.2.2 nicht mehr).
- Antworten sind JSON, außer der Vorschau (PBM-Bild), `GET /` (die Weboberfläche) und `GET /api` (Weiterleitung `302` auf diese Seite).
- Jede Antwort trägt `Access-Control-Allow-Origin: *`, so dass Webseiten von anderen Adressen die Druckbrücke aufrufen dürfen. Vorab-Anfragen (`OPTIONS`) werden beantwortet, auch für Chromes „Private Network Access“.
- `GET /` kommt **gzip-komprimiert** (`Content-Encoding: gzip`). Browser packen das selbst aus; mit curl `--compressed` angeben.
- Ein Auftrag zur Zeit. Ein zweiter gleichzeitiger bekommt `409 busy`.
- Maße: 203 dpi, also **8 Punkte pro mm**. Der Druckkopf hat **384 Punkte (48 mm)**.
- Bilder: 1 Bit pro Punkt, **1 = schwarz**, höchstwertiges Bit links, jede Zeile auf ganze Bytes aufgefüllt (genau das Format von PBM P4). Bilder und Dokumente werden **in Leserichtung** geschickt; das Drehen für die Rolle übernimmt die Druckbrücke.
- Ein Druck dauert: Verbinden 1–3 s (wenn die Bluetooth-Verbindung ruht, sie bleibt nach einem Auftrag eine Minute offen), Übertragen etwa 1–7 s für ein 50 × 30-Etikett. Absender sollten bis zu **70 s** auf die Antwort warten.

## Schlüssel, Passwort und Rechte

Solange **weder ein Schlüssel noch ein Passwort** angelegt ist, ist die Druckbrücke offen (wie v0.1.0 ohne Schlüssel). Sonst braucht jeder Aufruf außer `GET /api/status` und `GET /api` eine Anmeldung, entweder mit dem Header

```
X-Api-Key: <Schlüssel>
```

oder (seit 0.2.8, wenn ein Passwort gesetzt ist) mit dem **Admin-Passwort** als HTTP Basic:

```
Authorization: Basic <base64("admin:" + Passwort)>
```

Das Passwort zählt wie ein `admin`-Schlüssel. Es ist für Menschen gedacht: Mit Passwort verlangt auch `GET /` (die Weboberfläche) die Anmeldung und antwortet sonst `401` mit `WWW-Authenticate: Basic realm="Druckbruecke"`, so dass der Browser selbst danach fragt und sein Passwort-Manager es speichern kann. Benutzername ist `admin` (die Druckbrücke prüft ihn nicht). Programme wie die Waage oder filament_to_bambuddy nehmen weiter einen Schlüssel mit Recht `print`. Ohne Passwort ist `GET /` offen wie bisher, und die Seite fragt selbst nach einem Admin-Schlüssel.

| Recht | darf |
|---|---|
| `print` | Status, Rollen lesen (`GET /api/media…`), alle Druckaufrufe (`/api/print`, `/api/print/bitmap`, `/api/print/document`, Vorschau, `/api/test`) |
| `admin` | alles: zusätzlich Schlüssel, Rollen anlegen/ändern/löschen, eingelegte Rolle, Drucker suchen und wählen, Einstellungen, WLAN, Firmware-Update |

- Höchstens **10** Schlüssel. Jeder hat `id`, `name`, `scopes`, `created`, `last_used` (UTC, `null` solange die Uhr per NTP noch nicht gestellt ist bzw. nie benutzt). „Zuletzt benutzt“ wird nur etwa alle 15 Minuten in den Flash geschrieben; nach einem Neustart kann es etwas älter sein.
- Der Schlüssel selbst (32 zufällige Zeichen, oder seit 0.2.8 ein selbst gewählter mit 12–64 Zeichen) wird **nur beim Anlegen** gezeigt. Gespeichert ist nur sein SHA-256-Wert.
- Ohne Passwort muss der erste Schlüssel ein `admin`-Schlüssel sein, und der letzte `admin`-Schlüssel lässt sich nicht löschen oder herabstufen, solange es andere gibt. So sperrt sich niemand aus. Mit Passwort gilt das nicht (das Passwort ist der Zugang für `admin`); dafür lässt sich das Passwort dann nur entfernen, wenn es keinen Schlüssel oder mindestens einen `admin`-Schlüssel gibt.
- Das Passwort (8–64 Bytes UTF-8, keine Steuerzeichen) liegt nur als gesalzener SHA-256-Wert (1000 Runden) im Flash. Nach einem falschen Passwort zählt der nächste Versuch erst nach 1 s, nach jedem weiteren doppelt so lange, höchstens 30 s; solange antwortet die Druckbrücke `429 too many attempts` mit `Retry-After`. Ein Browser, der schon richtig angemeldet ist, ist davon nicht betroffen. Falsche Versuche stehen mit der IP im Log.
- Ein Schlüssel aus v0.1.0 wird beim ersten Start von v0.2.0 zum Admin-Schlüssel **„Standard“** mit demselben Wert. Alte Clients laufen also weiter.
- Falscher oder fehlender Schlüssel: `401 {"ok":false,"error":"api key"}`. Schlüssel ohne das nötige Recht: `403 {"ok":false,"error":"scope"}`.
- **Schlüssel oder Passwort vergessen:** Bei laufender Druckbrücke die **BOOT-Taste** des Boards **10 s** gedrückt halten (die blaue LED blinkt schnell, dann leuchtet sie 2 s). Alle Schlüssel und das Passwort sind dann gelöscht, die Druckbrücke startet neu und ist offen. WLAN, Drucker, Rollen und Hostname bleiben. Nicht beim Einstecken oder Reset gedrückt halten: dann startet der Chip seinen Flash-Lader statt der Firmware.

## Fehler

Fehler kommen als `{"ok":false,"error":"<kurzer Text>"}`, manchmal mit mehr Feldern.

| Status | `error` | Bedeutung |
|---|---|---|
| 400 | `empty` | kein Body (oder ohne `Content-Length`; „chunked“ geht nicht) |
| 400 | `bad json` | Body ist kein JSON-Objekt |
| 400 | `invalid` + `field` | ein Feld einer Rolle ist ungültig, z. B. `{"error":"invalid","field":"width_mm"}` |
| 400 | `read-only` + `field` | bei eingebauten Rollen sind `id`, `name`, `kind`, `width_mm`, `length_mm` fest |
| 400 | `invalid item` + `detail` | ein Dokument-Element ist falsch, z. B. `"detail":"item 3: barcode data"` |
| 400 | `does not fit` | Dokument zu hoch für das Etikett; dazu `height_dots` (gebraucht), `layout_w_dots`, `layout_h_dots` |
| 400 | `too large` | Bild größer als das Etikett (mit `layout_w_dots`, `layout_h_dots`) oder Endlos länger als 2 m, mit Drehung 180 länger als 2048 Zeilen (25,6 cm) |
| 400 | `not a pbm`, `bad size`, `incomplete` | Bild-Body nicht lesbar, Größe fehlt, zu wenig Daten |
| 400 | `copies` | `copies` nicht 1–20, oder mehrere Kopien eines Endlos-Bildes über 100 mm |
| 400 | `key` | eigener Schlüssel nicht 12–64 druckbare ASCII-Zeichen ohne Leerzeichen |
| 400 | `password` | Passwort nicht 8–64 Bytes, Steuerzeichen, oder Feld `password` fehlt |
| 401 | `api key` | Schlüssel bzw. Passwort fehlt oder falsch |
| 403 | `scope` | Schlüssel darf das nicht |
| 403 | `current password` | `POST /api/password`: das aktuelle Passwort (`current`) fehlt oder stimmt nicht |
| 429 | `too many attempts` | nach falschen Passwörtern kurz gesperrt; `Retry-After` sagt, wie lange |
| 404 | `unknown media` | Rolle gibt es nicht (mit `loaded`, `requested`) |
| 404 | `not found` | unbekannter Pfad oder Schlüssel |
| 409 | `media mismatch` | Auftrag nennt eine andere Rolle als die eingelegte: `{"ok":false,"error":"media mismatch","loaded":"dymo-99012","requested":"typonos-50x30"}` |
| 409 | `busy` | ein anderer Auftrag oder eine Suche läuft |
| 409 | `exists`, `too many`, `builtin`, `not builtin` | Rolle: Kennung vergeben, mehr als 16 eigene, eingebaute löschen, eigene zurücksetzen |
| 409 | `admin key first`, `last admin key`, `too many`, `key exists` | Schlüssel-Regeln (siehe oben); `key exists`: ein anderer Schlüssel hat schon diesen Wert |
| 409 | `no admin key` | Passwort entfernen ginge nicht: es gibt Schlüssel, aber keinen `admin`-Schlüssel |
| 412 | `no printer` | kein Drucker gewählt |
| 413 | `too large` | Body zu groß (Roh-TSPL 256 KiB, Bild 128 KiB, Dokument 32 KiB) |
| 500 | `scratch` | Zwischenspeicher im Flash nicht nutzbar |
| 502 | `connect failed` | Drucker nicht erreichbar (aus, zu weit weg, mit dem Handy verbunden, falsche PIN) |
| 502 | `write failed` | Verbindung abgebrochen, oder 30 s lang ging nichts voran |
| 503 | `no memory` | zu wenig Arbeitsspeicher frei |
| 507 | `storage full` | NVS voll |

## Rollen (Medienprofile)

Eine **Rolle** beschreibt eine Sorte Papier. Genau eine ist **eingelegt**; Aufträge laufen mit ihr. Nennt ein Auftrag ausdrücklich eine andere Rolle (`?media=` oder `"media"`), lehnt die Druckbrücke mit `409 media mismatch` ab. So druckt niemand ein Kassenbon-Layout auf Etiketten.

### Eingebaute Rollen

| id | Name | Art | Breite × Länge | Lücke | Dichte | Drehung | Druckbereich (Punkte) | **Layout** (Punkte, Leserichtung) | Versatz |
|---|---|---|---|---|---|---|---|---|---|
| `typonos-50x30` | TYPONOS 50 × 30 | Etiketten | 50 × 30 mm | 6 mm | 10 | 0 | 384 × 240 | **384 × 240** | 0 |
| `dymo-99012` | Dymo 99012 (36 × 89) | Etiketten | 36 × 89 mm | 5 mm | 10 | 90 | 288 × 712 | **712 × 288** (quer gelesen) | 48 |
| `dymo-99015` | Dymo 99015 (54 × 70) | Etiketten | 54 × 70 mm | 5 mm | 10 | 0 | 384 × 560 | **384 × 560** | 0 |
| `receipt-50` | Kassenrolle 50 mm | Endlos | 50 mm | – | 12 | 0 | 384 × beliebig | **384 × beliebig** | 0 |

Ohne Einstellung ist `typonos-50x30` eingelegt. Bei eingebauten Rollen lassen sich Lücke, Dichte, Geschwindigkeit, Drehung, Versatz und Vorschub ändern und per `reset` zurücksetzen; Name und Größe sind fest. Dazu kommen bis zu **16 eigene** Rollen.

### Felder

| Feld | Typ | Bedeutung |
|---|---|---|
| `id` | Text | Kennung `[a-z0-9-]{1,24}`. Bei eigenen Rollen frei wählbar oder aus dem Namen gebildet („Größe 40 × 60“ → `groesse-40-60`) |
| `name` | Text | Anzeigename, höchstens 32 Zeichen |
| `kind` | `label` / `continuous` | Etiketten / Endlospapier (Kassenrolle) |
| `width_mm` | Zahl | Rollenbreite, 10–120 mm, Zehntel erlaubt |
| `length_mm` | Zahl / `null` | Etikettenlänge in Vorschubrichtung, 5–300 mm; `null` bei Endlos |
| `gap_mm` | Zahl / `null` | Lücke zwischen Etiketten, 0–20 mm; `null` bei Endlos |
| `sensor` | `gap` / `mark` / `null` | Etiketten: wie der Drucker das nächste Etikett findet. `gap` (Standard) = Lücke, TSPL `GAP <gap_mm> mm,0 mm`; `mark` = schwarze Markierung auf der Rückseite, TSPL `BLINE <mark_mm> mm,<mark_offset_mm> mm` statt `GAP`. Auch bei eingebauten Rollen änderbar. `null` bei Endlos (dort immer `GAP 0 mm,0 mm`) |
| `mark_mm` | Zahl / `null` | Höhe der schwarzen Markierung, 0,5–20 mm (Standard 3); nur bei `sensor` `mark` benutzt, `null` bei Endlos |
| `mark_offset_mm` | Zahl / `null` | Zusätzlicher Vorschub nach der Markierung, 0–50 mm (Standard 0); `null` bei Endlos |
| `density` | 0–15 | Druckdichte (TSPL `DENSITY`): 0 = heller → 15 = dunkler, normal 10 |
| `speed` | Zahl / `null` | TSPL `SPEED` 1–15 in Zoll pro Sekunde: 1 = langsamer (etwa 25 mm/s) → 15 = schneller. Nicht jeder Drucker kann jede Stufe. `null` = Voreinstellung des Druckers |
| `rotation` | 0 / 90 / 180 / 270 | Wie das Etikett **gelesen** wird, relativ zum Vorschub. Clients legen in Leserichtung an, die Druckbrücke dreht. 90 = im Uhrzeigersinn. Endlos: nur 0 oder 180 |
| `x_offset_dots` | Zahl | Wo der Druckbereich auf dem 384-Punkte-Kopf beginnt. Beim Schreiben `null` = mittig (`((384 − Breite) / 2)`, auf 8 abgerundet) |
| `x_offset_auto` | bool | nur Antwort: `true`, wenn mittig gerechnet wird |
| `feed_mm` | Zahl / `null` | Endlos: Vorschub nach dem Auftrag zum Abreißen, 0–50 mm (Standard 5) |
| `builtin` | bool | nur Antwort |
| `printable_w_dots` | Zahl | nur Antwort: `min(Breite × 8, 384)`, auf 8 abgerundet (quer zum Kopf) |
| `printable_h_dots` | Zahl / `null` | nur Antwort: Länge × 8 (Etiketten) |
| `layout_w_dots`, `layout_h_dots` | Zahl / `null` | nur Antwort: **die Größe, in der Clients gestalten** (bei Drehung 90/270 vertauscht). Endlos: Breite fest, Höhe `null` (beliebig) |

## Aufrufe

### GET /api/status

Immer offen, enthält keine Geheimnisse.

```json
{"ok":true,"name":"Druckbrücke","version":"0.2.2","api":"0.2",
 "printer":{"address":"80:52:D3:F8:B9:BC","name":"PM240","paired":true,"connected":false},
 "busy":false,"jobs":12,
 "last":{"ok":true,"bytes":11683,"ms":2300,"error":"","at":5321},
 "media":{"loaded":"dymo-99012","name":"Dymo 99012 (36 × 89)","kind":"label","layout_w_dots":712,"layout_h_dots":288},
 "keys":2,"hostname":"printbridge","auth":true,"password":true,"uptime":5400,
 "wifi":{"ssid":"Heimnetz","ip":"192.168.0.50","rssi":-58,"ap":false,"ap_name":""},
 "heap":31744,"heap_largest":10228}
```

- `api` fehlt bei v0.1.0: Daran erkennen Clients, ob sie Bilder und Dokumente schicken können oder rohes TSPL bauen müssen.
- `printer.battery` gibt es seit 0.2.2 nicht mehr (bis 0.2.1 immer `null`: die Antwort des PM240 auf `BATTERY?` ist nicht als Prozentzahl lesbar).
- `auth` ist `true`, sobald Schlüssel oder ein Passwort existieren; `keys` ist die Zahl der Schlüssel, `password` (seit 0.2.8) sagt, ob ein Passwort gesetzt ist.

```
curl http://printbridge.local/api/status
```

```python
import requests
BRIDGE = "http://printbridge.local"
KEY = {"X-Api-Key": "…"}           # leer lassen ({}), solange kein Schlüssel existiert
print(requests.get(f"{BRIDGE}/api/status", timeout=5).json())
```

### Rollen verwalten

**`GET /api/media`** (print) – alle Rollen und die eingelegte:

```
curl -H "X-Api-Key: $KEY" http://printbridge.local/api/media
```

```json
{"ok":true,"loaded":"dymo-99012","media":[
 {"id":"typonos-50x30","name":"TYPONOS 50 × 30","kind":"label","width_mm":50,"length_mm":30,"gap_mm":6,
  "sensor":"gap","mark_mm":3,"mark_offset_mm":0,"density":10,"speed":null,"rotation":0,"x_offset_dots":0,"x_offset_auto":true,"feed_mm":null,
  "builtin":true,"printable_w_dots":384,"printable_h_dots":240,"layout_w_dots":384,"layout_h_dots":240},
 {"id":"dymo-99012","name":"Dymo 99012 (36 × 89)","kind":"label","width_mm":36,"length_mm":89,"gap_mm":5,
  "sensor":"gap","mark_mm":3,"mark_offset_mm":0,"density":10,"speed":null,"rotation":90,"x_offset_dots":48,"x_offset_auto":true,"feed_mm":null,
  "builtin":true,"printable_w_dots":288,"printable_h_dots":712,"layout_w_dots":712,"layout_h_dots":288},
 …]}
```

```python
m = requests.get(f"{BRIDGE}/api/media", headers=KEY, timeout=10).json()
loaded = next(p for p in m["media"] if p["id"] == m["loaded"])
W, H = loaded["layout_w_dots"], loaded["layout_h_dots"]   # H ist None bei Endlos
```

**`GET /api/media/{id}`** (print) – eine Rolle, gleiche Felder plus `"ok":true`.

**`POST /api/media/loaded`** (admin) – Rolle einlegen:

```
curl -H "X-Api-Key: $KEY" -H "Content-Type: application/json" \
     -d '{"id":"dymo-99012"}' http://printbridge.local/api/media/loaded
```
→ `{"ok":true,"loaded":"dymo-99012"}`

```python
requests.post(f"{BRIDGE}/api/media/loaded", json={"id": "dymo-99012"}, headers=KEY, timeout=10)
```

**`POST /api/media`** (admin) – eigene Rolle anlegen. Pflicht: `name`, `width_mm`, bei Etiketten `length_mm`. Standard: Etiketten, Lücke 3 mm, Dichte 10, Drehung 0, mittig, Vorschub 5 mm. Antwort `201` mit der Rolle.

```
curl -H "X-Api-Key: $KEY" -H "Content-Type: application/json" \
     -d '{"name":"Versand 40 × 60","width_mm":40,"length_mm":60,"gap_mm":3,"rotation":90}' \
     http://printbridge.local/api/media
```
→ `{"ok":true,"id":"versand-40-60",…,"layout_w_dots":480,"layout_h_dots":320}`

```python
r = requests.post(f"{BRIDGE}/api/media", headers=KEY, timeout=10,
                  json={"name": "Kassenrolle 58", "kind": "continuous", "width_mm": 58, "density": 12})
print(r.status_code, r.json())
```

**`PUT /api/media/{id}`** (admin) – nur die geschickten Felder ändern sich. Das Feld `handshake` von 0.2.1 wird angenommen und ignoriert (auch bei `POST`). `"x_offset_dots": null` stellt wieder auf mittig, `"speed": null` auf die Voreinstellung.

```
curl -X PUT -H "X-Api-Key: $KEY" -H "Content-Type: application/json" \
     -d '{"density":13,"gap_mm":5.5}' http://printbridge.local/api/media/typonos-50x30
```

```python
requests.put(f"{BRIDGE}/api/media/typonos-50x30", json={"density": 13}, headers=KEY, timeout=10)
```

**`DELETE /api/media/{id}`** (admin) – nur eigene Rollen. War sie eingelegt, ist danach `typonos-50x30` eingelegt.

```
curl -X DELETE -H "X-Api-Key: $KEY" http://printbridge.local/api/media/versand-40-60
```

**`POST /api/media/{id}/reset`** (admin) – eingebaute Rolle auf Werkseinstellung.

```
curl -X POST -H "X-Api-Key: $KEY" http://printbridge.local/api/media/typonos-50x30/reset
```

**Lücke einmessen:** Das macht der PM240 selbst. Nach dem Einlegen einer neuen Rolle die Vorschubtaste des Druckers **doppelt drücken**: Er schiebt Etiketten vor, druckt eine Selbsttestseite (mit Bluetooth-Adresse und Firmware) und hält genau an der Lücke. Den früheren Aufruf `POST /api/media/{id}/calibrate` (TSPL `GAPDETECT`) gibt es seit 0.2.6 nicht mehr: Der PM240 ignoriert `GAPDETECT` (kein Vorschub, keine Antwort).

### POST /api/print/bitmap

(print) Druckt ein 1-Bit-Bild auf die eingelegte Rolle.

| Parameter | |
|---|---|
| `?media=<id>` | optional; muss die eingelegte Rolle sein, sonst `409 media mismatch` |
| `?copies=1..20` | Kopien, Standard 1 |
| Body | **PBM P4** (erkannt an `P4` am Anfang, Größe aus dem Kopf) **oder** rohe Zeilen mit den Headern `X-Width` und `X-Height` (Punkte) |

- Das Bild ist in **Leserichtung**, 1 = schwarz, MSB links, Zeilen auf ganze Bytes aufgefüllt.
- **Etiketten:** höchstens `layout_w_dots × layout_h_dots`, sonst `400 too large` mit der Layoutgröße. Kleinere Bilder werden **mittig** gesetzt. Die Druckbrücke dreht nach der Rolle (bei 90/180/270 über einen Zwischenspeicher im Flash, das Board hat zu wenig RAM für ein ganzes gedrehtes Etikett).
- **Endlos:** höchstens `layout_w_dots` breit; das Etikett ist so lang wie das Bild (bis 16 000 Zeilen = 2 m). Schmalere Bilder stehen **links**. Lange Bilder gehen in Seiten zu 100 mm an den Drucker; mehrere Kopien gehen dann nur bis 100 mm Länge (`400 copies`). Mit Drehung 180 dreht die Druckbrücke auch Endlosaufträge im Zwischenspeicher; dann sind höchstens 2048 Zeilen (25,6 cm) möglich, sonst `400 too large`.
- Höchstens 128 KiB Body. Der Body wird beim Empfang gleich weitergegeben, nicht im RAM gesammelt.

Antwort:

```json
{"ok":true,"bytes":11683,"ms":2410,"media":"typonos-50x30","width_dots":384,"height_dots":240,"pages":1}
```

```
# PBM
curl -H "X-Api-Key: $KEY" -H "Content-Type: image/x-portable-bitmap" \
     --data-binary @etikett.pbm "http://printbridge.local/api/print/bitmap?media=typonos-50x30&copies=2"

# roh, 384 × 240 Punkte = 11 520 Bytes
curl -H "X-Api-Key: $KEY" -H "Content-Type: application/octet-stream" \
     -H "X-Width: 384" -H "X-Height: 240" --data-binary @etikett.raw \
     http://printbridge.local/api/print/bitmap
```

```python
with open("etikett.pbm", "rb") as f:
    r = requests.post(f"{BRIDGE}/api/print/bitmap", params={"media": "typonos-50x30", "copies": 1},
                      data=f.read(), headers={**KEY, "Content-Type": "image/x-portable-bitmap"}, timeout=90)
print(r.status_code, r.json())
```

### POST /api/print/document

(print) Die Druckbrücke setzt das Dokument mit ihrer eingebauten Schrift selbst. Body: JSON, höchstens 32 KiB.

```json
{"media":"receipt-50", "copies":1, "feed_mm":5,
 "items":[
  {"type":"text","text":"Auftrag 4711","size":2,"bold":true,"align":"center"},
  {"type":"text","text":"Spule PLA Matte Schwarz – 19,99 €","size":1,"align":"left","wrap":true},
  {"type":"columns","left":"Summe","right":"19,99 €","bold":true},
  {"type":"line"}, {"type":"feed","mm":3},
  {"type":"qr","data":"https://example.com/spule/42","size_mm":20,"align":"center"},
  {"type":"barcode","format":"code128","data":"SPULE-00042","height_mm":10,"text":true},
  {"type":"image","pbm_base64":"UDQKMTYgMgr//wAA","align":"center"}
 ]}
```

Oberste Ebene:

| Feld | Standard | |
|---|---|---|
| `media` | eingelegte Rolle | muss die eingelegte sein, sonst `409`; auch als `?media=` möglich |
| `copies` | 1 | 1–20 |
| `feed_mm` | aus der Rolle | nur Endlos: Vorschub nach dem Auftrag |
| `shrink` | `false` | nur Etiketten: zu hoher Inhalt wird gleichmäßig verkleinert (Punkte werden ausgelassen, Schrift wird gröber) statt `400 does not fit` |
| `valign` | `top` | nur Etiketten: `top`, `middle`, `bottom` – wo der Inhalt steht, wenn er kürzer ist |
| `items` | – | höchstens 64 Elemente, von oben nach unten |

Elemente:

| `type` | Felder | |
|---|---|---|
| `text` | `text`, `size` (1/2/3), `bold`, `align` (`left`/`center`/`right`, Standard `left`), `wrap` (Standard `true`) | Zeilenhöhe 24 / 48 / 72 Punkte (3 / 6 / 9 mm). `\n` bricht immer um. Mit `wrap` an Leerzeichen und nach `-`, ein zu langes Wort wird geteilt; ohne `wrap` wird abgeschnitten |
| `columns` | `left`, `right`, `size`, `bold` | links bündig links, rechts bündig rechts, in einer Zeile. Ist links zu lang, bricht es um; rechts steht in der ersten Zeile |
| `line` | `thickness` (Punkte, Standard 2), `dashed` | waagrechte Linie über die ganze Breite, 4 Punkte Abstand oben und unten |
| `feed` | `mm` (Standard 3) oder `dots` | Leerraum |
| `qr` | `data`, `size_mm` (Standard 20), `align` (Standard `center`), `ecc` (`L`/`M`/`Q`/`H`, Standard `M`) | QR-Code bis Version 15. Modulgröße = ganze Punkte, also eher etwas kleiner als `size_mm`; 2 Module Rand oben und unten |
| `barcode` | `format` (`code128`/`ean13`), `data`, `height_mm` (Standard 10), `text` (Ziffern darunter, Standard `false`), `module` (Punkte pro Modul, Standard so breit wie möglich, höchstens 3), `align` (Standard `center`) | Code 128 aus druckbarem ASCII (bis 64 Zeichen, Ziffernfolgen platzsparend), EAN-13 aus 12 Ziffern (Prüfziffer wird ergänzt) oder 13 (Prüfziffer muss stimmen). Ruhezonen sind eingerechnet |
| `image` | `pbm_base64`, `align` (Standard `center`) | PBM P4 in Base64, höchstens so breit wie das Layout |

**Schrift:** DejaVu Sans, eine Größe (24 Punkte Zeilenhöhe), für Größe 2 und 3 verdoppelt bzw. verdreifacht; fett = zweimal gedruckt, um einen Punkt versetzt. Enthalten sind ASCII, **Latin-1** (ä ö ü Ä Ö Ü ß, é, ñ, ° …) und **€ – — ‘ ’ ‚ “ ” „ • …**. Andere Zeichen drucken als `?`. Etwa 32–36 Zeichen passen bei Größe 1 in eine Zeile auf 48 mm.

**Etiketten:** Das Dokument wird in der Layoutgröße gesetzt. Ist es zu hoch: `400 {"error":"does not fit","height_dots":312,"layout_w_dots":384,"layout_h_dots":240}` – oder mit `"shrink":true` verkleinert. **Endlos:** so lang wie der Inhalt (bis 2 m).

Antwort wie beim Bild, `width_dots`/`height_dots` sind die Größe in Leserichtung.

```
curl -H "X-Api-Key: $KEY" -H "Content-Type: application/json" \
     -d '{"items":[{"type":"text","text":"Grüße aus der Werkstatt – 5 €","size":2,"align":"center"}]}' \
     http://printbridge.local/api/print/document
```

```python
doc = {"items": [{"type": "text", "text": "PLA Basic Weiß", "size": 2, "bold": True, "align": "center"},
                 {"type": "barcode", "format": "ean13", "data": "400638133393", "text": True}]}
print(requests.post(f"{BRIDGE}/api/print/document", json=doc, headers=KEY, timeout=90).json())
```

### Vorschau

`POST /api/print/document?preview=1` oder `POST /api/preview/document` (print): gleiche Eingabe, aber statt zu drucken kommt das gesetzte Bild als **PBM P4** (`image/x-portable-bitmap`) in Leserichtung zurück, bei Etiketten in voller Etikettengröße. Der Header `X-Media` nennt die Rolle. Fehler wie beim Drucken (JSON).

```
curl -H "X-Api-Key: $KEY" -H "Content-Type: application/json" -d @bon.json \
     -o vorschau.pbm http://printbridge.local/api/preview/document
```

```python
from io import BytesIO
from PIL import Image
r = requests.post(f"{BRIDGE}/api/preview/document", json=doc, headers=KEY, timeout=30)
r.raise_for_status()
Image.open(BytesIO(r.content)).save("vorschau.png")
```

### POST /api/test

(print) Druckt das Testetikett für eine Rolle: „Druckbrücke OK“, Name und Größe der Rolle, Layout in Punkten, IP-Adresse, Firmware und `ÄÖÜß €` – mit einem **Rahmen um den Layoutbereich**. Am Rahmen sieht man, ob Versatz und Drehung stimmen. `?media=<id>` (muss eingelegt sein), ohne = eingelegte Rolle.

```
curl -X POST -H "X-Api-Key: $KEY" "http://printbridge.local/api/test?media=dymo-99012"
```

```python
requests.post(f"{BRIDGE}/api/test", headers=KEY, timeout=90).json()
```

### POST /api/print

(print) Fertiges TSPL, wie in v0.1.0: Body = Druckauftrag (Bytes), `Content-Length` nötig, höchstens 256 KiB, wird beim Empfang weitergeschickt. Antwort `{"ok":true,"bytes":N,"ms":T}`.

```
curl -H "X-Api-Key: $KEY" -H "Content-Type: application/octet-stream" \
     --data-binary @etikett.tspl http://printbridge.local/api/print
```

```python
requests.post(f"{BRIDGE}/api/print", data=open("etikett.tspl", "rb").read(),
              headers={**KEY, "Content-Type": "application/octet-stream"}, timeout=90)
```

### Schlüssel verwalten

Alle mit Recht **admin**.

**`GET /api/keys`** → `{"ok":true,"keys":[{"id":"3f9a12c0","name":"Standard","scopes":["admin","print"],"created":"2026-11-28T18:02:11Z","last_used":"2026-11-28T19:40:03Z"}]}`

**`POST /api/keys`** `{"name":"Auftragssoftware","scopes":["print"]}` → `201 {"ok":true,"id":"a81c03fe","name":"Auftragssoftware","scopes":["print"],"created":"…","last_used":null,"key":"Xq7…(32 Zeichen)"}`. Den Wert von `key` gibt es nur dieses eine Mal.

Seit 0.2.8 darf `key` mitgeschickt werden, dann gilt dieser Wert statt eines zufälligen: 12–64 druckbare ASCII-Zeichen (`!` bis `~`), keine Leerzeichen, nicht gleich einem anderen Schlüssel (`409 key exists`). Die Antwort enthält ihn ebenfalls.

```
curl -H "X-Api-Key: $ADMIN" -H "Content-Type: application/json" \
     -d '{"name":"Waage","scopes":["print"],"key":"waage-im-keller-2026"}' http://printbridge.local/api/keys
```

**`PUT /api/keys/{id}`** `{"name":"Waage","scopes":["print"]}` – umbenennen oder Rechte ändern. Seit 0.2.8 ersetzt `"key":"…"` (gleiche Regeln wie beim Anlegen) den Wert des Schlüssels; der alte gilt danach nicht mehr. Die Antwort enthält den Wert nicht.

**`DELETE /api/keys/{id}`** → `{"ok":true}`.

```
curl -H "X-Api-Key: $ADMIN" -H "Content-Type: application/json" \
     -d '{"name":"Auftragssoftware","scopes":["print"]}' http://printbridge.local/api/keys
curl -X DELETE -H "X-Api-Key: $ADMIN" http://printbridge.local/api/keys/a81c03fe
```

```python
new = requests.post(f"{BRIDGE}/api/keys", json={"name": "Waage", "scopes": ["print"]},
                    headers={"X-Api-Key": ADMIN}, timeout=10).json()
print("Neuer Schlüssel:", new["key"])
```

### POST /api/password

Recht **admin** (Schlüssel oder Passwort). Setzt, ändert oder entfernt das Admin-Passwort.

| Body | Wirkung |
|---|---|
| `{"password":"neues Passwort"}` | setzt es (8–64 Bytes) |
| `{"password":"neu","current":"alt"}` | ändert es |
| `{"password":null,"current":"alt"}` | entfernt es |

Ist schon ein Passwort gesetzt, braucht Ändern und Entfernen zusätzlich `current` (das Passwort, das jetzt gilt) **oder** einen `admin`-Schlüssel im Header `X-Api-Key`; ein Browser, der nur angemeldet ist, reicht nicht. Falsches `current`: `403 current password` (zählt als Fehlversuch). Antwort: `{"ok":true,"password":true}` bzw. `false` nach dem Entfernen.

```
curl -u admin:altes-passwort -H "Content-Type: application/json" \
     -d '{"password":"neues-passwort","current":"altes-passwort"}' http://printbridge.local/api/password
```

```python
requests.post(f"{BRIDGE}/api/password", json={"password": "mein-druck-passwort"},
              headers={"X-Api-Key": ADMIN}, timeout=10)
# danach geht auch:
requests.get(f"{BRIDGE}/api/keys", auth=("admin", "mein-druck-passwort"), timeout=10)
```

### Gerät

Alle mit Recht **admin**, unverändert gegenüber v0.1.0 außer dem Recht.

| Aufruf | Zweck | Antwort |
|---|---|---|
| `GET /api/scan` | Bluetooth-Suche, etwa 10 s | `{"ok":true,"devices":[{"address":"80:52:D3:F8:B9:BC","name":"PM240","rssi":-50}]}` |
| `POST /api/printer` | `{"address":"80:52:D3:F8:B9:BC","name":"PM240","pin":"0000"}` speichert, `{"address":""}` vergisst (samt Kopplung) | `{"ok":true}` |
| `POST /api/settings` | `{"hostname":"printbridge"}`; `"api_key":"…"` setzt (für v0.1.0-Clients) den Wert des Admin-Schlüssels „Standard“, `""` löscht ihn | `{"ok":true}` |
| `GET /api/wifi/scan` | WLAN-Netze | `{"ok":true,"networks":[{"ssid":"…","rssi":-60,"open":false}]}` |
| `POST /api/wifi` | `{"ssid":"…","pass":"…"}` | `{"ok":true}` |
| `POST /update` | Firmware `Druckbruecke_app.bin` als multipart-Upload, Neustart danach | `{"ok":true}` |

```
curl -H "X-Api-Key: $ADMIN" -F "firmware=@Druckbruecke_app.bin" http://printbridge.local/update
```

```python
requests.post(f"{BRIDGE}/api/settings", json={"hostname": "etiketten"}, headers={"X-Api-Key": ADMIN}, timeout=10)
```

`GET /api` leitet (`302`) auf diese Seite auf GitHub weiter.

## Beispiel: Kassenbon

Kassenrolle einlegen (einmal) und einen Bon drucken:

```python
import requests

BRIDGE = "http://printbridge.local"
KEY = {"X-Api-Key": "…"}

requests.post(f"{BRIDGE}/api/media/loaded", json={"id": "receipt-50"}, headers=KEY, timeout=10)

posten = [("PLA Matte Schwarz 1 kg", "19,99 €"), ("PETG Weiß 1 kg", "22,49 €"), ("Versand", "4,90 €")]
items = [
    {"type": "text", "text": "Filamentlager Müller", "size": 2, "bold": True, "align": "center"},
    {"type": "text", "text": "Hauptstraße 1 · 12345 Musterstadt", "align": "center"},
    {"type": "feed", "mm": 2},
    {"type": "text", "text": "Auftrag 4711 · 28.11.2026 14:05"},
    {"type": "line", "dashed": True},
]
items += [{"type": "columns", "left": name, "right": preis} for name, preis in posten]
items += [
    {"type": "line"},
    {"type": "columns", "left": "Summe", "right": "47,38 €", "size": 2, "bold": True},
    {"type": "text", "text": "darin 19 % MwSt. 7,56 €", "align": "right"},
    {"type": "feed", "mm": 4},
    {"type": "qr", "data": "https://example.com/auftrag/4711", "size_mm": 22},
    {"type": "barcode", "format": "code128", "data": "A-4711", "height_mm": 8, "text": True},
    {"type": "text", "text": "Danke für den Einkauf!", "align": "center"},
]
bon = {"media": "receipt-50", "feed_mm": 8, "items": items}

# Erst ansehen ...
vorschau = requests.post(f"{BRIDGE}/api/preview/document", json=bon, headers=KEY, timeout=30)
open("bon.pbm", "wb").write(vorschau.content)
# ... dann drucken.
r = requests.post(f"{BRIDGE}/api/print/document", json=bon, headers=KEY, timeout=120)
print(r.status_code, r.json())
```

## PBM-Bilder erzeugen

PBM P4 ist das einfachste 1-Bit-Format: ein Textkopf `P4\n<Breite> <Höhe>\n`, danach die Zeilen, 1 = schwarz, MSB links, jede Zeile auf ganze Bytes aufgefüllt. Genau so will die Druckbrücke die Daten.

**Mit Pillow** (Python), in der Layoutgröße der eingelegten Rolle:

```python
import requests
from PIL import Image, ImageDraw, ImageFont

BRIDGE, KEY = "http://printbridge.local", {"X-Api-Key": "…"}
m = requests.get(f"{BRIDGE}/api/media", headers=KEY, timeout=10).json()
rolle = next(p for p in m["media"] if p["id"] == m["loaded"])
W = rolle["layout_w_dots"]
H = rolle["layout_h_dots"] or 240          # Endlos: Höhe frei wählen

img = Image.new("1", (W, H), 1)             # Modus "1": 1 = weiß in Pillow
d = ImageDraw.Draw(img)
font = ImageFont.truetype("DejaVuSans-Bold.ttf", 48)
d.text((W // 2, H // 2), "PLA Weiß", font=font, fill=0, anchor="mm")
d.rectangle((0, 0, W - 1, H - 1), outline=0, width=3)

buf = __import__("io").BytesIO()
img.save(buf, format="PPM")                 # Pillow schreibt Modus "1" als PBM P4 (schwarz = 1)
r = requests.post(f"{BRIDGE}/api/print/bitmap", params={"media": rolle["id"]}, data=buf.getvalue(),
                  headers={**KEY, "Content-Type": "image/x-portable-bitmap"}, timeout=90)
print(r.json())
```

Pillow speichert ein Bild im Modus `"1"` mit `format="PPM"` als PBM P4; dabei wird Pillows Schwarz (0) zur PBM-1. Ein Foto vorher mit `img.convert("L").convert("1")` (Floyd-Steinberg) oder einer Schwelle `img.convert("L").point(lambda v: 255 if v > 128 else 0, "1")` umwandeln.

**Roh statt PBM** (z. B. aus eigenem Code): Zeilen mit `(Breite + 7) // 8` Bytes, 1 = schwarz, und die Header `X-Width`/`X-Height`:

```python
raw = bytes(~b & 0xFF for b in img.tobytes())   # Pillow "1": 1 = weiß, also umdrehen
requests.post(f"{BRIDGE}/api/print/bitmap", data=raw,
              headers={**KEY, "X-Width": str(W), "X-Height": str(H)}, timeout=90)
```

**Für ein `image`-Element im Dokument:** `base64.b64encode(buf.getvalue()).decode()` als `pbm_base64`.

**Mit ImageMagick:** `convert logo.png -resize 200x -monochrome logo.pbm` (ImageMagick 7: `magick`).

## Was die Druckbrücke an den Drucker schickt

Für Interessierte und zur Fehlersuche. Je Auftrag (Etikett, Drehung 0):

```
SIZE 50.0 mm,30.0 mm
GAP 6.0 mm,0 mm
DIRECTION 0,0
DENSITY 10
[SPEED n]
CLS
BITMAP 0,0,48,240,1,<11 520 Byte, 0-Bit = schwarz>
PRINT 1

```

Das entspricht Byte für Byte dem, was die Hersteller-App Labelife schickt (Maße mit einer Nachkommastelle, `BITMAP` Modus 1, Leerzeile am Ende). `BITMAP x` ist der Versatz der Rolle. Rollen mit `"sensor":"mark"` bekommen statt `GAP` die Zeile `BLINE <mark_mm> mm,<mark_offset_mm> mm` (z. B. `BLINE 3.0 mm,0.0 mm`); am PM240 noch nicht ausprobiert. Endlospapier: `GAP 0.0 mm,0 mm`, Seiten zu höchstens 800 Zeilen (100 mm), jede mit eigenem `SIZE`/`BITMAP`/`PRINT`, am Ende `FEED <Vorschub in Punkten>`. `DIRECTION` ist immer `0,0`: Gedreht wird in der Druckbrücke (bis 0.2.8 drehte der Drucker Endlosseiten mit `DIRECTION 1,0` einzeln, mehrseitige Aufträge kamen dadurch in falscher Reihenfolge). Ob sich die Seiten auf dem PM240 lückenlos aneinanderreihen, zeigt der Testdruck auf einer Endlosrolle.

## Unterschiede zu v0.1.0

- Neu: Rollen, `/api/print/bitmap`, `/api/print/document`, Vorschau, mehrere Schlüssel mit Rechten, `GET /api`.
- `/api/status`: neu `api`, `media`, `keys`, `heap_largest`.
- `/api/test` druckt jetzt ein Bitmap-Testetikett für eine Rolle (`?media=`), nicht mehr TSPL `TEXT`.
- Der eine Schlüssel aus v0.1.0 wird zum Admin-Schlüssel „Standard“; `POST /api/settings` mit `api_key` geht weiter.
- `GET /api/scan`, `/api/printer`, `/api/settings`, `/api/wifi…`, `/update` brauchen mit Schlüsseln das Recht `admin`; `/api/print` und `/api/test` reichen `print`.
- Der TCP-Port 9100 ist weg (seit 0.2.2); rohes TSPL geht über `POST /api/print`.

## Änderungen in 0.2.2

Aufräumen ohne neue Funktionen; die Firmware ist kleiner.

- Entfernt: TCP-Port 9100 (rohes TSPL weiter über `POST /api/print`), Improv Serial (WLAN wird über das Einrichtungs-WLAN eingestellt), `GET /api/openapi.yaml`, `/api/test?text=1`.
- Keine Statusabfrage (`ESC ! ?`, `ESC ! o`) und kein `BATTERY?`/`CONFIG?` mehr vor einem Auftrag; der PM240 druckt ohne. Damit entfallen `503 printer not ready`, `printer_status` und `printer.battery` in `/api/status`.
- Rollen: `handshake` wird nicht mehr zurückgegeben; beim Anlegen und Ändern wird es angenommen und ignoriert. Gespeicherte Rollen bleiben erhalten.
- `GET /api` leitet auf diese Seite weiter, statt eine eigene Übersicht zu zeigen.

## Änderungen in 0.2.6

- Entfernt: `POST /api/media/{id}/calibrate` (antwortet jetzt `404 not found`). Eingemessen wird am Drucker: Vorschubtaste doppelt drücken.
- Rollen: neu `sensor` (`gap` oder `mark`), `mark_mm`, `mark_offset_mm` für Etikettenrollen mit schwarzer Markierung auf der Rückseite (TSPL `BLINE` statt `GAP`). Gespeicherte Rollen werden übernommen und behalten die Lücke (`gap`).
- `heap` und `heap_largest` in `/api/status` zählen nur noch Speicher, den die Firmware für Daten nutzen kann (ohne den übrigen IRAM, der nur 32-Bit-Zugriffe erlaubt).

## Änderungen in 0.2.8

- **Admin-Passwort** für Menschen: `POST /api/password`, HTTP Basic (`Authorization: Basic …`, Benutzer `admin`, Realm `Druckbruecke`) als Alternative zu einem `admin`-Schlüssel bei allen Aufrufen. Mit Passwort verlangt `GET /` die Anmeldung (`401` mit `WWW-Authenticate`). Falsche Passwörter sperren kurz (`429 too many attempts`).
- Mit Passwort ist die Druckbrücke auch ohne Schlüssel nicht mehr offen: Druckaufträge brauchen dann einen Schlüssel mit `print` (oder das Passwort).
- Mit Passwort darf der erste Schlüssel ein `print`-Schlüssel sein, und der letzte `admin`-Schlüssel darf weg.
- **Eigene Schlüsselwerte:** `key` bei `POST /api/keys` und `PUT /api/keys/{id}`. Neue Fehler `400 key`, `409 key exists`.
- `/api/status`: neu `password`; `auth` ist auch bei Passwort ohne Schlüssel `true`.
- CORS: `Authorization` ist als Header erlaubt.
- **BOOT-Taste 10 s** löscht alle Schlüssel und das Passwort (siehe [oben](#schlüssel-passwort-und-rechte)).
