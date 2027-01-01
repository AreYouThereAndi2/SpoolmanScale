# Einkaufsliste: Waage und Druckbrücke

[Übersicht](../WERKBANK.md) · [1 Aufbau](1-aufbau.md) · [2 Bedienung](2-bedienung.md) · [3 Wartung](3-wartung.md) · [4 Lochbord](4-lochbord.md) · [Einkaufsliste](einkaufsliste.md)

Links zu Amazon, gesucht am 24.12.2026. **Preis, Bestand, Prime und Lieferumfang vor dem Bestellen auf der Seite prüfen.** Die Mengen sind das, was gebraucht wird, viele Packungen enthalten mehr.

## Waage

| Teil | Gebraucht | Link |
|---|---|---|
| Display WT32-SC01 Plus | 1 | [AliExpress](https://a.aliexpress.com/_Ey1VKfI) |
| Wägezelle 10 kg mit HX711 | 1 | [Set mit 2 Stück](https://www.amazon.de/dp/B0F6SLXY9S) |
| NFC-Leser PN532 V3 | 1 | [Aideepen, 2 Stück](https://www.amazon.de/dp/B0B1QB4347) |
| 3,3-V-Regler AMS1117-3.3 | 1 | [Fasizi, 10 Stück](https://www.amazon.de/dp/B09Z28LTRD) |
| Barcode-Scanner GM861 | 1 | [GM861 im Stahlgehäuse](https://www.amazon.de/dp/B0FPQ3ZK3M) |
| USB-C-Einbaukabel | 1 | [FINEANDENG](https://www.amazon.de/dp/B0H6TSRVQW) |
| Netzteil USB-C, 5 V, mindestens 2 A | 1 | [Aukru 5 V 3 A](https://www.amazon.de/dp/B07RLG6THK) |
| Lautsprecher 8 Ω, 2 W, geschlossen, 20 × 30 mm, Stecker 1,25 mm 2-polig (optional, ab v0.10.19) | 1 | [Waveshare 2030 Typ B](https://www.amazon.de/dp/B0D9B7LQHK) |
| NFC-Aufkleber NTAG215, 25 mm | je Spule 1 | |
| Schrauben | | siehe [BUILDING.md](../BUILDING.md#additional-materials) |

## Druckbrücke mit Statuslicht und Klima

| Teil | Gebraucht | Link |
|---|---|---|
| ESP32, 30 Pins, USB-C | 1 | [ELEGOO, 3 Stück](https://www.amazon.de/dp/B0D8T5XD3P) |
| LED WS2812B | 4 | [Kuman, 100 Stück](https://www.amazon.de/dp/B07B7GVFRG) |
| DHT11 | 1 | |
| Passives Buzzer-Modul mit 3 Stiften (optional, statt Lautsprecher) | 1 | |

Ein anderer ESP32 passt nur, wenn er **30 Pins in derselben Reihenfolge** hat. Kein S3, C3 oder C6, die können kein Bluetooth Classic.

## Lochbord

| Teil | Gebraucht | Link |
|---|---|---|
| Lochbord 50 × 70 mm, einzelne Lötpunkte | 1 | |
| Buchsenleiste 40-polig, 2,54 mm ([geht auch ohne](4-lochbord.md#einfacher-ohne-buchsenleisten-und-ohne-diode)) | 1 | [40 Leisten, halb Stifte, halb Buchsen](https://www.amazon.de/dp/B07CC4V9ZY) |
| JST-XH-Set mit fertig gecrimpten Kabeln | 8 Stecker, 2- bis 4-polig | [elechawk, 2- bis 7-polig](https://www.amazon.de/dp/B0DFD5T8SP) |
| Diode 1N5819 ([geht auch ohne](4-lochbord.md#einfacher-ohne-buchsenleisten-und-ohne-diode)) | 1 | [Sortiment mit 8 Sorten](https://www.amazon.de/dp/B0BN1NKWYZ) |
| Widerstand 330 Ω und, mit Buzzer, 220 Ω. Bei nacktem DHT11 auch 10 kΩ | je 1 | [Sortiment](https://www.amazon.de/dp/B093BWKHTV) |
| Kabel 1,25 mm, 7-polig, für die Debug-Buchse | 1 | [Set MX1.25, 2- bis 10-polig](https://www.amazon.de/dp/B0CL9M349N) |
| Litze 26 AWG, 6 Farben | | [HuLuWa](https://www.amazon.de/dp/B09XWCZ5KC) |
| Schrumpfschlauch | | [Eventronic, 1 bis 12,7 mm](https://www.amazon.de/dp/B0B4JTSYTC) |

- Die Kabel im JST-XH-Set sind nur etwa 13 cm lang. Für längere Wege Litze anlöten. Die Reste taugen als dicke Drähte auf dem Board.
- **MX1.25** ist nicht dasselbe wie JST GH oder SH. Den Stecker vorher mit dem mitgelieferten Kabel des Displays vergleichen.
