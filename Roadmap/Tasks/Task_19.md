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
