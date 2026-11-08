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

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [ ] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [ ] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [ ] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [ ] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

<!-- ERKENNTNISSE-OFFEN: Vor der Archivierung ausfüllen und diese Zeile löschen. -->

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):**
- **Learnings & Stolpersteine:**
- **Wichtige Entscheidungen und ihre Gründe:**
- **Auswirkungen auf Folge-Tasks:**
- **Hinweise zu Tests und Befehlen:**
