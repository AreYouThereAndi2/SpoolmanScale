// ============================================================
//  SpoolmanScale – Localization (i18n)
//  lang.cpp - String table DE / EN
// ============================================================
#include <lvgl.h>
#include "services/tag_write.h"   // the TagWriteResult codes
#include "lang.h"

Lang   g_lang     = LANG_EN;
uint8_t g_date_fmt = 0;  // 0=DD.MM.YYYY  1=YYYY-MM-DD

// Order MUST exactly match the StringID enum in lang.h!
// Format: { "Deutsch", "English" }
const char* const STRINGS[][2] = {

  // Navigation
  { "Abbrechen",        "Cancel" },  // STR_CANCEL
  { "Zurück",           "Back" },  // STR_BACK
  { "Bestätigen",       "Confirm" },  // STR_CONFIRM
  { "Erneut versuchen", "Try again" },  // STR_RETRY
  { "ID neu eingeben",  "Enter new ID" },  // STR_ENTER_NEW_ID

  // Mainscreen Labels
  { "Waage",            "Scale" },  // STR_LBL_SCALE
  { "Letzte Benutzung", "Last used" },  // STR_LBL_LAST_USED
  { "Letzte Trocknung", "Last dried" },  // STR_LBL_LAST_DRIED
  { "Temperatur",       "Temperature" },  // STR_LBL_TEMP
  { "Hersteller",       "Vendor" },  // STR_LBL_VENDOR

  // Mainscreen Status
  { "Spule an Reader halten...",    "Hold spool near reader..." },  // STR_WAIT_SCAN
  { "NFC Tag erkannt",              "NFC tag detected" },  // STR_TAG_FOUND
  { "Kein WLAN",                    "No WiFi" },  // STR_NO_WIFI
  { "Warte...",                     "Please wait..." },  // STR_WAIT
  { "Warte auf Scan...",            "Waiting for scan..." },  // STR_WAIT_SCAN_SM
  { "unbekannt",                    "unknown" },  // STR_UNKNOWN
  { "heute",                        "today" },  // STR_TODAY
  { "gestern",                      "yesterday" },  // STR_YESTERDAY
  { "vor %d Tagen",                 "%d days ago" },  // STR_DAYS_AGO
  { "Fehler beim Speichern",        "Error saving" },  // STR_ERR_SAVE
  { "Nicht in Spoolman",            "Not in Spoolman" },  // STR_NOT_IN_SPOOLMAN
  { "Archiviert",                   "Archived" },  // STR_ARCHIVED
  { "Lese Tag...",                  "Reading tag..." },  // STR_READING_TAG
  { "Durchsuche Inventar...", "Searching inventory..." },  // STR_SEARCHING_INVENTORY
  { "Durchsuche Inventar... %u KB", "Searching inventory... %u KB" },  // STR_SEARCHING_INVENTORY_KB

  // Mainscreen Buttons
  { "Gewicht updaten", "Update Weight" },  // STR_BTN_WEIGHT
  { "Gewicht gespeichert: %.0f g",
    "Weight saved: %.0f g" },  // STR_WEIGHT_SAVED_OK
  { "Keine Spule: Tag auflegen oder scannen",
    "No spool: place the tag or scan" },  // STR_WEIGHT_NO_SPOOL
  { "Nicht gespeichert (HTTP %d)",
    "Not saved (HTTP %d)" },  // STR_WEIGHT_SAVE_FAIL
  { "Heute getrocknet", "Dried today" },  // STR_BTN_DRIED
  { "Spule verknüpfen", "Link Spool" },  // STR_BTN_LINK

  // Welcome Screen

  // WiFi Setup
  { "WLAN einrichten",          "WiFi setup" },  // STR_WIFI_TITLE
  { "Netzwerke suchen...",      "Scanning networks..." },  // STR_WIFI_SCAN
  { "Keine Netzwerke gefunden", "No networks found" },  // STR_WIFI_NO_NET
  { "WLAN-Passwort",            "WiFi password" },  // STR_WIFI_PASS_TITLE
  { "Passwort für: %s",         "Password for: %s" },  // STR_WIFI_PASS_HINT
  { "Passwort...",              "Password..." },  // STR_WIFI_PASS_PLACEHOLDER
  { "Verbinde mit %s...",       "Connecting to %s..." },  // STR_WIFI_CONNECTING
  { "Verbunden!",               "Connected!" },  // STR_WIFI_SUCCESS

  // Settings
  { "Einstellungen",               "Settings" },  // STR_SETTINGS_TITLE
  { "Verbindung",                  "Connection" },  // STR_TILE_CONNECTION
  { "WLAN, Bluetooth & Server",    "WiFi, Bluetooth & server" },  // STR_TILE_CONN_SUB
  { "Waage",                       "Scale" },  // STR_TILE_SCALE
  { "Kalibrieren | Beutel | Mehr", "Calibrate | Bag | More" },  // STR_TILE_SCALE_SUB
  { "Display",                     "Display" },  // STR_TILE_DISPLAY
  { "Helligkeit & Timeout",        "Brightness & Timeout" },  // STR_TILE_DISPLAY_SUB
  { "System",                      "System" },  // STR_TILE_SYSTEM
  { "Sprache | Update | Info", "Language | Update | Info" },  // STR_TILE_SYSTEM_SUB

  // Connection
  { "WLAN-Einstellungen", "WiFi settings" },  // STR_BTN_WIFI_SETTINGS
  { "Nicht konfiguriert", "Not configured" },  // STR_BTN_WIFI_NONE
  { "WLAN-Status",        "WiFi status" },  // STR_BTN_WIFI_STATUS
  { "Nicht verbunden",    "Not connected" },  // STR_BTN_WIFI_STATUS_SUB
  { "Server, OTA, Logs",  "Server, OTA, logs" },  // STR_BTN_WEB_SUB
  { "Webserver",          "Web server" },  // STR_WEB_SERVER
  { "Wartung",            "Maintenance" },  // STR_WEB_MAINT
  { "Einstellungen",      "Settings" },  // STR_WEB_CONFIG
  { "Aus: Port 80 antwortet nicht.",
    "Off: nothing answers on port 80." },  // STR_WEB_SERVER_HINT
  { "Schaltet die Weboberfläche im Netz an und aus. Ausgeschaltet antwortet Port 80 nicht mehr - außer FilaMan hat ein Geräte-Token hinterlegt, dann bleibt allein dessen Tag-Auslöser erreichbar.",
    "Turns the web interface on and off across the network. Switched off, port 80 stops answering - unless FilaMan holds a device token, in which case only its tag trigger stays reachable." },  // STR_WEB_SERVER_INFO
  { "Liefert Firmware-Upload, Logs, Neustart und das Tag-Schreiben. Standardmäßig aus: schreibt Firmware und NFC-Tags, ohne Passwort.",
    "Serves firmware upload, logs, restart and tag writing. Off by default: these write firmware and NFC tags, with no password." },  // STR_WEB_MAINT_HINT
  { "Firmware, Logs, Tags, Neustart",
    "Firmware, logs, tags, restart" },  // STR_WEB_MAINT_SUB
  { "Liefert Listenlimits, Trocknung, Anzeige und die Backend-Zugangsdaten. Standardmäßig aus: ändert Einstellungen ohne Passwort.",
    "Serves list limits, drying, display and the backend credentials. Off by default: changes settings with no password." },  // STR_WEB_CONFIG_HINT
  { "Listenlimits, Trocknung, Anzeige",
    "List limits, drying, display" },  // STR_WEB_CONFIG_SUB

  // Scale
  { "Waage",         "Scale" },  // STR_SCALE_TITLE
  { "Kalibrierung",  "Calibration" },  // STR_BTN_CALIBRATE
  { "Beutelgewicht", "Bag weight" },  // STR_BTN_BAGWEIGHT

  // Calibration
  { "Kalibrierung",             "Calibration" },  // STR_CAL_TITLE
  { "Faktor: --",               "Factor: --" },  // STR_CAL_FACTOR
  { "Faktor: %.4f",             "Factor: %.4f" },  // STR_CAL_OK
  { "Fehler: Gewicht = 0",      "Error: weight = 0" },  // STR_CAL_ZERO_ERR
  { LV_SYMBOL_OK "  Berechnen", LV_SYMBOL_OK "  Calculate" },  // STR_BTN_CALCULATE

  // Bag weight
  { "Vakuumbeutel inkl. Silikagelpack (in Gramm)",
    "Vacuum bag incl. silica gel pack (in grams)" },  // STR_BAG_DESC
  { "%.1fg gespeichert", "%.1fg saved" },  // STR_BAG_SAVED
  { "Ungültiger Wert",   "Invalid value" },  // STR_BAG_INVALID

  // Display
  { "Display", "Display" },  // STR_DISPLAY_TITLE
  { LV_SYMBOL_IMAGE "  Helligkeit: links dunkler, rechts heller",
    LV_SYMBOL_IMAGE "  Brightness: left darker, right brighter" },  // STR_BRIGHT_LABEL
  { LV_SYMBOL_EYE_OPEN "  Dimmen nach (Min.)",
    LV_SYMBOL_EYE_OPEN "  Dim after (min.)" },  // STR_DIM_LABEL
  { LV_SYMBOL_POWER "  Tiefschlaf nach (Min.)",
    LV_SYMBOL_POWER "  Deep sleep after (min.)" },  // STR_SLEEP_LABEL

  // System
  { "System", "System" },  // STR_SYSTEM_TITLE
  { "Deutsch / English", "Deutsch / English" },  // STR_BTN_LANG_SUB
  { "Firmware Update", "Firmware Update" },  // STR_BTN_FW_UPDATE
  { "Browser oder GitHub", "Browser or GitHub" },  // STR_BTN_FW_SUB
  { "Info & Unterstützung", "Info & Support" },  // STR_BTN_INFO
  { "Anleitung - Ko-fi - GitHub - Discord - MakerWorld", "Manual - Ko-fi - GitHub - Discord - MakerWorld" },  // STR_BTN_INFO_SUB

  // Language screen
  { "Sprache / Language", "Sprache / Language" },  // STR_LANG_TITLE
  { "Gerät startet nach Auswahl neu.",
    "Device will reboot after selection." },  // STR_LANG_HINT
  { "Datum / Date format:", "Datum / Date format:" },  // STR_DATE_FMT_LABEL

  // OTA
  { "Firmware Update", "Firmware Update" },  // STR_OTA_TITLE
  { "Upload via Webbrowser", "Upload via web browser" },  // STR_OTA_BROWSER
  { ".bin vom PC + SD-Logging", "Upload from PC + SD logging" },  // STR_OTA_BROWSER_SUB
  { "Update via GitHub", "Update via GitHub" },  // STR_OTA_GITHUB
  { "Direkt-Update aus GitHub Releases", "Direct update from GitHub Releases" },  // STR_OTA_GITHUB_SUB
  { "Browser Update", "Browser Update" },  // STR_OTA_BROWSER_TITLE
  { LV_SYMBOL_WARNING "  Kein WiFi\nBitte zuerst WiFi einrichten.",
    LV_SYMBOL_WARNING "  No WiFi\nPlease set up WiFi first." },  // STR_OTA_NO_WIFI
  { "Browser öffnen und aufrufen:",
    "Open browser and go to:" },  // STR_OTA_OPEN_BROWSER
  { "Datei auswählen: SpoolmanScale vX.Y.Z.bin",
    "Select file: SpoolmanScale vX.Y.Z.bin" },  // STR_OTA_FILE_HINT
  { LV_SYMBOL_WIFI "  Warte auf Upload...",
    LV_SYMBOL_WIFI "  Waiting for upload..." },  // STR_OTA_WAITING
  { LV_SYMBOL_DOWNLOAD "  Lade hoch...",
    LV_SYMBOL_DOWNLOAD "  Uploading..." },  // STR_OTA_UPLOADING
  { LV_SYMBOL_OK "  Update OK! Starte neu...",
    LV_SYMBOL_OK "  Update OK! Restarting..." },  // STR_OTA_SUCCESS
  { LV_SYMBOL_WARNING "  Update fehlgeschlagen",
    LV_SYMBOL_WARNING "  Update failed" },  // STR_OTA_FAIL
  { LV_SYMBOL_CLOSE "  Server stoppen",
    LV_SYMBOL_CLOSE "  Stop server" },  // STR_BTN_STOP_SERVER
  { "Aktuell: %s", "Current: %s" },  // STR_OTA_CURRENT

  // Info Screen
  { "SpoolmanScale  %s", "SpoolmanScale  %s" },  // STR_INFO_VERSION
  { "Tippe einen Button um den QR-Code anzuzeigen.",
    "Tap a button to show the QR code." },  // STR_INFO_HINT

  // QR Popups
  { "Projekt gefällt dir? Kauf mir einen Kaffee!",
    "Support this project!" },  // STR_QR_KOFI_DESC
  { "Quellcode, Releases & Dokumentation",
    "Source code, releases & docs" },  // STR_QR_GITHUB_DESC
  { "Community, Fragen & Support",
    "Community, questions & support" },  // STR_QR_DISCORD_DESC
  { "3D-Modelle & Designs auf MakerWorld",
    "3D models & designs on MakerWorld" },  // STR_QR_MAKER_DESC

  // Weight popup
  { "Heute getrocknet\nspeichern?", "Save dried\ntoday?" },  // STR_POPUP_DRIED_Q
  { "Gewicht in\nSpoolman updaten?", "Update weight\nin Spoolman?" },  // STR_POPUP_WEIGHT_Q
  { "Leergewicht\nmessen / eingeben", "Empty spool weight\nweigh / type in" },  // STR_BTN_EMPTY_SPOOL
  { "Ja, bestätigen",                 "Yes, confirm" },  // STR_BTN_CONFIRMED

  // Spool weight sub-popup
  { "Spulengewicht: %.0f g speichern als...",
    "Save spool weight: %.0f g as..." },  // STR_SPOOL_WEIGHT_TITLE
  { "Diese Spule\n(spool_weight)", "This spool\n(spool_weight)" },  // STR_BTN_THIS_SPOOL
  { "Dieses Filament\n(spool_weight)", "This filament\n(spool_weight)" },  // STR_BTN_THIS_FILAMENT
  { "Hersteller\n(empty_spool_weight)", "Vendor\n(empty_spool_weight)" },  // STR_BTN_THIS_VENDOR

  // Link Flow
  { "Bambu-Spule verknüpfen", "Link Bambu spool" },  // STR_LINK_BAMBU_TITLE
  { "Unbekannte Spule",       "Unknown spool" },  // STR_LINK_NTAG_TITLE
  { "Spool-ID eingeben",      "Enter Spool-ID" },  // STR_BTN_ENTER_ID
  { "Aus Liste wählen",       "Choose from list" },  // STR_BTN_FROM_LIST
  { "Spoolman Spool-ID",      "Spoolman Spool-ID" },  // STR_LINK_ID_TITLE
  { "Prüfe...",               "Checking..." },  // STR_LINK_CHECKING
  { "ID nicht gefunden",      "ID not found" },  // STR_LINK_ID_NOT_FOUND
  { "HTTP Fehler %d",         "HTTP Error %d" },  // STR_LINK_HTTP_ERR
  { "JSON Fehler",            "JSON error" },  // STR_LINK_JSON_ERR
  { "Kein WLAN",              "No WiFi" },  // STR_LINK_NO_WIFI
  { LV_SYMBOL_WARNING "  Spule bereits verknüpft",
    LV_SYMBOL_WARNING "  Tag already assigned!" },  // STR_WARN_A_TITLE
  { LV_SYMBOL_WARNING "  Trotzdem verknüpfen",
    LV_SYMBOL_WARNING "  Link anyway" },  // STR_BTN_OVERWRITE
  { "Hersteller wählen  (%d Spulen)", "Choose vendor  (%d spools)" },  // STR_VENDOR_TITLE
  { "Material wählen",                "Choose material" },  // STR_MAT_TITLE
  { "Keine Spulen ohne Tag\nin Spoolman gefunden.",
    "No unlinked spools\nfound in Spoolman." },  // STR_NO_VENDORS
  { "Keine Materialien gefunden.", "No materials found." },  // STR_NO_MATERIALS
  { "Keine passenden Spulen.\nBitte per ID verlinken.", "No matching spools.\nPlease link via ID." },  // STR_NO_SPOOLS
  { "Verknüpfen?", "Link this spool?" },  // STR_CONFIRM_LINK
  { LV_SYMBOL_OK "  Verknüpfen", LV_SYMBOL_OK "  Link" },  // STR_LINK_OK

  // Tare
  { LV_SYMBOL_OK "  Tare gesetzt!", LV_SYMBOL_OK "  Tare set!" },  // STR_TARE_OK
  { LV_SYMBOL_WARNING "  Waage nicht bereit",
    LV_SYMBOL_WARNING "  Scale not ready" },  // STR_TARE_NOT_READY
  { "API Fehler", "API Error" },  // STR_API_ERROR

  // Reboot popup
  { "Neustart erforderlich", "Restart required" },  // STR_REBOOT_TITLE
  { "Einstellung wird nach\ndem Neustart aktiv.",
    "Setting takes effect\nafter restart." },  // STR_REBOOT_MSG
  { LV_SYMBOL_REFRESH "  Jetzt neu starten",
    LV_SYMBOL_REFRESH "  Restart now" },  // STR_REBOOT_BTN

  // WiFi connecting result
  { LV_SYMBOL_WARNING "  Verbindung fehlgeschlagen.\nSSID: %s",
    LV_SYMBOL_WARNING "  Connection failed.\nSSID: %s" },  // STR_WIFI_CONN_FAILED

  // WiFi quality
  { "Ausgezeichnet", "Excellent" },  // STR_WIFI_QUAL_EXCELLENT
  { "Gut",           "Good" },  // STR_WIFI_QUAL_GOOD
  { "Mittel",        "Medium" },  // STR_WIFI_QUAL_MEDIUM
  { "Schwach",       "Weak" },  // STR_WIFI_QUAL_WEAK
  { "Verbunden",     "Connected" },  // STR_WIFI_STATUS_CONNECTED
  { "Getrennt",      "Disconnected" },  // STR_WIFI_STATUS_DISCONNECTED

  // Numpad buttons
  { LV_SYMBOL_OK "  Speichern", LV_SYMBOL_OK "  Save" },  // STR_BTN_SAVE

  // Spool list title
  { "Alle", "All" },  // STR_SPOOLS_ALL

  // Settings calibration sub
  { "Faktor: %.2f", "Factor: %.2f" },  // STR_CAL_FACTOR_SHORT

  // Archive confirm
  { "Spule wirklich\narchivieren?", "Really archive\nthis spool?" },  // STR_ARCHIVE_CONFIRM

  // Weight popup archive button
  { LV_SYMBOL_CLOSE " leer / Archivieren\nremaining=0",
    LV_SYMBOL_CLOSE " empty / Archive\nremaining=0" },  // STR_BTN_ARCHIVE_EMPTY

  // Welcome language select screen
  { "Sprache und Zeitzone", "Language and time zone" },  // STR_WELCOME_LANG_TITLE
  { "Beides lässt sich später in den Einstellungen ändern.\nWeiter startet das Gerät einmal neu.",
    "Both can be changed later in Settings.\nNext restarts the device once." },  // STR_WELCOME_LANG_HINT

  // WiFi scan count
  { "%d Netzwerke gefunden", "%d networks found" },  // STR_WIFI_NETWORKS_FOUND

  // Bag weight current label
  { "Aktuell: %.0f g", "Current: %.0f g" },  // STR_BAG_CURRENT

  // Warn popup A fields
  { "Spule #%d  |  %s %s\nAkt. Tag: %s",
    "Spool #%d  |  %s %s\nCur. tag: %s" },  // STR_WARN_A_SPOOL_INFO
  { "Spule #%d\nAkt. Tag: %s",
    "Spool #%d\nCur. tag: %s" },  // STR_WARN_A_SPOOL_SHORT

  // Link entry context
  { "%s | nicht in Spoolman", "%s | not in Spoolman" },  // STR_LINK_CTX_NOT_IN_SM

  // Weight popup buttons (with snprintf)
  { LV_SYMBOL_OK " Ohne Beutel\n%.0fg",
    LV_SYMBOL_OK " No bag\n%.0fg" },  // STR_BTN_NO_BAG_VAL
  { LV_SYMBOL_OK " Mit Beutel\n%.0fg - %.0fg",
    LV_SYMBOL_OK " With bag\n%.0fg - %.0fg" },  // STR_BTN_WITH_BAG_VAL
  { LV_SYMBOL_PLUS " Neue Spule\n%.0fg netto",
    LV_SYMBOL_PLUS " New spool\n%.0fg net" },  // STR_BTN_NEW_SPOOL_VAL

  // First boot welcome screen
  { "Willkommen!",
    "Welcome!" },  // STR_FIRSTBOOT_TITLE
  { "Deine SpoolmanScale ist fast bereit.",
    "Your SpoolmanScale is almost ready." },  // STR_FIRSTBOOT_SUB
  // Both backends are named here because this screen appears before the user
  // has chosen one. It must therefore not go through backendText().
  { "In wenigen Schritten richten wir\nWLAN, Server und die Waage ein.",
    "In a few steps we will set up\nWiFi, the server and the scale." },  // STR_FIRSTBOOT_HINT
  { LV_SYMBOL_RIGHT "  Los geht's",
    LV_SYMBOL_RIGHT "  Get started" },  // STR_FIRSTBOOT_BTN

  // Extra fields screen
  { "Spoolman Extra-Felder",
    "Spoolman Extra Fields" },  // STR_EXTRA_FIELDS_TITLE
  { "Prüfen...",
    "Checking..." },  // STR_EXTRA_FIELDS_CHECKING
  { LV_SYMBOL_OK "  Vorhanden: %s",
    LV_SYMBOL_OK "  Present: %s" },  // STR_EXTRA_FIELDS_ALL_OK
  { LV_SYMBOL_WARNING "  Fehlende Felder: %s",
    LV_SYMBOL_WARNING "  Missing fields: %s" },  // STR_EXTRA_FIELDS_MISSING
  { "Lege Felder an...",
    "Creating fields..." },  // STR_EXTRA_FIELDS_CREATING
  { LV_SYMBOL_WARNING "  Fehler beim Anlegen: %s",
    LV_SYMBOL_WARNING "  Error creating: %s" },  // STR_EXTRA_FIELDS_CREATE_FAIL
  { LV_SYMBOL_WARNING "  Kein WiFi",
    LV_SYMBOL_WARNING "  No WiFi" },  // STR_EXTRA_FIELDS_NO_WIFI
  { LV_SYMBOL_WARNING "  Kein Spoolman konfiguriert",
    LV_SYMBOL_WARNING "  No Spoolman configured" },  // STR_EXTRA_FIELDS_NO_SPOOLMAN

  // Calibration reminder screen
  { "Waage kalibrieren",
    "Calibrate scale" },  // STR_CAL_REMINDER_TITLE
  { "Für genaue Messungen muss die Waage\nkalibriert werden.\n\nLege ein bekanntes Gewicht auf\nund gehe zu Einstellungen > Waage\n> Kalibrierung.\n\nDies kann auch später gemacht werden.",
    "For accurate measurements the scale\nneeds to be calibrated.\n\nPlace a known weight on the scale\nand go to Settings > Scale > Calibration.\n\nYou can also do this later." },  // STR_CAL_REMINDER_MSG
  { "Verstanden",
    "Got it!" },  // STR_CAL_REMINDER_LATER
  { LV_SYMBOL_EDIT "  Jetzt kalibrieren",
    LV_SYMBOL_EDIT "  Calibrate now" },  // STR_CAL_REMINDER_NOW

  // Calibration TARE hint
  { "Erst TARE ohne Gewicht, dann Gewicht auflegen und berechnen.",
    "First TARE with nothing on the pad, then place the weight and calculate." },  // STR_CAL_TARE_HINT

  // Extra fields test button

  // Spoolman IP validation
  { "Verbindung wird geprüft...",
    "Testing connection..." },  // STR_SPOOLMAN_TESTING
  { LV_SYMBOL_WARNING "  Spoolman nicht erreichbar",
    LV_SYMBOL_WARNING "  Spoolman not reachable" },  // STR_SPOOLMAN_FAIL

  // More info filament screen
  { "Mehr Info",
    "More info" },  // STR_BTN_MORE_INFO

  // GitHub OTA check screen
  { "GitHub Update",
    "GitHub Update" },  // STR_GH_OTA_TITLE
  { "Auf Updates prüfen",
    "Check for Updates" },  // STR_GH_OTA_CHECK_BTN
  { "Prüfen...",
    "Checking..." },  // STR_GH_OTA_CHECKING
  { "Kein WLAN - bitte zuerst verbinden",
    "No WiFi - please connect first" },  // STR_GH_OTA_NO_WIFI
  { "Bereits aktuell",
    "Already up to date" },  // STR_GH_OTA_UP_TO_DATE
  { "Update verfügbar: %s",
    "Update available: %s" },  // STR_GH_OTA_UPDATE_AVAIL
  { "Jetzt installieren",
    "Install Now" },  // STR_GH_OTA_UPDATE_BTN
  { "Installiere... bitte warten",
    "Installing... please wait" },  // STR_GH_OTA_FLASHING
  { "Update erfolgreich - startet neu...",
    "Update successful - restarting..." },  // STR_GH_OTA_FLASH_OK
  { "Update fehlgeschlagen",
    "Update failed" },  // STR_GH_OTA_FLASH_FAIL
  { "Installiert: %s",
    "Installed: %s" },  // STR_GH_OTA_INSTALLED
  { "Neueste: %s",
    "Latest: %s" },  // STR_GH_OTA_LATEST
  { "Pre-release",
    "Pre-release" },  // STR_GH_OTA_PRERELEASE
  { "Autom. Suche",
    "Auto check" },  // STR_GH_OTA_AUTOCHECK
  { "Ältere Version verfügbar: %s",
    "Older release available: %s" },  // STR_GH_OTA_OLDER
  { "Zurückstufen",
    "Downgrade" },  // STR_GH_OTA_DOWNGRADE_BTN
  { "Auf %s zurückstufen?\nDiese Version ist älter als die installierte.",
    "Downgrade to %s?\nThis release is older than the installed one." },  // STR_GH_OTA_DOWNGRADE_ASK

  { "Last Used Modus",
    "Last Used Mode" },  // STR_BTN_LASTUSED_MODE
  { "OpenSpoolMan oder SpoolmanScale",
    "OpenSpoolMan or SpoolmanScale" },  // STR_BTN_LASTUSED_MODE_SUB
  { "Last Used Modus",
    "Last Used Mode" },  // STR_LASTUSED_TITLE
  { "OpenSpoolMan",
    "OpenSpoolMan" },  // STR_LASTUSED_OPT_OSM
  { "Zuletzt gewogen",
    "Last Weighed" },  // STR_LASTUSED_OPT_WEIGHED
  { "Wird die Nutzung deines Filaments in Spoolman genau getrackt, z.B. automatisch durch OpenSpoolMan beim Bambu Lab Drucker, dann wird auf dem Hauptscreen das Datum der letzten Benutzung aus Spoolman angezeigt.",
    "If your filament usage is tracked in Spoolman, e.g. automatically via OpenSpoolMan with a Bambu Lab printer, the main screen will show the date of the last use from Spoolman." },  // STR_LASTUSED_DESC_OSM
  { "Wird das 'Last Used' Feld in Spoolman nicht aktiv von dir genutzt, dann benutzt SpoolmanScale dieses Feld, um das Datum des letzten Gewichtsupdates zu speichern. Der Hauptscreen zeigt dann 'Zuletzt gewogen' statt 'Zuletzt benutzt'.",
    "If you don't actively use the 'Last Used' field in Spoolman, SpoolmanScale will use it to store the date of the last weight update. The main screen will then show 'Last Weighed' instead of 'Last Used'." },  // STR_LASTUSED_DESC_WEIGHED
  // FilaMan keeps both values itself, so the wording differs from Spoolman:
  // nothing is written, the scale only picks which source it reads.
  { "FilaMan",
    "FilaMan" },  // STR_LASTUSED_OPT_FILAMAN
  { "FilaMan pflegt 'Zuletzt benutzt' selbst und trägt dort echten Druckverbrauch ein, z.B. über seine Druckeranbindung. Solange noch kein Druck erfasst wurde, zeigt der Hauptscreen ersatzweise die letzte Wägung an.",
    "FilaMan maintains 'Last Used' itself and records real print consumption there, e.g. through its printer integration. Until a print has been recorded, the main screen falls back to the last weighing." },  // STR_LASTUSED_DESC_FILAMAN_USED
  { "FilaMan protokolliert jede Wägung mit Zeitstempel, auch die von dieser Waage. Der Hauptscreen zeigt dann 'Zuletzt gewogen' und damit, wann du die Spule zuletzt in der Hand hattest. Es wird nichts zusätzlich gespeichert.",
    "FilaMan logs every weighing with a timestamp, including the ones from this scale. The main screen then shows 'Last Weighed', i.e. when you last handled the spool. Nothing extra is stored." },  // STR_LASTUSED_DESC_FILAMAN_WEIGHED
  { "Druckverbrauch oder Wägung",
    "Print usage or weighing" },  // STR_BTN_LASTUSED_MODE_SUB_FM
  // BamBuddy keeps both dates itself: last_used is stamped when a print
  // consumes the spool, last_weighed_at when a weight is written. Neither is
  // ours to fill, so unlike Spoolman nothing is repurposed here.
  { "BamBuddy",
    "BamBuddy" },  // STR_LASTUSED_OPT_BAMBUDDY
  { "BamBuddy trägt 'Zuletzt benutzt' selbst ein, wenn ein Druck von dieser Spule verbraucht. Solange kein Druck erfasst wurde, zeigt der Hauptscreen ersatzweise die letzte Wägung an.",
    "BamBuddy fills 'last used' itself when a print consumes this spool. Until a print has been recorded, the main screen falls back to the last weighing." },  // STR_LASTUSED_DESC_BAMBUDDY_USED
  { "BamBuddy stempelt jede Wägung mit Zeitstempel, auch die von dieser Waage. Der Hauptscreen zeigt dann 'Zuletzt gewogen'. Nur das BamBuddy-Inventar führt dieses Feld - mit einem Spoolman-Server dahinter bleibt es leer.",
    "BamBuddy stamps every weighing, including the ones from this scale. The main screen then shows 'last weighed'. Only the BamBuddy inventory keeps this field - with a Spoolman server behind it, it stays empty." },  // STR_LASTUSED_DESC_BAMBUDDY_WEIGHED
  { "Druckverbrauch oder Wägung",
    "Print usage or weighing" },  // STR_BTN_LASTUSED_MODE_SUB_BB
  // BamBuddy's own inventory stores consumption and derives the rest, so it
  // cannot hold more filament than the label promises. Asked before writing
  // rather than letting the value snap back on the next scan.
  { "Mehr als das Etikett",
    "More than the label" },  // STR_BB_CAP_TITLE
  { "Gemessen: %.0f g. Das Etikett sagt %.0f g. Mehr, als das Etikett hergibt, lässt sich nicht speichern - der Rest stünde danach wieder auf voll.",
    "Measured: %.0f g. The label says %.0f g. No more than the label allows can be stored, so the remainder would read as full again." },  // STR_BB_CAP_BODY
  { "Etikett auf %.0f g anheben",
    "Raise label to %.0f g" },  // STR_BB_CAP_RAISE
  { "Etikett behalten",
    "Keep the label" },  // STR_BB_CAP_KEEP
  { "Trocknungsdatum",
    "Drying date" },  // STR_BB_DRIED_TITLE
  { "Nicht speichern",
    "Do not store" },  // STR_BB_DRIED_OFF
  { "Das Datum bleibt leer",
    "The date stays empty" },  // STR_BB_DRIED_OFF_SUB
  { "Spoolman hinter BamBuddy",
    "Spoolman behind BamBuddy" },  // STR_BB_DRIED_SPOOLMAN
  { "In extra.last_dried auf dem Spoolman-Server",
    "Into extra.last_dried on the Spoolman server" },  // STR_BB_DRIED_SPOOLMAN_SUB
  { "Nur wenn BamBuddy auf einen Spoolman-Server zeigt",
    "Only when BamBuddy points at a Spoolman server" },  // STR_BB_DRIED_SPOOLMAN_NA
  { "Ins Notizfeld",
    "Into the note field" },  // STR_BB_DRIED_NOTE
  { "Als [last_dried:JJJJ-MM-TT] in der Notiz",
    "As [last_dried:YYYY-MM-DD] in the note" },  // STR_BB_DRIED_NOTE_SUB
  { "BamBuddy hat kein Feld für ein Trocknungsdatum. Das Notizfeld geht immer und behält den übrigen Text. Der andere Weg schreibt in last_dried auf dem Spoolman-Server hinter BamBuddy.",
    "BamBuddy has no field for a drying date. The note field always works and keeps the rest of the text. The other route writes into last_dried on the Spoolman server behind BamBuddy." },  // STR_BB_DRIED_INFO
  // Short forms for the connection test line, which has room for about 34
  // characters. The "Inventar:" prefix is what says this names the data
  // source and not the backend - bare "Spoolman" always means the native one.
  { "Inventar: BamBuddy",
    "Inventory: BamBuddy" },  // STR_BB_INV_OWN
  { "Inventar: Spoolman",
    "Inventory: Spoolman" },  // STR_BB_INV_SPOOLMAN
  // Label above the database name on the backend screen. Same word as the
  // short form above, so the two places do not invent two vocabularies.
  { "Inventar",
    "Inventory" },  // STR_BACKEND_INVENTORY

  // AMS view. The unit names are built here rather than taken from the
  // server: both backends generate their own "AMS A" style labels, and a
  // generated English label would land on the screen untranslated.
  { "AMS-Status",
    "AMS status" },  // STR_AMSV_TITLE
  { "AMS ansehen",
    "Show the AMS" },  // STR_AMSV_BTN
  { "Fächer des Druckers",
    "The printer's bays" },  // STR_AMSV_BTN_SUB
  { "Neu laden",
    "Reload" },  // STR_AMSV_RELOAD
  { "AMS wird gelesen...",
    "Reading the AMS..." },  // STR_AMSV_LOADING
  { "AMS %d",
    "AMS %d" },  // STR_AMSV_UNIT
  { "AMS HT %d",
    "AMS HT %d" },  // STR_AMSV_UNIT_HT
  { "Extern",
    "External" },  // STR_AMSV_UNIT_EXT
  { "Leer",
    "Empty" },  // STR_AMSV_EMPTY
  { "%d%%",
    "%d%%" },  // STR_AMSV_HUM_PCT
  { "Stufe %d",
    "Step %d" },  // STR_AMSV_HUM_LEVEL
  // Says why the bays are still there. FilaMan keeps the assignment in its
  // database but temperature and humidity are live MQTT readings, so an
  // unreachable printer shows full bays with no climate - which looks like a
  // fault in the scale unless the line explains it.
  { "offline, letzter Stand",
    "offline, last known state" },  // STR_AMSV_OFFLINE
  // Not the same as offline: the server has simply never heard from its
  // driver. Saying "offline" there blames the printer for the server.
  { "Status unbekannt",
    "state unknown" },  // STR_AMSV_UNKNOWN
  { "Kein AMS gemeldet",
    "No AMS reported" },  // STR_AMSV_NO_AMS
  { "Kein Drucker gefunden",
    "No printer found" },  // STR_AMSV_NO_PRINTER
  { "Server antwortet %d",
    "The server answers %d" },  // STR_AMSV_ERR_HTTP
  { "Kein Netz",
    "No network" },  // STR_AMSV_ERR_NET
  { "Zu wenig Speicher für alle Fächer",
    "Not enough memory for every bay" },  // STR_AMSV_ERR_FULL
  { "Trocknet %d °C, %d min",
    "Drying %d °C, %d min" },  // STR_AMSV_DRYING_TIME
  { "Trocknet %d °C",
    "Drying %d °C" },  // STR_AMSV_DRYING_TEMP
  { "druckt %d%%",
    "printing %d%%" },  // STR_AMSV_JOB
  // The printer's own states, in words. Bambu keeps the last job and its
  // 100 % on the wire after a print until the next one starts, so the
  // percentage alone would read "printing 100%" for days.
  { "pausiert bei %d%%",
    "paused at %d%%" },  // STR_AMSV_JOB_PAUSED
  { "Druck fertig",
    "print finished" },  // STR_AMSV_STATE_FINISH
  { "Druck abgebrochen",
    "print failed" },  // STR_AMSV_STATE_FAILED
  { "bereit",
    "idle" },  // STR_AMSV_STATE_IDLE
  { "bereitet vor",
    "preparing" },  // STR_AMSV_STATE_PREPARE
  // Which of several printers is on screen. Same in both languages, but
  // it goes through T() so a language that numbers differently can change it.
  { "%d/%d",
    "%d/%d" },  // STR_AMSV_PRN_OF
  { "%s -> in welches Fach?",
    "%s -> into which bay?" },  // STR_AMSV_PICK_HEAD
  { "%s: einlegen oder Fach antippen",
    "%s: put it in or tap a bay" },  // STR_AMSV_PICK_HEAD_AUTO
  { "%s erkannt. Die Spule ist zugeordnet.",
    "%s was filled. The spool is assigned." },  // STR_AMSV_AUTO_DONE
  { "Spule ist zugeordnet",
    "The spool is assigned" },  // STR_AMSV_ASSIGNED
  { "Spule umgezogen",
    "The spool moved" },  // STR_AMSV_MOVED
  { "Zuordnung fehlgeschlagen",
    "Assignment failed" },  // STR_AMSV_ASSIGN_FAIL
  { "Nach dem Wiegen ins AMS",
    "Into the AMS after weighing" },  // STR_BBAMS_ASK
  { "Beim Abheben nach dem Fach fragen",
    "Ask for the bay on removal" },  // STR_BBAMS_ASK_SUB
  { "An: nach dem Wiegen einer bekannten Spule fragt die Waage beim Abheben, in welches AMS-Fach sie geht, und trägt das in BamBuddy ein.\n\nBamBuddy konfiguriert das Fach dabei über MQTT am Drucker mit - Material, Farbe und Temperaturen. Das ist gewollt, aber es wirkt auf den Drucker, nicht nur auf die Datenbank.",
    "On: after a known spool has been weighed, the scale asks on removal which AMS bay it goes into and records that in BamBuddy.\n\nBamBuddy also configures the bay on the printer over MQTT while doing so - material, colour and temperatures. That is intended, but it acts on the printer, not only on the database." },  // STR_BBAMS_ASK_INFO
  { "Fach selbst erkennen",
    "Find the bay by itself" },  // STR_BBAMS_AUTO
  { "Spule einlegen genügt",
    "Putting the spool in is enough" },  // STR_BBAMS_AUTO_SUB
  { "Solange die Waage nach dem Fach fragt, beobachtet sie alle Drucker. Wird ein leeres Fach gefüllt, ordnet sie die gewogene Spule diesem Fach zu und zeigt, welches es war.\n\nWerden mehrere Fächer gleichzeitig gefüllt, entscheidet sie nicht selbst: Dann das Fach antippen. Das geht auch sonst jederzeit.\n\nBraucht den Schalter \"Nach dem Wiegen ins AMS\".",
    "While the scale asks for the bay it watches every printer. When an empty bay is filled, it assigns the weighed spool to it and says which one it was.\n\nWhen several bays are filled at once it does not decide: tap the bay then. That works at any time.\n\nNeeds the switch \"Into the AMS after weighing\"." },  // STR_BBAMS_AUTO_INFO
  { "Werkseinstellungen",         "Factory Reset" },  // STR_BTN_FACTORY_RESET
  { "Alle Einstellungen löschen", "Erase all settings" },  // STR_BTN_FACTORY_RESET_SUB
  { "Werkseinstellungen?",        "Factory Reset?" },  // STR_FACTORY_RESET_TITLE
  { "Alle Einstellungen werden gelöscht:\nWLAN, Server-Adresse, Kalibrierung,\nSprache und alle anderen Daten.\nDanach startet das Gerät neu.",
    "All settings will be erased:\nWiFi, server address, calibration,\nlanguage and all other data.\nThe device will restart afterwards." },  // STR_FACTORY_RESET_MSG
  { "Ja, alles löschen",     "Yes, erase everything" },  // STR_FACTORY_RESET_CONFIRM
  { "Spule kopieren",        "Copy spool" },  // STR_BTN_COPY_SPOOL
  { "Spule kopieren",        "Copy spool" },  // STR_COPY_TITLE
  { "Spoolman-ID eingeben",  "Enter Spoolman ID" },  // STR_COPY_ID_BTN
  { "Aktive Spulen",         "Active spools" },  // STR_COPY_ACTIVE_BTN
  { "Archivierte Spulen",    "Archived spools" },  // STR_COPY_ARCHIVED_BTN
  { "Neue Spule anlegen?",   "Create new spool?" },  // STR_COPY_CONFIRM_TITLE
  { "Spule erstellt!",       "Spool created!" },  // STR_COPY_OK
  { "Fehler beim Erstellen", "Error creating spool" },  // STR_COPY_FAIL
  { "Keine Spulen gefunden", "No spools found" },  // STR_COPY_NO_SPOOLS
  { "Setup überspringen",    "Skip setup" },  // STR_BTN_SKIP_SETUP
  { "Unlink",                "Unlink" },  // STR_UNLINK_BTN
  { "Spule unlinken?",       "Unlink spool?" },  // STR_UNLINK_TITLE
  { "Löscht den Eintrag im Tag-Feld in Spoolman.\nDie Spule bleibt erhalten.",
    "Clears the tag field entry in Spoolman.\nThe spool itself is kept." },  // STR_UNLINK_MSG
  { "Ja, unlinken", "Yes, unlink" },  // STR_UNLINK_CONFIRM
  { "Verbinde mit WLAN...", "Connecting to WiFi..." },  // STR_WIFI_CONNECTING_BOOT
  { "Gerät wird gestartet...", "Starting up, please wait..." },  // STR_BOOTING
  { "Neustart", "Reboot" },  // STR_BTN_REBOOT
  { "Gerät neu starten", "Restart device" },  // STR_BTN_REBOOT_SUB
  { "Ganze Gramm", "Whole grams" },  // STR_WHOLE_GRAM
  { "Mehr Spulen gefunden - nicht gelistet? Per Spool-ID verknüpfen", "More spools found - not listed? Use Spool-ID" },  // STR_LIST_MORE_SPOOLS
  { "Mehr Hersteller gefunden - nicht gelistet? Per Spool-ID verknüpfen", "More vendors found - not listed? Use Spool-ID" },  // STR_LIST_MORE_VENDORS
  { "Mehr Materialien gefunden - nicht gelistet? Per Spool-ID verknüpfen", "More materials found - not listed? Use Spool-ID" },  // STR_LIST_MORE_MATS

  // Auto-Weight
  { "Auto-Gewichtsupdate",
    "Auto weight update" },  // STR_AUTO_WEIGHT_TITLE
  { "Sobald eine Spule erkannt und das Gewicht\n3 Sekunden stabil ist, wird es automatisch\ngespeichert (ohne Beutel).",
    "Once a spool is detected and the weight\nis stable for 3 seconds, it will be saved\nautomatically (without bag)." },  // STR_AUTO_WEIGHT_INFO
  { LV_SYMBOL_REFRESH " Auto aktivieren",
    LV_SYMBOL_REFRESH " Enable auto" },  // STR_AUTO_WEIGHT_ENABLE
  { LV_SYMBOL_REFRESH " Auto deaktivieren",
    LV_SYMBOL_REFRESH " Disable auto" },  // STR_AUTO_WEIGHT_DISABLE
  { "Lagerort",
    "Location" },  // STR_BTN_LOCATION
  { "Lagerort wählen",
    "Select location" },  // STR_LOCATION_TITLE
  { LV_SYMBOL_CLOSE " Kein Lagerort",
    LV_SYMBOL_CLOSE " No location" },  // STR_LOCATION_NONE
  { "Lade...",
    "Loading..." },  // STR_LOCATION_LOADING
  { "Kein WLAN",
    "No WiFi" },  // STR_LOCATION_NO_WIFI
  { "Keine Spoolman-Lagerorte gefunden",
    "No Spoolman locations found" },  // STR_LOCATION_NO_LOCATIONS
  { "Leere Lagerorte werden nicht angezeigt",
    "Empty locations are not shown" },  // STR_LOCATION_HINT_EMPTY
  { "Zu viele Lagerorte - nicht alle angezeigt",
    "Too many locations - not all shown" },  // STR_LOCATION_LIMIT_HIT
  { "Ortsabfrage bei Entnahme", "Location on removal" },  // STR_BTN_AUTO_LOC_POPUP
  { "Trocknungserinnerung",     "Drying Reminder" },  // STR_BTN_DRYING_REMINDER
  { "Trocknungserinnerung",     "Drying Reminder" },  // STR_DRYING_REMINDER_TITLE

  // Drying Reminder Screen
  { "Aus",      "Off" },  // STR_DRY_MODE_OFF
  { "Material", "Material" },  // STR_DRY_MODE_MATERIAL
  { "Manuell",  "Manual" },  // STR_DRY_MODE_MANUAL
  { "Kein Ampelsignal aktiv.\n\nMaterial: Schwellwerte pro Filamenttyp\n(konfigurierbar im Browser).\n\nManuell: Eigene Grenzwerte in Tagen.",
    "No alert signal active.\n\nMaterial: Thresholds per filament type\n(configurable in browser).\n\nManual: Custom limits in days." },  // STR_DRY_OFF_DESC
  { "Schwellwerte im Browser editierbar.", "Thresholds editable in browser." },  // STR_DRY_MAT_HINT
  { "Material", "Material" },  // STR_DRY_MAT_HDR_MAT
  { "Gelb (Tage)", "Yellow (days)" },  // STR_DRY_MAT_HDR_YELLOW
  { "Rot (Tage)", "Red (days)" },  // STR_DRY_MAT_HDR_RED
  { "Gelb ab", "Yellow from" },  // STR_DRY_MAN_YELLOW_LBL
  { "Rot ab", "Red from" },  // STR_DRY_MAN_RED_LBL
  { "Tippen zum Bearbeiten", "Tap to edit" },  // STR_DRY_MAN_EDIT_HINT
  { "Grenzwerte gelten für alle Materialien.", "Limits apply to all materials." },  // STR_DRY_MAN_INFO
  { "Tage", "days" },  // STR_DRY_DAYS_UNIT
  { "Gelb-Schwellwert", "Yellow threshold" },  // STR_DRY_NUMPAD_YELLOW_TITLE
  { "Rot-Schwellwert", "Red threshold" },  // STR_DRY_NUMPAD_RED_TITLE
  { "Effektive Werte (%.1fx Multiplikator eingerechnet)", "Effective values (%.1fx multiplier included)" },  // STR_DRY_MAT_EFF_NOTE
  { "Versiegelt", "Sealed" },  // STR_DRY_SEALED_HDR

  // Backend selection. "Spoolman" and "FilaMan" are product names and stay
  // untranslated, so they are not in this table.
  // "Server" described the technology, not the purpose. Both Spoolman and
  // FilaMan manage a filament inventory, and that is what the user picks
  // here. The address screen keeps "Server", because a server address is
  // literally what gets typed in there.
  { "Filamentverwaltung", "Filament manager" },  // STR_BACKEND_TITLE
  { "Adresse",            "Address" },  // STR_BACKEND_ADDRESS
  { "API-Key",            "API key" },  // STR_BACKEND_APIKEY
  { "Device-Token",       "Device token" },  // STR_BACKEND_DEVICE_TOKEN
  { "gesetzt",            "set" },  // STR_BACKEND_SET
  { "fehlt",              "missing" },  // STR_BACKEND_MISSING

  // Web interface. The same server serves the firmware upload and the
  // FilaMan credentials, so the screen title stays neutral.
  { "Weboberfläche", "Web interface" },  // STR_WEB_TITLE
  { "Adresse am Rechner im Browser öffnen und dort API-Key und Gerätecode eintragen. Der Status unten aktualisiert sich von selbst.",
    "Open this address in a browser on your computer and enter the API key and device code there. The status below updates on its own." },  // STR_WEB_SETUP_HINT
  // BamBuddy has one credential where FilaMan has two, so the sentence that
  // tells the user what to type differs.
  { "Adresse am Rechner im Browser öffnen und dort den API-Key eintragen. Der Status unten aktualisiert sich von selbst.",
    "Open this address in a browser on your computer and enter the API key there. The status below updates on its own." },  // STR_WEB_SETUP_HINT_BB
  { "Im Browser einrichten", "Set up in browser" },  // STR_BTN_WEB_SETUP
  { "Fertig",                "Done" },  // STR_BTN_FINISH
  { "Weiter",                "Next" },  // STR_BTN_NEXT
  { "Welche Filamentverwaltung benutzt du? Das lässt sich später jederzeit im Menü ändern.",
    "Which filament manager do you use? This can be changed in the menu at any time." },  // STR_SETUP_BACKEND_HINT
  // Shown instead of a spool count when the server answered but the number
  // could not be asked for yet, which is the normal FilaMan setup case.
  { "verbunden",         "connected" },  // STR_CONNECTED
  { "AN",                "ON" },  // STR_ON
  { "AUS",               "OFF" },  // STR_OFF
  { "Im Browser öffnen", "Open in browser" },  // STR_BTN_OPEN_BROWSER
  // Names every product in both languages and in every backend mode. Not
  // passed through backendText(), see the comment at the call site.
  { "Nicht mit Spoolman, FilaMan oder BamBuddy verbunden",
    "Not affiliated with Spoolman, FilaMan or BamBuddy" },  // STR_NOT_AFFILIATED
  { "Kein Tag erkannt, bitte neu auflegen",
    "No tag detected, place it again" },  // STR_LINK_NO_TAG

  // Main screen weight box and More-info detail grid
  { "Waage - Spule",     "Scale - Spool" },  // STR_LBL_SCALE_SPOOL_CAP
  { "Gesamt",            "Total" },  // STR_LBL_TOTAL_CAP
  { "o. Beutel",         "w/o bag" },  // STR_LBL_WO_BAG_CAP
  { "Farbe",             "Hex Color" },  // STR_LBL_HEX_COLOR
  { "Produktionsdatum",  "Production date" },  // STR_LBL_PRODUCTION_DATE
  { "Artikelnr.",        "Article no." },  // STR_LBL_ARTICLE_NO_SHORT
  { "Leergewicht Spule", "Spool weight (empty)" },  // STR_LBL_SPOOL_WEIGHT_EMPTY

  // Status bar address selector
  { "Im Statusbalken zeigen", "Show in status bar" },  // STR_BTN_IP_STATUSBAR
  { "Gerät",                  "Device" },  // STR_IP_BAR_DEVICE

  // Remote link. Deliberately not passed through backendText(): this only
  // ever happens in FilaMan mode, so naming it outright is clearer than a
  // substitution that can never differ.
  { "FilaMan: Spule verknüpfen?", "FilaMan: link spool?" },  // STR_REMOTE_LINK_TITLE
  { "Aufliegenden Tag mit dieser Spule verknüpfen?",
    "Link the tag on the scale to this spool?" },  // STR_REMOTE_LINK_QUESTION
  { "Verknüpfen",             "Link" },  // STR_REMOTE_LINK_CONFIRM
  { "Details nicht abrufbar", "Details unavailable" },  // STR_REMOTE_LINK_NO_DETAILS
  { "Verknüpfung abgelaufen", "Link request timed out" },  // STR_REMOTE_LINK_TIMEOUT

  // Tag versus spool comparison
  { "Tag",      "Tag" },  // STR_REMOTE_LINK_COL_TAG
  { "Spule",    "Spool" },  // STR_REMOTE_LINK_COL_SPOOL
  { "Material", "Material" },  // STR_REMOTE_LINK_ROW_MATERIAL
  { "Farbe",    "Colour" },  // STR_REMOTE_LINK_ROW_COLOR

  // FilaMan options sub screen
  { "Weitere Optionen",        "More options" },  // STR_BTN_MORE_OPTIONS
  { "Mehrere Tags verknüpfen", "Link multiple tags" },  // STR_CU_WRITE
  { "Schreibt in Spoolmans Feld card_uids",
    "Writes to Spoolman's card_uids field" },  // STR_CU_WRITE_SUB
  { "An: eine gescannte UID kommt an die Liste, statt sie zu ersetzen. "
    "Verknüpfte Spulen erscheinen wieder in der Verlinken-Liste, damit ein "
    "zweites Tag dazukommen kann.\n\n"
    "Aus: in card_uids steht immer nur eine UID.\n\n"
    "Nur für card_uids, weil es als einziges Extra-Feld eine Liste aufnimmt. "
    "Spoolman NFC kann mehrere Tags von Haus aus und braucht den Schalter "
    "nicht.",
    "On: a scanned UID is appended to the list instead of replacing it. Linked "
    "spools show up in the link list again so a second tag can join them.\n\n"
    "Off: card_uids only ever holds one UID.\n\n"
    "card_uids only, because it is the one extra field that holds a list. "
    "Spoolman NFC does several tags natively and needs no switch." },  // STR_CU_WRITE_INFO
  { "UID nicht hinzugefügt",        "UID not added" },  // STR_CU_NOT_WRITTEN
  { "Tag hängt schon an Spule #%d", "Tag already on spool #%d" },  // STR_TAG_ON_OTHER_SPOOL
  { LV_SYMBOL_WARNING "  Spule hat schon UIDs",
    LV_SYMBOL_WARNING "  Spool already has UIDs" },  // STR_WARN_A_ADD_TITLE
  { "Spule #%d  |  %s %s\nHat bereits %d UID(s)",
    "Spool #%d  |  %s %s\nAlready has %d UID(s)" },  // STR_WARN_A_ADD_INFO
  { "Spule #%d\nHat bereits %d UID(s)",
    "Spool #%d\nAlready has %d UID(s)" },  // STR_WARN_A_ADD_SHORT
  { "UID hinzufügen", "Add UID" },  // STR_BTN_ADD_UID
  { "Diese Spule ist mehrfach gebunden.\nNur das Tag auf der Waage lösen\noder die ganze Bindung?",
    "This spool is bound more than once.\nRemove only the tag on the scale\nor the whole binding?" },  // STR_UNLINK_MULTI_MSG
  { "Nur dieses Tag",                "Only this tag" },  // STR_BTN_UNLINK_ONE
  { "Alle lösen",                    "Unlink all" },  // STR_BTN_UNLINK_ALL
  { "Ohne Nachfrage verknüpfen",     "Link without asking" },  // STR_FLM_AUTOLINK
  { "wenn die Spule schon aufliegt", "when the spool is already on" },  // STR_FLM_AUTOLINK_SUB
  { " (Filament)",                   " (filament)" },  // STR_TARE_FROM_FILAMENT
  { " (Hersteller)",                 " (brand)" },  // STR_TARE_FROM_BRAND
  { "Ohne Beutel wiegen - sonst %.0f g zu viel",
    "Weigh without the bag - %.0f g too much otherwise" },  // STR_SPOOL_WEIGHT_BAG_HINT
  { "Ohne Tag wiegen",              "Weigh without a tag" },  // STR_FLM_TAGLESS
  { "wenn kein Tag aufgelegt wird", "when no tag is presented" },  // STR_FLM_TAGLESS_SUB
  { "Spule gewählt - jetzt wiegen", "Spool selected - weigh it now" },  // STR_REMOTE_LINK_WEIGH
  { LV_SYMBOL_EYE_CLOSE "  Bildschirm aus nach (Min.)",
    LV_SYMBOL_EYE_CLOSE "  Screen off after (min.)" },  // STR_SCREENOFF_LABEL
  { "Nie", "Never" },  // STR_SCREENOFF_NEVER
  { "Löst FilaMan eine Verknüpfung aus und die Spule liegt schon auf der Waage, wird ohne Rückfrage verknüpft. Passen Material oder Farbe nicht zusammen, fragt die Waage trotzdem nach.",
    "When FilaMan triggers a link and the spool is already on the scale, it is linked without asking. If the material or colour do not match, the scale asks anyway." },  // STR_FLM_AUTOLINK_INFO
  { "Wird nach einer Verknüpfung aus FilaMan innerhalb von 10 Sekunden kein Tag aufgelegt, lädt die Waage die dort gewählte Spule trotzdem und zeigt sie an. Gewogen wird sie danach wie jede andere: bei eingeschalteter Automatik von selbst, sonst über den Gewichtsknopf. FilaMans eigener Dialog meldet dabei einen Fehler, weil dort kein Tag geschrieben wurde - geladen ist die Spule trotzdem. Auf einen Tag wird nie etwas geschrieben, und die Zuordnung endet, sobald die Spule wieder heruntergenommen wird.",
    "If no tag is presented within 10 seconds of a link from FilaMan, the scale loads the spool chosen there anyway and shows it. Weighing then works as for any other spool: on its own when automatic weighing is on, otherwise through the weight button. FilaMan's own dialog reports an error because no tag was written there - the spool is loaded regardless. Nothing is ever written to a tag, and the spool is released as soon as it is taken off the pad." },  // STR_FLM_TAGLESS_INFO
  // FilaMan variants of the spool-weight scope buttons. The Spoolman ones
  // carry the REST field name in brackets, which is a real reading aid there
  // because the three scopes use three different names. In FilaMan two of
  // the three are called the same thing, so the bracket helps nobody and is
  // simply wrong on top. FilaMan also calls a vendor a manufacturer.
  { "Diese Spule",     "This spool" },  // STR_BTN_THIS_SPOOL_FM
  { "Dieses Filament", "This filament" },  // STR_BTN_THIS_FILAMENT_FM
  { "Hersteller",      "Manufacturer" },  // STR_BTN_THIS_VENDOR_FM
  { LV_SYMBOL_CLOSE " leer / Archivieren\nRest wird 0",
    LV_SYMBOL_CLOSE " empty / Archive\nremaining set to 0" },  // STR_BTN_ARCHIVE_EMPTY_FM

  // Auto AMS assignment. FilaMan marks a freshly weighed spool as pending on
  // every printer driver for a few seconds, so the next tray to be loaded
  // gets it. The wording avoids "auto assign" on its own because the whole
  // point of the ask mode is that it is not automatic.
  { "Auto AMS-Zuordnung",           "Auto AMS assign" },  // STR_AMS_TITLE
  { "Spule beim Einlegen zuordnen", "assign the spool as it goes in" },  // STR_AMS_SUB
  { "FilaMan merkt eine gewogene Spule einige Sekunden vor. Wer in dieser Zeit ein AMS-Fach belädt, bekommt sie zugeordnet. Geöffnet wird das Fenster nur von einem Gewicht, deshalb bucht die Waage beim Zuordnen ein zweites Mal: die Messung steht dann doppelt im Protokoll, der Wert bleibt gleich. Wandert die Spule ohnehin gleich in den Drucker, genügt kurz auflegen.",
    "FilaMan reserves a weighed spool for a few seconds. Whoever loads an AMS tray in that time gets it assigned. Only a weight opens that window, so assigning books the value a second time: the measurement then shows twice in the log, the value stays the same. If the spool is going into the printer anyway, just resting it on the pad is enough." },  // STR_AMS_INFO
  { "Aus",        "Off" },  // STR_AMS_MODE_OFF
  { "Nachfragen", "Ask" },  // STR_AMS_MODE_ASK
  // Not "Immer an": next to "Nachfragen" that reads as "the question is
  // always on", which is the opposite of what it does. Users asking for a way
  // out of the popup had the mode in front of them and did not recognise it.
  { "Automatisch", "Automatic" },  // STR_AMS_MODE_ALWAYS
  { "Es wird nichts vorgemerkt. Wiegen und Lagerort verhalten sich genau wie bisher.",
    "Nothing is reserved. Weighing and location behave exactly as before." },  // STR_AMS_OFF_DESC
  { "Beim Abnehmen wird gefragt, ob die Spule in den Drucker wandert. Ein Ja sendet das Gewicht und öffnet das Fenster.",
    "When the spool is lifted you are asked whether it goes into the printer. A yes sends the weight and opens the window." },  // STR_AMS_ASK_DESC
  // The gain first, the price second: this is the mode people come looking
  // for when the popup is in their way, so it has to say so before it warns.
  { "Kein Popup, kein Countdown: jede Wiegung merkt die Spule vor. Der Preis ist, dass auch kurzes Nachwiegen sie vormerkt.",
    "No popup, no countdown: every weighing reserves the spool. The price is that checking a weight reserves it too." },  // STR_AMS_ALWAYS_DESC
  { "Fenster",                               "Window" },  // STR_AMS_WINDOW_LBL
  { "wie lange die Spule vorgemerkt bleibt", "how long the spool stays reserved" },  // STR_AMS_WINDOW_HINT
  { "s",                                     "s" },  // STR_AMS_SEC_UNIT
  { "Bei Ablauf", "When it runs out" },  // STR_AMS_TIMER_LBL
  { "wenn niemand antwortet", "when nobody answers" },  // STR_AMS_TIMER_HINT
  { "Ja",                                    "Yes" },  // STR_AMS_TIMER_YES
  { "Nein",                                  "No" },  // STR_AMS_TIMER_NO
  { "Spule jetzt ins AMS legen?", "Putting the spool into the AMS?" },  // STR_AMS_POPUP_Q
  { "Zuordnung startet in %d s", "Assignment starts in %d s" },  // STR_AMS_POPUP_STARTS_IN
  { "Ohne Zuordnung in %d s", "Without assigning in %d s" },  // STR_AMS_POPUP_CLOSES_IN
  { "Ja, zuordnen", "Yes, assign" },  // STR_AMS_BTN_YES
  { "Der ApiKey darf keine Geräte verwalten",
    "This ApiKey may not manage devices" },  // STR_AMS_ERR_FORBIDDEN
  { "Server antwortet nicht (HTTP %d)", "Server not answering (HTTP %d)" },  // STR_AMS_ERR_HTTP
  { "%.0f g sind gespeichert", "%.0f g are saved" },  // STR_AMS_POPUP_SAVED
  { "Zuordnung %d s", "Assigning %d s" },  // STR_AMS_WINDOW_RUNNING
  { "Server: Zuordnung aktiv", "Server: assigning active" },  // STR_AMS_SRV_ON
  { "Server: aus", "Server: off" },  // STR_AMS_SRV_OFF
  { "%.0f g werden dabei gespeichert", "%.0f g will be saved too" },  // STR_AMS_POPUP_WILL_SAVE
  { "Neu aus Tag anlegen", "Create from tag" },  // STR_NEWTAG_BTN
  { "Spule aus Tag anlegen?", "Create spool from tag?" },  // STR_NEWTAG_TITLE
  { "%s %s\nFarbe: %s\nWaagengewicht (netto): %.0f g", "%s %s\nColour: %s\nScale weight (net): %.0f g" },  // STR_NEWTAG_MSG
  { "Nenngewicht", "Label weight" },  // STR_NEWTAG_LABEL_W
  { "Spule angelegt!", "Spool created!" },  // STR_NEWTAG_OK
  { "Anlegen fehlgeschlagen", "Could not create spool" },  // STR_NEWTAG_FAIL

  { "Tag-Feld", "Tag field" },  // STR_TAG_FIELD
  { "Jedes Projekt legt die Tag-UID in ein anderes Extra-Feld, weil Spoolman "
    "lange keines dafür hatte. Seit Version 0.27 hat Spoolman ein eigenes "
    "Tag-Modell.\n\n"
    "Hier wird bestimmt, wohin die Waage schreibt. Kann der Server das native "
    "Modell, wählt sie es beim ersten Scan von selbst - eine Auswahl, die du "
    "selbst getroffen hast, bleibt stehen.\n\n"
    "Gelesen wird immer aus allen Quellen, damit beim Umstellen keine Spule "
    "unsichtbar wird. Beim nächsten Verknüpfen wandert eine anderswo gefundene "
    "UID in die gewählte Quelle.\n\n"
    "Fehlt das gewählte Extra-Feld auf dem Server, legt die Waage es beim "
    "ersten Schreiben selbst an. Für Spoolman NFC ist kein Feld nötig.",
    "Every project puts the tag UID in a different extra field, because "
    "Spoolman had none for it for a long time. Since version 0.27 Spoolman has "
    "a tag model of its own.\n\n"
    "This is where you say what the scale writes to. On a server that has the "
    "native model it picks that by itself on the first scan; a choice you made "
    "yourself is left alone.\n\n"
    "Every source is always read, so nothing goes missing when you switch. On "
    "the next link a UID found elsewhere moves into the selected source.\n\n"
    "If the selected extra field is missing on the server, the scale creates "
    "it on the first write. Spoolman NFC needs no field." },  // STR_TAG_FIELD_INFO

  { "Spoolman NFC (nativ)",   "Spoolman NFC (native)" },  // STR_TF_NATIVE
  { "Vom Server unterstützt", "Supported by the server" },  // STR_TF_NATIVE_SUB
  { "Erst ab Spoolman v0.27", "Spoolman v0.27 and later" },  // STR_TF_NATIVE_NA
  { "Spoolman hat seit Version 0.27 ein eigenes Tag-Modell, statt einer UID in "
    "einem Extra-Feld. Diese Zeile ist wählbar, sobald der Server es kann.\n\n"
    "Was es besser macht: eine Spule kann mehrere Tags tragen, ohne Liste in "
    "einem Textfeld. Ein Scan ist eine einzige Anfrage, die die Spule gleich "
    "mitliefert, statt Suche plus Nachprüfung. Und ein Tag, der schon an einer "
    "anderen Spule hängt, wird als solcher gemeldet statt still "
    "überschrieben.\n\n"
    "Die Extra-Felder bleiben trotzdem wählbar: SpoolLink, SpoolSense und "
    "FilaMan schreiben weiter ihre eigenen, und wer eines davon parallel "
    "betreibt, braucht es.",
    "Since version 0.27 Spoolman has a tag model of its own, instead of a UID "
    "in an extra field. This entry is selectable once the server has it.\n\n"
    "What it does better: a spool can hold several tags with no list squeezed "
    "into a text field. A scan is one request that returns the spool with it, "
    "rather than a search plus a verification pass. And a tag that already "
    "belongs to another spool is reported as such instead of being silently "
    "overwritten.\n\n"
    "The extra fields stay selectable regardless: SpoolLink, SpoolSense and "
    "FilaMan keep writing their own, and anyone running one of them alongside "
    "still needs it." },  // STR_TF_NATIVE_INFO
  { "extra.tag",                 "extra.tag" },  // STR_TF_TAG
  { "Diese Waage, OpenSpoolman", "This scale, OpenSpoolman" },  // STR_TF_TAG_SUB
  { "Das Feld, das diese Waage seit jeher benutzt, und das auch OpenSpoolman "
    "und spoolnymous schreiben.\n\n"
    "Ein Wert pro Spule, kein Listenformat. Die Waage legt die UID so ab, wie "
    "sie sie liest - als reines Hex ohne Trenner, bei Bambu-Tags die tray_uuid. "
    "OpenSpoolman legt dort eine eigene UUID ab, die Feldbelegung ist also "
    "gleich, der Inhalt nicht zwingend.\n\n"
    "Die richtige Wahl, wenn nichts dagegen spricht.",
    "The field this scale has always used, and the one OpenSpoolman and "
    "spoolnymous write as well.\n\n"
    "One value per spool, no list format. The scale stores the UID the way it "
    "reads it, as plain hex without separators, and the tray_uuid for Bambu tags. OpenSpoolman "
    "puts a UUID of its own in there, so the field matches but the contents "
    "need not.\n\n"
    "The right choice unless something speaks against it." },  // STR_TF_TAG_INFO

  { "extra.nfc_id",                     "extra.nfc_id" },  // STR_TF_NFCID
  { "FilaMan, nfc2klipper, SpoolSense", "FilaMan, nfc2klipper, SpoolSense" },  // STR_TF_NFCID_SUB
  { "Das Feld, auf das sich FilaMan, nfc2klipper und SpoolSense geeinigt "
    "haben.\n\n"
    "Ein Wert pro Spule, kein Listenformat. Erwartet wird reines Hex in "
    "Großbuchstaben ohne Trenner - die Waage schreibt hier also "
    "04A1B2C3D4E5F6 statt 04:A1:B2:C3:D4:E5:F6, sonst finden die anderen "
    "Programme die UID nicht.\n\n"
    "Sinnvoll, wenn eines davon parallel auf dieselbe Spoolman-Datenbank "
    "zugreift.",
    "The field FilaMan, nfc2klipper and SpoolSense settled on.\n\n"
    "One value per spool, no list format. It expects plain uppercase hex "
    "without separators, so the scale writes 04A1B2C3D4E5F6 rather than "
    "04:A1:B2:C3:D4:E5:F6 - otherwise the other tools will not find the "
    "UID.\n\n"
    "Useful when one of them works on the same Spoolman database." },  // STR_TF_NFCID_INFO

  { "extra.card_uids",         "extra.card_uids" },  // STR_TF_CARDUIDS
  { "SpoolLink, Snapmaker U1", "SpoolLink, Snapmaker U1" },  // STR_TF_CARDUIDS_SUB
  { "Das Feld, das SpoolLink in der Snapmaker-Firmware und Spool Studio "
    "benutzen.\n\n"
    "Das einzige Extra-Feld, das eine Liste aufnimmt: mehrere UIDs, "
    "kommagetrennt, reines Hex in Großbuchstaben. Beim Snapmaker U1 ist das "
    "die Regel, weil eine Spule je ein Tag pro Flansch trägt und auf beide "
    "Seiten des Druckers passen muss.\n\n"
    "Von den Extra-Feldern lässt nur dieses die Option \"Mehrere Tags "
    "verknüpfen\" zu. Spoolman NFC kann das ebenfalls und braucht keinen "
    "Schalter dafür, weil mehrere Tags dort der Normalfall sind statt eines "
    "Formats in einem Textfeld. Wer die Wahl hat, nimmt Spoolman NFC - dieses "
    "Feld ist die richtige Wahl, wenn SpoolLink daneben laufen soll.",
    "The field SpoolLink in the Snapmaker firmware and Spool Studio use.\n\n"
    "The only extra field that holds a list: several UIDs, comma separated, "
    "plain uppercase hex. On the Snapmaker U1 that is the rule, because a "
    "spool carries one tag per flange so it fits either side of the "
    "printer.\n\n"
    "Of the extra fields only this one allows \"Link multiple tags\". Spoolman "
    "NFC can do it too and needs no switch, because several tags are the "
    "normal case there rather than a format squeezed into a text field. Given "
    "the choice, take Spoolman NFC - this field is the right one when "
    "SpoolLink is to run alongside." },  // STR_TF_CARDUIDS_INFO

  { "Trocknungsdatum", "Drying date" },  // STR_EF_LAST_DRIED
  { "Wann die Spule zuletzt getrocknet wurde. Spoolman hat dafür kein eigenes "
    "Feld, deshalb schreibt die Waage es nach extra.last_dried.\n\n"
    "Fehlt das Feld, legt die Waage es beim ersten Speichern einer Trocknung "
    "selbst an.",
    "When the spool was last dried. Spoolman has no field of its own for it, "
    "so the scale writes it to extra.last_dried.\n\n"
    "If the field is missing, the scale creates it the first time a drying is "
    "saved." },  // STR_EF_LAST_DRIED_INFO

  { "vorhanden",                   "present" },  // STR_EF_PRESENT
  { "fehlt auf dem Server",        "missing on the server" },  // STR_EF_MISSING
  { "Feld auf dem Server anlegen", "Create the field on the server" },  // STR_EF_CREATE_ROW
  { "Lade Spulen ...", "Loading spools ..." },  // STR_LOADING_SPOOLS
  { "%d Spulen, sortiere ...", "%d spools, sorting ..." },  // STR_LOADING_FILTER

  // ── Web interface ─────────────────────────────────────
  { "Status",
    "Status" },  // STR_W_NAV_STATUS
  { "Backend",
    "Backend" },  // STR_W_NAV_BACKEND
  { "Trocknung",
    "Drying" },  // STR_W_NAV_DRYING
  { "Tags",
    "Tags" },  // STR_W_NAV_TAGS
  { "Einstellungen",
    "Settings" },  // STR_W_NAV_SETTINGS
  { "Logs",
    "Logs" },  // STR_W_NAV_LOGS
  { "Firmware",
    "Firmware" },  // STR_W_NAV_FIRMWARE
  { "Unabhängig von Spoolman, FilaMan und BamBuddy - Open-Source-Projekt",
    "Not affiliated with Spoolman, FilaMan or BamBuddy - Open Source Project" },  // STR_W_DISCLAIMER
  { "Speichern",
    "Save" },  // STR_W_SAVE
  { "Gespeichert",
    "Saved" },  // STR_W_SAVED
  { "Fehler",
    "Error" },  // STR_W_ERROR
  { "Auf Standard zurück",
    "Reset to defaults" },  // STR_W_DEFAULTS
  { "%s ist ausgeschaltet",
    "%s is switched off" },  // STR_W_OFF_TITLE
  { "Dieser Bereich ist am Gerät abgeschaltet und wird deshalb nicht ausgeliefert.",
    "This section is disabled on the device, so it is not being served." },  // STR_W_OFF_BODY
  { "Hier einschalten:",
    "Turn it on here:" },  // STR_W_OFF_WHERE
  { "Einstellungen &rsaquo; System &rsaquo; Weboberfläche",
    "Settings &rsaquo; System &rsaquo; Web interface" },  // STR_W_OFF_PATH
  { "Danach diese Seite neu laden.",
    "Then reload this page." },  // STR_W_OFF_RELOAD
  { "Zurück zum Status",
    "Back to status" },  // STR_W_BACK_STATUS
  { "Netzwerk",
    "Network" },  // STR_W_C_NETWORK
  { "Hardware",
    "Hardware" },  // STR_W_C_HARDWARE
  { "Bestandsverwaltung",
    "Inventory" },  // STR_W_C_INVENTORY
  { "Zugriff",
    "Access" },  // STR_W_C_ACCESS
  { "Gerät",
    "Device" },  // STR_W_C_DEVICE
  { "WLAN",
    "WiFi" },  // STR_W_R_WIFI
  { "Adresse",
    "Address" },  // STR_W_R_ADDRESS
  { "Name",
    "Name" },  // STR_W_R_NAME
  { "Gateway",
    "Gateway" },  // STR_W_R_GATEWAY
  { "Waage",
    "Scale" },  // STR_W_R_SCALE
  { "NFC-Leser",
    "NFC reader" },  // STR_W_R_NFC
  { "SD-Karte",
    "SD card" },  // STR_W_R_SD
  { "Laufzeit",
    "Uptime" },  // STR_W_R_UPTIME
  { "Backend",
    "Backend" },  // STR_W_R_BACKEND
  { "Erreichbar",
    "Reachable" },  // STR_W_R_REACHABLE
  { "Tags gescannt",
    "Tags scanned" },  // STR_W_R_SCANS
  { "bereit",
    "ready" },  // STR_W_S_READY
  { "fehlt",
    "missing" },  // STR_W_S_MISSING
  { "an",
    "on" },  // STR_W_S_ON
  { "aus",
    "off" },  // STR_W_S_OFF
  { "ja",
    "yes" },  // STR_W_S_YES
  { "nein",
    "no" },  // STR_W_S_NO
  { "nicht verbunden",
    "not connected" },  // STR_W_S_NOWIFI
  { "Was ausgeschaltet ist, wird nicht ausgeliefert - auch die Endpunkte dahinter nicht. Umschalten am Gerät unter",
    "A section that is off is not served at all, and neither are the endpoints behind it. Switch it on the device under" },  // STR_W_ACCESS_NOTE
  { "Neu starten",
    "Restart" },  // STR_W_RESTART
  { "Alle Einstellungen liegen im NVS, ein Neustart verliert nichts.",
    "Settings are kept in NVS, so a restart loses nothing." },  // STR_W_RESTART_NOTE
  { "Gerät jetzt neu starten?",
    "Restart the device now?" },  // STR_W_RESTART_ASK
  { "Startet neu",
    "Restarting" },  // STR_W_RESTARTING
  { "warte auf das Gerät",
    "waiting for the device" },  // STR_W_RESTART_WAIT
  { " (SD-Karte steckt, der Start dauert rund 20 s länger)",
    " (SD card fitted, boot takes about 20s longer)" },  // STR_W_RESTART_SD
  { "immer noch am Warten",
    "still waiting" },  // STR_W_RESTART_LONG
  { "Das Gerät hat nicht geantwortet. Vielleicht ist es nicht mehr im Netz -",
    "The device has not answered. It may be off the network -" },  // STR_W_RESTART_GONE
  { "neu laden",
    "reload" },  // STR_W_RELOAD
  { "Adresse",
    "Address" },  // STR_W_C_BACKEND_ADDR
  { "Adresse des Backends",
    "Backend address" },  // STR_W_HOST_LABEL
  { "Hostname oder IP, bei Bedarf mit Port. Ein Name funktioniert auch hinter einem Reverse Proxy, wo die IP allein nicht ans Ziel führt.",
    "Host name or IP, with a port when one is needed. A name also works behind a reverse proxy, where the IP alone does not reach the target." },  // STR_W_HOST_HINT
  { "Ohne Port geht es auf 80. Üblich sind Spoolman 7912, FilaMan 8083, BamBuddy 8000.",
    "Without a port this goes to 80. The usual ones are Spoolman 7912, FilaMan 8083, BamBuddy 8000." },  // STR_W_HOST_PORTHINT
  { "Die Adresse darf nicht leer sein.",
    "The address cannot be empty." },  // STR_W_HOST_EMPTY
  { "Verbinde ...",
    "Connecting ..." },  // STR_W_HOST_TESTING
  { "Erreichbar",
    "Reachable" },  // STR_W_HOST_OK
  { "Nicht erreichbar",
    "Not reachable" },  // STR_W_HOST_FAIL
  { "Zugangsdaten",
    "Credentials" },  // STR_W_C_CREDS
  { "API-Key",
    "API key" },  // STR_W_APIKEY
  { "Gerätecode",
    "Device code" },  // STR_W_DEVICE_CODE
  { "Registrieren",
    "Register" },  // STR_W_REGISTER
  { "hinterlegt",
    "set" },  // STR_W_SET
  { "fehlt",
    "missing" },  // STR_W_UNSET
  { "Spoolman braucht keine Zugangsdaten.",
    "Spoolman needs no credentials." },  // STR_W_NO_CREDS
  { "Schwellwerte je Material",
    "Thresholds per material" },  // STR_W_C_DRYING
  { "Material",
    "Material" },  // STR_W_DRY_MATERIAL
  { "Gelb ab",
    "Amber after" },  // STR_W_DRY_YELLOW
  { "Rot ab",
    "Red after" },  // STR_W_DRY_RED
  { "Lagerung",
    "Storage" },  // STR_W_DRY_STORAGE
  { "trocken",
    "sealed" },  // STR_W_DRY_SEALED
  { "Tage",
    "days" },  // STR_W_DRY_DAYS
  { "Faktor für trockene Lagerung",
    "Multiplier for sealed storage" },  // STR_W_DRY_MULT
  { "Luftdicht gelagert hält Filament länger. Die Schwellwerte oben werden für diese Materialien mit dem Faktor multipliziert.",
    "Filament stored airtight lasts longer. The thresholds above are multiplied by this factor for those materials." },  // STR_W_DRY_MULT_HINT
  { "Gerätename",
    "Device name" },  // STR_W_C_DEVNAME
  { "Name oder ganze Adresse, zum Beispiel scale.home.arpa. Der Teil vor dem ersten Punkt ist auch der Name, den der Router zeigt.",
    "A name, or a whole address such as scale.home.arpa. The part before the first dot is also the name your router shows." },  // STR_W_DEVNAME_HINT
  { "Buchstaben, Ziffern und Bindestriche, durch Punkte getrennt. Kein Bindestrich am Anfang oder Ende, keine Leerzeichen, kein leerer Teil zwischen zwei Punkten.",
    "Letters, digits and hyphens, separated by dots. No hyphen at the start or end, no spaces, no empty part between two dots." },  // STR_W_DEVNAME_BAD
  { "Jetzt erreichbar unter %s - beim Router nach dem nächsten Verbinden.",
    "Reachable now at %s - the router shows it after the next connection." },  // STR_W_DEVNAME_NOW
  { "Listenlimits",
    "List limits" },  // STR_W_C_LIMITS
  { "Spulenliste",
    "Spool list" },  // STR_W_LIMIT_SPOOLS
  { "Standortliste",
    "Location list" },  // STR_W_LIMIT_LOCS
  { "Wie viele Einträge die Auswahl am Gerät zeigt.",
    "How many entries the picker on the device shows." },  // STR_W_LIMIT_HINT
  { "Zu viele Einträge lassen die Anzeige einfrieren - ein Neustart erfolgt nicht von selbst.",
    "Too many entries freeze the display - it does not reboot by itself." },  // STR_W_LIMIT_WARN
  { "Anzeige",
    "Display" },  // STR_W_C_DISPLAY
  { "Helligkeitsanhebung",
    "Brightness lift" },  // STR_W_GAIN
  { "Links aus (100), rechts heller (300). Die Hintergrundbeleuchtung ist bei 255 schon am Anschlag, das hier ist der verbleibende Hebel auf ein dunkles Panel.",
    "Left is off (100), right is brighter (300). The backlight is already at its ceiling at 255, so this is the only remaining lever on a dim panel." },  // STR_W_GAIN_HINT
  { "Tag beschreiben",
    "Write a tag" },  // STR_W_C_WRITETAG
  { "Spule",
    "Spool" },  // STR_W_TAG_SPOOL
  { "-- Spule wählen --",
    "-- pick a spool --" },  // STR_W_TAG_PICK
  { "Auf dem Tag",
    "On the tag" },  // STR_W_TAG_ONTAG
  { "Würde geschrieben",
    "Will be written" },  // STR_W_TAG_WILLBE
  { "Kein Tag auf dem Leser.",
    "No tag on the reader." },  // STR_W_TAG_NOTAG
  { "Tag auf dem Leser:",
    "Tag on the reader:" },  // STR_W_TAG_ONREADER
  { "Erst eine Spule wählen.",
    "Pick a spool first." },  // STR_W_TAG_PICKFIRST
  { "Leerer Tag",
    "Blank tag" },  // STR_W_TAG_BLANK
  { "Daten, die diese Firmware nicht lesen kann",
    "Data this firmware cannot read" },  // STR_W_TAG_UNKNOWN
  { "Tag beschreiben",
    "Write tag" },  // STR_W_TAG_WRITE
  { "Tag überschreiben",
    "Overwrite tag" },  // STR_W_TAG_OVERWRITE
  { "Tag stimmt bereits überein",
    "Tag already matches" },  // STR_W_TAG_MATCHES
  { "Tag leeren",
    "Erase tag" },  // STR_W_TAG_ERASE
  { "Alles auf diesem Tag löschen?",
    "Erase everything on this tag?" },  // STR_W_TAG_ERASE_ASK
  { "Spule mit diesem Tag verknüpfen",
    "Link the spool to this tag" },  // STR_W_TAG_LINK
  { "Diese Spule hängt an %s, das damit zum vorherigen Tag wird.",
    "This spool is linked to %s, which becomes its previous tag." },  // STR_W_TAG_RELINK
  { "Eingereiht.",
    "Queued." },  // STR_W_TAG_QUEUED
  { "Spulenliste nicht verfügbar",
    "Spool list unavailable" },  // STR_W_TAG_NOLIST
  { "SKU",
    "SKU" },  // STR_W_TAG_SKU
  { "Düse",
    "Nozzle" },  // STR_W_TAG_NOZZLE
  { "Bett",
    "Bed" },  // STR_W_TAG_BED
  { "Gewicht",
    "Weight" },  // STR_W_TAG_WEIGHT
  { "Durchmesser",
    "Diameter" },  // STR_W_TAG_DIA
  { "Länge",
    "Length" },  // STR_W_TAG_LENGTH
  { "Links steht, was gerade auf dem Tag liegt, rechts, was die gewählte Spule ergäbe. Abweichende Zeilen sind farbig.",
    "On the left what the tag holds right now, on the right what the selected spool would put there. Lines that differ are coloured." },  // STR_W_TAG_COMPARE
  { "SD-Karte",
    "SD card" },  // STR_W_C_LOGS
  { "Ansehen",
    "View" },  // STR_W_LOG_VIEW
  { "Löschen",
    "Delete" },  // STR_W_LOG_DELETE
  { "Diese Datei löschen?",
    "Delete this file?" },  // STR_W_LOG_DELETE_ASK
  { "Keine SD-Karte erkannt",
    "No SD card detected" },  // STR_W_LOG_NOSD
  { "Eine FAT32-formatierte Karte einlegen, um die Diagnoseprotokolle zu aktivieren.",
    "Insert a FAT32 formatted card to enable diagnostic logging." },  // STR_W_LOG_NOSD_HINT
  { "Noch keine Protokolle.",
    "No logs yet." },  // STR_W_LOG_EMPTY
  { "Firmware",
    "Firmware" },  // STR_W_C_FIRMWARE
  { "Installiert",
    "Installed" },  // STR_W_FW_INSTALLED
  { "Datei hochladen",
    "Upload a file" },  // STR_W_FW_FILE
  { "Flashen",
    "Flash" },  // STR_W_FW_FLASH
  { "Das Gerät startet nach dem Schreiben von selbst neu. Strom nicht trennen.",
    "The device restarts by itself once written. Do not cut the power." },  // STR_W_FW_HINT
  { "Update erfolgreich",
    "Update successful" },  // STR_W_FW_OK
  { "Das Gerät startet neu ...",
    "Device is restarting ..." },  // STR_W_FW_RESTARTING
  { "Update fehlgeschlagen",
    "Update failed" },  // STR_W_FW_FAIL
  { "Bitte erneut versuchen.",
    "Please try again." },  // STR_W_FW_RETRY
  { "Update über GitHub",
    "Update from GitHub" },  // STR_W_C_FW_GITHUB
  { "Kanal",
    "Channel" },  // STR_W_FW_CHANNEL
  { "Release",
    "Release" },  // STR_W_FW_CH_STABLE
  { "Vorabversion",
    "Pre-release" },  // STR_W_FW_CH_PRE
  { "Neueste",
    "Latest" },  // STR_W_FW_LATEST
  { "Nach Updates suchen",
    "Check for updates" },  // STR_W_FW_CHECK
  { "Suche ...",
    "Checking ..." },  // STR_W_FW_CHECKING
  { "Bereits aktuell",
    "Already up to date" },  // STR_W_FW_UPTODATE
  { "Update verfügbar",
    "Update available" },  // STR_W_FW_AVAIL
  { "Installieren",
    "Install" },  // STR_W_FW_INSTALL
  { "Wird installiert ...",
    "Installing ..." },  // STR_W_FW_INSTALLING
  { "Kein WLAN",
    "No WiFi connection" },  // STR_W_FW_NOWIFI
  { "Das Gerät prüft oder schreibt gerade",
    "The device is already checking or writing" },  // STR_W_FW_BUSY
  { "Suche fehlgeschlagen",
    "Check failed" },  // STR_W_FW_CHECK_FAIL
  { "Der Kanal ist derselbe wie am Gerät. Das Image wird vom Gerät geladen, nicht vom Browser.",
    "The channel is the same setting as on the device. The image is fetched by the device, not by this browser." },  // STR_W_FW_GH_HINT
  { "Andere Version",
    "Another version" },  // STR_W_FW_PICK
  { "Liste laden",
    "Load list" },  // STR_W_FW_PICK_LOAD
  { "Diese Version installieren",
    "Install this version" },  // STR_W_FW_PICK_GO
  { "Hier lässt sich auch eine ältere Version wählen, um zurückzugehen. Kalibrierung und Einstellungen bleiben erhalten. Der Web-Flasher bietet immer nur die neueste Version an.",
    "An older version can be chosen here too, to go back. Calibration and settings are kept. The web flasher only ever offers the newest version." },  // STR_W_FW_PICK_NOTE
  { "installiert",
    "installed" },  // STR_W_FW_PICK_NOW
  { "Vorabversion",
    "pre-release" },  // STR_W_FW_PICK_PRE
  { "Veröffentlicht",
    "Released" },  // STR_W_FW_RELEASED
  { "Installiert am",
    "Installed on" },  // STR_W_FW_SINCE
  { "Release Notes",
    "Release notes" },  // STR_W_FW_NOTES
  { "Was ist neu",
    "What is new" },  // STR_W_FW_WHATSNEW
  { "Nicht als Release veröffentlicht",
    "Not a published release" },  // STR_W_FW_UNPUBLISHED
  { "unbekannt",
    "unknown" },  // STR_W_FW_UNKNOWN
  { "Ausblenden",
    "Hide" },  // STR_W_FW_HIDE
  { "{v} installieren?",
    "Install {v}?" },  // STR_W_FW_CONFIRM
  { "Das Gerät startet nach dem Download automatisch neu, die Seite lädt sich dann selbst. Strom nicht trennen.",
    "The device restarts by itself when the download finishes, and this page reloads. Do not cut the power." },  // STR_W_FW_REBOOTS
  { "Ältere Version",
    "Older release" },  // STR_W_FW_OLDER
  { "Auf {v} zurückstufen?",
    "Downgrade to {v}?" },  // STR_W_FW_DOWNGRADE
  { "{v} ist älter als die installierte {i}.",
    "{v} is older than the installed {i}." },  // STR_W_FW_DOWNWARN
  { "Gewicht",
    "Weight" },  // STR_W_R_WEIGHT
  { "Konnte nicht geladen werden.",
    "Could not be loaded." },  // STR_W_LOAD_FAIL
  { "Jede Zeile auf der Karte ist ein eigener Schreibzugriff. Läuft alles rund, lässt sich das Protokoll oben abschalten, ohne die Karte zu ziehen. Das Sitzungsprotokoll weiter unten läuft immer weiter.",
    "Every line on the card is a write of its own. When everything runs fine, switch the log off above instead of pulling the card. The session log further down keeps running either way." },  // STR_W_LOG_NOTE
  { "Sitzungsprotokoll",
    "Session log" },  // STR_W_C_SESSION
  { "Die letzten Zeilen seit dem Start, im Arbeitsspeicher gehalten und beim Neustart weg. Eine SD-Karte braucht es nur, um Protokolle zu behalten.",
    "The last lines since start, held in memory and gone on restart. An SD card is only needed to keep logs, not to have them." },  // STR_W_SESSION_NOTE
  { "Noch nichts protokolliert.",
    "Nothing logged yet." },  // STR_W_SESSION_EMPTY
  { "Aktualisieren",
    "Refresh" },  // STR_W_SESSION_REFRESH
  { "Wird geladen...",
    "Loading..." },  // STR_W_SESSION_BUSY
  { "Geholt um",
    "Fetched at" },  // STR_W_SESSION_UPDATED
  { "Zeilen",
    "lines" },  // STR_W_SESSION_LINES
  { "Angehalten, zum Weiterlesen auf Aktualisieren tippen",
    "Paused, press refresh to follow again" },  // STR_W_SESSION_PAUSED
  { "neu",
    "new" },  // STR_W_SESSION_NEW
  { "Text kopieren",
    "Copy text" },  // STR_W_SESSION_COPY
  { "Kopiert",
    "Copied" },  // STR_W_SESSION_COPIED
  { "Kopieren nicht möglich, bitte markieren",
    "Cannot copy, please select the text" },  // STR_W_SESSION_COPYFAIL
  { "Einen beschreibbaren NTAG auflegen, Spule wählen, schreiben. Was auf dem Tag steht, wird ersetzt. Tags ab Werk sind meist MIFARE Classic oder gesperrt und lassen sich nur lesen.",
    "Place a writable NTAG on the reader, pick a spool, and write it. Whatever is already on the tag is replaced. Factory tags are usually MIFARE Classic or locked, and can only be read." },  // STR_W_TAG_NOTE
  { "<b>Welcher Tag für welches Format.</b> OpenSpool braucht rund 180 Byte und damit einen <b>NTAG215</b> (496 Byte) oder <b>NTAG216</b> (872 Byte). Auf einen NTAG213 (144 Byte) passt davon nichts, dort geht nur Anycubic ACE, das mit 112 Byte auskommt. Meldet ein Tag keine Größe, rechnet die Waage sicherheitshalber mit den 144 Byte eines NTAG213 - dann den Tag einmal mit einer NFC-App als NDEF formatieren, das trägt die Größe ein.",
    "<b>Which tag for which format.</b> OpenSpool needs about 180 bytes, so it wants an <b>NTAG215</b> (496 bytes) or an <b>NTAG216</b> (872 bytes). None of it fits an NTAG213 (144 bytes), which leaves Anycubic ACE, and that needs only 112. A tag that reports no size at all is treated as the 144 bytes of an NTAG213 to stay safe - format such a tag as NDEF once with any NFC app and it will report its real size." },  // STR_W_TAG_SIZES
  { "FilaMan legt beides an verschiedenen Stellen an und zeigt es jeweils nur einmal.<br><b>API-Key:</b> auf das Zahnrad neben dem Benutzernamen klicken, <b>API Keys</b> öffnen und einen Key erstellen. Oben eintragen und speichern.<br><b>Gerätecode:</b> <b>Admin-Bereich &gt; Geräte</b> öffnen und <b>Gerät erstellen</b> klicken. Den sechsstelligen Code oben eintragen und registrieren.<br>Ein Gerät anlegen kann nur ein Admin. Den Key mit demselben Konto erstellen, sonst lehnt FilaMan die AMS-Zuordnung ab.",
    "FilaMan creates the two in different places and shows each only once.<br><b>API key:</b> click the gear icon next to your user name, open <b>API Keys</b> and create a key. Enter it above and save.<br><b>Device code:</b> open <b>Admin Panel &gt; Devices</b> and click <b>Create Device</b>. Enter the six character code above and register.<br>Only an admin can create a device. Create the key with the same account, or FilaMan refuses the AMS assignment." },  // STR_W_FM_SETUP
  { "Der Schlüssel steht in BamBuddy unter den Einstellungen. Läuft die Instanz ohne Anmeldung, bleibt das Feld leer.",
    "The key is in BamBuddy under settings. Leave the field empty if the instance runs without authentication." },  // STR_W_BB_SETUP
  { "Strom nicht trennen",
    "Do not cut the power" },  // STR_OTA_KEEP_POWER
  { "Kaffee ausgeben",
    "Buy me a coffee" },  // STR_W_KOFI
  { "Adresse ist ein Name",
    "Address is a name" },  // STR_SP_LOCKED_TITLE
  { "Dieser Ziffernblock kann nur Zahlen. Die Adresse im Browser ändern:",
    "This keypad can only make numbers. Change the address in the browser:" },  // STR_SP_LOCKED_INFO
  { "Weboberfläche aus: Einstellungen > System > Weboberfläche",
    "Web interface off: Settings > System > Web interface" },  // STR_SP_WEB_OFF
  { "Adresse leeren",
    "Clear address" },  // STR_SP_CLEAR
  { "Adresse verwerfen? Danach ist das Backend nicht mehr eingerichtet, und am Gerät lässt sich nur eine IP eingeben.",
    "Discard the address? The backend is then no longer set up, and the device itself can only enter an IP." },  // STR_SP_CLEAR_ASK
  { "Alle löschen",
    "Delete all" },  // STR_W_LOG_DELETE_ALL
  { "{n} Dateien löschen? Das Log von heute wird dabei neu begonnen.",
    "Delete {n} files? Today's log is started over." },  // STR_W_LOG_DELETE_ALL_ASK
  { "{n} Dateien",
    "{n} files" },  // STR_W_LOG_COUNT
  // Its own entry rather than a rule in code: which counts need their own
  // wording is a property of the language, not of the list.
  { "1 Datei",
    "1 file" },  // STR_W_LOG_COUNT_ONE
  { "Eine Datei löschen? Das Log von heute wird dabei neu begonnen.",
    "Delete one file? Today's log is started over." },  // STR_W_LOG_DELETE_ALL_ASK_ONE
  { "Zeitzone",
    "Time zone" },  // STR_TZ_TITLE
  { "Gilt für jeden Zeitstempel des Geräts und für die Zählung der Trocknungstage. Kein Neustart nötig.",
    "Applies to every timestamp the device writes and to the drying day count. No restart needed." },  // STR_TZ_HINT
  { "Gilt für jeden Zeitstempel des Geräts und für die Zählung der Trocknungstage. Wirkt sofort, ohne Neustart.",
    "Applies to every timestamp the device writes and to the drying day count. Takes effect at once, no restart." },  // STR_W_TZ_NOTE

  { "Felder",
    "Fields" },  // STR_FLM_FIELDS
  { "wohin der Tag geschrieben wird",
    "where the tag is written" },  // STR_FLM_FIELDS_SUB
  { "FilaMan hat ein eigenes Feld für NFC-Tags, und die Waage benutzt es. Daneben führt das Bambu-Lab-Plugin zwei Felder für die RFID-Chips einer Bambu-Spule und merkt sich die Tray-UUID in external_id.\n\nGelesen werden alle vier, immer und ohne Schalter: eine Spule, die der Drucker kennt, soll die Waage auch erkennen. Geschrieben wird nur, was hier eingeschaltet ist.",
    "FilaMan has a field of its own for NFC tags and the scale uses it. Alongside it the Bambu Lab plugin keeps two fields for the RFID chips of a Bambu spool, and remembers the tray uuid in external_id.\n\nAll four are read, always and without a switch: a spool the printer knows is a spool this scale should recognise. Only what is switched on here is written." },  // STR_FLM_FIELDS_INFO

  { "Tag-Feld",
    "Tag field" },  // STR_FLM_TAGFIELD
  { "Anders als bei Spoolman gibt es hier nichts zu wählen, und das ist gut so. rfid_uid ist FilaMans eigenes Feld für genau diesen Zweck, es ist das einzige, das die Server-Suche durchsucht, und das Bambu-Plugin fasst es laut eigener Zusage nie an.\n\nEin Ausweichfeld würde jeden Scan vom Schnellpfad auf den vollen Inventar-Scan werfen: unter 1 kB gegen 176 kB bei 280 Spulen.",
    "Unlike Spoolman there is nothing to choose here, and that is a good thing. rfid_uid is FilaMan's own field for exactly this, it is the only one the server side search covers, and the Bambu plugin never touches it - its own documentation says so.\n\nWriting somewhere else would drop every scan from the fast path to a full inventory load: under 1 kB against 176 kB on a library of 280." },  // STR_FLM_TAGFIELD_INFO

  { "Bambu-Tag-Felder pflegen",
    "Maintain the Bambu tag fields" },  // STR_FLM_BTAGS
  { "Chip-UID in den ersten freien Slot",
    "chip uid into the first free slot" },  // STR_FLM_BTAGS_SUB
  { "Eine Bambu-Spule trägt zwei RFID-Chips, einen je Seite. Das Plugin füllt nur den ersten der beiden Felder, mit dem, was der Drucker gemeldet hat; den zweiten hält es für einen weiteren Leser frei.\n\nAn: die Waage trägt die Chip-UID der aufliegenden Seite in den ersten freien der beiden Slots ein. Ein belegter Slot wird nie überschrieben. Legt man beide Seiten auf, sind danach beide gefüllt.\n\nNutzen: die Spule wird auch dann gefunden, wenn sich ihr Tag nicht entschlüsseln lässt und nur seine Chip-UID hergibt.",
    "A Bambu spool carries two RFID chips, one per flange. The plugin fills only the first of the two fields, with what the printer reported, and keeps the second free for another reader.\n\nOn: the scale writes the chip uid of the side on the reader into the first free of the two slots. A slot that holds something is never overwritten. Present both sides and both end up filled.\n\nWhat it buys: the spool is still found when its tag will not decrypt and has nothing but its chip uid to offer." },  // STR_FLM_BTAGS_INFO

  { "external_id mitschreiben",
    "Write external_id too" },  // STR_FLM_EXTID
  { "verhindert doppelte Spulen",
    "stops duplicate spools" },  // STR_FLM_EXTID_SUB
  { "Das Bambu-Plugin prüft vor dem Anlegen einer Spule nur external_id. Eine von der Waage verknüpfte Spule trägt die Tray-UUID aber in rfid_uid und ist für diese Prüfung unsichtbar - sie wird ein zweites Mal angelegt.\n\nAn: die Waage trägt bambulab:<Tray-UUID> nach, solange das Feld leer ist. Damit hören die Doppel auf.\n\nDer Preis: das Plugin behandelt die Spule danach als seine und schreibt das Restgewicht aus der AMS-Schätzung fort. Bis zur nächsten Wägung steht dann eine Schätzung dort, wo ein gemessener Wert stand.",
    "Before creating a spool the Bambu plugin looks at external_id and nothing else. A spool linked by this scale carries the tray uuid in rfid_uid instead and is invisible to that check, so it gets created a second time.\n\nOn: the scale fills in bambulab:<tray uuid> while the field is empty. That ends the duplicates.\n\nThe price: the plugin then treats the spool as its own and maintains the remaining weight from the AMS estimate. Until the next weighing an estimate stands where a measured value stood." },  // STR_FLM_EXTID_INFO

  { "Tag gefunden - mehrere Spulen",
    "Tag found - several spools" },  // STR_TAG_FOUND_DUP

  // ---- device name --------------------------------------------------
  { "mDNS",
    "mDNS" },  // STR_W_R_MDNS
  { "Auch erreichbar über",
    "Also reachable at" },  // STR_W_DEVNAME_ALSO
  { "wird geprüft ...",
    "checking ..." },  // STR_W_DEVNAME_DNS_WAIT
  { "Der Name wird in deinem Netz aufgelöst und zeigt auf diese Waage.",
    "This name resolves on your network and points at this scale." },  // STR_W_DEVNAME_DNS_OK
  { "Der Name zeigt auf %s, nicht auf diese Waage.",
    "This name points at %s, not at this scale." },  // STR_W_DEVNAME_DNS_OTHER
  { "Dein DNS-Server kennt diesen Namen nicht.",
    "Your DNS server does not know this name." },  // STR_W_DEVNAME_DNS_NONE
  { "Im lokalen Netz auf .local antworten (mDNS)",
    "Answer to .local on the local network (mDNS)" },  // STR_W_MDNS
  { "Findet die Waage ohne DNS-Server. Aus, wenn in deinem Netz kein .local laufen soll.",
    "Finds the scale with no DNS server involved. Off if your network should carry no .local traffic." },  // STR_W_MDNS_HINT

  // Spool status (FilaMan). Id 6 is covered by STR_ARCHIVED above.
  { "Status wählen", "Select status" },  // STR_STATUS_TITLE
  { "Neu",           "New" },  // STR_STATUS_NEW
  { "Geöffnet",      "Opened" },  // STR_STATUS_OPENED
  { "Trocknet",      "Drying" },  // STR_STATUS_DRYING
  { "Aktiv",         "Active" },  // STR_STATUS_ACTIVE
  { "Leer",          "Empty" },  // STR_STATUS_EMPTY
  { "Unbekannt",     "Unknown" },  // STR_STATUS_UNKNOWN

  // Writing a tag
  { "Beschreiben + verknüpfen", "Write + link" },  // STR_REMOTE_LINK_WRITE
  { "Tag im Format %s beschreiben und mit dieser Spule verknüpfen?",
    "Write the tag as %s and link it to this spool?" },  // STR_REMOTE_LINK_Q_WRITE
  { "Tag beschreiben?", "Write tag?" },  // STR_TW_ASK_TITLE
  { "Der Tag wird im Format %s beschrieben. Was jetzt darauf steht, geht verloren.",
    "The tag is written as %s. Whatever is on it now is lost." },  // STR_TW_ASK_HINT
  { "Beschreiben",               "Write" },  // STR_TW_BTN_WRITE
  { "Nicht jetzt",               "Not now" },  // STR_TW_BTN_SKIP
  { "Tag beschrieben",           "Tag written" },  // STR_TW_OK
  { "Kein Tag auf dem Leser",    "No tag on the reader" },  // STR_TW_ERR_NO_TAG
  { "Dieser Tag ist nur lesbar", "This tag can only be read" },  // STR_TW_ERR_NOT_NTAG
  { "Spule nicht abrufbar", "Spool could not be fetched" },  // STR_TW_ERR_BACKEND
  { "Der Tag ist zu klein für dieses Format. OpenSpool braucht einen NTAG215 mit 496 Byte, ein NTAG213 hat nur 144. Die Spule ist trotzdem mit dem Tag verknüpft - sie wird also erkannt, der Tag trägt nur keine Daten.",
    "This tag is too small for the format. OpenSpool wants an NTAG215 with 496 bytes, an NTAG213 holds only 144. The spool is linked to the tag all the same, so it is still recognised - the tag just carries no data." },  // STR_TW_ERR_SPACE
  { "Fehlgeschlagen - Tag still halten", "Failed - keep the tag still" },  // STR_TW_ERR_WRITE
  { "Tag beim Trigger beschreiben", "Write tag on trigger" },  // STR_FLM_REMOTE_WRITE
  { "Nur wenn nicht gefragt wird", "Only when not asking" },  // STR_FLM_REMOTE_WRITE_SUB
  { "Wenn der Filament-Manager einen Schreibvorgang auslöst, fragt die Waage nach - dort kannst du zwischen Beschreiben und nur Verknüpfen wählen. Ohne Nachfrage (Verknüpfen ohne Rückfrage) gibt es diese Wahl nicht. Dieser Schalter entscheidet dann, ob ein beschreibbarer NTAG die Spulendaten bekommt oder nur verknüpft wird. Bambu-Tags sind nur lesbar und werden immer nur verknüpft.",
    "When the filament manager triggers a write, the scale writes the tag and links it in one step. With the prompt turned off (link without asking) that happens without any question at all. Off, the trigger only links, exactly as it did before. Bambu tags are read-only and are always only linked." },  // STR_FLM_REMOTE_WRITE_INFO
  { "%s passt nicht: %u Byte nötig, %u vorhanden. Dafür braucht es einen NTAG215.",
    "%s does not fit: %u bytes needed, %u available. That wants an NTAG215." },  // STR_W_TAG_TOOSMALL

  // Results of a write or an erase
  { "Tag nicht beschrieben", "Tag not written" },  // STR_TW_FAILED
  { "Die Spulendaten stehen jetzt im Format OpenSpool auf dem Tag.",
    "The spool data is now on the tag, as OpenSpool." },  // STR_TW_OK_INFO
  { "Tag auch löschen?", "Erase the tag too?" },  // STR_TW_ERASE_ASK_TITLE
  { "Die Verknüpfung ist gelöst. Der Tag trägt die Spulendaten aber weiter.",
    "The link is gone. The tag still carries the spool data though." },  // STR_TW_ERASE_ASK_HINT
  { "Löschen",      "Erase" },  // STR_TW_BTN_ERASE
  { "Behalten",     "Keep" },  // STR_TW_BTN_KEEP
  { "Tag gelöscht", "Tag erased" },  // STR_TW_ERASED
  { "Der Tag ist leer und kann neu beschrieben werden.",
    "The tag is empty and ready to be written again." },  // STR_TW_ERASED_INFO
  { "Tag nicht gelöscht", "Tag not erased" },  // STR_TW_ERASE_FAILED
  { "OK",                 "OK" },  // STR_BTN_OK

  // Web access. The first line is an LVGL label and stays one row wide; the
  // other two are the web footer and carry HTML.
  { "Weboberfläche dafür freigeschaltet",
    "Web interface switched on for this" },  // STR_WEB_GATE_OPENED
  { "sind am Gerät ausgeschaltet und werden nicht ausgeliefert. Einschalten unter",
    "are switched off on the device and are not being served. Switch them on under" },  // STR_W_FOOT_GATE_OFF
  { "Welche Bereiche ausgeliefert werden, entscheidet das Gerät unter",
    "Which sections are served is decided on the device under" },  // STR_W_FOOT_GATE_ALL

  // Weight popup, in place of the archive button when the spool is archived.
  // The %.0f is the net weight on the pad: the button names the number it is
  // about to write, so nothing is decided out of sight.
  { LV_SYMBOL_REFRESH " Reaktivieren\nRest wird %.0f g",
    LV_SYMBOL_REFRESH " Reactivate\nremaining set to %.0f g" },  // STR_BTN_REACTIVATE

  // Backend options, mirrored in the browser
  { "Wird geladen ...",
    "Loading ..." },  // STR_W_LOADING
  { "am Gerät",
    "on the device" },  // STR_W_ON_DEVICE
  { "Dieses Backend hat keine weiteren Optionen.",
    "This backend has no further options." },  // STR_W_NO_OPTIONS
  { "Filamentverwaltung",
    "Filament manager" },  // STR_W_C_BACKEND
  { "Adresse, Zugangsdaten und Optionen gehören jeweils zu einer Verwaltung und bleiben beim Wechsel erhalten.",
    "Address, credentials and options belong to one manager each and survive a switch." },  // STR_W_BACKEND_NOTE
  // %s is the name of the backend being switched to.
  { "Auf %s umschalten? Die Waage spricht danach mit einem anderen Bestand.",
    "Switch to %s? The scale will talk to a different inventory afterwards." },  // STR_W_BACKEND_ASK
  { "Panel",
    "Panel" },  // STR_W_C_PANEL
  { "Beim Auflegen aufwachen",
    "Wake when a spool is put down" },  // STR_W_WAKE
  // Only the half a reader can act on. Why it is on by default is already in
  // the label; what belongs here is when to turn it off.
  { "Ausschalten, wenn die Waage neben etwas steht, das sie anstößt.",
    "Turn it off for a scale that shares a bench with something that knocks it." },  // STR_W_WAKE_HINT

  // Resetting the calibration, and the two refusals that keep a bad one from
  // being stored in the first place.
  { "Kalibrierung und Tara zurücksetzen?",
    "Reset calibration and tare?" },  // STR_CAL_RESET_CONFIRM
  { LV_SYMBOL_OK "  Kalibrierung zurückgesetzt",
    LV_SYMBOL_OK "  Calibration reset" },  // STR_CAL_RESET_DONE
  { "Referenz: 10 - 20000 g", "Reference: 10 - 20000 g" },  // STR_CAL_RANGE_ERR
  { LV_SYMBOL_WARNING "  Unplausibel: %d Zähler für %.0f g",
    LV_SYMBOL_WARNING "  Implausible: %d counts for %.0f g" },  // STR_CAL_IMPLAUSIBLE
  { LV_SYMBOL_WARNING "  Waage unruhig (Streuung %d von %d)",
    LV_SYMBOL_WARNING "  Scale unsteady (spread %d of %d)" },  // STR_CAL_UNSTABLE
  { "I2C-Bus",          "I2C bus" },  // STR_W_R_I2C
  { "Bus neu abfragen", "Rescan bus" },  // STR_W_RESCAN

  // ---- Writing a tag after a link ----
  { "Tag nach Verlinken beschreiben",
    "Write tag after linking" },  // STR_TW_OPT_ASK
  { "Was nach dem Verlinken einer Spule mit dem Tag geschieht. Beschrieben "
    "wird er vollständig, sein bisheriger Inhalt ist verloren.\n\n"
    "Aus: nur die UID wird mit der Spule verknüpft, der Tag bleibt unberührt. "
    "Beschreiben geht weiterhin über die Tag-Seite der Weboberfläche, wo "
    "vorher sichtbar ist, was auf den Tag geht.\n\n"
    "Fragen: die Waage fragt jedes Mal nach.\n\n"
    "Immer schreiben: ohne Rückfrage, nur das Ergebnis wird gemeldet.\n\n"
    "Geschrieben wird nur ein NTAG, der gross genug ist. Ein NTAG213 mit "
    "144 Byte ist für OpenSpool und FilaMan zu klein, NTAG215 und NTAG216 "
    "reichen. Bambu-Tags lassen sich nicht beschreiben.",
    "What happens to the tag once a spool is linked. Writing replaces its "
    "contents completely; whatever is on it now is lost.\n\n"
    "Off: only the UID is bound to the spool, the tag itself is left alone. "
    "Writing is still available on the tag page of the web interface, where "
    "what goes on the tag is visible beforehand.\n\n"
    "Ask: the scale asks every time.\n\n"
    "Write every time: no question, only the result is reported.\n\n"
    "Only an NTAG with room for the record is written. An NTAG213 with 144 "
    "bytes is too small for OpenSpool and FilaMan, NTAG215 and NTAG216 are "
    "not. Bambu tags cannot be written at all." },  // STR_TW_OPT_ASK_INFO
  { "Format", "Format" },  // STR_TW_OPT_FMT
  { "Das Format entscheidet, wer den Tag lesen kann.\n\n"
    "OpenSpool ist ein NDEF-Datensatz mit Material, Farbe, Marke, "
    "Temperaturen und der Spulen-ID, den FilaMan und OpenSpool-Leser "
    "verstehen.\n\n"
    "FilaMan ist derselbe Datensatz unter dem Protokollnamen, den eine "
    "FilaMan-Installation erwartet.\n\n"
    "Anycubic ACE schreibt keinen Datensatz, sondern rohe Seiten mit "
    "Artikelnummer, Marke, Material, Farbe, Düsen- und Betttemperatur, "
    "Durchmesser, Länge und Gewicht. Das liest die ACE selbst.",
    "The format decides who can read the tag.\n\n"
    "OpenSpool is an NDEF record carrying material, colour, brand, "
    "temperatures and the spool id, which FilaMan and OpenSpool readers "
    "understand.\n\n"
    "FilaMan is the same record under the protocol name a FilaMan "
    "installation expects.\n\n"
    "Anycubic ACE writes no record at all but raw pages holding SKU, brand, "
    "material, colour, nozzle and bed temperature, diameter, length and "
    "weight. The ACE reads those itself." },  // STR_TW_OPT_FMT_INFO
  { "OpenSpool",              "OpenSpool" },  // STR_TW_FMT_OPENSPOOL
  { "FilaMan",                "FilaMan" },  // STR_TW_FMT_FILAMAN
  { "Anycubic ACE",           "Anycubic ACE" },  // STR_TW_FMT_ACE
  { "Automatik an der Waage", "Automatic on the scale" },  // STR_W_C_TAGOPTS
  { "Nach dem Verlinken",     "After linking" },  // STR_W_TAGOPT_ASK
  { "Format",                 "Format" },  // STR_W_TAGOPT_FMT
  { "Gilt für das, was die Waage nach einem Verlinken selbst tut. "
    "Das Schreiben auf dieser Seite hat seine eigene Formatauswahl.",
    "Applies to what the scale does on its own after a link. Writing from this "
    "page has its own format selector." },  // STR_W_TAGOPT_NOTE
  { "Speichern",    "Download" },  // STR_W_LOG_DOWNLOAD
  { "Kal. löschen", "Reset cal." },  // STR_BTN_CAL_RESET_SHORT
  { "Kein Material passte - Filter aufgehoben",
    "No material matched - filter dropped" },  // STR_LIST_MAT_IGNORED
  { "Bei Abweichung fragen", "Ask on a mismatch" },  // STR_TW_OPT_MISM
  { "Wenn der Tag nicht zur Spule passt",
    "When the tag disagrees with the spool" },  // STR_TW_OPT_MISM_SUB
  { "Trägt der Tag ein anderes Material, eine andere Marke oder eine deutlich "
    "andere Farbe als die verknüpfte Spule, bietet die Waage an, ihn neu zu "
    "beschreiben. Verglichen wird nur der Inhalt, nicht das Format. Aus "
    "bleibt der Tag unangetastet.",
    "If the tag carries a different material, brand or a clearly different "
    "colour than the spool it is bound to, the scale offers to write it again. "
    "Only the contents are compared, not the format. Off leaves the tag "
    "untouched." },  // STR_TW_OPT_MISM_INFO
  { "Tag weicht ab",   "Tag disagrees" },  // STR_TW_MISM_TITLE
  { "%s",              "%s" },  // STR_TW_MISM_HINT
  { "Neu beschreiben", "Write again" },  // STR_TW_BTN_REWRITE
  { "Tag",             "Tag" },  // STR_TW_MISM_TAG
  { "Server",          "Server" },  // STR_TW_MISM_SERVER
  { "An der Waage fragen, wenn der Tag nicht zur Spule passt",
    "Ask at the scale when the tag disagrees with the spool" },  // STR_W_TAGOPT_MISM
  { "Spule %d wird geschrieben...", "Writing spool %d..." },  // STR_W_TW_WRITING
  { "Tag wird geleert...",          "Erasing the tag..." },  // STR_W_TW_ERASING
  { "Spule %d (%s) als %s geschrieben",
    "Wrote spool %d (%s) as %s" },  // STR_W_TW_WROTE
  { ", verknüpft",      ", linked to the spool" },  // STR_W_TW_LINKED
  { ", verknüpft (%s)", ", linked (%s)" },  // STR_W_TW_LINKED_NOTE
  { ", aber das Verknüpfen schlug fehl (HTTP %d)",
    ", but linking failed (HTTP %d)" },  // STR_W_TW_LINK_FAIL
  { "Tag geleert", "Tag erased" },  // STR_W_TW_ERASED
  { "Löschen fehlgeschlagen - Tag ruhig halten",
    "Erase failed - keep the tag still" },  // STR_W_TW_ERASE_FAIL
  { "MIFARE Classic, nur lesbar", "MIFARE Classic, read-only" },  // STR_W_TAG_KIND_MIFARE
  { "NTAG, beschreibbar",         "NTAG, writable" },  // STR_W_TAG_KIND_NTAG
  { ", %u Byte",                  ", %u bytes" },  // STR_W_TAG_KIND_BYTES
  { "Gebunden über: %s",          "Bound through: %s" },  // STR_UNLINK_SOURCES
  { "Aus",                        "Off" },  // STR_TW_MODE_OFF
  { "Fragen",                     "Ask" },  // STR_TW_MODE_ASK
  { "Immer schreiben",            "Write every time" },  // STR_TW_MODE_ALWAYS

  // ---- Hardware self diagnosis -----------------------------------------
  { "  -  antippen", "  -  tap for help" },  // STR_DIAG_TAP
  { "Später",        "Later" },  // STR_DIAG_BTN_LATER
  { "Erneut prüfen", "Check again" },  // STR_DIAG_BTN_RECHECK

  { "Kein Modul am I2C-Bus", "Nothing on the I2C bus" },  // STR_DIAG_BUS_EMPTY_BANNER
  { "Kein Modul am I2C-Bus", "Nothing on the I2C bus" },  // STR_DIAG_BUS_EMPTY_TITLE
  { "Weder der NFC-Reader noch der Waagen-ADC antworten.\n\n"
    "Das 7-polige Kabel muss bündig links in der 8-poligen I/O-Buchse sitzen. "
    "Ein Pin daneben und beide Module sind stromlos.\n\n"
    "Prüfe Pin 1 (5V, rot), Pin 2 (GND, schwarz), Pin 3 (SDA, gelb) und "
    "Pin 4 (SCL, grün).",
    "Neither the NFC reader nor the scale ADC answers.\n\n"
    "The 7 pin cable has to sit flush to the left in the 8 pin I/O socket. "
    "One pin off and both modules are unpowered.\n\n"
    "Check pin 1 (5V, red), pin 2 (GND, black), pin 3 (SDA, yellow) and "
    "pin 4 (SCL, green)." },  // STR_DIAG_BUS_EMPTY_TEXT

  { "Waagen-ADC fehlt (NAU7802)", "Scale ADC missing (NAU7802)" },  // STR_DIAG_NAU_MISSING_BANNER
  { "Waagen-ADC fehlt", "Scale ADC missing" },  // STR_DIAG_NAU_MISSING_TITLE
  { "Die NAU7802 antwortet nicht auf 0x2A. Der NFC-Reader schon, SDA und SCL "
    "sind also grundsätzlich in Ordnung.\n\n"
    "Prüfe VIN, GND, SDA und SCL an der NAU7802.\n\n"
    "Bei fertigen STEMMA-QT-Kabeln von Drittanbietern stimmt die "
    "Pinreihenfolge oft nicht mit der des WT32-Kabels überein.\n\n"
    "Mit einem HX711 statt der NAU7802: DT an Pin 7 (GPIO14), SCK an Pin 5 "
    "(GPIO12), VCC an 3,3V. Die Waage findet ihn dann von selbst.\n\n"
    "Ist dieses Gerät bewusst ohne Waage gebaut, schalte sie unter "
    "Einstellungen > Waage ab - dann verschwindet diese Meldung.",
    "The NAU7802 does not answer on 0x2A. The NFC reader does, so SDA and SCL "
    "are basically fine.\n\n"
    "Check VIN, GND, SDA and SCL on the NAU7802.\n\n"
    "On third party STEMMA QT cables the pin order often does not match the "
    "WT32 cable.\n\n"
    "With an HX711 instead of the NAU7802: DT to pin 7 (GPIO14), SCK to pin 5 "
    "(GPIO12), VCC to 3.3V. The scale then finds it by itself.\n\n"
    "If this device was deliberately built without a scale, switch it off "
    "under Settings > Scale and this finding goes away." },  // STR_DIAG_NAU_MISSING_TEXT
  { "Waagen-ADC fehlt (HX711)", "Scale ADC missing (HX711)" },  // STR_DIAG_HX_MISSING_BANNER
  { "Der HX711 liefert keine Messwerte mehr. Er war schon einmal da, die "
    "Waage sucht ihn also an seinen zwei Pins.\n\n"
    "Prüfe am HX711: VCC an 3,3V (nicht an 5V), GND, DT an Pin 7 (GPIO14) "
    "und SCK an Pin 5 (GPIO12).\n\n"
    "Ist dieses Gerät bewusst ohne Waage gebaut, schalte sie unter "
    "Einstellungen > Waage ab - dann verschwindet diese Meldung.",
    "The HX711 has stopped delivering readings. It was found before, so the "
    "scale keeps looking for it on its two pins.\n\n"
    "Check on the HX711: VCC to 3.3V (not 5V), GND, DT to pin 7 (GPIO14) and "
    "SCK to pin 5 (GPIO12).\n\n"
    "If this device was deliberately built without a scale, switch it off "
    "under Settings > Scale and this finding goes away." },  // STR_DIAG_HX_MISSING_TEXT

  { "NFC-Reader fehlt (PN532)", "NFC reader missing (PN532)" },  // STR_DIAG_PN532_MISSING_BANNER
  { "NFC-Reader fehlt",         "NFC reader missing" },  // STR_DIAG_PN532_MISSING_TITLE
  { "Der PN532 antwortet nicht auf 0x24. Der Waagen-ADC schon, SDA und SCL "
    "sind also grundsätzlich in Ordnung.\n\n"
    "Prüfe zuerst die beiden DIP-Schalter auf dem Modul: für I2C muss "
    "SW1 = ON und SW2 = OFF stehen. In der HSU- oder SPI-Stellung meldet sich "
    "der Chip auf dem I2C-Bus überhaupt nicht - genau dieses Bild.\n\n"
    "Sonst braucht der PN532 5V von Pin 1 des I/O-Kabels. Schließe ihn nicht "
    "über den STEMMA-QT-Durchgang der NAU7802 an - der führt nur 3,3V.",
    "The PN532 does not answer on 0x24. The scale ADC does, so SDA and SCL "
    "are basically fine.\n\n"
    "Check the two DIP switches on the module first: I2C needs SW1 = ON and "
    "SW2 = OFF. Set to HSU or SPI the chip does not answer on the I2C bus at "
    "all - which is exactly what is happening here.\n\n"
    "Otherwise the PN532 needs 5V from pin 1 of the I/O cable. Do not daisy "
    "chain it through the NAU7802 STEMMA QT passthrough - that one only "
    "carries 3.3V." },  // STR_DIAG_PN532_MISSING_TEXT

  { "NFC-Reader antwortet nicht", "NFC reader does not answer" },  // STR_DIAG_PN532_MUTE_BANNER
  { "NFC-Reader meldet sich nicht", "NFC reader stays silent" },  // STR_DIAG_PN532_MUTE_TITLE
  { "Der PN532 bestätigt 0x24, beantwortet aber keinen Befehl. Er steht damit "
    "auf I2C - sonst würde er sich gar nicht melden - und SDA und SCL "
    "stimmen ebenfalls.\n\n"
    "Prüfe zuerst die beiden DIP-Schalter: für I2C muss SW1 = ON und SW2 = OFF "
    "stehen. Ein Schalter zwischen zwei Stellungen ist die häufigste Ursache.\n\n"
    "Prüfe dann die 5V an Pin 1. Zu wenig Spannung lässt den Chip sich am Bus "
    "melden, ohne dass er arbeiten kann.\n\n"
    "Einen Reset zum Ziehen gibt es hier nicht: der orange RST-Draht liegt auf "
    "einem Ausgang des Moduls statt auf dessen Reset-Eingang. Aus- und wieder "
    "einstecken ist der einzige harte Reset.",
    "The PN532 acknowledges 0x24 but answers no command. That means it is set "
    "to I2C - it would not answer at all otherwise - and SDA and SCL are "
    "right too.\n\n"
    "Check the two DIP switches first: I2C needs SW1 = ON and SW2 = OFF. A "
    "switch resting between positions is the most common cause.\n\n"
    "Then check the 5V on pin 1. Too little supply lets the chip announce "
    "itself on the bus without being able to work.\n\n"
    "There is no reset to pull here: the orange RST wire sits on an output of "
    "the module rather than its reset input. Unplugging and replugging is the "
    "only hard reset there is." },  // STR_DIAG_PN532_MUTE_TEXT

  { "Waage nicht kalibriert", "Scale not calibrated" },  // STR_DIAG_UNCAL_BANNER
  { "Waage nicht kalibriert", "Scale not calibrated" },  // STR_DIAG_UNCAL_TITLE
  { "Der angezeigte Wert ist der Rohwert des ADC, nicht Gramm. Deshalb steht "
    "dort eine sechsstellige Zahl, die von selbst um Hunderte springt.\n\n"
    "Das ist kein Defekt und kein Verkabelungsfehler. Die Waage weiß nur noch "
    "nicht, wie viele Messschritte ein Gramm sind.\n\n"
    "Lege ein bekanntes Gewicht auf und kalibriere sie.",
    "The value on screen is the raw ADC reading, not grams. That is why it is "
    "a six digit number that jumps by hundreds on its own.\n\n"
    "This is neither a defect nor a wiring mistake. The scale simply does not "
    "know yet how many counts make a gram.\n\n"
    "Place a known weight on it and calibrate." },  // STR_DIAG_UNCAL_TEXT

  { "Wägezelle verpolt (A+/A-)", "Load cell reversed (A+/A-)" },  // STR_DIAG_INVERTED_BANNER
  { "Wägezelle verpolt", "Load cell reversed" },  // STR_DIAG_INVERTED_TITLE
  { "Die Waage liest bei leerer Plattform stark negativ und hat seit dem Start "
    "nie ein positives Gewicht gesehen. Auflegen macht die Zahl kleiner statt "
    "größer.\n\n"
    "Tausche am Verstärker (NAU7802 oder HX711) die beiden Signaladern an "
    "A+ und A- (weiß und grün).\n\n"
    "Danach neu tarieren und kalibrieren.",
    "The scale reads far below zero with an empty platform and has never seen "
    "a positive weight since it started. Loading it makes the number go down "
    "instead of up.\n\n"
    "Swap the two signal wires on the amplifier (NAU7802 or HX711) at A+ and "
    "A- (white and green).\n\n"
    "Then tare and calibrate again." },  // STR_DIAG_INVERTED_TEXT

  { "Wägezelle unruhig", "Load cell unstable" },  // STR_DIAG_NOISY_BANNER
  { "Wägezelle unruhig", "Load cell unstable" },  // STR_DIAG_NOISY_TITLE
  { "Der Messwert schwankt dauerhaft um mehr als %d g, obwohl auf der "
    "Plattform nichts bewegt wird.\n\n"
    "Das ist typisch für eine lose Ader am Verstärker (NAU7802 oder HX711). "
    "Prüfe E+ (rot), E- (schwarz) und die Signaladern an A+ und A- (weiß, "
    "grün) auf kalte Lötstellen.\n\n"
    "Prüfe außerdem, ob ein Kabel gegen die Wiegeplattform drückt.",
    "The reading keeps swinging by more than %d g although nothing on the "
    "platform is moving.\n\n"
    "That is typical for a loose wire on the amplifier (NAU7802 or HX711). "
    "Check E+ (red), E- (black) and the signal wires at A+ and A- (white, "
    "green) for cold solder joints.\n\n"
    "Also check whether a cable is pressing against the weighing platform." },  // STR_DIAG_NOISY_TEXT

  { "So kalibrierst du", "How to calibrate" },  // STR_CAL_HELP_TITLE
  { "1. Plattform leer räumen und TARE drücken. Die Anzeige muss auf 0 gehen.\n\n"
    "2. Ein Gewicht auflegen, das du genau kennst. Ideal sind etwa 1000 g - "
    "eine volle Spule, auf einer Küchenwaage nachgewogen, reicht völlig.\n\n"
    "3. Dieses Gewicht in Gramm eintippen und auf Berechnen drücken.\n\n"
    "Je genauer das Referenzgewicht, desto genauer misst die Waage danach.",
    "1. Clear the platform and press TARE. The reading has to go to 0.\n\n"
    "2. Place a weight you know exactly. Around 1000 g is ideal - a full spool "
    "checked on a kitchen scale is plenty.\n\n"
    "3. Type that weight in grams and press Calculate.\n\n"
    "The more precise the reference weight, the more accurate the scale is "
    "afterwards." },  // STR_CAL_HELP_TEXT

  { "Diagnose",    "Diagnosis" },  // STR_W_R_DIAG
  { "ohne Befund", "nothing found" },  // STR_W_S_DIAG_OK

  // ---- PN532 reset line, the optional hardware modification ----
  { "Hardware-Umbau möglich", "A hardware change is available" },  // STR_NFCRST_HINT_TITLE
  { "Der NFC-Leser dieser Waage musste schon einmal neu gestartet werden.\n\n"
    "Dagegen gibt es einen optionalen Umbau: der orange RST-Draht gehört auf "
    "RSTPDN. Dann kann die Waage den Leser wirklich zurücksetzen.\n\n"
    "Anleitung in der Doku unter Verkabelung. Prüfen danach unter "
    "System > NFC-Reset prüfen. Es geht nichts kaputt, wenn du es lässt.",
    "The NFC reader on this scale has had to be restarted at least once.\n\n"
    "There is an optional change against it: the orange RST wire belongs on "
    "RSTPDN. The scale can then genuinely reset the reader.\n\n"
    "Guide in the docs under Wiring. Check afterwards under System > Check NFC "
    "reset. Nothing breaks if you leave it." },  // STR_NFCRST_HINT_TEXT
  { "Später",              "Later" },  // STR_NFCRST_LATER
  { "Nicht mehr anzeigen", "Do not show again" },  // STR_NFCRST_NEVER

  { "NFC-Reset prüfen",       "Check NFC reset" },  // STR_NFCRST_ROW
  { "Nach dem Umlöten",       "After the rewiring" },  // STR_NFCRST_ROW_SUB
  { "Leitung geprüft, aktiv", "Line verified, in use" },  // STR_NFCRST_ROW_DONE
  { "Reset-Leitung sitzt", "Reset line is there" },  // STR_NFCRST_OK_TITLE
  { "Der Leser hat auf die Leitung reagiert. Ab dem nächsten Start benutzt "
    "die Waage den Hardware-Reset.",
    "The reader responded to the line. From the next start the scale uses the "
    "hardware reset." },  // STR_NFCRST_OK_TEXT
  { "Keine Wirkung", "No effect" },  // STR_NFCRST_FAIL_TITLE
  { "Der Leser hat nichts gemerkt. Der orange Draht liegt noch auf dem alten "
    "Pad, oder die Lötstelle hat keinen Kontakt.\n\n"
    "Es ändert sich nichts, die Waage arbeitet weiter wie bisher.",
    "The reader did not notice. The orange wire is still on the old pad, or "
    "the joint is not making contact.\n\n"
    "Nothing changes, the scale carries on as before." },  // STR_NFCRST_FAIL_TEXT

  // ── Hardware UID into extra.rfid_tag ──
  { "Chip-UID mitschreiben",  "Also write the chip UID" },  // STR_HW_UID_WRITE
  { "Zusätzlich in rfid_tag", "Into rfid_tag as well" },  // STR_HW_UID_WRITE_SUB
  { "An: die Hardware-UID des Chips, der gerade auf dem Leser liegt, kommt "
    "zusätzlich in das Extra-Feld rfid_tag, als kommagetrennte Liste. Die "
    "Bindung selbst bleibt unverändert in dem Feld, das oben gewählt ist.\n\n"
    "Happy Hare an einem Voron liest ausschließlich rfid_tag, und die Leser "
    "an den Gates sehen nur die Hardware-UID des Chips, nie die tray_uuid "
    "einer Bambu-Spule. Ohne dieses Feld findet der Drucker die Spule nicht, "
    "die auf der Waage längst erkannt wird.\n\n"
    "Eine Bambu-Spule trägt zwei Chips, also zwei UIDs. Die Liste wächst von "
    "selbst: einmal jede Seite auflegen, danach antwortet die Spule an beiden "
    "Gates.\n\n"
    "Die Waage schreibt dabei in jede Spule, die sie erkennt, nicht erst beim "
    "Verknüpfen. Steht die UID schon drin, geht keine Anfrage mehr raus. Fehlt "
    "das Feld, legt die Waage es beim ersten Schreiben an.",
    "On: the hardware UID of the chip currently on the reader goes into the "
    "rfid_tag extra field as well, as a comma separated list. The binding "
    "itself stays untouched in the field selected above.\n\n"
    "Happy Hare on a Voron reads rfid_tag and nothing else, and the readers at "
    "its gates only ever see the chip's hardware UID, never the tray_uuid of a "
    "Bambu spool. Without this field the printer cannot find the spool the "
    "scale recognises perfectly well.\n\n"
    "A Bambu spool carries two chips and therefore two UIDs. The list grows on "
    "its own: put each side on the reader once and the spool answers at both "
    "gates.\n\n"
    "The scale writes this into every spool it recognises, not only when a "
    "link is made. Once the UID is in there, no request goes out again. If the "
    "field is missing, the scale creates it on the first write." },  // STR_HW_UID_WRITE_INFO

  // ── A link that could not use the selected source ──
  { "Tag-Quelle nicht verfügbar", "Tag source unavailable" },  // STR_TF_NOREL_TITLE
  { "Dieser Spoolman hat noch keine eigene Tag-Relation - die gibt es erst ab "
    "v0.27. Als Quelle sind aber die nativen Tags gewählt.\n\n"
    "Der Tag wurde deshalb in das Extra-Feld tag geschrieben. Die Spule wird "
    "damit gefunden, nur nicht auf dem schnellsten Weg.\n\n"
    "Dauerhaft besser: Spoolman auf v0.27 oder neuer aktualisieren. Dann zieht "
    "die Waage die Bindung beim nächsten Verknüpfen von selbst in die Relation "
    "um.",
    "This Spoolman has no tag relation of its own yet - that arrives in v0.27. "
    "The selected source is native tags all the same.\n\n"
    "The tag went into the extra field tag instead. The spool is found by it, "
    "just not by the fastest route.\n\n"
    "Better for good: update Spoolman to v0.27 or newer. The scale then moves "
    "the binding into the relation by itself, on the next link." },  // STR_TF_NOREL_TEXT

  // ── The tag on the other flange ──
  { "Zweites Tag abfragen", "Ask for a second tag" },  // STR_TAG2_ASK
  { "Nach dem Verknüpfen",  "Right after a link" },  // STR_TAG2_ASK_SUB
  { "An: nach jedem erfolgreichen Verknüpfen fragt die Waage nach einem "
    "zweiten Tag. Spule umdrehen, Tag auflegen, fertig - es geht an dieselbe "
    "Spule wie das erste.\n\n"
    "Der Wunsch dahinter war ein zweiter Leser, einer je Gehäuseseite. Das "
    "gibt die Hardware nicht her, also macht hier ein Ablauf, was sonst ein "
    "Bauteil täte.\n\n"
    "Bei einer Bambu-Spule tragen beide Chips dieselbe tray_uuid, die zweite "
    "Chip-UID käme also ohnehin irgendwann dazu. Die Frage sagt nur, wann der "
    "Moment dafür ist. Zwei NTAGs teilen dagegen gar nichts, und ohne die "
    "Frage müsste die Spule ein zweites Mal von Hand gesucht werden.\n\n"
    "Die Zeile erscheint nur, wo die gewählte Quelle mehr als ein Tag halten "
    "kann. Ob das zweite Tag auch beschrieben wird, entscheidet weiterhin die "
    "Einstellung zum Tag-Schreiben.",
    "On: after every successful link the scale asks for a second tag. Turn the "
    "spool over, put the tag on the reader, done - it goes to the same spool "
    "as the first one.\n\n"
    "What was asked for was a second reader, one per side of the case. The "
    "hardware has one, so here a flow does what a part would have done.\n\n"
    "On a Bambu spool both chips carry the same tray uuid, so the second chip "
    "uid would turn up eventually anyway. The question only says when that "
    "moment is. Two NTAGs share nothing at all, and without it the spool has "
    "to be looked up by hand a second time.\n\n"
    "The row only appears where the selected source can hold more than one "
    "tag. Whether the second tag is written as well is still decided by the "
    "tag writing setting." },  // STR_TAG2_ASK_INFO
  { "Zweites Tag", "Second tag" },  // STR_TAG2_TITLE
  { "Spule umdrehen und das zweite Tag auflegen",
    "Turn the spool over and place the second tag" },  // STR_TAG2_PROMPT
  { "Schließt in %d s",      "Closes in %d s" },  // STR_TAG2_CLOSES_IN
  { "Fertig",                "Done" },  // STR_TAG2_BTN_DONE
  { "Zweites Tag verknüpft", "Second tag linked" },  // STR_TAG2_LINKED

  // ── A device built without a load cell ──
  { "Keine Waage angeschlossen", "No scale connected" },  // STR_NO_SCALE
  { "Waage vorhanden",           "Scale fitted" },  // STR_SCALE_FITTED
  { "An: das Gerät hat eine Wiegezelle und verhält sich wie bisher.\n\n"
    "Aus: der ganze Waagenteil verschwindet. Der NAU7802 wird beim Start gar "
    "nicht erst gesucht, der Hauptbildschirm zeigt statt der Gewichte einen "
    "Hinweis und trägt an der Stelle von TARE nichts mehr, der Knopf "
    "\"Gewicht updaten\" wird zum Lagerort-Knopf, und Kalibrierung und "
    "Beutelgewicht verschwinden aus diesem Menü.\n\n"
    "Gedacht für ein Gerät, das nur aus Display und Leser gebaut ist: Tag "
    "auflegen, Spule sehen, Lagerort und Drucker zuordnen. Ohne diesen "
    "Schalter meldet so ein Gerät dauerhaft einen Defekt, den es nicht hat."
    "\n\n"
    "Die Umstellung braucht einen Neustart.",
    "On: the device has a load cell and behaves exactly as before.\n\n"
    "Off: the whole weighing side disappears. The NAU7802 is not even looked "
    "for at startup, the main screen carries a note instead of the weights and "
    "nothing where TARE used to be, the \"Update weight\" button becomes the "
    "location button, and calibration and bag weight leave this menu.\n\n"
    "Meant for a device built from display and reader alone: hold a tag "
    "against it, see the spool, give it a location and a printer. Without this "
    "switch such a device reports a fault it does not have, for good.\n\n"
    "Changing it needs a restart." },  // STR_SCALE_FITTED_INFO
  { "Ohne Waage | Mehr", "No scale | More" },  // STR_TILE_SCALE_SUB_OFF
  { "Waage vorhanden",   "Scale fitted" },  // STR_W_SCALE_FITTED
  { "Aus, wenn das Gerät nur aus Display und Leser besteht. Braucht einen "
    "Neustart.",
    "Off if the device is display and reader only. Needs a restart." },  // STR_W_SCALE_FITTED_HINT
  { "abgeschaltet", "switched off" },  // STR_W_S_SCALE_OFF

  { "Passwort", "Password" },  // STR_WEB_PASS
  { "Gesetzt - der Browser fragt danach",
    "Set - the browser asks for it" },  // STR_WEB_PASS_SET
  { "Nicht gesetzt", "Not set" },  // STR_WEB_PASS_UNSET
  { "Schützt die Bereiche Einstellungen und Gerät im Browser: Backend, "
    "Einstellungen, Tags, Logs und Firmware. Ohne Passwort darf jedes Gerät "
    "im Netz diese Bereiche nutzen, sobald sie eingeschaltet sind - auch "
    "Firmware flashen.\n\n"
    "4 bis 8 Ziffern. Der Browser fragt danach, der Benutzername ist egal. "
    "Leer speichern entfernt das Passwort.",
    "Protects the Settings and Device sections in the browser: backend, "
    "settings, tags, logs and firmware. Without a password any device on the "
    "network can use those sections once they are switched on - firmware "
    "upload included.\n\n"
    "4 to 8 digits. The browser asks for it, the user name does not matter. "
    "Save empty to remove the password." },  // STR_WEB_PASS_INFO
  { "Web-Passwort", "Web password" },  // STR_WEB_PASS_TITLE
  { "4 bis 8 Ziffern. Leer speichern entfernt das Passwort.",
    "4 to 8 digits. Save empty to remove the password." },  // STR_WEB_PASS_HINT
  { "Passwort",      "Password" },  // STR_W_R_PASSWORD
  { "gesetzt",       "set" },  // STR_W_S_SET
  { "nicht gesetzt", "not set" },  // STR_W_S_NOTSET
  { "Ohne Passwort kann jedes Gerät im Netz die eingeschalteten Bereiche nutzen, "
    "Firmware flashen eingeschlossen. Setzen am Gerät unter",
    "Without a password any device on the network can use the sections that "
    "are on, firmware upload included. Set one on the device under" },  // STR_W_PASS_NOTE
  { "Passwort nötig: beliebiger Benutzername, das Web-Passwort der Waage.",
    "Password required: any user name, the scale's web password." },  // STR_W_AUTH_NEEDED
  { "Diese Adresse gehört nicht zur Waage. Bitte über die IP-Adresse oder den "
    "Gerätenamen aufrufen.",
    "This address does not belong to the scale. Open it by IP address or by "
    "its device name." },  // STR_W_BAD_HOST
  { "Anfrage von einer fremden Seite abgelehnt.",
    "Request from a foreign page refused." },  // STR_W_BAD_ORIGIN
  { "%d Spulen", "%d spools" },  // STR_SPOOLS_COUNT
  { "Beide Tags gehören jetzt zu dieser Spule.",
    "Both tags now belong to this spool." },  // STR_TAG2_LINKED_INFO
  { "Zweites Tag nicht verknüpft", "Second tag not linked" },  // STR_TAG2_FAILED
  { "Spule #%d verliert das Tag.",
    "Spool #%d loses the tag." },  // STR_TAGMOVE_HINT
  { "Umhängen",                "Move" },  // STR_TAGMOVE_BTN
  { "Umhängen fehlgeschlagen", "Move failed" },  // STR_TAGMOVE_FAILED
  { "Hängt an:",               "On spool:" },  // STR_TAGMOVE_FROM
  { "Umhängen zu:",            "Move to:" },  // STR_TAGMOVE_TO
  { "%d Min",                  "%d min" },  // STR_MINUTES_FMT
  { "%d T.",                   "%d d" },  // STR_DAYS_ABBR_FMT
  { "%.0f g neu",              "%.0f g new" },  // STR_NEW_SPOOL_WEIGHT_FMT
  { "Diff",                    "Diff" },  // STR_LBL_DIFF_CAP
  { "Datei wählen",            "Choose file" },  // STR_W_FW_CHOOSE
  { "Keine Datei gewählt",     "No file chosen" },  // STR_W_FW_NOFILE
  { "Wartung (Firmware, Logs, Tags)",
    "Maintenance (firmware, logs, tags)" },  // STR_W_R_MAINT_GATE
  { "AMS-Ansicht", "AMS view" },  // STR_AMS_BTN_VIEW
  { "%s -> Fenster für die Zuordnung öffnen?",
    "%s -> open the assignment window?" },  // STR_AMSV_WINDOW_HEAD
  { "Fenster öffnen", "Open window" },  // STR_AMSV_BTN_WINDOW
  { "Gespeichert - Test übersprungen, das Gerät ist beschäftigt",
    "Saved - test skipped, the device is busy" },  // STR_W_HOST_SAVED_ONLY
  { "Bereits mit einem WLAN verbunden.",
    "Already connected to WiFi." },  // STR_WIFI_ALREADY_CONNECTED
  { "WLAN ändern",                  "Change WiFi" },  // STR_BTN_WIFI_CHANGE
  { "Per Handy einrichten",         "Set up by phone" },  // STR_BTN_WIFI_PORTAL
  { "WLAN per Handy einrichten", "Set up WiFi by phone" },  // STR_PORTAL_TITLE
  { "1. WLAN der Waage beitreten", "1. Join the scale's WiFi" },  // STR_PORTAL_STEP_JOIN
  { "2. Seite öffnen",              "2. Open the page" },  // STR_PORTAL_STEP_OPEN
  { "WLAN: %s",                     "WiFi: %s" },  // STR_PORTAL_NET_FMT
  { "Passwort: %s",                 "Password: %s" },  // STR_PORTAL_PASS_FMT
  { "Öffnet sich meist von selbst", "Usually opens by itself" },  // STR_PORTAL_OPENS_ITSELF
  { "Meldet das Handy \"kein Internet\", verbunden bleiben.",
    "If the phone reports \"no internet\", stay connected." },  // STR_PORTAL_ANDROID_HINT
  { "Warte auf Eingabe am Handy...", "Waiting for the phone..." },  // STR_PORTAL_WAITING
  { "Daten empfangen, verbinde gleich...",
    "Received, connecting in a moment..." },  // STR_PORTAL_RECEIVED
  { LV_SYMBOL_WARNING "  Das WLAN der Waage konnte nicht starten.",
    LV_SYMBOL_WARNING "  The scale's WiFi could not start." },  // STR_PORTAL_START_FAILED
  { "Wähle das WLAN, mit dem sich die Waage verbinden soll.",
    "Choose the WiFi network the scale should join." },  // STR_PORTAL_PAGE_INTRO
  { "Netzwerk",     "Network" },  // STR_PORTAL_PAGE_NETWORK
  { "Bitte wählen", "Please choose" },  // STR_PORTAL_PAGE_CHOOSE
  { "Oder Namen eingeben (verstecktes Netz)",
    "Or type its name (hidden network)" },  // STR_PORTAL_PAGE_OTHER
  { "Passwort",  "Password" },  // STR_PORTAL_PAGE_PASS
  { "Verbinden", "Connect" },  // STR_PORTAL_PAGE_SUBMIT
  { "Die Waage verbindet sich jetzt mit %s. Das Ergebnis erscheint auf ihrem Display, dieses WLAN schaltet sich dabei ab.",
    "The scale is now connecting to %s. The result appears on its display, and this WiFi network switches off." },  // STR_PORTAL_PAGE_DONE
  { "Bitte ein Netzwerk wählen oder seinen Namen eingeben (höchstens 32 Zeichen).",
    "Please choose a network or type its name (32 characters at most)." },  // STR_PORTAL_PAGE_ERR_SSID
  { "Das Passwort hat 8 bis 64 Zeichen, bei einem offenen Netz bleibt es leer.",
    "The password has 8 to 64 characters, or stays empty for an open network." },  // STR_PORTAL_PAGE_ERR_PASS
  { "API-Key fehlt noch", "API key still missing" },  // STR_BB_KEY_MISSING
  { "API-Key abgelehnt",  "API key rejected" },  // STR_BB_KEY_REJECTED

  // AMS view: info mode and the detail card
  { "Info", "Info" },  // STR_AMSV_INFO
  { "Fach antippen zeigt die Spule",
    "Tap a bay to see its spool" },  // STR_AMSV_INFO_HINT
  { "Der externe Halter kann nicht zugewiesen werden",
    "The external holder cannot be assigned" },  // STR_AMSV_EXT_NO_PICK
  { "%s - Fach %d", "%s - bay %d" },  // STR_AMSD_BAY
  { "Restmenge",    "Remaining" },  // STR_AMSD_REMAINING
  { "%s von %s",    "%s of %s" },  // STR_AMSD_OF
  { "Kein Gewicht im Backend hinterlegt",
    "No weight stored in the backend" },  // STR_AMSD_NO_WEIGHT
  { "Keine Spule im Backend verknüpft",
    "No spool linked in the backend" },  // STR_AMSD_NO_SPOOL
  { "Details werden geladen ...", "Loading details ..." },  // STR_AMSD_LOADING
  { "Details nicht abrufbar",     "Details unavailable" },  // STR_AMSD_FAIL
  { "Ersatz %s",                  "Backup %s" },  // STR_AMSD_BACKUP
  { "Trocknung von heute für\ndiese Spule speichern?",
    "Record today's drying for\nthis spool?" },  // STR_AMSD_DRIED_Q
  { "Wird gespeichert ...",     "Saving ..." },  // STR_AMSD_SAVING
  { "Speichern fehlgeschlagen", "Saving failed" },  // STR_AMSD_WRITE_FAIL

  // The caption the main screen and More Info used to spell out as a literal.
  { "Material", "Material" },  // STR_LBL_MATERIAL

  // More captions that used to be literals, for the same reason.
  { "Status",             "Status" },  // STR_LBL_STATUS
  { "Status",             "Status" },  // STR_WIFI_ROW_STATUS
  { "Gateway",            "Gateway" },  // STR_WIFI_ROW_GATEWAY
  { "Name",               "Name" },  // STR_IP_BAR_NAME
  { "%s Server",          "%s Server" },  // STR_SERVER_TITLE
  { "%s UUID",            "%s UUID" },  // STR_BACKEND_UUID
  { "Language / Sprache", "Language / Sprache" },  // STR_LANG_SCREEN_TITLE
  { "DEL",                "DEL" },  // STR_KEY_DEL

  // AMS detail card: drying for the whole unit, and the material conflict hint
  { "Trocknung von heute speichern?",
    "Record today's drying?" },  // STR_AMSD_DRIED_Q_ALL
  { "Alle %d Spulen in %s", "All %d spools in %s" },  // STR_AMSD_DRIED_ALL
  { "Nur diese Spule",      "This spool only" },  // STR_AMSD_DRIED_ONE
  { "%d Spulen werden gespeichert ...",
    "Saving %d spools ..." },  // STR_AMSD_BATCH_RUNNING
  { "%d von %d gespeichert", "%d of %d saved" },  // STR_AMSD_BATCH_DONE
  { "Trocknet %d min",       "Drying %d min" },  // STR_AMSV_DRYING_MIN
  { "Trocknet",              "Drying" },  // STR_AMSV_DRYING
  { "Drucker meldet %s - Zuordnung im Backend prüfen",
    "Printer reports %s - check the assignment in the backend" },  // STR_AMSD_TYPE_CONFLICT
  { "Snapmaker-Tags lesen", "Read Snapmaker tags" },  // STR_W_SNAPMAKER
  { "Versucht bei einem 4-Byte-Tag, der kein Bambu-Tag ist, die Snapmaker-Schlüssel und liest Material und Farbe vom Tag. Kostet jeden anderen 4-Byte-Tag etwa eine halbe Sekunde beim Auflegen. Aus lassen, wenn keine Snapmaker-Spulen im Haus sind.",
    "Tries Snapmaker's keys on a 4 byte tag that is not a Bambu tag and reads material and colour off the tag. Costs every other 4 byte tag about half a second when it is put down. Leave it off if there are no Snapmaker spools around." },  // STR_W_SNAPMAKER_HINT
  { "Einmalig kurz per USB aktualisieren",
    "A quick one-time update over USB" },  // STR_PART_HINT_TITLE
  { "Für künftige Updates mit neuen Funktionen muss der Speicherbereich für die Firmware vergrößert werden. Das geht nur einmalig per USB-Kabel über den Web-Flasher: etwa 2 Minuten, alle Einstellungen bleiben erhalten. Danach kommen Updates wieder wie gewohnt drahtlos.",
    "For future updates with new features, the storage area for the firmware has to be enlarged. That only works once over a USB cable with the web flasher: about 2 minutes, every setting is kept. After that, updates arrive over the air as usual." },  // STR_PART_HINT_TEXT
  { "Layout",   "Layout" },  // STR_W_R_LAYOUT
  { "aktuell",  "current" },  // STR_W_S_LAYOUT_NEW
  { "veraltet", "outdated" },  // STR_W_S_LAYOUT_OLD
  { "Einmal per USB über den Web Flasher neu flashen bringt das aktuelle Layout. Die Einstellungen bleiben dabei erhalten.",
    "One flash over USB with the web flasher brings the current layout. Your settings are kept." },  // STR_W_S_LAYOUT_OLD_HINT
  { "Firmware",                                "Firmware" },  // STR_W_R_FIRMWARE
  { "%s von %s MB",                            "%s of %s MB" },  // STR_W_S_MB_OF
  { "Datenbereich", "Data area" },  // STR_W_R_DATA_AREA
  { "%s MB, noch nicht genutzt", "%s MB, not used yet" },  // STR_W_S_DATA_UNUSED
  { "nicht vorhanden",                         "not present" },  // STR_W_S_NONE
  { "Absturzspeicher", "Crash dump" },  // STR_W_R_COREDUMP
  { "Nicht verknüpft: keine Verbindung", "Not linked: no connection" },  // STR_LINK_NO_CONNECTION
  { "Unlink fehlgeschlagen: keine Verbindung", "Not unlinked: no connection" },  // STR_UNLINK_NO_CONNECTION
  { "Keine Verbindung", "No connection" },  // STR_NO_CONNECTION
  { "Keine Verbindung zu Spoolman", "No connection to Spoolman" },  // STR_NO_CONNECTION_TO
  { "Keine Verbindung zum Server", "No connection to the server" },  // STR_SERVER_DOWN_TITLE
  { "Der Server hat nicht geantwortet. Prüfe, ob er läuft und ob die Waage im WLAN ist, und versuche es dann noch einmal.",
    "The server did not answer. Check that it is running and that the scale is on the WiFi, then try again." },  // STR_SERVER_DOWN_TEXT
  { "Protokoll schreiben",
    "Write the log" },  // STR_W_R_LOGDEST
  { "Aus",
    "Off" },  // STR_W_S_DEST_OFF
  { "SD-Karte",
    "SD card" },  // STR_W_S_DEST_SD
  { "Intern",
    "Internal" },  // STR_W_S_DEST_INT
  { "Umfang",
    "Scope" },  // STR_W_R_LOGLVL
  { "Knapp",
    "Minimal" },  // STR_W_S_LVL_MIN
  { "Normal",
    "Normal" },  // STR_W_S_LVL_NORM
  { "Ausführlich",
    "Verbose" },  // STR_W_S_LVL_VERB
  { "Interner Speicher",
    "Internal storage" },  // STR_W_LOG_INTERNAL
  { "{a} von {b} Zeilen",
    "{a} of {b} lines" },  // STR_W_LOG_LINES_OF
  { "Alle",
    "All" },  // STR_W_LOG_SRC_ALL
  { "Nicht verfügbar",
    "Not available" },  // STR_W_LOG_INT_NONE
  { "Der interne Speicher fasst 4.096 Zeilen und überschreibt die ältesten. Das sind etwa zwei Tage im Umfang \"Normal\" und mehrere Stunden im Umfang \"Ausführlich\".",
    "The internal storage holds 4,096 lines and overwrites the oldest. That is about two days at normal scope and several hours at verbose." },  // STR_W_LOG_INT_NOTE
  { "Spule hat sich geändert, Liste neu geladen",
    "That spool changed, the list was reloaded" },  // STR_LIST_SPOOL_CHANGED
  { "Stand: %02d:%02d (vor %s min)",
    "As of %02d:%02d (%s min ago)" },  // STR_LIST_AS_OF
  { "Neu laden",
    "Reload" },  // STR_LIST_RELOAD
  { "Tag wird beschrieben",
    "Writing the tag" },  // STR_TW_BUSY_WRITE
  { "Tag wird gelöscht",
    "Erasing the tag" },  // STR_TW_BUSY_ERASE
  { "Spule bitte liegen lassen, bis die Bestätigung kommt.",
    "Please leave the spool where it is until this is confirmed." },  // STR_TW_BUSY_HINT

  // Tag page in the browser: a MIFARE tag, and the spool the scale shows
  { "Nur lesbar, und nichts darauf, was die Waage kennt.",
    "Read-only, and nothing on it this scale knows." },  // STR_W_TAG_NOREC
  { "Tray-UUID",           "Tray UUID" },  // STR_W_TAG_TRAY
  { "Spule auf der Waage", "Spool on the scale" },  // STR_W_TAG_ONSCALE
  { "Die Waage zeigt gerade keine Spule.",
    "The scale shows no spool right now." },  // STR_W_TAG_NOSPOOL

  // Tag view on the device, from the NFC chip in the header
  { "NFC-Tag",   "NFC tag" },  // STR_TV_TITLE
  { "UID",       "UID" },  // STR_TV_UID
  { "Chip",      "Chip" },  // STR_TV_CHIP
  { "leer",      "blank" },  // STR_TV_FMT_BLANK
  { "unbekannt", "unknown" },  // STR_TV_FMT_UNKNOWN
  { "keins",     "none" },  // STR_TV_FMT_NONE
  { "Auf dem Tag steht nichts. Er kann beschrieben werden.",
    "There is nothing on the tag. It can be written." },  // STR_TV_BLANK_NOTE
  { "Kein Tag auf dem Leser. Leg einen auf, er erscheint hier sofort.",
    "No tag on the reader. Put one down and it shows up here right away." },  // STR_TV_PLACE
  { "Der NFC-Leser antwortet gerade nicht. Tags werden erst wieder gelesen, wenn er zurück ist.",
    "The NFC reader is not answering right now. Tags are read again once it is back." },  // STR_TV_READER_DOWN
  { "Spule #%d schreiben", "Write spool #%d" },  // STR_TV_WRITE
  { "Keine Spule erkannt", "No spool recognised" },  // STR_TV_NOSPOOL
  { "Tag zu klein",        "Tag too small" },  // STR_TV_TOOSMALL
  { "Tag löschen?",        "Erase the tag?" },  // STR_TV_ERASE_TITLE
  { "Was darauf steht, geht verloren. Eine Verknüpfung mit einer Spule bleibt bestehen.",
    "Whatever is on it is lost. A link to a spool stays as it is." },  // STR_TV_ERASE_HINT

  // Tag page in the browser: linking the tag on the reader without writing it
  { "Nur verknüpfen", "Link only" },  // STR_W_TAG_LINKONLY
  { "Dieser Tag ist nur lesbar. Verknüpfen geht trotzdem.",
    "This tag can only be read. It can still be linked." },  // STR_W_TAG_RO_LINK
  { "Spule #%d ist schon mit Tag %s verknüpft. Stattdessen diesen Tag verknüpfen? Der bisherige verliert die Verknüpfung.",
    "Spool #%d is already linked to tag %s. Link this tag instead? The old one loses its link." },  // STR_W_TL_ASK_REPLACE
  { "Spule #%d ist schon mit Tag %s verknüpft. Diesen Tag dazu verknüpfen? Beide führen danach zur Spule.",
    "Spool #%d is already linked to tag %s. Link this tag as well? Both lead to the spool afterwards." },  // STR_W_TL_ASK_ADD
  { "Nicht angenommen: es läuft schon eine Verknüpfung, oder Spule oder Tag fehlen.",
    "Not accepted: a link is already running, or the spool or the tag is missing." },  // STR_W_TL_REFUSED
  { "Verknüpfe mit Spule #%d ...", "Linking to spool #%d ..." },  // STR_W_TL_BUSY
  { "Tag mit Spule #%d verknüpft.", "Tag linked to spool #%d." },  // STR_W_TL_OK
  { "Der Tag ist schon mit Spule #%d verknüpft.", "The tag is already linked to spool #%d." },  // STR_W_TL_ALREADY
  { "Der Tag gehört zu Spule #%d. Dort zuerst die Verknüpfung lösen.",
    "The tag belongs to spool #%d. Unlink it there first." },  // STR_W_TL_HELD
  { "Auf dem Leser liegt inzwischen ein anderer Tag. Nichts verknüpft.",
    "A different tag is on the reader now. Nothing was linked." },  // STR_W_TL_CHANGED
  { "Der Server hat die Verknüpfung abgelehnt.", "The server refused the link." },  // STR_W_TL_FAILED
  { "%s | Vorlage #%d", "%s | template #%d" },  // STR_COPY_CARD_TEMPLATE
  { "Neue Spule: %.0f g netto | leer %.0f g", "New spool: %.0f g net | empty %.0f g" },  // STR_COPY_CARD_WEIGHT
  { "Anlegen", "Create" },  // STR_COPY_CARD_CREATE

  // Bluetooth: the Connection tile, the screen behind it, the device scan
  { "Bluetooth",                  "Bluetooth" },  // STR_BT_TITLE
  { "Bluetooth nutzen",           "Use Bluetooth" },  // STR_BT_SWITCH
  { "Funk nur bei Bedarf an", "Radio only on when needed" },  // STR_BT_SWITCH_SUB
  { "Bluetooth-Geräte suchen...", "Scanning for Bluetooth devices..." },  // STR_BT_SCANNING
  { "Keine Geräte gefunden", "No devices found" },  // STR_BT_NONE_FOUND
  { "(ohne Namen)",               "(no name)" },  // STR_BT_UNNAMED
  { "Bluetooth konnte nicht gestartet werden. Zu wenig freier Speicher, siehe Log.",
    "Bluetooth could not be started. Not enough free memory, see the log." },  // STR_BT_INIT_FAILED
  { "Aus: kein Bluetooth, nichts läuft im Hintergrund. An: Funktionen wie die Gerätesuche starten den Funk bei Bedarf und geben ihn danach wieder frei. Die Suche zeigt, was in Reichweite ist. Verbunden wird nur zum Drucken, mit dem eingerichteten Drucker. Nach dem Einschalten startet die Waage einmal neu.",
    "Off: no Bluetooth, nothing runs in the background. On: features such as the device scan start the radio when needed and release it afterwards. The scan lists what is in range. A connection is only made to print, to the printer that is set up. After switching it on, the scale restarts once." },  // STR_BT_HELP
  { "Geräte",                "Devices" },  // STR_BT_DEVICES
  { "Noch nicht gesucht",    "Not searched yet" },  // STR_BT_DEVICES_NONE_YET
  { "%d in Reichweite",      "%d in range" },  // STR_BT_DEVICES_FMT
  { "stark",                 "strong" },  // STR_BT_SIG_STRONG
  { "mittel",                "medium" },  // STR_BT_SIG_MEDIUM
  { "schwach",               "weak" },  // STR_BT_SIG_WEAK
  { "Adresse",               "Address" },  // STR_BT_CARD_ADDRESS
  { "Signal",                "Signal" },  // STR_BT_CARD_SIGNAL
  { "Schließen",             "Close" },  // STR_BT_CLOSE
  { "Als Drucker",           "As printer" },  // STR_BT_CARD_USE_PRINTER
  { "Eingestellter Drucker", "The printer" },  // STR_BT_CARD_IS_PRINTER
  { "Entfernen",             "Remove" },  // STR_BT_CARD_FORGET_PRINTER

  // The label printer: its screen, its rows, what a print came back with
  { "Drucker", "Printer" },  // STR_PRN_TITLE
  { "Kein Drucker", "No printer" },  // STR_PRN_NONE
  { "Gerät", "Device" },  // STR_PRN_DEVICE
  { "Keines gewählt, auf der Gerätekarte wählen", "None picked, pick one on the device card" },  // STR_PRN_DEVICE_NONE
  { "Modell", "Model" },  // STR_PRN_MODEL
  { "(experimentell, ungetestet)", "(experimental, untested)" },  // STR_PRN_EXPERIMENTAL
  { "Etikett", "Label stock" },  // STR_PRN_MEDIA
  { "%u x %u mm", "%u x %u mm" },  // STR_PRN_MEDIA_FMT
  { "Testdruck", "Test print" },  // STR_PRN_TEST
  { "Rahmen, Name und QR-Code auf dem eingelegten Etikett", "Frame, name and QR code on the loaded label" },  // STR_PRN_TEST_SUB
  { "Drucker entfernen", "Remove printer" },  // STR_PRN_FORGET
  { "Das Etikett wurde an den Drucker übertragen.", "The label was sent to the printer." },  // STR_PRN_OK
  { "Kein Drucker gewählt.", "No printer picked." },  // STR_PRN_ERR_NO_PRINTER
  { "Das Etikett konnte nicht gerendert werden.", "The label could not be rendered." },  // STR_PRN_ERR_RASTER
  { "Das Etikett ist breiter als der Druckkopf.", "The label is wider than the print head." },  // STR_PRN_ERR_TOO_WIDE
  { "Das Etikett passt nicht zum eingelegten Format.", "The label does not match the loaded stock." },  // STR_PRN_ERR_MEDIA
  { "Bluetooth ist aus.", "Bluetooth is off." },  // STR_PRN_ERR_BLE_OFF
  { "Der Drucker antwortet nicht. Ist er eingeschaltet und in Reichweite?",
    "The printer does not answer. Is it on and in range?" },  // STR_PRN_ERR_CONNECT
  { "Das Gerät ist kein unterstützter Drucker.", "The device is not a supported printer." },  // STR_PRN_ERR_NOT_PRINTER
  { "Die Verbindung ließ sich nicht trennen. Bitte neu starten.",
    "The link would not close. Please restart." },  // STR_PRN_ERR_STUCK
  { "Die Übertragung ist abgebrochen.", "The transfer was cut off." },  // STR_PRN_ERR_WRITE
  { "Der Drucker wird auf der Gerätekarte gewählt. Modell und Etikett passen den Druck an den Druckkopf und das eingelegte Etikett an; der Testdruck zeigt, ob beides stimmt. Beim Drucken steht die Waage einige Sekunden.",
    "The printer is picked on the device card. Model and label stock fit the print to the head and the loaded label; the test print shows whether both are right. The scale pauses for a few seconds while printing." },  // STR_PRN_HELP

  // The printer page in the browser
  { "Drucker", "Printer" },  // STR_W_NAV_PRINTER
  { "Nur bei Bedarf an: der Funk läuft, während ein Gerät ihn braucht, und wird danach freigegeben. Nach dem Einschalten startet die Waage einmal neu.",
    "Only when needed: the radio runs while a device needs it and is released afterwards. After switching it on, the scale restarts once." },  // STR_W_P_BLE_HINT
  { "Unterstützte Drucker", "Supported printers" },  // STR_W_P_SUPPORTED
  { "getestet",             "tested" },  // STR_W_P_TESTED
  { "Thermodrucker der Phomemo-M-Serie über Bluetooth, den TYPONOS PM240 (experimentell) über die Druckbrücke im WLAN. Weitere Modelle kommen mit Rückmeldungen aus der Community.",
    "Phomemo M-series thermal printers over Bluetooth, the TYPONOS PM240 (experimental) through the print bridge on the Wi-Fi. More models come with feedback from the community." },  // STR_W_P_SUPPORTED_HINT
  { "Geräte in Reichweite", "Devices in range" },  // STR_W_P_DEVICES
  { "Geräte suchen",        "Scan for devices" },  // STR_BT_SCAN_WEB
  { "Die Suche läuft auf der Waage und dauert etwa 5 Sekunden; solange steht sie.",
    "The scan runs on the scale and takes about 5 seconds; the scale pauses meanwhile." },  // STR_W_P_SCAN_HINT
  { "Breite quer zum Druckkopf mal Länge in Laufrichtung, wie auf der Rolle angegeben.",
    "Width across the head by length along the feed, as printed on the roll." },  // STR_W_P_MEDIA_HINT
  { "Druckt Rahmen, Name und QR-Code auf das eingelegte Etikett. Das Ergebnis erscheint auch auf der Waage.",
    "Prints a frame, the name and a QR code on the loaded label. The verdict also shows on the scale." },  // STR_W_P_TEST_HINT
  { "Letzter Testdruck",               "Last test print" },  // STR_W_P_LAST_TEST
  { "An die Waage übergeben",          "Handed to the scale" },  // STR_W_P_QUEUED
  { "Etikett drucken",                 "Print label" },  // STR_PRN_LABEL_PRINT
  { "Keine bekannte Spule aufgelegt.", "No known spool on the pad." },  // STR_PRN_ERR_NO_SPOOL
  // The captions on a printed label, short: the lines are 16 px on a 40 mm roll
  { "Farbe", "Colour" },  // STR_LBL_L_COLOR
  { "Etikett wird erstellt...",
    "Preparing the label..." },  // STR_PRN_PH_RENDER
  { "Drucker wird gesucht...",
    "Looking for the printer..." },  // STR_PRN_PH_FIND
  { "Verbinde mit dem Drucker...",
    "Connecting to the printer..." },  // STR_PRN_PH_CONNECT
  { "Etikett wird gesendet",
    "Sending the label" },  // STR_PRN_PH_SEND
  { "Drucker druckt...",
    "The printer is printing..." },  // STR_PRN_PH_AWAIT
  { "Gedruckt",
    "Printed" },  // STR_PRN_DONE_TITLE
  { "Der Drucker hat den Druck bestätigt.",
    "The printer confirmed the print." },  // STR_PRN_DONE_MSG
  { "Gesendet",
    "Sent" },  // STR_PRN_UNCONF_TITLE
  { "Der Drucker hat den Druck nicht bestätigt. Papier und Deckel prüfen.",
    "The printer did not confirm the print. Check the paper and the lid." },  // STR_PRN_UNCONF_MSG
  { "Nicht gedruckt",
    "Not printed" },  // STR_PRN_FAIL_TITLE
  { "Nur Geräte mit Namen. Fehlt deins? Näher an die Waage bringen und neu suchen.",
    "Only devices with a name. Yours is missing? Bring it closer to the scale and scan again." },  // STR_BT_FILTER_NOTE
  { "Alle anzeigen (+%d ohne Namen)",
    "Show all (+%d without a name)" },  // STR_BT_SHOW_ALL_FMT
  { "Nur Geräte mit Namen",
    "Only devices with a name" },  // STR_BT_SHOW_NAMED
  { "Anleitung",
    "Manual" },  // STR_QR_DOCS_TITLE
  { "Einrichtung, Funktionen, häufige Fragen",
    "Setup, features, common questions" },  // STR_QR_DOCS_DESC
  { "Auf der Waage",
    "On the scale" },  // STR_W_C_ONSCALE
  { "NFC-Tag",
    "NFC tag" },  // STR_W_TAG_BADGE_TAG
  { "Vorschau",
    "Preview" },  // STR_W_TAG_PREVIEW
  { "Kein Eintrag in %s für diesen Tag.",
    "No record in %s for this tag." },  // STR_W_TAG_NOTLINKED
  { "Spulen-ID",
    "Spool ID" },  // STR_W_TAG_SPOOLID
  { "Protokoll",
    "Protocol" },  // STR_W_TAG_PROTO
  { "Rohdaten",
    "Raw data" },  // STR_W_TAG_RAW
  { "Rohdaten des Tags",
    "Raw tag data" },  // STR_W_TAG_RAW_TITLE
  { "Kopieren",
    "Copy" },  // STR_W_COPY
  { "Kopiert",
    "Copied" },  // STR_W_COPIED
  { "Schreibe...",
    "Writing..." },  // STR_W_TW_BUSY_BTN
  { "Tag auf dem Leser liegen lassen",
    "Keep the tag on the reader" },  // STR_W_TW_KEEP
  { "Tag auflegen und noch einmal versuchen",
    "Put the tag on and try again" },  // STR_W_TW_RETRY
  { "Zweiten Tag für diese Spule?",
    "A second tag for this spool?" },  // STR_W_T2_OFFER
  { "Etwa für den Halter oder die Box. Beide Tags finden dieselbe Spule.",
    "For the holder or the box, say. Both tags find the same spool." },  // STR_W_T2_OFFER_HINT
  { "Zweiten Tag schreiben",
    "Write a second tag" },  // STR_W_T2_START
  { "Fertig",
    "Done" },  // STR_W_T2_DONE_BTN
  { "Jetzt den zweiten Tag auflegen",
    "Now put the second tag on" },  // STR_W_T2_WAIT
  { "Ersten Tag abnehmen, zweiten auf den Leser legen. Die Waage zeigt dieselbe Frage.",
    "Take the first tag off, put the second on the reader. The scale asks the same." },  // STR_W_T2_WAIT_HINT
  { "Noch %d s",
    "%d s left" },  // STR_W_T2_LEFT
  { "Zweiter Tag wird verknüpft...",
    "Linking the second tag..." },  // STR_W_T2_LINKING
  { "Zweiter Tag verknüpft",
    "Second tag linked" },  // STR_W_T2_OK
  { "Spule #%d wird jetzt von beiden Tags gefunden.",
    "Spool #%d is now found by both tags." },  // STR_W_T2_OK_HINT
  { "Zweiter Tag nicht verknüpft",
    "Second tag not linked" },  // STR_W_T2_FAIL
  { "Kein zweiter Tag aufgelegt.",
    "No second tag was put on." },  // STR_W_T2_EXPIRED
  { "Diesen Tag mit Spule #%d beschreiben?",
    "Write spool #%d to this tag?" },  // STR_W_ASK_WRITE
  { "Auf diesem Tag steht schon etwas",
    "This tag already holds something" },  // STR_W_ASK_OVER_TITLE
  { "Überschreiben mit Spule #%d?",
    "Overwrite it with spool #%d?" },  // STR_W_ASK_OVER
  { "Überschreiben",
    "Overwrite" },  // STR_W_ASK_YES_OVER
  { "Beschreiben",
    "Write" },  // STR_W_ASK_YES_WRITE
  { "Nicht angenommen: es wird schon geschrieben, oder die Spulen-ID fehlt.",
    "Not accepted: a write is already running, or the spool ID is missing." },  // STR_W_TW_REFUSED
  { "Erstnutzung", "First used" },  // STR_LBL_L_FIRST
  { "Angelegt",    "Added" },  // STR_LBL_L_ADDED
  { "TESTDRUCK",   "TEST PRINT" },  // STR_LBL_TEST_BAND
  { "Dieses Feature hat viel Zeit gekostet. Ich freue mich über eine Spende.",
    "This feature took a lot of time. I'd be glad about a donation." },  // STR_LBL_TEST_DONATE
  { "Für OpenSpoolman",             "For OpenSpoolman" },  // STR_OSM_TAG
  { "Bambu-UUID auch in extra.tag", "Bambu UUID also in extra.tag" },  // STR_OSM_TAG_SUB
  { "OpenSpoolman kennt die nativen Tags von Spoolman noch nicht. Es findet eine Bambu-Spule über die UUID im Feld extra.tag.\n\nIst das an, schreibt die Waage die UUID beim Verknüpfen zusätzlich dort hinein und legt das Feld an, falls es fehlt. Andere Tags betrifft das nicht.",
    "OpenSpoolman does not know Spoolman's native tags yet. It finds a Bambu spool by the UUID in the field extra.tag.\n\nWith this on, the scale also writes the UUID there when linking, and creates the field if it is missing. Other tags are not affected." },  // STR_OSM_TAG_INFO
  { "Alles eingerichtet", "All set" },  // STR_EF_HEAD_OK
  { "Es fehlen Felder",   "Fields are missing" },  // STR_EF_HEAD_MISSING
  { "Anlegen",            "Create" },  // STR_EF_BTN_CREATE
  { "Kein Feld nötig",    "No field needed" },  // STR_EF_NATIVE_SUB
  { "Für das Update %s muss der Speicherbereich für die Firmware vergrößert werden. Das geht nur einmalig per USB-Kabel über den Web-Flasher: etwa 2 Minuten, alle Einstellungen bleiben erhalten. Danach kommen Updates wieder wie gewohnt drahtlos.",
    "For the update %s, the storage area for the firmware has to be enlarged. That only works once over a USB cable with the web flasher: about 2 minutes, every setting is kept. After that, updates arrive over the air as usual." },  // STR_PART_HINT_BLOCKED
  { "Später", "Later" },  // STR_PART_HINT_LATER
  { "Web-Flasher", "Web flasher" },  // STR_PART_HINT_QR
  { "%s passt nicht mehr: einmal per USB flashen", "%s no longer fits: flash once over USB" },  // STR_GH_OTA_TOO_BIG
  { "Firmware wird hochgeladen", "Uploading the firmware" },  // STR_W_FW_UPLOADING
  { "Die Datei ist größer als der Speicher dieser Waage ({s}). Einmal per USB über den Web-Flasher aktualisieren, dann passt sie.",
    "The file is larger than the storage of this scale ({s}). Update once over USB with the web flasher, then it fits." },  // STR_W_FW_TOOBIG
  { "Bietet der Flasher \"Install\" statt \"Update\" an, das Häkchen bei \"Erase\" nicht setzen, sonst sind WLAN und Kalibrierung weg.",
    "If the flasher offers \"Install\" instead of \"Update\", leave the \"Erase\" box unticked, or WiFi and calibration are gone." },  // STR_PART_HINT_ERASE
  { "Der Server hat das Anfangsgewicht nicht übernommen. Es gilt weiter der alte Wert.",
    "The server did not accept the initial weight. The old value still stands." },  // STR_INIT_W_FAIL_TEXT
  // Empty spool weight, weighed or typed in (issue #40)
  { "Leergewicht der Spule", "Empty spool weight" },  // STR_TARE_CHOICE_TITLE
  { "Leere Spule wiegen\njetzt auf der Waage: %.0f g", "Weigh the empty spool\non the scale now: %.0f g" },  // STR_TARE_CHOICE_WEIGH
  { "Wert eingeben\nbekannt oder vom Hersteller", "Type in a value\nknown or from the maker" },  // STR_TARE_CHOICE_TYPE
  { "Leergewicht eingeben", "Enter empty spool weight" },  // STR_TARE_ENTER_TITLE
  { "Waage %.0f g\n- Spule %.0f g\n= Rest %.0f g", "Scale %.0f g\n- spool %.0f g\n= %.0f g left" },  // STR_TARE_ENTER_REST
  { "Leergewicht der Spule ohne Filament, %.0f bis %.0f g", "Weight of the spool without filament, %.0f to %.0f g" },  // STR_TARE_ENTER_RANGE
  { "Mehr als auf der Waage liegt", "More than is on the scale" },  // STR_TARE_ENTER_OVER
  // What else a Bambu tag says, on the tag card and the tags page
  { "Trocknen",     "Drying" },  // STR_W_TAG_DRY
  { "Bambu-Code",   "Bambu code" },  // STR_W_TAG_CODE
  { "Zweite Farbe", "Second colour" },  // STR_W_TAG_COLOR2
  // The Bambu catalog's card on the tags page
  { "Bambu-Katalog", "Bambu catalog" },  // STR_W_BCAT_TITLE
  { "Noch nicht geladen.", "Not loaded yet." },  // STR_W_BCAT_NONE
  { "%d Farben, geladen am %s, zuletzt geprüft am %s.", "%d colours, loaded on %s, last checked on %s." },  // STR_W_BCAT_STATE
  { "Wird geladen ...", "Loading ..." },  // STR_W_BCAT_BUSY
  { "Laden fehlgeschlagen: %s.", "Loading failed: %s." },  // STR_W_BCAT_FAIL
  { "Laden", "Load" },  // STR_W_BCAT_LOAD
  { "Aktualisieren", "Update" },  // STR_W_BCAT_UPDATE
  { "Die Waage holt die Farbtabelle aus BambuStudio (GitHub, rund 230 KB) und speichert eine kompakte Kopie. Danach zeigt sie bei jedem Bambu-Tag den Farbnamen und die Artikelnummer, auch ohne Internet. Bambu ergänzt die Tabelle, wenn neue Farben erscheinen: Die Waage sieht einmal am Tag nach und lädt nur, wenn sich etwas geändert hat. Das folgt dem Schalter für den automatischen Update-Check.",
    "The scale fetches the colour table from BambuStudio (GitHub, about 230 KB) and keeps a compact copy. From then on it shows the colour name and article number of every Bambu tag, offline as well. Bambu extends the table when new colours come out: the scale looks once a day and only downloads when something changed. This follows the switch for the automatic update check." },  // STR_W_BCAT_NOTE
  { "Unverändert, nichts neu geladen.", "Unchanged, nothing downloaded." },  // STR_W_BCAT_UNCHANGED
  // https to the backend
  { "Zertifikat nicht prüfen (nur bei https)", "Do not check the certificate (https only)" },  // STR_W_TLS_INSECURE
  { "Eine Adresse mit https:// wird verschlüsselt angesprochen. Öffentliche Zertifikate wie Let's Encrypt prüft die Waage selbst. Zeigt der Browser bei deinem Server eine Warnung, weil das Zertifikat selbst signiert ist, schalte das hier ein: Die Verbindung bleibt verschlüsselt, die Waage prüft aber nicht, wer antwortet.",
    "An address with https:// is reached encrypted. Public certificates such as Let's Encrypt are checked by the scale itself. If your browser warns about your server because its certificate is self-signed, switch this on: the connection stays encrypted, but the scale does not check who answers." },  // STR_W_TLS_INSECURE_HINT
  { "Verbindung offen halten (nur bei https)", "Keep the connection open (https only)" },  // STR_W_TLS_KEEP
  { "Der Aufbau einer https-Verbindung dauert auf der Waage etwa 0,6 s, eine offene Verbindung antwortet in rund 30 ms. Die Waage öffnet sie schon, wenn eine Spule aufgelegt wird, und schließt sie nach der gewählten Zeit ohne Anfrage. 30 Minuten lohnen sich nur, wenn dein Server die Verbindung so lange offen lässt.",
    "Opening an https connection takes the scale about 0.6 s, an open connection answers in about 30 ms. The scale opens it as soon as a spool is put on, and closes it after the chosen time without a request. 30 minutes only pay off if your server keeps the connection open that long." },  // STR_W_TLS_KEEP_HINT
  // The address screen on the device
  { "https: im Browser", "https: in the browser" },  // STR_SP_HTTPS_HINT
  { "https-Adresse",     "https address" },  // STR_SP_HTTPS_TITLE
  // The printer page's print position card, and the calibration page
  { "Druckposition",          "Print position" },  // STR_W_P_CAL_TITLE
  { "Lage der Rolle",         "Roll position" },  // STR_W_P_CAL_ROLL
  { "Links",                  "Left" },  // STR_W_P_CAL_LEFT
  { "Mitte",                  "Centre" },  // STR_W_P_CAL_CENTER
  { "Rechts",                 "Right" },  // STR_W_P_CAL_RIGHT
  { "Versatz",                "Offset" },  // STR_W_P_CAL_OFFSET
  { "− nach links, + nach rechts", "− to the left, + to the right" },  // STR_W_P_CAL_OFFSET_DIR
  { "Kalibrierseite drucken", "Print calibration page" },  // STR_W_P_CAL_PRINT
  { "Trag die erste Zahl ein, die links auf dem Etikett steht. Sitzt der Rahmen danach nicht mittig, stell mit − und + nach.",
    "Enter the first number on the left of the label. If the frame is not centred afterwards, adjust with − and +." },  // STR_W_P_CAL_HINT
  { "Erste Zahl links = Versatz", "Leftmost number = offset" },  // STR_LBL_CAL_EDGE
  { "Mehr als 1 mm Rand links und rechts vom Rahmen: Etikettgröße prüfen.",
    "More than 1 mm margin left and right of the frame: check the label size." },  // STR_W_P_CAL_HINT2
  // The print position screen on the device
  { "Kalibrierseite drucken, dann die erste Zahl links auf dem Etikett einstellen.",
    "Print the calibration page, then set the first number on the left of the label." },  // STR_PRN_OFFSET_HINT
  { "Wo die Rolle unter dem Druckkopf läuft, hängt davon ab, wie sie im Halter sitzt. Die Kalibrierseite druckt ein Lineal über den ganzen Kopf: Die erste Zahl links auf dem Etikett ist der Versatz. Sitzt der Rahmen danach mit gleichem Rand links und rechts, passt es. Gedrückt halten zählt schnell.",
    "Where the roll runs under the head depends on how it sits in the holder. The calibration page prints a ruler across the whole head: the first number on the left of the label is the offset. Once the frame has the same margin left and right, it is right. Hold a button to count fast." },  // STR_PRN_OFFSET_HELP
  // Thermal labels and the dryer
  { "Beim Trocknen mit hoher Temperatur wird das Etikett auf der Spule schwarz.",
    "Drying at a high temperature turns the label on the spool black." },  // STR_PRN_HEAT_SHORT
  { "Die Etiketten sind Thermopapier: Der Drucker färbt sie ohne Tinte, allein mit Wärme. Dieselbe Reaktion löst auch das Trocknen aus. Auf einer Spule, die mit hoher Temperatur getrocknet wird, färbt sich das ganze Etikett schwarz, im AMS HT bei 85 °C meist schon beim ersten Mal. Bei niedrigeren Temperaturen geschieht das langsamer und kann sich über mehrere Trocknungen aufbauen. Schrift und QR-Code sind danach nicht mehr lesbar.",
    "The labels are thermal paper: the printer colours them without ink, by heat alone. Drying sets off the same reaction. On a spool dried at a high temperature the whole label turns black, in the AMS HT at 85 °C mostly the very first time. At lower temperatures it happens more slowly and can build up over several drying runs. Text and QR code can no longer be read afterwards." },  // STR_PRN_HEAT_HELP
  // A Bambu tag that does not describe the spool it is linked to
  { "Passt nicht zum Tag",       "Does not match the tag" },  // STR_LINK_MISMATCH_TITLE
  { "Trotzdem verknüpfen",       "Link anyway" },  // STR_BTN_LINK_ANYWAY
  { "Tag passt nicht zur Spule", "Tag does not match the spool" },  // STR_TAG_MISMATCH_STATUS
  { "Der Tag passt nicht zu Spule #%d.\nTag: %s\nSpule: %s\nTrotzdem verknüpfen?",
    "The tag does not match spool #%d.\nTag: %s\nSpool: %s\nLink anyway?" },  // STR_W_TL_MISMATCH
  { "Anzeige: Spule #%d", "Showing spool #%d" },  // STR_TAG_VIEW_SPOOL
  // Web: colour scheme
  { "Design",     "Theme" },  // STR_W_NAV_THEME
  { "Farbschema", "Colour scheme" },  // STR_W_C_THEME
  { "Gilt für die Waage und diese Weboberfläche. Die Waage startet dafür neu, alle Einstellungen bleiben erhalten.",
    "Applies to the scale and to this web interface. The scale restarts for it; every setting is kept." },  // STR_W_THEME_HINT
  { "Dunkel", "Dark" },  // STR_W_THEME_DARK
  { "Hell", "Light" },  // STR_W_THEME_LIGHT
  { "Aktiv", "Active" },  // STR_W_THEME_ACTIVE
  { "Übernehmen und neu starten", "Apply and restart" },  // STR_W_THEME_APPLY
  { "Gespeichert. Gilt ab dem nächsten Neustart der Waage.", "Saved. Takes effect when the scale next restarts." },  // STR_W_THEME_LATER
  { "Die Waage startet neu, die Seite lädt gleich von selbst.", "The scale is restarting, this page reloads by itself." },  // STR_W_THEME_RESTARTING
  { "Spoolman dunkel", "Spoolman dark" },  // STR_W_THEME_SPOOLMAN_DARK
  { "Spoolman hell", "Spoolman light" },  // STR_W_THEME_SPOOLMAN_LIGHT
  { "FilaMan dunkel", "FilaMan dark" },  // STR_W_THEME_FILAMAN_DARK
  { "FilaMan hell", "FilaMan light" },  // STR_W_THEME_FILAMAN_LIGHT
  { "Farben vom Backend", "Backend colours" },  // STR_W_THEME_FOLLOW_H
  { "Farben folgen dem Backend", "Colours follow the backend" },  // STR_W_THEME_FOLLOW
  { "FilaMan und Spoolman bringen eigene Farben mit, BamBuddy behält die Standardfarben. Hell oder dunkel kommt aus deiner Wahl oben.", "FilaMan and Spoolman bring their own colours, BamBuddy keeps the standard ones. Light or dark comes from your choice above." },  // STR_W_THEME_FOLLOW_HINT
  { "Schema nach dem Neustart", "Scheme after restart" },  // STR_W_THEME_AFTER
  { "Eigene Farben", "Your own colours" },  // STR_W_THEME_OWN_H
  { "Auf dem gewählten Schema. Jede Farbe behält ihre Helligkeit, Text bleibt so gut lesbar wie vorher.", "On top of the scheme. Every colour keeps its brightness, so text stays as readable as before." },  // STR_W_THEME_OWN_HINT
  { "Akzent", "Accent" },  // STR_W_THEME_ACCENT
  { "Titel, aktive Auswahl, Schieberegler, Links.", "Titles, the active choice, sliders, links." },  // STR_W_THEME_ACCENT_HINT
  { "Grundton", "Ground tone" },  // STR_W_THEME_TONE
  { "Hintergrund, Flächen, Linien und die graue Schrift.", "Background, surfaces, lines and the grey text." },  // STR_W_THEME_TONE_HINT
  { "Vom Schema", "Scheme's own" },  // STR_W_THEME_SCHEME_OWN
  { "Eigene Farbe", "Own colour" },  // STR_W_THEME_OWN_COLOUR
  { "Farbton", "Hue" },  // STR_W_THEME_HUE
  { "Stärke", "Strength" },  // STR_W_THEME_STRENGTH
  { "Links grau, in der Mitte wie das Schema, rechts kräftiger.", "Grey on the left, as the scheme in the middle, stronger on the right." },  // STR_W_THEME_STRENGTH_HINT
  { "Vorschau", "Preview" },  // STR_W_THEME_PREVIEW
  { "Zurück zu den Farben des Schemas", "Back to the scheme's colours" },  // STR_W_THEME_RESET
  { "auf dem Hintergrund", "on the background" },  // STR_W_THEME_ON_BG
  { "+ eigene Farben", "+ own colours" },  // STR_W_THEME_PLUS_OWN
  { "Orange", "Orange" },  // STR_W_COL_ORANGE
  { "Pink", "Pink" },  // STR_W_COL_PINK
  { "Blau", "Blue" },  // STR_W_COL_BLUE
  { "Violett", "Violet" },  // STR_W_COL_VIOLET
  { "Gelb", "Yellow" },  // STR_W_COL_YELLOW
  { "Petrol", "Petrol" },  // STR_W_COL_PETROL
  { "Rot", "Red" },  // STR_W_COL_RED
  { "Grün", "Green" },  // STR_W_COL_GREEN
  { "Sand", "Sand" },  // STR_W_COL_SAND
  { "Helle Schemata: Beim Scrollen und beim Wechsel zwischen Screens zeigt das Display sichtbare Schlieren, weil es jedes Bild in Streifen aufbaut. Dunkle Schemata wirken dabei ruhiger.",
    "Light schemes: while scrolling and when screens change, the display shows visible smearing, because it builds every frame in strips. Dark schemes look calmer there." },  // STR_W_THEME_LIGHT_NOTE
  { "Tag gehört zu Filament #%d", "Tag belongs to filament #%d" },  // STR_TAG_ON_FILAMENT
  { "Server verlangt einen Zugang", "Server asks for access" },  // STR_SM_AUTH_MISSING
  { "Zugang abgelehnt", "Access rejected" },  // STR_SM_AUTH_REJECTED
  { "Nur ausfüllen, wenn ein Proxy mit Passwort davor steht oder der Server einen Schlüssel verlangt.", "Only fill this in when a proxy with a password sits in front of it or the server asks for a key." },  // STR_W_SM_AUTH_HINT
  { "Zugang", "Access" },  // STR_W_SM_AUTH_KIND
  { "Keiner", "None" },  // STR_W_SM_AUTH_NONE
  { "API-Key (X-API-Key)", "API key (X-API-Key)" },  // STR_W_SM_AUTH_KEY
  { "Token (Bearer)", "Token (Bearer)" },  // STR_W_SM_AUTH_BEARER
  { "Benutzer und Passwort", "User and password" },  // STR_W_SM_AUTH_BASIC
  { "Benutzer", "User" },  // STR_W_SM_USER
  { "Schlüssel oder Passwort", "Key or password" },  // STR_W_SM_SECRET
  { "Die Adresse beginnt mit http://, der Zugang geht also unverschlüsselt durchs Netz. Schützt vor fremden Schreibzugriffen, nicht vor Mitlesen im selben Netz.", "The address starts with http://, so the access crosses the network unencrypted. It keeps others from writing, not from listening on the same network." },  // STR_W_SM_AUTH_PLAIN
  { "Webseite", "Web page" },  // STR_W_THEME_WEB_H
  { "Hell oder dunkel wie das System", "Light or dark as the system sets it" },  // STR_W_THEME_WEB_OS
  { "Nur diese Webseite: Sie folgt der Einstellung von Gerät oder Browser, in der Farbfamilie der Waage. Die Waage bleibt, wie oben gewählt. Wirkt sofort, ohne Neustart.", "This web page only: it follows the device or browser setting, in the scale's colour family. The scale stays as chosen above. Takes effect at once, without a restart." },  // STR_W_THEME_WEB_OS_HINT
  { "Zu lang: höchstens %u Zeichen. Nichts gespeichert.", "Too long: %u characters at most. Nothing saved." },  // STR_W_SM_SECRET_LONG
  { "Der Zugang wurde für %s eingegeben und geht nicht an die neue Adresse. Bitte für diese Adresse neu eingeben.", "This access was entered for %s and is not sent to the new address. Enter it again for this address." },  // STR_W_SM_AUTH_REBIND
  { "Für Schrift wird die Helligkeit angepasst, bis sie lesbar ist, auf der Waage wie hier. Flächen behalten die gewählte Farbe.",
    "For text its lightness is adjusted until it reads, on the scale as here. Fills keep the chosen colour." },  // STR_W_THEME_TEXT_ADJUSTED
  { "Die Farben folgen dem Backend und wechseln beim nächsten Neustart der Waage.",
    "The colours follow the backend and change when the scale next restarts." },  // STR_W_BACKEND_THEME_NOTE
  { "Eigene Farben zurücksetzen", "Reset own colours" },  // STR_THEME_RESET_OWN
  { "Akzent und Grundton aus dem Web", "Accent and ground tone from the web" },  // STR_THEME_RESET_OWN_SUB
  { "Noch nicht übernommen", "Not applied yet" },  // STR_W_THEME_UNSAVED
  { "Ins AMS",                         "Into AMS" },  // STR_AMS_MAIN_ASSIGN
  { "Scan: verknüpfe mit Spule #%d",
    "Scan: linking to spool #%d" },  // STR_SCAN_LINKING
  { "Tag liegt auf, Scan #%d ignoriert",
    "Tag on reader, scan #%d ignored" },  // STR_SCAN_TAG_WINS
  { "Spule #%d geladen, jetzt wiegen",
    "Spool #%d loaded, weigh it now" },  // STR_SCAN_SPOOL_LOADED
  { "Spule #%d nicht gefunden",
    "Spool #%d not found" },  // STR_SCAN_SPOOL_MISSING
  { "%s: keine aktive Spule",
    "%s: no active spool" },  // STR_SCAN_NO_ACTIVE
  { "EAN %s unbekannt",
    "EAN %s unknown" },  // STR_SCAN_UNKNOWN_ARTICLE
  { "%d Spulen passen, bitte auflegen",
    "%d spools match, put it down" },  // STR_SCAN_MANY_PUT_DOWN
  { "EAN-Suche braucht Spoolman",
    "EAN lookup needs Spoolman" },  // STR_SCAN_NEEDS_SPOOLMAN
  { "Scan: kein WLAN",
    "Scan: no Wi-Fi" },  // STR_SCAN_NO_WIFI
  { "Code nicht erkannt",
    "Code not recognised" },  // STR_SCAN_UNKNOWN_CODE
  { "Scanner wird eingestellt, bitte nochmal scannen",
    "Setting up the scanner, please scan again" },  // STR_SCAN_TUNING
  { "Barcode-Scanner",
    "Barcode scanner" },  // STR_W_C_SCANNER
  { "Scanner angeschlossen",
    "Scanner fitted" },  // STR_W_SCANNER_ON
  { "Ein UART-Scanner wie der GM861 liest Spoolman-QR-Codes, Spulen-Links und den EAN-Code auf dem Karton. Standard: TX des Scanners an GPIO 13 (Pin 6, weiß), RX optional an GPIO 21 (Pin 8). Der Anschluss hat nur 5 V: den TX-Pegel des Scanners vorher messen, er muss bei 3,3 V liegen. GPIO 10 und 11 sind der I2C-Bus und stehen nicht zur Wahl.",
    "A UART scanner such as the GM861 reads Spoolman QR codes, spool links and the EAN on the box. Default: the scanner's TX to GPIO 13 (pin 6, white), its RX optionally to GPIO 21 (pin 8). The connector only has 5 V: measure the scanner's TX level first, it must sit at 3.3 V. GPIO 10 and 11 are the I2C bus and cannot be chosen." },  // STR_W_SCANNER_HINT
  { "RX-Pin (an TX des Scanners)",
    "RX pin (to the scanner's TX)" },  // STR_W_SCANNER_RX
  { "TX-Pin (an RX des Scanners)",
    "TX pin (to the scanner's RX)" },  // STR_W_SCANNER_TX
  { "Baudrate",
    "Baud rate" },  // STR_W_SCANNER_BAUD
  { "nicht verbunden",
    "not connected" },  // STR_W_SCANNER_NONE
  { "Letzter Code",
    "Last code" },  // STR_W_SCANNER_LAST
  { "Beleuchtung",
    "Light" },  // STR_W_SCANNER_LAMP
  { "Grüne LED bei Treffer",
    "Green LED on a read" },  // STR_W_SCANNER_LED
  { "Nicht ändern",
    "Leave as is" },  // STR_W_SCANNER_KEEP
  { "Beim Lesen (Standard)",
    "While reading (default)" },  // STR_W_SCANNER_LAMP_STD
  { "Immer an",
    "Always on" },  // STR_W_SCANNER_LAMP_ON
  { "An",
    "On" },  // STR_W_SCANNER_ON_SHORT
  { "Aus",
    "Off" },  // STR_W_SCANNER_OFF
  { "Wird bei jedem Start an den Scanner geschickt und braucht dafür die Leitung zu seinem RX (TX-Pin, Pin 8). Beleuchtung schaltet beide Lichter des GM861 gemeinsam. „Nicht ändern“ lässt, was mit den Setup-Codes aus dem Handbuch eingestellt ist.",
    "Sent to the scanner at every start, which needs the wire to its RX (TX pin, pin 8). Light switches both lights of the GM861 together. “Leave as is” keeps what the setup codes from its manual set." },  // STR_W_SCANNER_LIGHT_HINT
  { "Vom Scanner bestätigt.",
    "Confirmed by the scanner." },  // STR_W_SCANNER_LIGHT_OK
  { "Keine Antwort vom Scanner. Ändert sich das Licht trotzdem, fehlt der Rückweg: Scanner-TXD zum RX-Pin.",
    "No answer from the scanner. If the light changes anyway, the way back is missing: scanner TXD to the RX pin." },  // STR_W_SCANNER_LIGHT_NOANS
  { "Ohne TX-Pin kann die Waage nichts senden.",
    "Without a TX pin the scale cannot send anything." },  // STR_W_SCANNER_LIGHT_NOTX
  { "Vom Scanner empfangen",
    "Received from the scanner" },  // STR_W_SCANNER_RXBYTES
  { "Noch nichts angekommen. Leuchtet und piept der Scanner beim Lesen, erreicht seine TXD-Leitung den RX-Pin nicht, oder er gibt über USB aus: im Handbuch den Einstellcode „Serial Output“ (Kapitel 2.1) scannen.",
    "Nothing received yet. If the scanner lights up and beeps when it reads, its TXD wire does not reach the RX pin, or it sends over USB: scan the setup code “Serial Output” in its manual (chapter 2.1)." },  // STR_W_SCANNER_RX0
  { "Druck fertig",
    "Print finished" },  // STR_PD_TITLE
  { "War der Druck erfolgreich?",
    "Did the print come out well?" },  // STR_PD_Q_OK
  { "Erfolgreich",
    "Good" },  // STR_PD_GOOD
  { "Fehlgeschlagen",
    "Failed" },  // STR_PD_BAD
  { "Später",
    "Later" },  // STR_PD_LATER
  { "Ist eine Spule leer?",
    "Is a spool empty?" },  // STR_PD_Q_SPOOL
  { "Leer: archivieren",
    "Empty: archive" },  // STR_PD_EMPTY
  { "Rest nachwiegen",
    "Weigh the rest" },  // STR_PD_REWEIGH
  { "Weiter",
    "Next" },  // STR_PD_NEXT
  { "Drucker ausschalten?",
    "Switch the printer off?" },  // STR_PD_Q_POWER
  { "Erst wenn Düse und Bett unter %d °C sind.",
    "Only once nozzle and bed are below %d °C." },  // STR_PD_POWER_HINT
  { "BamBuddy schaltet selbst ab (Auto Power Off).",
    "BamBuddy switches it off itself (Auto Power Off)." },  // STR_PD_POWER_BB
  { "Nach Abkühlen aus",
    "Off when cool" },  // STR_PD_OFF_COOL
  { "Anlassen",
    "Leave on" },  // STR_PD_LEAVE_ON
  { "Leere Spule auflegen zum Archivieren",
    "Put the empty spool down to archive" },  // STR_PD_PUT_EMPTY
  { "Spule auflegen, sie wird gewogen",
    "Put the spool down to weigh it" },  // STR_PD_PUT_WEIGH
  { "Aus unter %d °C, jetzt %d °C",
    "Off below %d °C, now %d °C" },  // STR_PD_COOLING
  { "Drucker ausgeschaltet",
    "Printer switched off" },  // STR_PD_OFF_DONE
  { "Schalten fehlgeschlagen (%d)",
    "Switching failed (%d)" },  // STR_PD_OFF_FAIL
  { "Bewertung nicht gespeichert (%d)",
    "Verdict not saved (%d)" },  // STR_PD_VERDICT_FAIL
  { "Steckdose",
    "Smart plug" },  // STR_PWR_TITLE
  { "Drucker einschalten?",
    "Switch the printer on?" },  // STR_PWR_Q_ON
  { "Drucker ausschalten?",
    "Switch the printer off?" },  // STR_PWR_Q_OFF
  { "Einschalten",
    "Switch on" },  // STR_PWR_ON_NOW
  { "Sofort aus",
    "Off now" },  // STR_PWR_OFF_NOW
  { "An",
    "On" },  // STR_PWR_ON
  { "Aus",
    "Off" },  // STR_PWR_OFF
  { "kühlt",
    "cooling" },  // STR_PWR_COOLING
  { "Drucker eingeschaltet",
    "Printer switched on" },  // STR_PWR_SWITCHED_ON
  { "Keine Steckdose in BamBuddy",
    "No smart plug in BamBuddy" },  // STR_PWR_NO_PLUG
  { "Nach Druckende",
    "After the print" },  // STR_PWR_AFTER
  { "Geht nach dem Druck aus, wenn er abgekühlt ist",
    "Switches off after the print, once cool" },  // STR_PWR_AFTER_SET
  { "Druck nicht fertig geworden, Drucker bleibt an",
    "Print did not finish, printer stays on" },  // STR_PWR_AFTER_FAILED
  { "später",
    "later" },  // STR_PWR_AFTER_CHIP
  { "Es wird gedruckt. Sofort aus bricht den Druck ab.",
    "A print is running. \"Off now\" ends it." },  // STR_PWR_HINT_PRINTING
  { "Ausschalten ist geplant.",
    "Switching off is planned." },  // STR_PWR_Q_PLANNED
  { "Doch anlassen",
    "Keep it on" },  // STR_PWR_KEEP_ON
  { "Drucker bleibt an",
    "Printer stays on" },  // STR_PWR_KEPT_ON
  { "Nach dem Druck fragen",
    "Ask after a print" },  // STR_BB_PRINTDONE
  { "Erfolg, leere Spule, Ausschalten",
    "Outcome, empty spool, power" },  // STR_BB_PRINTDONE_SUB
  { "Wenn BamBuddy einen fertigen Druck ohne Bewertung archiviert hat, fragt die Waage nach: War er erfolgreich (wird in BamBuddy gespeichert), ist eine Spule leer (die nächste aufgelegte Spule wird zum Archivieren angeboten) oder soll sie nachgewogen werden, und soll der Drucker aus.\n\nGilt für den Drucker, der in der AMS-Ansicht gewählt ist. Ausschalten wartet, bis Düse und Bett abgekühlt sind, außer BamBuddy hat Auto Power Off für die Steckdose eingestellt.\n\nDer API-Schlüssel braucht dafür zusätzlich \"Manage Archives\" und \"Control Printer\".",
    "When BamBuddy has archived a finished print that nobody has judged yet, the scale asks: did it come out well (saved in BamBuddy), is a spool empty (the next spool put down is offered for archiving) or does it need weighing, and should the printer go off.\n\nApplies to the printer picked in the AMS view. Switching off waits until nozzle and bed have cooled, unless BamBuddy has Auto Power Off set for the plug.\n\nThe API key also needs \"Manage Archives\" and \"Control Printer\" for this." },  // STR_BB_PRINTDONE_INFO
  { "Ans AMS-Trocknen erinnern",
    "Remind to dry the AMS" },  // STR_ADR_NAME
  { "Die Waage sieht alle 10 Minuten nach den AMS aller Drucker. Ist eines zu feucht, liegt eine Spule darin und druckt der Drucker gerade nicht, erinnert sie ans Trocknen.\n\nGilt für AMS 2 Pro und AMS HT, die anderen können nicht trocknen. Starten musst du am Bildschirm des Druckers: P1S und P1P nehmen den Befehl von außen nicht an.\n\nTippen wechselt zwischen Aus, 40, 50 und 60 %.",
    "Every 10 minutes the scale looks at the AMS of all printers. When one is too damp, holds a spool and its printer is not printing, the scale reminds you to dry it.\n\nFor the AMS 2 Pro and the AMS HT, the others cannot dry. Start it on the printer's screen: the P1S and P1P do not take the command from outside.\n\nA tap steps through off, 40, 50 and 60 %." },  // STR_ADR_INFO
  { "Ab 40 %",
    "From 40 %" },  // STR_ADR_40
  { "Ab 50 %",
    "From 50 %" },  // STR_ADR_50
  { "Ab 60 %",
    "From 60 %" },  // STR_ADR_60
  { "%s: AMS trocknen",
    "%s: dry the AMS" },  // STR_ADR_TITLE
  { "%s ist feucht: %d %%.",
    "%s is damp: %d %%." },  // STR_ADR_Q
  { "Trocknen am Bildschirm des Druckers starten.",
    "Start drying on the printer's screen." },  // STR_ADR_HINT
  { "OK",
    "OK" },  // STR_ADR_OK
  { "Neue Spulen nur mit BamBuddy",
    "New spools need BamBuddy" },  // STR_NS_ONLY_BB
  { "Suche %s ...",
    "Looking up %s ..." },  // STR_NS_LOOKING
  { "%s unbekannt, am Handy anlegen",
    "%s unknown, add it on the phone" },  // STR_NS_NOT_FOUND
  { "filament_to_bambuddy kennt diesen Code nicht. Amazon-Aufkleber (X00…) stehen in keiner Produktdatenbank: besser den Barcode des Herstellers scannen. Oder die Spule einmal am Handy anlegen. Die App merkt sich den Code, und die Waage erkennt ihn beim nächsten Scan.",
    "filament_to_bambuddy does not know this code. Amazon stickers (X00…) are in no product database: scan the maker's barcode instead. Or add the spool once on the phone. The app remembers the code, and the scale knows it at the next scan." },  // STR_NS_NOT_FOUND_HELP
  { "Mit dem Handy scannen: öffnet die App mit diesem Code",
    "Scan with the phone: opens the app with this code" },  // STR_STATUS_QR_CAP
  { "Neue Spule: %s",
    "New spool: %s" },  // STR_NS_TITLE
  { "%d g, Quelle: %s",
    "%d g, source: %s" },  // STR_NS_HINT
  { "Anlegen",
    "Create" },  // STR_NS_CREATE
  { "Spule #%d angelegt",
    "Spool #%d created" },  // STR_NS_CREATED
  { "Preis ca. %.2f %s pro Rolle",
    "Price about %.2f %s a spool" },  // STR_NS_PRICE
  { "Mit Preis",
    "With price" },  // STR_NS_WITH_PRICE
  { "Ohne Preis",
    "No price" },  // STR_NS_NO_PRICE
  { "filament_to_bambuddy-Adresse",
    "filament_to_bambuddy address" },  // STR_W_F2B_URL
  { "Kennt keine Spule den gescannten Code (EAN, Hersteller- oder Amazon-Nummer), fragt die Waage hier nach dem Produkt und bietet an, die Spule anzulegen. Leer lassen schaltet das ab.",
    "When no spool answers to a scanned code (EAN, maker or Amazon number), the scale asks this app about the product and offers to create the spool. Leave empty to switch this off." },  // STR_W_F2B_HINT
  { "Austragen",
    "Take out" },  // STR_AMSD_UNLOAD
  { "Sicher?",
    "Sure?" },  // STR_AMSD_UNLOAD_SURE
  { "Zubehör an dieser Spule",
    "Parts on this spool" },  // STR_EXTRAS_TITLE
  { "Abzug: %.0f g (bis zu 3)",
    "Taken off: %.0f g (up to 3)" },  // STR_EXTRAS_SUM
  { "Zubehör an der Spule",
    "Parts on the spool" },  // STR_W_C_EXTRAS
  { "Filament-Clip, RFID-Halter und Ähnliches: Ihr Gewicht wird zusätzlich zur Leerspule abgezogen. Angekreuzt (bis zu 3) gilt für jede Spule; auf der Waage lässt sich je Spule eine eigene Auswahl treffen, die sie sich merkt.",
    "Filament clip, RFID holder and the like: their weight comes off on top of the empty spool. Ticked ones (up to 3) apply to every spool; on the scale, each spool can get its own choice, which it remembers." },  // STR_W_EXTRAS_HINT
  { "Teil",
    "Part" },  // STR_W_EXTRAS_NAME
  { "Standard",
    "Default" },  // STR_W_EXTRAS_DEFAULT
  { "BamBuddy-Inventar",
    "BamBuddy inventory" },  // STR_W_BB_INV
  { "Automatisch (BamBuddy fragen)",
    "Automatic (ask BamBuddy)" },  // STR_W_BB_INV_AUTO
  { "Spoolman (über BamBuddy)",
    "Spoolman (through BamBuddy)" },  // STR_W_BB_INV_SM
  { "BamBuddys eigenes Inventar",
    "BamBuddy's own inventory" },  // STR_W_BB_INV_LOCAL
  { "BamBuddy verweigert die Abfrage (HTTP %d): dem API-Schlüssel fehlt „Read Status“. Inventar hier fest wählen.",
    "BamBuddy refused the question (HTTP %d): the API key lacks “Read Status”. Set the inventory here." },  // STR_W_BB_INV_DENIED
  { "BamBuddy nutzt %s, die Waage folgt BamBuddy. Die Wahl hier gilt nur, wenn BamBuddy die Abfrage verweigert.",
    "BamBuddy uses %s and the scale follows BamBuddy. The choice here only counts while BamBuddy refuses the question." },  // STR_W_BB_INV_OVERRULED
  { "Spoolman-Adresse für die Waage",
    "Spoolman address for the scale" },  // STR_W_BB_SM_URL
  { "Nur nötig, wenn BamBuddy seinen Spoolman unter einer Adresse kennt, die die Waage nicht erreicht (Docker-Name wie http://spoolman:8000). Leer: BamBuddys Adresse. Damit findet ein Box-Scan vorhandene Spulen.",
    "Only needed when BamBuddy knows its Spoolman by an address the scale cannot reach (a Docker name like http://spoolman:8000). Empty: BamBuddy's address. A box scan uses it to find spools you have." },  // STR_W_BB_SM_URL_HINT
  { "Suche: %s (%d)",
    "Lookup: %s (%d)" },  // STR_SCAN_FAIL_WHY
  { "Anlegen: %s (%d)",
    "Creating: %s (%d)" },  // STR_NS_FAIL_WHY
  { "filament_to_bambuddy nicht erreichbar",
    "filament_to_bambuddy unreachable" },  // STR_WHY_F2B_NET
  { "filament_to_bambuddy antwortet nicht",
    "filament_to_bambuddy does not answer" },  // STR_WHY_F2B_SLOW
  { "Spoolman nicht erreichbar, Adresse prüfen",
    "Spoolman unreachable, check its address" },  // STR_WHY_SM_NET
  { "BamBuddy nicht erreichbar",
    "BamBuddy unreachable" },  // STR_WHY_BB_NET
  { "API-Schlüssel: Recht fehlt",
    "API key lacks a permission" },  // STR_WHY_AUTH
  { "abgelehnt, Inventar-Modus prüfen",
    "refused, check the inventory mode" },  // STR_WHY_MODE
  { "nicht gefunden",
    "not found" },  // STR_WHY_NOT_FOUND
  { "Spoolman hinter BamBuddy nicht erreichbar",
    "Spoolman behind BamBuddy unreachable" },  // STR_WHY_SM_DOWN
  { "Serverfehler",
    "server error" },  // STR_WHY_SERVER
  { "Antwort unlesbar",
    "unreadable answer" },  // STR_WHY_ANSWER
  { "Neue Spulen aus einem Box-Scan legt filament_to_bambuddy an, wie vom Handy: auf deinem Spoolman-Filament, mit Druckprofilen, Lagerort aus dem Speicher. Etiketten kommen im Layout, das am Handy angeordnet ist. Ist es nicht erreichbar, macht die Waage beides selbst.",
    "New spools from a box scan are created by filament_to_bambuddy, as from the phone: on your Spoolman filament, with slicer profiles and the remembered location. Labels come in the layout arranged on the phone. When it cannot be reached, the scale does both itself." },  // STR_W_F2B_CREATES
  { "Tara",
    "Tare" },  // STR_QP_TARE
  { "AMS",
    "AMS" },  // STR_QP_AMS
  { "Info",
    "Info" },  // STR_QP_INFO
  { "Einstellungen",
    "Settings" },  // STR_QP_SETTINGS
  { "Vom linken Rand wischen: zurück. Nach oben wischen: schließen.",
    "Swipe from the left edge: back. Swipe up: close." },  // STR_QP_HINT
  { "Waage",
    "Scale" },  // STR_W_NAV_SCALE
  { "Waage live",
    "Scale live" },  // STR_W_C_SCALE_LIVE
  { "Leicht auf die Schale drücken: Rohwert und Gewicht müssen steigen. Eine Streuung unter 1 g bei leerer Schale ist gut.",
    "Press lightly on the platform: the raw value and the weight must go up. A spread below 1 g on an empty platform is good." },  // STR_W_SCALE_LIVE_HINT
  { "Wandler",
    "Converter" },  // STR_W_SCALE_ADC
  { "Rohwert",
    "Raw value" },  // STR_W_SCALE_RAW
  { "Gewicht",
    "Weight" },  // STR_W_SCALE_WEIGHT
  { "Streuung (Spitze-Spitze)",
    "Spread (peak to peak)" },  // STR_W_SCALE_SPREAD
  { "Drift (letzte Minute)",
    "Drift (last minute)" },  // STR_W_SCALE_DRIFT
  { "Verworfene Messwerte",
    "Rejected readings" },  // STR_W_SCALE_REJECTED
  { "Kalibrierfaktor",
    "Calibration factor" },  // STR_W_SCALE_CAL
  { "Nullpunkt (Rohwert)",
    "Zero point (raw)" },  // STR_W_SCALE_ZERO
  { "keiner gefunden",
    "none found" },  // STR_W_SCALE_NONE
  { "Nullpunkt nachführen",
    "Zero tracking" },  // STR_W_C_AUTO_ZERO
  { "Nullpunkt automatisch nachführen",
    "Track the zero point automatically" },  // STR_W_AUTO_ZERO
  { "Liegt nichts auf der Schale und sie ist ruhig, zieht die Waage kleine Abweichungen (bis 2 g) nach 10 Sekunden auf 0 g zurück. Gespeichert wird höchstens alle 10 Minuten.",
    "With nothing on the platform and the reading steady, the scale pulls small deviations (up to 2 g) back to 0 g after 10 seconds. It is stored at most every 10 minutes." },  // STR_W_AUTO_ZERO_HINT
  { "Töne", "Sounds" },  // STR_W_C_SOUND
  { "Lautstärke", "Volume" },  // STR_W_SOUND
  { "Aus", "Off" },  // STR_W_SOUND_OFF
  { "Leise", "Quiet" },  // STR_W_SOUND_QUIET
  { "Normal", "Normal" },  // STR_W_SOUND_NORMAL
  { "Laut", "Loud" },  // STR_W_SOUND_LOUD
  { "Braucht einen Lautsprecher am Anschluss SPK des Displays oder einen passiven Buzzer an der Druckbrücke im Gehäuse. Kurzer Ton: Spule erkannt. Zwei steigende: gespeichert. Zwei gleiche: unbekannter Tag oder Hinweis. Zwei fallende: Fehler. Beim Ändern kommt ein Probeton.",
    "Needs a speaker on the display's SPK connector or a passive buzzer on the print bridge in the housing. One short tone: spool recognised. Two rising: saved. Two alike: unknown tag or a warning. Two falling: something failed. Changing it plays a sample." },  // STR_W_SOUND_HINT
  { "Waagen-Chip",
    "Scale chip" },  // STR_W_C_SCALE_ADC
  { "Automatisch erkennen (empfohlen)",
    "Detect automatically (recommended)" },  // STR_W_SCALE_ADC_AUTO
  { "HX711 fest vorgeben",
    "Force HX711" },  // STR_W_SCALE_ADC_HX
  { "NAU7802 fest vorgeben",
    "Force NAU7802" },  // STR_W_SCALE_ADC_NAU
  { "Normalerweise erkennt die Waage den Chip selbst. Nur wenn das scheitert, hier den Chip fest vorgeben. Die Einstellung gilt ab dem nächsten Start.",
    "Normally the scale finds the chip by itself. Only if that fails, name the chip here. The setting applies from the next start." },  // STR_W_SCALE_ADC_HINT
  { "Wartezeit der HX711-Suche (ms)",
    "HX711 search wait (ms)" },  // STR_W_SCALE_FIND
  { "So lange wartet die Waage beim Start auf die ersten Messwerte des HX711. Standard 1500, erlaubt 500 bis 5000. Länger hilft, wenn der HX711 nach dem Einschalten langsam anläuft.",
    "How long the scale waits at start for the HX711's first readings. Default 1500, allowed 500 to 5000. Longer helps when the HX711 is slow to start." },  // STR_W_SCALE_FIND_HINT
  { "Sichern und wiederherstellen",
    "Backup and restore" },  // STR_W_C_BACKUP
  { "Alle Einstellungen dieser Waage als eine Datei: Kalibrierung, Backend, Zubehör, Anzeige. Nach einem Neuflashen oder für eine zweite Waage wieder einspielen.",
    "Every setting of this scale as one file: calibration, backend, accessories, display. Load it back after a reflash or into a second scale." },  // STR_W_BACKUP_HINT
  { "Mit WLAN-Passwort und API-Schlüsseln",
    "Include Wi-Fi password and API keys" },  // STR_W_BACKUP_SECRETS
  { "Einstellungen herunterladen",
    "Download settings" },  // STR_W_BACKUP_SAVE
  { "Sicherung einspielen",
    "Load a backup" },  // STR_W_BACKUP_LOAD
  { "Einspielen",
    "Load" },  // STR_W_BACKUP_RESTORE
  { "%d Einstellungen übernommen. Sie gelten nach dem Neustart.",
    "%d settings loaded. They apply after a restart." },  // STR_W_BACKUP_DONE
  { "Das ist keine Sicherung dieser Waage.",
    "This is not a backup of this scale." },  // STR_W_BACKUP_BAD
  // Weight button (app_loop.cpp, automatic weighing): a tag is read but the
  // pad weighs too little for its spool, so nothing is written.
  { "Spule fehlt", "No spool" },  // STR_WB_NO_SPOOL
  // The PM240 through the print bridge (services/print_bridge.h)
  { "(druckt nicht über BLE)",
    "(does not print over BLE)" },  // STR_PRN_NOTE_BLE_NO_PRINT
  { "(WLAN-Brücke)",
    "(Wi-Fi bridge)" },  // STR_PRN_NOTE_BRIDGE
  { "Druckbrücke",
    "Print bridge" },  // STR_PRN_BRIDGE
  { "Adresse im Browser eintragen",
    "Enter its address in the browser" },  // STR_PRN_BRIDGE_NONE
  { "Der PM240 druckt nur über klassisches Bluetooth, das die Waage nicht hat. Die Druckbrücke, ein zweiter ESP32 neben dem Drucker, nimmt den Auftrag über das WLAN an und gibt ihn weiter. Ihre Adresse und der API-Schlüssel werden im Browser auf der Seite Drucker eingetragen.",
    "The PM240 prints over classic Bluetooth only, which the scale does not have. The print bridge, a second ESP32 next to the printer, takes the job over Wi-Fi and hands it on. Its address and API key are entered in the browser, on the Printer page." },  // STR_PRN_BRIDGE_HELP
  { "Verbinde mit der Druckbrücke...",
    "Connecting to the print bridge..." },  // STR_PRN_PH_BRIDGE
  { "Druckbrücke nicht erreichbar. Ist sie eingeschaltet und im WLAN?",
    "Print bridge not reachable. Is it on and in the Wi-Fi?" },  // STR_PRN_ERR_BRIDGE_UNREACH
  { "Druckbrücke: kein Drucker gewählt.",
    "Print bridge: no printer chosen." },  // STR_PRN_ERR_BRIDGE_NO_PRN
  { "Druckbrücke: Drucker nicht erreichbar. Ist er eingeschaltet?",
    "Print bridge: printer not reachable. Is it on?" },  // STR_PRN_ERR_BRIDGE_PRN
  { "Druckbrücke: API-Schlüssel falsch.",
    "Print bridge: wrong API key." },  // STR_PRN_ERR_BRIDGE_AUTH
  { "Druckbrücke beschäftigt. Gleich noch einmal versuchen.",
    "Print bridge busy. Try again in a moment." },  // STR_PRN_ERR_BRIDGE_BUSY
  { "Die Druckbrücke hat den Auftrag abgelehnt.",
    "The print bridge refused the job." },  // STR_PRN_ERR_BRIDGE_REFUSED
  { "über die Druckbrücke (WLAN)",
    "through the print bridge (Wi-Fi)" },  // STR_W_P_VIA_BRIDGE
  { "Der PM240 druckt nicht über Bluetooth LE, nur über klassisches Bluetooth. Für ihn den Eintrag mit WLAN-Brücke wählen.",
    "The PM240 does not print over Bluetooth LE, only over classic Bluetooth. Pick the Wi-Fi bridge entry for it." },  // STR_W_P_PM240_HINT
  { "Adresse der Druckbrücke",
    "Print bridge address" },  // STR_W_P_BRIDGE_HOST
  { "printbridge.local oder eine IP-Adresse, wahlweise mit :Port. Hängt die Brücke am Kabel, genügt \"kabel\". Sie selbst wird auf ihrer eigenen Seite eingerichtet.",
    "printbridge.local or an IP address, optionally with :port. For a bridge on the cable, \"kabel\" is enough. The bridge itself is set up on its own page." },  // STR_W_P_BRIDGE_HOST_HINT
  { "API-Schlüssel der Druckbrücke",
    "Print bridge API key" },  // STR_W_P_BRIDGE_KEY
  { "Nur nötig, wenn auf der Brücke einer gesetzt ist. Leer gelassen bleibt der gespeicherte; geleert und gespeichert wird er entfernt. Geprüft wird er erst beim Drucken.",
    "Only needed when one is set on the bridge. Left alone, the stored one stays; cleared and saved, it is removed. It is checked when printing." },  // STR_W_P_BRIDGE_KEY_HINT
  { "Verbindung prüfen",
    "Check connection" },  // STR_W_P_BRIDGE_CHECK
  { "gespeichert",
    "stored" },  // STR_W_P_BRIDGE_KEY_SET
  { "Druckbrücke wird gefragt...",
    "Asking the print bridge..." },  // STR_W_P_BRIDGE_CHECKING
  { "Nur ein Name oder eine IP-Adresse, wahlweise mit :Port.",
    "Only a name or an IP address, optionally with :port." },  // STR_W_P_BRIDGE_HOST_BAD
  { "Der Schlüssel darf keine Leer- oder Sonderzeichen enthalten.",
    "The key may not contain spaces or special characters." },  // STR_W_P_BRIDGE_KEY_BAD
  { "Die Waage ist gerade beschäftigt. Gleich noch einmal versuchen.",
    "The scale is busy right now. Try again in a moment." },  // STR_W_P_BRIDGE_JOB_BUSY
  { "Unter dieser Adresse antwortet keine Druckbrücke.",
    "No print bridge answers at this address." },  // STR_W_P_BRIDGE_NOT_ONE
  { "Druckbrücke erreichbar",
    "Print bridge reachable" },  // STR_W_P_BRIDGE_REACH
  { "Akku %d %%",
    "battery %d %%" },  // STR_W_P_BRIDGE_BATTERY
  { "gespeichert", "saved" },  // STR_WIFI_KNOWN_WORD
  { "Gespeicherte Netze", "Saved networks" },  // STR_WIFI_SAVED_TITLE
  { "%d gespeichert", "%d saved" },  // STR_WIFI_SAVED_COUNT
  { "Verbunden, bevorzugt", "Connected, preferred" },  // STR_WIFI_ST_CONN_PREF
  { "Bevorzugt", "Preferred" },  // STR_WIFI_ST_PREFERRED
  { "Gespeichert", "Saved" },  // STR_WIFI_ST_SAVED
  { "Jetzt verbinden", "Connect now" },  // STR_WIFI_CONNECT_NOW
  { "Vergessen", "Forget" },  // STR_WIFI_FORGET
  { "Zum Vergessen erst ein anderes Netz wählen.", "To forget it, choose another network first." },  // STR_WIFI_PREF_KEEP
  { "Noch kein Netz gespeichert.", "No network saved yet." },  // STR_WIFI_SAVED_NONE
  { "Druckbrücke: andere Rolle eingelegt (%s).",
    "Print bridge: another roll is loaded (%s)." },  // STR_PRN_ERR_BRIDGE_MEDIA
  { "Druckbrücke: Schlüssel darf nicht drucken.",
    "Print bridge: the key may not print." },  // STR_PRN_ERR_BRIDGE_SCOPE
  { "Druckbrücke: Etikett größer als die eingelegte Rolle.",
    "Print bridge: the label is larger than the loaded roll." },  // STR_PRN_ERR_BRIDGE_LARGE
  { "Druckbrücke: eingelegte Rolle unbekannt. Auf der Brücke eine Rolle wählen.",
    "Print bridge: loaded roll unknown. Choose a roll on the bridge." },  // STR_PRN_ERR_BRIDGE_NO_ROLL
  { "Eingelegte Rolle",
    "Loaded roll" },  // STR_PRN_ROLL
  { "Kassenrolle, Etikett 30 mm",
    "receipt roll, label 30 mm" },  // STR_PRN_ROLL_RECEIPT
  { "Die Druckbrücke weiß, welche Rolle eingelegt ist, und die Waage druckt das Etikett in deren Größe. Gewählt wird die Rolle auf der Seite der Brücke oder im Browser der Waage auf der Seite Drucker. Auf einer Kassenrolle wird das Etikett 30 mm lang.",
    "The print bridge knows which roll is loaded, and the scale prints the label at its size. The roll is chosen on the bridge's page or in the scale's browser, on the Printer page. On a receipt roll the label is 30 mm long." },  // STR_PRN_ROLL_HELP
  { "Eingelegte Rolle",
    "Loaded roll" },  // STR_W_P_ROLL
  { "Druckgröße", "Print size" },  // STR_PRN_FIT
  { "Etikett füllen", "Fill the label" },  // STR_PRN_FIT_FILL
  { "90 %", "90 %" },  // STR_PRN_FIT_90
  { "80 %", "80 %" },  // STR_PRN_FIT_80
  { "70 %", "70 %" },  // STR_PRN_FIT_70
  { "Normal, wie auf 50 x 30 mm", "Normal, as on 50 x 30 mm" },  // STR_PRN_FIT_50X30
  { "Füllen = größer, 70 % = kleiner. Der Druck steht in der Mitte des Etiketts. Auf kleinen Etiketten wie 50 x 30 ändert sich wenig, sonst wäre der QR-Code nicht mehr lesbar.",
    "Fill = larger, 70 % = smaller. The print sits in the middle of the label. On small labels such as 50 x 30 little changes, the QR code would not read otherwise." },  // STR_W_P_FIT_HINT
  { "Das Etikett wird in der Größe dieser Rolle gedruckt, die Brücke dreht es passend. Die Rolle wechseln braucht einen Schlüssel mit Admin-Recht; eigene Rollen werden auf der Seite der Brücke angelegt.",
    "The label is printed at this roll's size; the bridge turns it to fit. Changing the roll needs a key with the admin scope; custom rolls are created on the bridge's page." },  // STR_W_P_ROLL_HINT
  { "Eingelegt: %s",
    "Loaded: %s" },  // STR_W_P_ROLL_LOADED
  { "Etikett {w} x {h} mm",
    "label {w} x {h} mm" },  // STR_W_P_ROLL_SIZE
  { "Druckbrücke: Schlüssel darf keine Rolle wählen. Dafür einen Schlüssel mit Admin-Recht eintragen.",
    "Print bridge: the key may not choose a roll. Enter a key with the admin scope for that." },  // STR_W_P_ROLL_ADMIN
  { "Diese Druckbrücke kennt keine Rollen (v0.1): gedruckt wird 50 x 30 mm wie bisher.",
    "This print bridge knows no rolls (v0.1): it prints 50 x 30 mm as before." },  // STR_W_P_ROLL_LEGACY
  { "Düse",      "Nozzle" },  // STR_LBL_L_NOZZLE
  { "Bett",      "Bed" },  // STR_LBL_L_BED
  { "Netto",     "Net" },  // STR_LBL_L_NET
  { "Leerspule", "Empty spool" },  // STR_LBL_L_EMPTY

  // Remembered WiFi networks: the connected one becomes the preferred one
  { "Bevorzugen",
    "Make preferred" },  // STR_WIFI_PREFER

  // Second tag: a Bambu chip of another spool
  { "Dieser Bambu-Tag gehört zu einer anderen Spule und wird nicht verknüpft.",
    "This Bambu tag belongs to another spool and is not linked." },  // STR_TAG2_OTHER_SPOOL

  // Self diagnosis: a stored zero that held a load
  { "Nullpunkt passt nicht",
    "Zero point is off" },  // STR_DIAG_ZERO_BANNER
  { "Nullpunkt passt nicht",
    "Zero point is off" },  // STR_DIAG_ZERO_TITLE
  { "Beim Start zeigte die Waage deutlich unter 0 g. Meist lag beim gespeicherten Nullpunkt etwas auf, zum Beispiel eine Spule.\n\nNimm alles von der Waage und drücke TARE.\n\nSinkt die Zahl danach beim Auflegen, statt zu steigen, sind am Verstärker (NAU7802 oder HX711) A+ und A- vertauscht.",
    "At start the scale read well below 0 g. Usually something lay on the pad as the stored zero was set, a spool for example.\n\nTake everything off the pad and press TARE.\n\nIf the number then goes down instead of up when you load the pad, A+ and A- are swapped on the amplifier (NAU7802 or HX711)." },  // STR_DIAG_ZERO_TEXT

  // Room climate (SHT4x): header chip, climate screen, drying tile
  { "Raumklima",
    "Room climate" },  // STR_W_C_CLIMATE
  { "Luftfeuchte",
    "Humidity" },  // STR_W_R_HUMIDITY
  { "jetzt",
    "now" },  // STR_W_CLIMATE_NOW
  { "Verlauf %s",
    "History %s" },  // STR_CLIMATE_SPAN_FMT
  { "%d bis %d %%",
    "%d to %d %%" },  // STR_CLIMATE_RH_RANGE_FMT
  { "%.1f bis %.1f %s",
    "%.1f to %.1f %s" },  // STR_CLIMATE_T_RANGE_FMT
  { "Der Sensor misst einmal pro Minute Temperatur und Luftfeuchte. Angezeigt wird ein Mittel über etwa 5 Minuten, damit kurzer Luftzug den Wert nicht springen lässt.\n\nDer Verlauf reicht 24 Stunden zurück: die letzten 10 Minuten Messung für Messung, davor ein Mittelwert je 10 Minuten. Er übersteht Neustart und Standby, aber keinen Stromausfall. Dazu hält die Waage für jeden Tag Mittel- und Höchstwerte fest, über zwei Jahre lang, als Grundlage für die Trocknungserinnerung.\n\nWozu: Der Verlauf zeigt, wie trocken das Filament lagert. Je feuchter die Luft, desto schneller nimmt Filament Wasser auf und desto früher lohnt sich Trocknen. Gemessen wird an der Waage: Ihre Abwärme kann die Temperatur etwas höher und die Luftfeuchte etwas niedriger zeigen.\n\nDen Verlauf und alle gespeicherten Tage zeigt die Seite Trocknung im Browser. Der Knopf mit °C oben wechselt die Raumtemperatur zu °F und zurück.",
    "The sensor measures temperature and humidity once a minute. The value shown is an average over about 5 minutes, so a short draught does not make it jump.\n\nThe history reaches back 24 hours: the last 10 minutes reading by reading, before that one mean per 10 minutes. It survives a restart and the standby, but not a power cut. The scale also keeps the mean and highest values of every day for over two years, as the basis for the drying reminder.\n\nWhat for: the history shows how dry the filament is stored. The more humid the air, the faster filament takes up water and the sooner drying pays off. It is measured at the scale: its own heat can make the temperature read a little high and the humidity a little low.\n\nThe Drying page in the browser shows the history and every kept day. The °C button above switches the room temperature to °F and back." },  // STR_CLIMATE_HELP

  // Room climate on the web drying page: the last 24 hours and every kept day
  { "Letzte 24 Stunden",
    "Last 24 hours" },  // STR_W_CLIMATE_24H
  { "Alle Tage",
    "All days" },  // STR_W_CLIMATE_ALL_DAYS
  { "Der erste Tag wird um Mitternacht gespeichert, danach erscheint hier jeder Tag.",
    "The first day is kept at midnight; from then on every day shows up here." },  // STR_W_CLIMATE_DAYS_EMPTY
  { "Tagesmittel",
    "daily mean" },  // STR_W_CLIMATE_KEY_MEAN
  { "bis zum Tageshöchstwert",
    "up to the daily high" },  // STR_W_CLIMATE_KEY_RH
  { "Tagestief bis -hoch",
    "daily low to high" },  // STR_W_CLIMATE_KEY_T
  { "Gemessen an der Waage einmal pro Minute, geglättet über 5 Minuten. Die letzten 24 Stunden überstehen Neustart und Standby. Jeder Tag wird um Mitternacht mit Mittel, Tief und Hoch gespeichert, über zwei Jahre lang, auch über Updates hinweg.",
    "Measured at the scale once a minute, smoothed over 5 minutes. The last 24 hours survive a restart and the standby. Every day is kept at midnight with its mean, low and high, for over two years, also through updates." },  // STR_W_CLIMATE_NOTE
  { "Heute bisher",
    "Today so far" },  // STR_W_CLIMATE_SO_FAR
  { "Tief {lo} um {lt} · Hoch {hi} um {ht} · Mittel {m}",
    "low {lo} at {lt} · high {hi} at {ht} · mean {m}" },  // STR_W_CLIMATE_STATS_FMT
  { "1 Tag ({d}) · Mittel {m} % · Hoch {x} %",
    "1 day ({d}) · mean {m} % · high {x} %" },  // STR_W_CLIMATE_SUM1_FMT
  { "{n} Tage seit {d} · Mittel {m} % · feuchtester Tag {x} % ({w})",
    "{n} days since {d} · mean {m} % · most humid {x} % ({w})" },  // STR_W_CLIMATE_SUM_FMT
  { "{d}: Mittel {m} %, Hoch {x} % · gemessen {t}",
    "{d}: mean {m} %, high {x} % · measured {t}" },  // STR_W_CLIMATE_TIP_RH_FMT
  { "{d}: Mittel {m}, Tief {l}, Hoch {h} {u}",
    "{d}: mean {m}, low {l}, high {h} {u}" },  // STR_W_CLIMATE_TIP_T_FMT
  { "heute",
    "today" },  // STR_W_CLIMATE_TODAY
  { "Heute bisher: Mittel {m} %, Hoch {x} %, {t}.",
    "Today so far: mean {m} %, high {x} %, {t}." },  // STR_W_CLIMATE_TODAY_FMT

  // Room climate in the drying reminder
  { "Raumklima einrechnen",
    "Count room climate" },  // STR_DRY_CLIMATE_SWITCH
  { "Raumklima in der Erinnerung einrechnen",
    "Count the room climate in the reminder" },  // STR_W_DRY_CLIMATE_SWITCH
  { "Feuchte Tage zählen mehr, trockene weniger: das Tagesmittel der Luftfeuchte durch 50 %, zwischen einem halben und zwei Tagen. Nur für Filament in der Raumluft: im Modus Material nicht für Materialien, die als luftdicht gelagert markiert sind. Tage ohne Messung zählen einfach. Das Filament sollte im selben Raum wie die Waage lagern.",
    "Humid days count more, dry ones less: the day's mean humidity divided by 50 %, between half a day and two days. Only for filament in the room air: in the material mode not for materials marked as stored airtight. Days without a measurement count as one. The filament should be kept in the same room as the scale." },  // STR_W_DRY_CLIMATE_NOTE
  { "Letzte 30 Tage: %d %% im Mittel, ein Tag zählt wie %.2f",
    "Last 30 days: %d %% on average, a day counts as %.2f" },  // STR_W_DRY_CLIMATE_RECENT_FMT
  { "Noch kein gemessener Tag, bis dahin zählt jeder Tag einfach.",
    "No measured day yet; until then every day counts as one." },  // STR_W_DRY_CLIMATE_NO_DAYS
  { "Die Trocknungserinnerung färbt bei jeder Spule das Trocknungsdatum: grün, gelb ab der ersten Schwelle, rot ab der zweiten. Gezählt werden die Tage seit dem letzten Trocknen.\n\nMaterial: Jedes Material hat eigene Schwellen, einstellbar im Browser. Lagert ein Material luftdicht, werden seine Schwellen mit dem Faktor für luftdichte Lagerung multipliziert.\n\nManuell: Zwei Schwellen für alle Spulen, hier zum Antippen.",
    "The drying reminder colours the drying date of every spool: green, amber from the first threshold, red from the second. It counts the days since the last drying.\n\nMaterial: every material has its own thresholds, set in the browser. A material stored airtight has its thresholds multiplied by the factor for airtight storage.\n\nManual: two thresholds for every spool, set here with a tap." },  // STR_DRY_HELP
  { "Die Trocknungserinnerung färbt bei jeder Spule das Trocknungsdatum: grün, gelb ab der ersten Schwelle, rot ab der zweiten. Gezählt werden die Tage seit dem letzten Trocknen.\n\nMaterial: Jedes Material hat eigene Schwellen, einstellbar im Browser. Lagert ein Material luftdicht, werden seine Schwellen mit dem Faktor für luftdichte Lagerung multipliziert.\n\nManuell: Zwei Schwellen für alle Spulen, hier zum Antippen.\n\nRaumklima einrechnen: Mit dem Klimasensor zählt jeder Tag nach seiner mittleren Luftfeuchte. 50 % zählt als ein Tag. Bei 60 % zählen 5 Tage wie 6, bei 40 % wie 4. Höchstens zählt ein Tag doppelt, mindestens halb. Tage ohne Messung zählen als ein Tag, daher wirkt das Klima erst nach und nach. Im Modus Material gilt es nur für Materialien, die nicht luftdicht lagern, im Modus Manuell für alle Spulen. Das Filament sollte im selben Raum wie die Waage lagern.",
    "The drying reminder colours the drying date of every spool: green, amber from the first threshold, red from the second. It counts the days since the last drying.\n\nMaterial: every material has its own thresholds, set in the browser. A material stored airtight has its thresholds multiplied by the factor for airtight storage.\n\nManual: two thresholds for every spool, set here with a tap.\n\nCount room climate: with the climate sensor, every day counts by its mean humidity. At 50 % a day counts as one. At 60 %, 5 days count as 6; at 40 %, as 4. A day counts at most double and at least half. Days without a measurement count as one day, so the climate shows its effect only over time. In the material mode it applies only to materials not stored airtight, in the manual mode to every spool. The filament should be kept in the same room as the scale." },  // STR_DRY_HELP_CLIMATE

  // An empty spool after weighing
  { "Leere Spule erkennen",
    "Detect empty spools" },  // STR_EMPTY_ASK
  { "Nach dem Wiegen Archivieren anbieten",
    "Offer to archive after weighing" },  // STR_EMPTY_ASK_SUB
  { "Bleiben nach dem Wiegen höchstens 10 g Filament übrig, fragt die Waage, ob die Spule leer ist. Archivieren + Tag frei: Die Spule kommt ins Archiv und ihr NFC-Tag wird gelöst, damit er auf die nächste Rolle kann. Die Waage fragt danach, ob sie die Daten auf dem Tag löschen soll. Gesperrt wird ein Tag nie. Gefragt wird nur, wenn ein Leergewicht hinterlegt ist.",
    "When at most 10 g of filament are left after weighing, the scale asks whether the spool is empty. Archive + free tag: the spool is archived and its NFC tag is released, ready for the next spool. The scale then asks whether to erase the data on the tag. A tag is never locked. It only asks when an empty weight is stored." },  // STR_EMPTY_ASK_INFO
  { "Spule #%d",
    "Spool #%d" },  // STR_EMPTY_TITLE
  { "Spule leer? Noch %.0f g übrig.",
    "Spool empty? %.0f g left." },  // STR_EMPTY_QUESTION
  { "Mit freiem Tag kannst du ihn auf die nächste Rolle kleben.",
    "A freed tag can go onto the next spool." },  // STR_EMPTY_HINT
  { "Archivieren + Tag frei",
    "Archive + free tag" },  // STR_EMPTY_ARCHIVE_FREE
  { "Nur archivieren",
    "Archive only" },  // STR_EMPTY_ARCHIVE_ONLY
  { "Nicht jetzt",
    "Not now" },  // STR_EMPTY_NOT_NOW
  { "Spule #%d archiviert",
    "Spool #%d archived" },  // STR_EMPTY_DONE
  { "Spule #%d nicht archiviert",
    "Spool #%d not archived" },  // STR_EMPTY_FAILED
  // The print bridge on the cable (services/bridge_wire.h)
  { "Kabel zur Waage", "Cable to the scale" },  // STR_W_P_CABLE
  { "verbunden, gedruckt wird über das Kabel", "connected, prints go over the cable" },  // STR_W_P_CABLE_ON
  { "keins erkannt, es geht über das WLAN", "none found, prints go over the WLAN" },  // STR_W_P_CABLE_OFF
  { "Statuslicht", "Status light" },  // STR_W_P_LIGHT
  { "Aus", "Off" },  // STR_W_P_LIGHT_OFF
  { "Gedimmt", "Dim" },  // STR_W_P_LIGHT_DIM
  { "Hell", "Bright" },  // STR_W_P_LIGHT_BRIGHT
  { "Blau: Spule erkannt. Gelb: Tag unbekannt oder Hinweis. Grün: gespeichert. Rot: Fehler. Violett: Etikett wird gedruckt.",
    "Blue: spool recognised. Amber: unknown tag or a warning. Green: saved. Red: something failed. Violet: a label is printing." },  // STR_W_P_LIGHT_HINT
};

StringID tagWriteResultString(uint8_t code) {
  switch (code) {
    case TW_OK:            return STR_TW_OK;
    case TW_ERR_NO_TAG:    return STR_TW_ERR_NO_TAG;
    case TW_ERR_NOT_NTAG:  return STR_TW_ERR_NOT_NTAG;
    case TW_ERR_BACKEND:   return STR_TW_ERR_BACKEND;
    case TW_ERR_SPACE:     return STR_TW_ERR_SPACE;
    default:               return STR_TW_ERR_WRITE;
  }
}

// Without this, a missing entry is not a compile error: every string from the
// gap onwards reads as the wrong one, in every language, and the only symptom
// is a UI that looks scrambled. That is what a merge produces when two
// branches both append here, and nothing else would catch it.
static_assert(sizeof(STRINGS) / sizeof(STRINGS[0]) == STR_COUNT,
              "STRINGS and the StringID enum are out of step");
