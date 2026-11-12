# Task_23: Echte Sensoren

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_23.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Feuchte- und Lichtsensor liefern echte, kalibrierte Werte: ADC1 mit `adc_cali`, Sensorversorgung nur während der Messung. Die Kalibrierung trocken/nass und die Lichtschwellen werden mit echtem Substrat und echtem Grow-Light bestimmt. Die Pumpen bleiben in diesem Task noch aus.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 22 archiviert (alle Sim- und App-Funktionen fertig).
- **Relevantes Vorwissen:**
  - `docs/hardware.md`: Analoge Eingänge nur ADC1 (GPIO32–39); Sensoren nur während der Messung aus einem GPIO versorgt; Pin-Header ist die einzige Stelle im Code.
  - `docs/testing.md`: On-Target-Tests im Env `esp32dev`, z. B. `test_adc_board`.
  - Interfaces `SensorReader` und Licht-Eingang aus Tasks 08–09; Kalibrier-Assistent aus Task 19.
  - `docs/research/soil-moisture-sensor.md`.

## Umfang

**Gehört dazu:**

- ADC-Adapter (oneshot + `adc_cali`) für Feuchte und Licht in `firmware/src/`, Sensorversorgung per GPIO mit Einschwingzeit.
- Betriebsmodus mit echten Sensoren, aber weiterhin ohne Pumpenansteuerung (Null-Pumpentreiber), bis Task 24 abgeschlossen ist.
- On-Target-Test `firmware/test/test_adc_board/`.
- Kalibrierung mit echtem Substrat (trocken/nass) per App, Bestimmung der absoluten Lichtgrenzen am Grow-Light.
- Fehlergrenzen (100/2900 mV) prüfen und ggf. anpassen; neue Defaults in `docs/control-loop.md`.

**Gehört nicht dazu:**

- Pumpen und PWM (Task 24).
- Endmontage (Task 25).

## Umsetzungsschritte

1. Pins für Feuchte, Licht und Sensorversorgung im Pin-Header final setzen und in `docs/hardware.md` spiegeln.
2. On-Target-Test schreiben (Wert im plausiblen Bereich, Versorgung schaltet), dann den ADC-Adapter implementieren.
3. Modus "echte Sensoren, keine Pumpe" verdrahten; Tests für die Modusauswahl ergänzen.
4. Sensor in trockener und nasser Erde messen und per App kalibrieren; Werte notieren.
5. Lichtwerte bei Grow-Light an und aus messen; absolute Grenzen festlegen.
6. Neue Defaults in Config, `docs/control-loop.md` und `docs/hardware.md` übernehmen; offene Entscheidung "Calibration values" in `docs/project-brief.md` schließen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- On-Target: `../.venv/Scripts/pio.exe test -e esp32dev -f test_adc_board` (Board angeschlossen):
  - Feuchte-mV liegt bei gestecktem Sensor im plausiblen Bereich.
  - Ohne Versorgung bzw. abgesteckt erkennt die Fehlerlogik einen Sensorfehler.
- Native: Erweiterte Modusauswahl-Tests; alle bisherigen Tests bleiben grün.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll: Messwerte trocken/nass und hell/dunkel sind mit Datum und Bedingungen in `docs/hardware.md` notiert; das Dashboard zeigt plausible echte Werte; das Light-Gate erkennt die Dunkelphase des echten Grow-Lights.
- Die Pumpen-Ausgänge bleiben in diesem Modus spannungslos (Multimeter).

## Offene Fragen / Annahmen

- Messung bei ausgeschaltetem WLAN-Sender vs. aktiv: Rauschunterschied prüfen und ggf. dokumentieren.
- Sitzt der Sensor erst nach der Endmontage im Topf, wird die Kalibrierung mit einem Probetopf durchgeführt und in Task 25 überprüft.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Vorläufige Sensor-Pins stehen schon in `docs/wiring.md` und `docs/hardware.md` (2026-11-12): Feuchte AOUT GPIO32 (A4), Versorgung GPIO26; Licht OUT GPIO33 (A5), Versorgung GPIO25. In Schritt 1 übernehmen oder bewusst ändern, dann in `board_pins.h` eintragen und in `docs/wiring.md` 🟡 durch ✅ ersetzen.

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
