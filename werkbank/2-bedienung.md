# Werkbank 2: Bedienung

[Übersicht](../WERKBANK.md) · [1 Aufbau](1-aufbau.md) · [2 Bedienung](2-bedienung.md) · [3 Wartung](3-wartung.md) · [4 Lochbord](4-lochbord.md) · [Einkaufsliste](einkaufsliste.md)

Die Waage im Alltag: Gesten, Weboberfläche, Inventar, Zubehör und Etiketten.

## Bedienen wie am Handy

Die Waage kennt zwei Gesten. Die Knöpfe bleiben trotzdem da.

| Geste | Was passiert |
|---|---|
| Vom **linken Rand** nach rechts wischen | Zurück, wie der Zurück- oder Schließen-Knopf oben links. Ist das Schnellmenü offen, schließt es zuerst. |
| Vom **oberen Rand** nach unten wischen, oder den kleinen Strich oben in der Mitte antippen | Das **Schnellmenü** fährt von oben herein. |
| Im Schnellmenü nach **oben** wischen, daneben tippen oder zurückwischen | Das Schnellmenü fährt wieder hoch. |

Im Schnellmenü:

- WLAN und IP-Adresse, dazu das verbundene Backend.
- Ein Regler für die Helligkeit. Er wird sofort gespeichert.
- Vier Kacheln: **Tara**, **AMS**, **Info** und **Einstellungen**.

Kurze Hinweise:

- Die Wisch-Gesten müssen ganz am Rand beginnen, in den äußersten 2 bis 3 mm des Glases. So wird ein Wischen in einer Liste nicht mit Zurück verwechselt.
- Bei einer Frage, die auf eine Antwort wartet (zum Beispiel nach dem Druck), öffnet sich das Schnellmenü nicht.
- Fenster und Fragen gleiten jetzt kurz von unten herein, wie eine Karte am Handy.

## Weboberfläche: Waage, Nullpunkt, Sicherung

**Waage** (eigener Reiter, nur wenn eine Waage eingebaut ist):

- Zeigt live, welcher Wandler gefunden wurde (HX711 oder NAU7802), den Rohwert, das Gewicht, die Streuung und den Kalibrierfaktor.
- Ideal für den ersten Test nach dem Löten: leicht auf die Schale drücken, Rohwert und Gewicht müssen **steigen**. Eine Streuung unter 1 g bei leerer Schale ist gut. Darüber hat meist eine Ader Wackelkontakt.
- **Nullpunkt nachführen** (ab Werk an): Liegt nichts auf der Schale und ist sie ruhig, holt die Waage kleine Abweichungen bis 2 g nach 10 Sekunden auf 0 g zurück, etwa wegen der Temperatur. Eine aufgelegte Spule wird nie wegtariert. Gespeichert wird höchstens alle 10 Minuten, das schont den Flash.

**Einstellungen → Sichern und wiederherstellen:**

- **Einstellungen herunterladen** speichert alle Einstellungen als eine Datei: Kalibrierung, Backend, Zubehör, Anzeige, Scanner, Drucker.
- WLAN-Passwort und API-Schlüssel kommen nur mit, wenn das Häkchen gesetzt ist. Die Datei dann sicher aufbewahren.
- **Einspielen** schreibt die Datei zurück, danach startet die Waage neu. Gerätewerte wie die Firmware-Version oder ob ein HX711 gefunden wurde, misst die Waage selbst neu.

## Statuslicht (Druckbrücke am Kabel)

Hängen LEDs an einer Druckbrücke im Gehäuse (Aufbau: [Stufe 7](1-aufbau.md#stufe-7-druckbrücke-im-gehäuse-mit-statuslicht-und-dht11-optional-ab-v01018)), zeigt die Waage damit, was gerade ist:

| Farbe | Bedeutung |
|---|---|
| Blau | bekannte Spule liegt auf |
| Gelb | Tag unbekannt, oder ein Hinweis in der Statuszeile |
| Grün | gespeichert |
| Rot | Fehler, Text in der Statuszeile |
| Violett | Etikett wird gedruckt |
| Türkis, als Balken | 3D-Druck läuft: jede helle LED ist ein fertiges Viertel, die schwache das laufende |
| Gelb, als Balken | 3D-Druck ist pausiert |

Der Balken braucht BamBuddy, Druckbrücke 0.4.0 und Waage v0.10.20. Er gilt für den Drucker, der in der AMS-Ansicht gewählt ist, und wird einmal pro Minute aufgefrischt. Alles andere in der Tabelle geht vor. Nach einem fertigen Druck leuchten alle vier noch bis zu zehn Minuten.

Mit dem gedimmten Display gehen die übrigen Farben aus, der Balken bleibt an. Schläft die Waage ganz, ist auch er aus. Aus, gedimmt oder hell: Weboberfläche → Drucker → **Statuslicht**.

## Spule ins AMS (ab v0.10.22 ohne Antippen)

Das AMS liest nur die Chips von Bambu. Bei allen anderen Spulen muss BamBuddy erfahren, welche Spule in welchem Fach steckt. Das erledigt die Waage:

1. Spule auflegen, wiegen lassen, abheben. Die Waage fragt nach dem Fach.
2. Spule in ein **leeres** Fach einlegen. Nach etwa 4 bis 6 Sekunden zeigt die Waage zum Beispiel „AMS 1 - Fach 3 erkannt. Die Spule ist zugeordnet.“

BamBuddy stellt danach Material, Farbe und Temperaturen am Drucker ein. Die Waage beobachtet dabei **alle Drucker**, nicht nur den angezeigten.

- **Antippen geht weiterhin**, auch bevor die Spule im Fach ist.
- **Mehrere Drucker:** Links über den Fächern steht, wessen AMS du siehst, zum Beispiel „1/2  P1S“. Tippe darauf, um zum nächsten Drucker zu wechseln. Zum Einlegen brauchst du nicht zu wechseln.
- **Zeit:** 90 Sekunden. Der Balken im Knopf „Abbrechen“ zeigt, wie viel noch bleibt.
- **Spule austauschen:** Die alte erst herausnehmen, etwa 10 Sekunden warten, dann die neue einlegen. Geht es schneller, erkennt die Waage den Wechsel nicht, dann das Fach antippen.
- **Mehrere Fächer gleichzeitig gefüllt:** Die Waage rät nicht, das Fach antippen.
- **Kommt die Spule ins Regal**, auf „Abbrechen“ tippen. Dann fragt die Waage wie gewohnt nach dem Lagerort.
- **Falsches Fach erkannt?** AMS-Ansicht → Fach antippen → „Austragen“, dann die Spule neu auflegen.

Zwei Schalter unter Einstellungen → BamBuddy-Optionen: **„Nach dem Wiegen ins AMS“** muss an sein (ab Werk aus). **„Fach selbst erkennen“** ist ab Werk an.

## Ans AMS-Trocknen erinnern (ab v0.10.25)

Der P1S lässt das Trocknen nur an seinem eigenen Bildschirm starten. Die Waage kann dich aber daran erinnern: Ist ein AMS 2 Pro oder AMS HT zu feucht, liegt eine Spule darin und druckt der Drucker gerade nicht, erscheint „AMS trocknen“ mit dem Namen des Druckers.

- **OK:** keine weitere Erinnerung, bis das AMS einmal trocken war.
- **Später** oder das **x:** in 12 Stunden noch einmal.
- Startest du das Trocknen am Drucker, verschwindet der Hinweis nach höchstens 10 Minuten von selbst.

**Grenze einstellen:** Einstellungen → BamBuddy-Optionen → **„Ans AMS-Trocknen erinnern“**. Jeder Tipp schaltet weiter: Aus, 40, 50, 60 %. Ab Werk sind es 50 %. Das AMS lite (A1 mini) und das erste AMS können nicht trocknen, für sie kommt keine Erinnerung.

## Töne (Lautsprecher oder Buzzer)

Mit einem [Lautsprecher am Display](1-aufbau.md#lautsprecher-optional-ab-v01019) oder einem [passiven Buzzer an der Druckbrücke](1-aufbau.md#stufe-7-druckbrücke-im-gehäuse-mit-statuslicht-und-dht11-optional-ab-v01018) hörst du, was gerade passiert:

| Ton | Bedeutung |
|---|---|
| ein kurzer | Spule erkannt |
| zwei, steigend | gespeichert |
| zwei gleiche | Tag unbekannt, oder ein Hinweis in der Statuszeile |
| zwei, fallend | Fehler, Text in der Statuszeile |

Ohne Verbindung zum Server bleibt es beim Auflegen still. Lautstärke oder Aus: Weboberfläche → Waage → **Töne**. Beim Umstellen kommt ein Probeton.

## Raumklima (Klimasensor SHT4x)

Mit einem DHT11 an der Druckbrücke ([Stufe 7](1-aufbau.md#stufe-7-druckbrücke-im-gehäuse-mit-statuslicht-und-dht11-optional-ab-v01018)) oder einem SHT4x (Aufbau: [Stufe 6](1-aufbau.md#stufe-6-klimasensor-sht4x-optional-ab-v01016)) zeigt die Waage das Raumklima:

- **Kopfzeile:** ein Tropfen mit Luftfeuchte und Temperatur, z. B. „52 %  21°“. Ein Tipp öffnet den Klima-Bildschirm. Wird die Kopfzeile zu voll, fällt zuerst die Temperatur weg, dann der ganze Chip.
- **Klima-Bildschirm:** Luftfeuchte und Temperatur groß, ihr Bereich über den gezeigten Zeitraum und je eine Kurve. Die Zeitachse wächst mit dem Verlauf von 1 bis 24 Stunden. Der Knopf **°C** oben wechselt die Raumtemperatur auf **°F** und zurück (Druck- und Trocknungstemperaturen bleiben in °C). Das **?** erklärt, was gemessen und gespeichert wird.
- **Trocknungserinnerung:** Im Menü Waage stehen die Werte auf ihrer Kachel. Auf dem Bildschirm der Erinnerung führt die Zeile **Raumklima** zum Klima-Bildschirm. Ist die Erinnerung an, steht daneben der Schalter **Raumklima einrechnen**: Feuchte Tage zählen dann mehr, trockene weniger (Tagesmittel der Luftfeuchte durch 50 %, zwischen einem halben und zwei Tagen). Ab Werk aus. Im Modus Material gilt das nur für Materialien, die nicht luftdicht lagern.
- **Weboberfläche → Trocknung:** die Werte, die letzten 24 Stunden mit Tief, Hoch und Mittel und alle gespeicherten Tage. Dort lässt sich der Schalter ebenfalls setzen. Unter Status steht eine Zeile mit den Werten.
- **Für Home Assistant oder BamBuddy:** `/status.json` enthält `climate` mit `present`, `t` und `rh` (letzte Messung, °C, %), `age` (Sekunden seit der Messung) und `tAvg`/`rhAvg` (über etwa 5 Minuten geglättet, so zeigt es die Waage). Ein REST-Sensor in Home Assistant kann das abfragen.

Gemessen wird einmal pro Minute. Die letzten 24 Stunden überstehen Neustart und Update, aber keinen Stromausfall. Jeder Tag wird mit Mittel-, Tief- und Höchstwerten im Flash gespeichert (über zwei Jahre), der laufende Tag stündlich gesichert, sodass ein Stromausfall höchstens eine Stunde kostet. Diese Tage liegen in einem eigenen Bereich des Datenspeichers und überstehen Updates.

## BamBuddy mit Spoolman: welches Inventar?

BamBuddy antwortet unter zwei Adressen: mit seinem eigenen Inventar (`/api/v1/inventory`) oder, wenn in BamBuddy Spoolman eingeschaltet ist, mit Spoolman dahinter (`/api/v1/spoolman/inventory`). Die Waage fragt BamBuddy, welches gilt (`/api/v1/settings/spoolman`). Das beantwortet BamBuddy aber nur einem API-Schlüssel mit **„Read Status“**. Ohne diese Berechtigung nahm die Waage stillschweigend das eigene Inventar, was hinter Spoolman falsch ist.

**Weboberfläche → Backend → BamBuddy-Inventar:**

- **Automatisch (BamBuddy fragen):** wie bisher. Darunter steht, was gerade gilt, oder in Rot „BamBuddy verweigert die Abfrage (HTTP 403)“.
- **Spoolman (über BamBuddy)** und **BamBuddys eigenes Inventar:** gelten nur, solange BamBuddy die Abfrage verweigert. Antwortet BamBuddy, folgt die Waage BamBuddy, und die Seite sagt das. Sonst hätte die Waage eine Spule aus dem einen Inventar angezeigt und ihr Gewicht über BamBuddys Gerätefunktionen in das andere geschrieben.

filament_to_bambuddy hat denselben Schalter, unten auf seiner Seite, mit derselben Regel. Am einfachsten: dem Schlüssel „Read Status“ geben und beide auf **Automatisch** lassen.

**Spoolman-Adresse für die Waage:** Für einen Box-Scan sucht die Waage direkt in Spoolman nach vorhandenen Spulen, unter der Adresse, die BamBuddy für seinen Spoolman kennt. Läuft beides in Docker, ist das oft ein Name wie `http://spoolman:8000`, den nur BamBuddy erreicht. Jeder Box-Scan endete dann mit „Suche fehlgeschlagen (-1)“. In diesem Fall unter **Backend → Spoolman-Adresse für die Waage** die Adresse eintragen, unter der die Waage Spoolman erreicht (z. B. `http://192.168.1.5:7912`). Leer bleibt BamBuddys Adresse.

**Deine Spoolman-Filamente:** Im Spoolman-Modus sucht filament_to_bambuddy zu einem gescannten Code zuerst in deinen eigenen Spoolman-Filamenten (Artikelnummer, sonst Marke, Material und Farbe). Findet es eines, legt die Waage die neue Spule genau auf diesem Filament an, mit seinen Temperaturen, seinem Leergewicht und seinem Preis, statt BamBuddy ein neues, fast leeres Filament machen zu lassen. Ist das Filament inzwischen gelöscht, legt sie die Spule wie bisher an.

Was die Waage beim Scannen jetzt außerdem kann:

- **QR-Codes von BamBuddy-Etiketten** (`…/inventory?spool=12`), von den Etiketten der Waage selbst und von filament_to_bambuddy laden die Spule. Bisher kam „unbekannter Code“.
- **UPC-Codes mit führender Null** (Hatchbox, Overture, Inland …) findet die Waage wieder. filament_to_bambuddy speichert sie ohne die Null, die Waage verglich bisher genau und bot jedes Mal eine neue Spule an.
- **Nachkauf:** Ist die letzte Spule eines Produkts aufgebraucht, bietet der Scan einer neuen Box eine neue Spule auf demselben Filament an. Bisher kam nur „keine aktive Spule“.
- **Leergewicht:** Kommt es vom Spoolman-Filament, legt die Waage es nicht mehr auf jede neue Spule. Die Spule erbt es vom Filament, eine Korrektur dort gilt dann für alle.
- **filament_to_bambuddy legt die Spule an**, genau wie vom Handy. Sie kommt auf dein Spoolman-Filament und bekommt das Druckprofil für jedes deiner Druckermodelle. Betttemperatur, Preis und Artikelnummer landen auf dem Filament, der Lagerort aus dem Speicher, und der Code wird gemerkt. Ist filament_to_bambuddy nicht erreichbar, legt die Waage die Spule wie bisher selbst über BamBuddy an.
- **Etiketten im Handy-Layout:** Druckt die Waage ein Etikett, holt sie es von filament_to_bambuddy, in der Anordnung, die du am Handy eingestellt hast (siehe dort, *Etiketten drucken*). Ohne filament_to_bambuddy druckt sie ihr eigenes Etikett.
- **Klare Fehlermeldungen:** Statt „fehlgeschlagen (-1)“ steht da, was los ist, z. B. „filament_to_bambuddy nicht erreichbar“, „Spoolman nicht erreichbar, Adresse prüfen“, „API-Schlüssel: Recht fehlt“, „abgelehnt, Inventar-Modus prüfen“. Die Zahl dahinter bleibt für die Fehlersuche.
- **Leergewicht einer Spule ändern** geht jetzt auch mit BamBuddy + Spoolman. BamBuddy speichert es dort seit #2908.
- Die Anfrage an filament_to_bambuddy darf 30 s dauern statt 15 s. Der Durchschnittspreis aus den Shop-Angeboten kommt wieder mit.

## Zubehör an der Spule abziehen (Clip, RFID-Halter)

Die Waage kennt das Leergewicht der Spule aus FilaMan, Spoolman oder BamBuddy. Ein Filament-Clip oder ein RFID-Halter an der Spule wiegt zusätzlich ein paar Gramm, und die zieht die Waage auf Wunsch ebenfalls ab.

1. **Weboberfläche → Einstellungen → Zubehör an der Spule:** Bis zu 8 Teile mit Namen und Gewicht eintragen, z. B. „Clip 1“ = 2 g, „Clip 2“ = 5 g, „RFID-Halter 1“ = 3 g. Bis zu **3** davon als **Standard** ankreuzen, dann **Speichern**. Ein leerer Name gibt den Platz frei.
2. **Der Standard** gilt für jede Spule, für die nichts anderes gewählt ist.
3. **Je Spule:** Im Wiegen-Dialog steht oben rechts z. B. `✎ -5 g`. Antippen öffnet die Auswahl: bis zu 3 Teile antippen, dann **OK**. Die Waage merkt sich die Auswahl für diese Spule und zeigt den Dialog mit den neuen Zahlen wieder an.

Abgezogen wird überall, wo aus der Anzeige ein Filamentgewicht wird: Netto auf dem Hauptbildschirm, die Knöpfe im Wiegen-Dialog, automatisches Wiegen, die AMS-Abfrage, die Spulenwahl nach Gewicht und **Leerspule wiegen**. Wird also eine leere Spule mit Clip gewogen, landet nur die Spule als Leergewicht im Backend. Die Brutto-Angabe an FilaMan ist das Gewicht ohne Zubehör, so wie beim Beutel.

Der Abzug ist eine Einstellung der Waage. Er liegt nicht im Backend: Eine zweite Waage oder BamBuddy selbst wissen nichts davon.

## Etikettendrucker TYPONOS PM240 (über die Druckbrücke)

Der PM240 spricht **TSPL**, die Befehlssprache vieler Etikettendrucker, und druckt **nur über klassisches Bluetooth (SPP)**. Das zeigt ein Mitschnitt der Hersteller-App (Labelife, 16.11.2026): Sie öffnet eine RFCOMM-Verbindung und schickt reines TSPL. Seine BLE-Dienste (`ff00` mit `ff02`/`ff04`, `ae00`/`ae01`, `ae3a`/`ae3b`) nehmen einen Auftrag zwar an, drucken aber nichts, mit nRF Connect auf jedem Schreib-Kanal ausprobiert. Der ESP32-S3 der Waage kann kein klassisches Bluetooth. Deshalb steht neben dem Drucker die **Druckbrücke**: ein kleiner ESP32 (das Original mit klassischem Bluetooth, z. B. ESP32-WROOM-32), der Aufträge über das WLAN annimmt und per SPP an den Drucker gibt. Aufbau und Einrichtung der Brücke: [bridge/README.md](../bridge/README.md).

Die Waage baut den Auftrag genau wie die App und schickt ihn per `POST http://<Brücke>/api/print`:

```
SIZE 50.0 mm,30.0 mm
GAP 6.0 mm,0 mm
DIRECTION 0,0
DENSITY 10
CLS
BITMAP 0,0,48,240,0,<48 Bytes x 240 Zeilen, Bit 0 = schwarz>
PRINT 1
```

Der Kopf ist 48 mm breit (384 Punkte bei 203 dpi). Bei 50-mm-Etiketten druckt er die mittleren 48 mm, die Waage schneidet je 1 mm links und rechts ab. Dort liegt ohnehin ihr Rand.

**Einrichten:**

1. Die Druckbrücke einrichten (siehe [bridge/README.md](../bridge/README.md)): ins WLAN bringen, den PM240 suchen und wählen, dort einen Testdruck machen.
2. An der Waage: Einstellungen → Bluetooth → **Drucker** → Modell antippen, bis **PM240 (WLAN-Brücke)** erscheint. Bluetooth muss dafür nicht eingeschaltet sein. Etikett **50 x 30 mm**.
3. In der Weboberfläche → **Drucker**: Modell „TYPONOS PM240 (WLAN-Brücke)“, darunter die **Adresse der Druckbrücke** eintragen (`printbridge.local` oder die IP, wahlweise mit `:Port`), und den **API-Schlüssel**, falls auf der Brücke einer gesetzt ist. Speichern.
4. **Verbindung prüfen**: Die Waage fragt `GET /api/status` der Brücke und zeigt, ob sie erreichbar ist und welcher Drucker gewählt ist.
5. Testdruck, an der Waage oder in der Weboberfläche.
6. Ist der Druck zu groß, zum Beispiel auf dem Dymo 99012: **Druckgröße** (ab v0.10.27) in der Weboberfläche → **Drucker** oder an der Waage auf dem Druckerbildschirm. „Etikett füllen“ = größer → „70 %“ = kleiner; „Normal“ druckt wie auf 50 x 30 mm. Der Druck steht immer in der Mitte. Gilt auch für Etiketten im Layout von filament_to_bambuddy.

Der Eintrag **PM240 (druckt nicht über BLE)** bleibt in der Liste, damit Waagen, die ihn schon gewählt hatten, nicht auf einen anderen Drucker springen. Er druckt auf dem PM240 nichts; der BLE-Weg bleibt für TSPL-Drucker der Phomemo-Klasse PM241/PM245, die über BLE drucken.

**Meldungen der Druckbrücke** auf der Druckkarte:

- „Druckbrücke nicht erreichbar“: Name löst nicht auf oder keine Verbindung. Brücke an? Im selben WLAN? Falls `printbridge.local` nicht klappt, die IP der Brücke eintragen.
- „Druckbrücke: kein Drucker gewählt“: Auf der Seite der Brücke den PM240 suchen und wählen.
- „Druckbrücke: Drucker nicht erreichbar“: Die Brücke kommt nicht an den Drucker. Drucker an? Hält das Handy noch die Verbindung?
- „Druckbrücke: API-Schlüssel falsch“: Den Schlüssel in der Weboberfläche der Waage neu eintragen.
- „Druckbrücke beschäftigt“: Ein anderer Auftrag läuft, gleich noch einmal versuchen.
- „Druckbrücke: andere Rolle eingelegt (…)“: Seit die Waage zuletzt gefragt hat, wurde auf der Brücke eine andere Rolle gewählt. Die Waage hat die Liste neu geholt; einfach noch einmal drucken, dann passt das Etikett zur neuen Rolle.
- „Druckbrücke: Schlüssel darf nicht drucken“: Der eingetragene Schlüssel hat auf der Brücke weder `print` noch `admin`. Auf der Brücke einen Schlüssel mit `print` anlegen und hier eintragen.
- „Druckbrücke: Etikett größer als die eingelegte Rolle“: Die Rolle auf der Brücke wurde geändert, während gedruckt wurde. Noch einmal drucken.
- „Druckbrücke: eingelegte Rolle unbekannt“: Die Brücke nennt keine eingelegte Rolle, die die Waage kennt. Auf der Brücke eine Rolle wählen.

### Rollen (ab Druckbrücke v0.2.0)

Ab v0.2.0 kennt die Druckbrücke **Rollen**: für jede Etikettensorte Breite, Länge, Lücke, Dichte, die Lage auf dem Kopf und wie das Etikett gelesen wird. **Welche Rolle eingelegt ist, wird an der Brücke gewählt** (auf ihrer Seite, oder in der Weboberfläche der Waage, siehe unten). Die Waage fragt vor dem Druck `GET /api/media` (die Antwort gilt eine Minute), legt das Etikett in der Größe der eingelegten Rolle an, so wie man es liest, und schickt es als Bild an `POST /api/print/bitmap?media=<Rolle>`. Drehen, Lücke, Dichte und die Lage auf dem Kopf erledigt die Brücke. Die Einstellungen „Etikett“ und „Druckposition“ der Waage spielen dann keine Rolle und werden ausgeblendet.

| Rolle | Etikett, wie man es liest | Aufbau auf der Waage |
|---|---|---|
| TYPONOS 50 × 30 | 48 × 30 mm (384 × 240 Punkte: die 48 mm, die der Kopf erreicht) | wie bisher: Hersteller, Materialband, Name, vier Zeilen links, QR-Code rechts |
| Dymo 99012 (36 × 89) | quer, 89 × 36 mm (712 × 288 Punkte; die Brücke dreht um 90°) | QR-Code in eigener Spalte rechts (25 mm), daneben Kopf und bis zu fünf Zeilen in größerer Schrift |
| Dymo 99015 (54 × 70) | hoch, 48 × 70 mm (384 × 560 Punkte; der Kopf ist 48 mm breit) | größere Schrift, bis zu sieben Zeilen über die ganze Breite, QR-Code (25 mm) darunter |
| Kassenrolle 50 mm | 48 × 30 mm (384 × 240 Punkte) | wie TYPONOS 50 × 30; die Brücke schiebt danach zum Abreißen vor |
| eigene Rollen | in ihrer Größe, so groß der Speicher erlaubt (rund 330 000 Punkte, z. B. 48 × 100 mm) | ab 300 Punkten in beide Richtungen größere Schrift, ab mehr Fläche als 50 × 30 weitere Zeilen, ab doppelt so breit wie hoch der QR-Code in eigener Spalte |

Weitere Zeilen auf größeren Etiketten, in dieser Reihenfolge, soweit Platz ist und der Server die Angabe hat: Düsen- und Betttemperatur (Spoolman), Nettogewicht des Filaments, Gewicht der leeren Spule, Artikelnummer. Sie machen den QR-Code nie kleiner, als er ohne sie wäre.

**Kassenrolle:** Auf Endlospapier hat ein Etikett keine Länge; die Waage druckt das Spulenetikett dort 30 mm lang, wie auf der TYPONOS-Rolle.

**Eigene Rollen** (andere Breiten, andere Längen, andere Drehung) werden auf der Seite der Brücke angelegt; die Waage übernimmt ihre Größe beim nächsten „Verbindung prüfen“ oder spätestens nach einer Minute.

**In der Weboberfläche → Drucker:** Nach **Verbindung prüfen** steht unter den Feldern der Brücke **Eingelegte Rolle** mit Name und Etikettengröße. Dort kann man auch die eingelegte Rolle wechseln (`POST /api/media/loaded`). Das braucht einen Schlüssel mit dem Recht `admin`; mit einem reinen Druckschlüssel sagt die Seite „Schlüssel darf keine Rolle wählen“. Auf der Waage zeigt die Zeile **Eingelegte Rolle** im Druckerbildschirm den Namen und die Größe; ein Tipp erklärt, wo sie gewechselt wird. Der Testdruck nimmt immer die eingelegte Rolle.

**Ältere Brücke (v0.1.0):** Sie kennt keine Rollen (`GET /api/media` gibt 404, `GET /api/status` hat kein Feld `api`). Die Waage druckt dann wie bisher den TSPL-Auftrag für 50 × 30 mm, Etikett und Druckposition stellt man an der Waage ein.

**Noch nicht am Gerät getestet.** Wenn etwas schiefgeht, bitte das Log schicken, die Zeilen beginnen mit `TSPL:`, `Bridge:`, `Printer:` und `Label:`. Druck verschoben oder leer: Lücke (6 mm) und Dichte (10) sind die Werte der App für die 50 x 30-mm-Rolle. Andere Rollen brauchen eventuell andere Werte.
