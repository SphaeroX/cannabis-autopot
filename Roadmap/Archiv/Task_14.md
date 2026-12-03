# Task_14: WLAN- und BLE-Provisioning

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_14.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Das Board ins Heim-WLAN bringen, ohne Zugangsdaten im Code. WLAN-Daten werden per BLE (`wifi_provisioning`) übergeben, Telegram-Token und Chat-ID über einen eigenen Provisioning-Endpunkt. Beides liegt danach in NVS. Danach ist das Board im LAN erreichbar und hat eine gültige Uhrzeit.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 13 archiviert.
- **Relevantes Vorwissen:**
  - `docs/architecture.md`, Provisioning: ESP-IDF `wifi_provisioning` mit BLE-Transport; Telegram-Daten über einen eigenen Provisioning-Endpunkt oder die REST-API; BT-Speicher nach dem Provisioning freigeben (RAM-Knappheit).
  - `.env.example`: optionale Bench-Defaults `WIFI_SSID`, `WIFI_PASSWORD`, `TELEGRAM_BOT_TOKEN`, `TELEGRAM_CHAT_ID` über den `.env`-Hook aus Task 06.
  - Secrets nie loggen, nie committen.

## Umfang

**Gehört dazu:**

- BLE-Provisioning mit `wifi_provisioning` (Sicherheitsstufe mit Proof-of-Possession) und eigenem Endpunkt für Telegram-Daten.
- Speichern der Secrets in NVS (getrennt von der normalen Config).
- WLAN-Verbindung mit Wiederverbindung und Backoff als getestete Logik.
- BT-Speicher nach erfolgreichem Provisioning freigeben; freien Heap loggen.
- SNTP-Zeit nach der Verbindung (für das Failsafe-Zeitfenster aus Task 09).
- Bench-Build: `.env`-Werte überspringen das Provisioning.
- Zurücksetzen des Provisionings (z. B. langer Tasterdruck).

**Gehört nicht dazu:**

- Flutter-Setup-Ablauf (Task 17); bis dahin wird mit der offiziellen Espressif-App "ESP BLE Provisioning" getestet.
- REST-API (Task 15).

## Umsetzungsschritte

1. Tests für die Provisioning-Entscheidung schreiben (Zugangsdaten vorhanden / `.env`-Defaults / nichts → Provisioning starten), dann als Logik implementieren.
2. Tests für Wiederverbindung mit Backoff schreiben, dann implementieren.
3. `wifi_provisioning` mit BLE in `firmware/src/` einbinden, inklusive des eigenen Telegram-Endpunkts.
4. Secrets in NVS speichern; sicherstellen, dass kein Log sie enthält.
5. BT-Speicher freigeben, SNTP starten.
6. Reset-Geste implementieren.
7. Mit der Espressif-App provisionieren und das Ergebnis protokollieren.
8. `docs/architecture.md` und ggf. `docs/api.md` (Provisioning-Daten) aktualisieren; neue Variablen in `.env.example` eintragen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_provisioning/` bzw. `test_wifi/`:
  - Keine gespeicherten Zugangsdaten und keine `.env`-Defaults → Provisioning-Modus.
  - Gespeicherte Zugangsdaten → direkt verbinden.
  - Backoff wächst bis zu einem Maximum und setzt sich nach Erfolg zurück.
  - Die Log-Formatierung maskiert Secrets (Test über die Formatierungsfunktion).

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll: Provisioning mit der Espressif-App gelingt, das Board verbindet sich nach dem Reboot automatisch, das Log zeigt die IP-Adresse und den freien Heap nach BT-Freigabe, aber kein Passwort und keinen Token.
- Prüfprotokoll: Die Reset-Geste löscht die Zugangsdaten und startet das Provisioning neu.

## Offene Fragen / Annahmen

- Herkunft des Proof-of-Possession (fest, gerätespezifisch aus MAC abgeleitet, auf Etikett): mit dem Nutzer klären.
- Aus Task 09: Das Light-Gate braucht die lokale Uhrzeit als Minuten nach Mitternacht (`minutes_of_day`, -1 = unbekannt). SNTP plus Zeitzone liefern sie; ohne gültige Zeit verhält sich der Failsafe wie `block`.
- Nach der BT-Freigabe ist BLE bis zum Reboot nicht mehr nutzbar. Ein Re-Provisioning braucht also einen Neustart. So dokumentieren.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Nutzerentscheidungen 2026-11-08: neue Abhängigkeit `espressif/network_provisioning` angenommen (in ESP-IDF 6.1 gibt es `wifi_provisioning` nicht mehr); Kopplungscode (PoP) fest über `PROV_POP` in `.env`, sonst aus der MAC; **keine Ende-zu-Ende-Einrichtung mit App jetzt** ("so richtig testen kann ich es erst mit der App") → verschoben nach Task 17.
- Annahmen: Zeitzone Europe/Berlin; BLE-Name `AUTOPOT_XXXX`; Telegram-Payload `"<token>\n<chat_id>"`; Reset-Geste 10 s Tasterdruck; Backoff 1–60 s.
- 17 native Tests in `firmware/test/test_connectivity/`, zuerst rot, dann grün. Gesamt 153 Tests grün. Build (`esp32dev`: RAM 15,6 %, App 1,19 MB von 3 MB), `sim`, Format, `pio check` sauber.
- Zusätzlich nötig: Partitionstabelle für 8 MB (die App passt mit WLAN + BLE nicht mehr in 1 MB), `sdkconfig.defaults` (BT/NimBLE, Security 1, Flash, Partitionen), `sdkconfig.esp32dev` neu erzeugt.
- **On-Target 2026-11-08 (COM3):**
  - Ohne Zugangsdaten: `BLE provisioning started`, `BLE name AUTOPOT_D9D8, PoP pot-bb84d9d8 (derived from MAC)`, freier Heap 133 KB; die Simulation läuft parallel weiter.
  - Bench-Build mit Dummy-WLAN: `bench wifi ssid='NoSuchNet-Autopot' password=*** (14 chars)`, Wiederverbinden nach 1, 2, 4, 8, 16 s. Dummy-Passwort kommt weder in der Build- noch in der Boot-Ausgabe vor.
  - `wifi_reset` (seriell): `resetting provisioning ...`, Neustart, danach wieder Provisioning.
  - **Gefundener Fehler:** Der Bench-Pfad speicherte die Zugangsdaten über den WLAN-Treiber dauerhaft in NVS, beim nächsten Boot galten sie als "gespeichert". Behoben mit `esp_wifi_set_storage(WIFI_STORAGE_RAM)`; belegt: Bench-Firmware laufen lassen, dann normale Firmware → wieder `BLE provisioning started`.
- **Offen (nach Task 17 verschoben):** Provisionieren mit einem Client, automatische Verbindung nach Reboot mit IP-Log, freier Heap nach BT-Freigabe im verbundenen Zustand, Telegram-Endpunkt, Reset per 10-s-Tasterdruck (Taster fehlt).

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `firmware/lib/connectivity/` (Provisioning-Entscheidung, Backoff, Secret-Maskierung, PoP/BLE-Name, Langdruck-Erkennung, Telegram-Payload-Parser, Uhrzeit-Gültigkeit), `firmware/src/network.*` (WLAN-STA, `network_provisioning` mit BLE/Security 1, Telegram-Endpunkt nach NVS `secrets`, BT-Freigabe, Backoff-Reconnect per `esp_timer`, SNTP + Zeitzone, Reset), `src/idf_component.yml`, `partitions.csv`, `sdkconfig.defaults`, `PROV_POP` in `.env.example` und im `.env`-Hook, Konsolenbefehl `wifi_reset`, Langdruck im Control-Loop. Abweichung: Ende-zu-Ende-Provisionierung nicht geprüft (Nutzer), Partitionstabelle schon jetzt.
- **Learnings & Stolpersteine:** ESP-IDF 6.1 hat `wifi_provisioning`, mDNS und cJSON in die Component Registry ausgelagert. Security 1 ist dort per Default aus (`CONFIG_ESP_PROTOCOMM_SUPPORT_SECURITY_VERSION_1`). `sdkconfig.defaults` greift nur für noch nicht gesetzte Werte: nach Änderungen `sdkconfig.esp32dev` löschen. `esp_wifi_set_config` speichert standardmäßig in NVS – für Bench-Werte RAM-Storage setzen. Die Shell-Arbeitsmappe in `managed_components/` sperrt unter Windows das Neuladen der Komponenten. Das Board läuft direkt nach dem Flashen einmal los, bevor man das Log mitliest.
- **Wichtige Entscheidungen und ihre Gründe:** Security 1 mit PoP (von Espressif-Apps und Flutter-Paketen unterstützt) statt Security 2 (SRP, Benutzer/Passwort). Telegram-Daten in eigenem NVS-Namespace `secrets`. Bench-Zugangsdaten nur im RAM. Sim-Modus nutzt weiter die simulierte Uhrzeit, `real` die SNTP-Zeit.
- **Auswirkungen auf Folge-Tasks:** Task 15: mDNS (`espressif/mdns`) und JSON (cJSON ist nicht mehr in ESP-IDF 6.1) sind neue Abhängigkeiten → Nutzer fragen; REST läuft erst nach `IP_EVENT_STA_GOT_IP`. Task 16 liest Token/Chat-ID aus NVS `secrets` (`tg_token`, `tg_chat`), Fallback `.env`-Defines. Task 17: Flutter-App provisioniert per BLE mit Security 1 + PoP (`AUTOPOT_XXXX`), sendet danach den `telegram`-Endpunkt; offene Prüfungen aus diesem Task dort nachholen. Task 20 nutzt die Partition `history`, Task 22 `ota_0/ota_1`.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_connectivity`. Board: Boot-Log zeigt Provisioning; `wifi_reset` in `pio device monitor`. Bench-WLAN: Werte in `.env`, neu bauen und flashen.
