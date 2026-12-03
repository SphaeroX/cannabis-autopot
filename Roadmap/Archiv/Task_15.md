# Task_15: REST-API v1, mDNS, docs/api.md

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_15.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die App bekommt eine lokale Schnittstelle: Das Board ist per mDNS auffindbar und liefert Status, Config und im Sim-Modus die Sim-Regler über REST/JSON. Der Vertrag zwischen Firmware und App steht in `docs/api.md` und in gemeinsamen JSON-Fixtures.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 14 archiviert (WLAN-Verbindung).
- **Relevantes Vorwissen:**
  - `docs/conventions.md`: Pfade in `kebab-case` unter `/api/v1/`, JSON-Felder in `snake_case` mit Einheiten-Suffix (`moisture_mv`, `pump_ms`); `docs/api.md` entsteht mit dem ersten Endpoint; Firmware, App und Doku werden gemeinsam geändert.
  - `docs/architecture.md`: REST/JSON über HTTP im LAN, Discovery per mDNS.
  - Secrets nie in REST-Antworten.
  - `Roadmap/README.md`: Root-`tests/` hält komponentenübergreifende Fixtures (`tests/api/`).

## Umfang

**Gehört dazu:**

- `esp_http_server` mit `GET /api/v1/status` (Feuchte, Licht, Zustand, TankEmpty, Fehler, Pumpenzustand, Modus, Uptime, Firmware-Version).
- `GET` und `PUT /api/v1/config` mit Validierung aus Task 07; Fehler → HTTP 400 mit Feldliste.
- `GET` und `PUT /api/v1/sim` (Zeitraffer, Tank leer, Licht-Override, Fehler) nur im Sim-Modus, sonst 409.
- mDNS-Hostname und Service (z. B. `_autopot._tcp`).
- JSON-Serialisierung und -Parsing als getestete Logik.
- `docs/api.md` und Beispiel-Payloads unter `tests/api/` (von Firmware- und App-Tests genutzt).

**Gehört nicht dazu:**

- Verlauf, Pumpentest, OTA, Kalibrierung (Tasks 19–22).
- Telegram (Task 16).

## Umsetzungsschritte

1. Beispiel-Payloads in `tests/api/` und `docs/api.md` entwerfen und mit dem Nutzer abstimmen.
2. Tests schreiben, die die Serialisierung von Status, Config und Sim gegen die Fixtures prüfen (Red).
3. Serialisierung und Parsing implementieren (Green).
4. Tests für Validierungsfehler → 400 und Sim-Endpunkt im Modus `real` → 409 schreiben, dann implementieren.
5. Handler in `firmware/src/` mit `esp_http_server` schreiben; mDNS starten.
6. Mit `curl` gegen das Board prüfen und die Aufrufe protokollieren.
7. Offene Frage zum HTTP-Server für die PC-Sim mit dem Nutzer klären und das Ergebnis umsetzen oder verschieben.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_api/`:
  - Status-Serialisierung entspricht `tests/api/status.json` (Feldnamen, Einheiten).
  - Config-Roundtrip; ungültige Werte liefern eine Fehlerliste.
  - Keine Antwort enthält Secret-Felder (Test sucht nach Token- und Passwort-Feldern).
  - Sim-Änderungen werden im Modus `real` abgelehnt.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll: `curl http://<hostname>.local/api/v1/status` liefert JSON gemäß `docs/api.md`. `PUT /api/v1/sim` mit `tank_empty: true` führt im Trockenlauf zu TankEmpty im nächsten Status.
- `docs/api.md` beschreibt alle Endpunkte, Felder, Fehlercodes; `tests/api/` enthält die Fixtures.

## Offene Fragen / Annahmen

- Aus Task 14: ESP-IDF 6.1 enthält weder mDNS noch cJSON (beide in der ESP Component Registry: `espressif/mdns`, `espressif/cjson`); jede davon ist eine neue Abhängigkeit → Nutzer fragen, Eintrag in `docs/architecture.md` (Tabelle "Accepted dependencies") und `firmware/src/idf_component.yml`. REST erst nach `IP_EVENT_STA_GOT_IP` starten (`src/network.cpp`).
- JSON-Bibliothek: cJSON ist Teil von ESP-IDF, für `native`-Tests aber nicht automatisch vorhanden. Der Nutzer entscheidet, ob ein eigener kleiner Serialisierer oder eine Bibliothek verwendet wird (neue Abhängigkeit → fragen).
- Authentifizierung im LAN (keine oder Token): mit dem Nutzer klären, spätestens vor Task 21 (Pumpe) und Task 22 (OTA).
- PC-Sim mit REST-Server (Wunsch des Nutzers, App ohne Board testen): Dafür braucht es eine neue Abhängigkeit für den PC. Nutzer fragen; wird sie abgelehnt, testet die App gegen den Board-Sim.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Nutzer 2026-11-08: `espressif/mdns` und `espressif/cjson` freigegeben. Umgesetzt mit mDNS 1.14.1; cJSON **nicht verwendet**, weil die API nur flache Objekte braucht und ein eigener kleiner Parser/Writer (`lib/api/json_flat.*`) auch in den Native-Tests läuft.
- Annahmen: keine Authentifizierung in v1 (vor Task 21/22 klären); Config-PUT wird gespeichert und gilt nach Neustart (`restart_required`); Hostname `autopot`; Sim-PUT wird über eine Queue im nächsten Tick angewendet. PC-Sim mit REST-Server: verschoben (bräuchte eine PC-Abhängigkeit); die App testet gegen den Board-Sim.
- Fixtures in `tests/api/` (status, config, config_put_*, sim, sim_put_*), `docs/api.md` angelegt.
- 19 native Tests in `firmware/test/test_api/` gegen die Fixtures, zuerst rot, dann im ersten Lauf grün. Gesamt 172 Tests grün (einzelne Suiten wegen Windows-Anwendungssteuerung "WinError 4551" wiederholt, siehe `docs/testing.md`). Build (RAM 20 %, App 1,29 MB), `sim`, Format, `pio check` sauber.
- **Prüfprotokoll am Board 2026-11-08** (Bench-WLAN aus `.env`, vom Nutzer eingetragen; PC im selben Netz):
  - Boot-Log: `bench wifi ssid='…' password=*** (12 chars)`, `connected, ip 192.168.2.121`, `REST API v1 listening on port 80`, `mDNS: autopot.local …`, `time synced: 2026-11-08 20:04 local`, freier Heap verbunden 174 KB.
  - `curl http://autopot.local/api/v1/status` → 200, JSON gemäß `docs/api.md` (`"mode":"sim"`, `"moisture_mv":2100`, `"light_gate":"bright"`, `"pending_water_ml":50`, …). `autopot.local` löst unter Windows per mDNS auf.
  - `GET /sim` → 200 `{"speed":60,"tank_ml":1600,…}`; `GET /config` → 200 mit allen Keys.
  - `PUT /config {"portion_ml":9999,"nope":1}` → 400 mit Feldliste (`out_of_range` 5–500, `unknown_key`); `PUT /sim {oops` → 400 `invalid_json`; unbekannter Pfad → 404; `PUT /config {"portion_ml":50}` → 200 `{"saved":true,"restart_required":true}`.
  - `PUT /sim {"tank_empty":true,"light_override":"dark","soil_mv":2400,"speed":600}` → 200 `{"accepted":4}`; 2 s später Status `"status":"tank_empty"`, `"tank_empty":true`. Danach `{"tank_empty":false,"button":true,"light_override":"auto","speed":60}` → Status wieder `normal`.
  - Hinweis: `firmware_version` zeigte `84b084e-dirty` (Version stammt aus `git describe` zum Zeitpunkt der CMake-Konfiguration; wird bei geänderter Konfiguration neu ermittelt).

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `firmware/lib/api/` (`json_flat.*` flacher JSON-Leser/-Schreiber ohne Heap; `api.*` Status/Config/Sim-Payloads, PUT-Validierung alles-oder-nichts, Feldfehlerlisten, 409 im Modus `real`), `firmware/src/http_api.*` (`esp_http_server`, mDNS `autopot.local` / `_autopot._tcp` / `_http._tcp`), `src/api_state.h` (Snapshot unter Mutex, Sim-Befehle per Queue), `docs/api.md`, Fixtures `tests/api/`. Abweichung: cJSON trotz Freigabe nicht verwendet (eigener flacher Parser, nativ testbar). PC-Sim ohne REST-Server (verschoben). Config-Änderungen gelten erst nach Neustart.
- **Learnings & Stolpersteine:** ESP-IDF 6.1 enthält weder mDNS noch cJSON. Nach Änderungen an `idf_component.yml` scheitert das Neuladen der Komponenten gelegentlich an gesperrten Dateien: `managed_components/` löschen. Windows-Anwendungssteuerung blockiert zufällig frisch gebaute Test-Programme (`WinError 4551`): Suite einzeln wiederholen. `autopot.local` löst unter Windows per mDNS ohne Zusatzsoftware auf. Fixture-Vergleich mit Whitespace-Normalisierung erlaubt lesbare Fixtures.
- **Wichtige Entscheidungen und ihre Gründe:** Keine Authentifizierung in v1 (lokales Netz, nur Lesen, Config und Sim); vor Pumpentest (Task 21) und OTA (Task 22) entscheiden. Config-PUT ändert nicht live, sondern speichert und meldet `restart_required` (die Laufzeit-Komponenten werden mit der Config erzeugt). REST-Server erst nach erhaltener IP, einmalig.
- **Auswirkungen auf Folge-Tasks:** Task 16: Telegram-Notifier ersetzt `LogNotifier`; Status-Felder `tank_empty`/`moisture_fault`/`light_sensor_fault` entsprechen den Alarmen. Task 17/18: App nutzt `docs/api.md` und die Fixtures in `tests/api/` für ihre Parser-Tests; Discovery per `_autopot._tcp`. Task 19: Config-PUT existiert; ein Neustart-Endpunkt oder Live-Anwenden fehlt noch. Task 20 (Verlauf) und 21/22 ergänzen Endpunkte in `docs/api.md`; Auth vorher klären.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_api`; Board: `curl http://autopot.local/api/v1/status`, `curl -X PUT -d '{"tank_empty": true}' http://autopot.local/api/v1/sim`.
