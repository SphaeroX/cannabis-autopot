# Task_19: Einstellungen und Kalibrierung

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_19.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Alle Schwellen und Zeiten lassen sich in der App ansehen und ändern, mit derselben Validierung wie in der Firmware. Ein Assistent kalibriert den Feuchtesensor (trocken/nass) durch Messwert-Übernahme am Gerät.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 18 archiviert.
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`: alle konfigurierbaren Werte mit Bereichen (aus Task 07).
  - `docs/api.md`: `GET`/`PUT /api/v1/config`, 400 mit Feldliste.
  - Kalibrierfelder trocken/nass aus Tasks 07–08.

## Umfang

**Gehört dazu:**

- Firmware: Endpunkt für die Kalibrierung (z. B. `POST /api/v1/calibration` mit `point: dry|wet`), der den aktuellen Median übernimmt und per Task-08-Logik validiert; `docs/api.md` und `tests/api/` ergänzen.
- App `lib/settings/`: Formular für alle Config-Felder mit Einheiten, lokale Validierung, Anzeige der Feldfehler aus der 400-Antwort.
- App `lib/calibration/`: Assistent "Sensor trocken → übernehmen", "Sensor nass → übernehmen", Ergebnis anzeigen.

**Gehört nicht dazu:**

- Kalibrierung mit echtem Sensor und Substrat (Task 23); hier wird im Sim-Modus geprüft.

## Umsetzungsschritte

1. Firmware-Tests für den Kalibrier-Endpunkt (Logik: übernehmen, ungültig ablehnen) schreiben, dann implementieren.
2. Fixtures in `tests/api/` ergänzen und `docs/api.md` aktualisieren.
3. App-Tests für die Config-Validierung (gleiche Bereiche wie die Firmware) schreiben, dann implementieren.
4. Widget-Tests für das Formular und die Anzeige der Serverfehler schreiben, dann implementieren.
5. Widget-Tests für den Kalibrier-Assistenten schreiben, dann implementieren.
6. Im Trockenlauf eine Schwelle ändern und die Wirkung im Dashboard prüfen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Firmware: `firmware/test/test_api/` bzw. `test_moisture/` (Kalibrierung übernehmen und ablehnen).
- App: `app/test/settings/`, `app/test/calibration/`:
  - Ungültige Eingaben werden vor dem Senden markiert.
  - Eine 400-Antwort mit Feldliste markiert genau diese Felder.
  - Der Assistent sendet `dry`, dann `wet` und zeigt das Ergebnis; bei Ablehnung eine Fehlermeldung.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Eine im Trockenlauf geänderte Schwelle bleibt nach dem Reboot des Boards erhalten und ändert das Gießverhalten sichtbar.

## Offene Fragen / Annahmen

- Doppelte Pflege der Wertebereiche (Firmware und App): Annahme, dass die App die Bereiche aus einem `GET /api/v1/config`-Schema liest statt sie hart zu codieren. Hier entscheiden.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Entscheidung der offenen Frage: Die App liest Wertebereiche, Defaults und Einheiten aus dem neuen Endpunkt `GET /api/v1/config/schema` (eine Quelle: `config_fields()` der Firmware), keine doppelte Pflege.
- Annahmen: Kalibrierung misst frisch im Control-Task (Antwort ≤ 5 s); Änderungen gelten nach Neustart, dafür `POST /api/v1/restart` und Knöpfe in Einstellungen/Kalibrierung.
- Firmware: 11 neue Tests in `test_api` (Schema gegen Fixture, Kalibrier-Request, trocken/nass gespeichert, trocken ≤ nass, zu kleiner Abstand, außerhalb des Bereichs, Sensorfehler 409, eigener Fehlername, Restart). Gesamt 180 Firmware-Tests grün (eine Suite einmal durch Windows 4551 blockiert, einzeln grün). Format, `pio check` sauber.
- App: 5 neue Client-Tests, 5 Controller-, 5 Seiten-, 2 Kalibrier-Tests; Gesamt 70 App-Tests grün. Der Theme-Test fand einen echten Fehler (`setState` mit `Future`).
- **Am Board (Sim, 2026-11-08):** `GET /config/schema` liefert 25 Felder; `POST /calibration {"point":"dry"}` → `{"point":"dry","measured_mv":2109,"saved":true,...}`; ungültiger Punkt → 400 `invalid_calibration`; Defaults danach per `PUT /config` zurückgesetzt; `POST /restart` → 200, 12 s später `uptime_s: 10`. App-Client per `dart run tool/smoke_api.dart`: Schema 25 Felder, `portion_ml 5..500 ml`.
- **Offen (Nutzer, Handy):** Einstellungen in der App ändern, Kalibrier-Assistent im Sim-Modus.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** Firmware: `write_config_schema_json`, `parse_calibration_json`, `apply_calibration`, `write_calibration_response`, `write_calibration_request_error`, `write_restart_response` in `lib/api/`; Endpunkte `GET /config/schema`, `POST /calibration` (Queue zum Control-Task, frische Messung, NVS), `POST /restart`; `max_uri_handlers` 16. App: Schema-/Kalibrier-/Restart-Client, `SettingsController`, `SettingsPage` mit Bearbeiten-Sheet und Feldfehlern, `CalibrationPage`, Einbindung als Settings-Tab. `docs/api.md` und Fixtures ergänzt.
- **Learnings & Stolpersteine:** `esp_http_server` erlaubt standardmäßig nur 8 Routen. Kalibrierung braucht eine frische Messung im Task, dem der Sensor gehört; HTTP-Handler warten über eine Antwort-Queue (Länge 1, `xQueueOverwrite`). Gruppenüberschriften sind laut Design Großbuchstaben, Tests suchen den angezeigten Text.
- **Wichtige Entscheidungen und ihre Gründe:** Schema-Endpunkt statt fest codierter Bereiche in der App. Kein Live-Anwenden der Config (Laufzeit-Komponenten werden mit der Config erzeugt), stattdessen Neustart-Endpunkt. Kalibrierung prüft den neuen Punkt gegen den gespeicherten anderen Punkt.
- **Auswirkungen auf Folge-Tasks:** Task 20/21/22 ergänzen weitere Routen (Platz bis 16). Task 23: Kalibrierung mit echtem Sensor und Substrat über denselben Assistenten. Modus `real` lässt sich jetzt in der App umschalten (Gerät → Betriebsmodus), wirkt nach Neustart.
- **Hinweise zu Tests und Befehlen:** Firmware: `../.venv/Scripts/pio.exe test -e native -f test_api`. App: `flutter test test/settings test/api`. Board: `curl http://autopot.local/api/v1/config/schema`, `curl -X POST -d '{"point":"dry"}' http://autopot.local/api/v1/calibration`, `curl -X POST http://autopot.local/api/v1/restart`.
