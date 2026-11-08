# Task_08: Feuchtemessung und Kalibrierung

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_08.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Aus rohen Sensorwerten eine robuste Bodenfeuchte machen: Median über mehrere Samples, Umrechnung trocken/nass in Prozent und Erkennung eines abgesteckten oder defekten Sensors. Danach weiß die Regel-Logik verlässlich, ob die Erde zu trocken ist.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 07 archiviert (Config mit Kalibrierfeldern).
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`, Watering cycle Schritt 1: Sensor nur zur Messung einschalten, 10–20 Samples, Median; Signal invertiert (trocken = hohe mV).
  - Fehlertabelle: Feuchtesensor hängt bei < ~100 mV oder > ~2900 mV → Pumpe sperren, Alarm.
  - `docs/research/soil-moisture-sensor.md`: Sensorverhalten.
  - `docs/testing.md`: Fakes in `firmware/test/support/`, Zeit wird injiziert.

## Umfang

**Gehört dazu:**

- Logik-Komponente `firmware/lib/moisture/`: Median-Filter, Umrechnung mV → % mit Kalibrierung (invertiert, begrenzt auf 0–100), Fehlerklassifikation.
- Interface `SensorReader` (Versorgung an/aus, Sample lesen in mV) im Logik-Kern; Fake in `firmware/test/support/`.
- Plausibilitätsprüfung der Kalibrierung (trocken muss deutlich über nass liegen).

**Gehört nicht dazu:**

- ADC-Adapter mit `adc_cali` und echte Sensorversorgung (Task 23).
- Kalibrier-Assistent in der App (Task 19).
- Reaktion auf Fehler (Pumpe sperren, Alarm) – das macht Task 11; hier wird nur klassifiziert.

## Umsetzungsschritte

1. Tests für den Median schreiben (ungerade/gerade Anzahl, Ausreißer) und rot sehen.
2. Median implementieren.
3. Tests für die Umrechnung mV → % inklusive Inversion und Begrenzung schreiben, dann implementieren.
4. Tests für ungültige Kalibrierung schreiben, dann implementieren.
5. Tests für die Fehlerklassifikation (zu niedrig, zu hoch, ok) schreiben, dann implementieren.
6. `SensorReader`-Interface und Fake ergänzen: Versorgung nur während der Messung an.
7. `docs/control-loop.md` bei Bedarf präzisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_moisture/`:
  - Median bei ungeraden und geraden Samplezahlen, einzelne Ausreißer verändern ihn nicht.
  - Trocken-mV → 0 %, Nass-mV → 100 %, Werte außerhalb werden begrenzt.
  - Kalibrierung mit trocken ≤ nass wird abgelehnt.
  - < 100 mV und > 2900 mV werden als Sensorfehler klassifiziert (Grenzen aus der Config).
  - Die Messung schaltet die Sensorversorgung an und danach wieder aus.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Die Komponente enthält keine ESP-IDF-Includes (`grep -r esp_ firmware/lib/moisture` findet nichts).

## Offene Fragen / Annahmen

- Aus Task 07: Kalibrier- und Grenzwerte liegen in `Config` (`moist_dry_mv`, `moist_wet_mv`, `moist_thr_mv`, `moist_hyst_mv`, `moist_samples`, `sens_min_mv`, `sens_max_mv`); `sanitize_config` prüft nur Einzelbereiche, die Plausibilität trocken > nass gehört hierher.
- Die Fehlergrenzen 100/2900 mV sind Richtwerte und werden in Task 23 mit dem echten Sensor überprüft.
- Ob mit Prozent oder mit mV-Schwellen geregelt wird: Annahme mV-Schwellen intern, Prozent für die Anzeige.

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
