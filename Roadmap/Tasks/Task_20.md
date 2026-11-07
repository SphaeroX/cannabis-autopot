# Task_20: Verlauf end-to-end

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_20.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Messwerte werden auf dem Board in einem Flash-Ringpuffer (~7 Tage) gespeichert, von der App abgeholt, länger lokal gespeichert und als Chart angezeigt. Damit ist die offene Entscheidung zur History-Speicherung umgesetzt.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 18 archiviert (Task 19 per Reihenfolge).
- **Relevantes Vorwissen:**
  - `Roadmap/README.md`: Entscheidung "Gerät + App" für den Verlauf.
  - `docs/api.md`, Konventionen für Pfade und Felder.
  - Die Partitionstabelle muss zwei OTA-Slots für Task 22 freilassen.

## Umfang

**Gehört dazu:**

- Firmware `firmware/lib/history/`: Datensatz fester Größe (Zeit, Feuchte, Licht, Zustand, Pumpenlauf), Ringpuffer mit Überlauf und Abfrage `seit Zeitpunkt`.
- Speicher-Adapter (eigene Partition mit `esp_partition` oder NVS-Blob, hier entscheiden), robust gegen Stromausfall mitten im Schreiben.
- Eigene `partitions.csv` mit Daten-Partition und zwei OTA-Slots.
- Endpunkt `GET /api/v1/history?since=<ts>` mit Paging; `docs/api.md` und `tests/api/` ergänzen.
- App `lib/history/`: Abholen, Zusammenführen ohne Duplikate, lokale Speicherung, Chart (Feuchte, Licht, Gießereignisse).

**Gehört nicht dazu:**

- OTA selbst (Task 22).

## Umsetzungsschritte

1. Firmware-Tests für den Ringpuffer (Überlauf, `since`-Filter, Paging) schreiben, dann implementieren.
2. Tests für Stromausfall mitten im Schreiben (Fake-Flash) schreiben, dann implementieren.
3. Partitionstabelle anlegen; Build prüfen; Partitionen in `docs/architecture.md` dokumentieren.
4. Endpunkt und Fixtures ergänzen.
5. Pakete für Chart und lokale Speicherung vorschlagen und freigeben lassen.
6. App-Tests für Zusammenführen und Persistenz schreiben, dann implementieren.
7. Chart-Widget-Test schreiben, dann implementieren; Trockenlauf mit Zeitraffer prüfen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Firmware `firmware/test/test_history/`:
  - Nach Überlauf sind die ältesten Einträge ersetzt, Reihenfolge stimmt.
  - `since` liefert nur neuere Einträge; Paging liefert alle ohne Lücke.
  - Ein abgebrochener Schreibvorgang korrumpiert keine älteren Einträge.
- App `app/test/history/`:
  - Überlappende Abrufe ergeben keine Duplikate.
  - Lokal gespeicherte Daten überstehen einen App-Neustart (gemockte Speicherung).
  - Das Chart rendert mit Fixture-Daten ohne Fehler.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Nach mehreren simulierten Tagen im Trockenlauf zeigt das Chart Feuchte, Licht und Gießereignisse; nach dem Reboot des Boards sind die Daten noch da.
- `docs/project-brief.md`: Die offene Entscheidung "Measurement history storage" ist erledigt.

## Offene Fragen / Annahmen

- Abtastintervall und Datensatzgröße: Annahme alle 10 min, ~7 Tage. Bei Zeitraffer gilt Sim-Zeit.
- Speicherort (eigene Partition oder NVS) wird hier entschieden, abgestimmt mit der Flash-Größe des Boards.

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
