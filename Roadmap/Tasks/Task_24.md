# Task_24: Echte Pumpen

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_24.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die Peristaltikpumpe (Stecker M2, GPIO27) und die Luftpumpe (Stecker M1, GPIO4), beide nur vorwärts mit DIP 1/3 ON und DIP 2/4 OFF (Task 06), laufen sicher am echten Board: PWM mit Softstart, verifizierte DIP-Zuordnung, kein Zucken beim Boot, kein Brownout beim 3-A-Anlauf. Die Fördermenge ist gemessen. Danach ist der Modus `real` vollständig.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 23 archiviert.
- **Relevantes Vorwissen:**
  - `docs/research/esp-do-board.md`: ⚠ Treiber-IC, Strombelastbarkeit, Versorgungsschiene, DIP-Zuordnung GPIO 2/4/13/27; Erkenntnisse aus Task 01 im Archiv.
  - `docs/hardware.md`: Zuordnung Pumpe/Stecker und DIP-Stellung laut Task 06; GPIO2 ist Strapping-Pin; nie GPIO12 high beim Boot.
  - `docs/research/pumps.md`: 5 V, 3 A Anlauf.
  - `pump_safety` (Task 06), Softstart-Profil (Task 10), `air_pump` (Task 10).
  - Neue Hardware (z. B. MOSFET-Modul) nur nach Rückfrage.

## Umfang

**Gehört dazu:**

- LEDC-PWM-Adapter für die Gießpumpe mit Softstart-Rampe und für die Luftpumpe in `firmware/src/`.
- Prüfung beim Boot: Kein Zucken der Pumpe (GPIO2), Ausgänge LOW vor der LEDC-Initialisierung.
- Brownout-Verhalten bei wiederholtem Anlauf prüfen; bei Problemen MOSFET-Lösung mit dem Nutzer entscheiden.
- Fördermenge in ml/s messen und als Default übernehmen.
- Modus `real` mit echten Sensoren und Pumpen freigeben; maximale Laufzeit auf dem Board prüfen.

**Gehört nicht dazu:**

- Endmontage im gedruckten Topf (Task 25).

## Umsetzungsschritte

1. Aus Task 13 nachholen: Spannung an M1/M2 im Sim-Modus mit dem Multimeter (≈ 0 V). Prüfen, ob die Pumpe beim Boot/Reset kurz vorwärts zuckt (Nutzer akzeptiert einen kleinen Ruckler, Task 06). Pins sind seit Task 06 gesetzt; ⚠-Punkte in `docs/research/esp-do-board.md` auflösen.
2. On-Target-Test für einen kurzen Pumpenlauf schreiben (startet, stoppt spätestens nach der Maximallaufzeit), dann den PWM-Adapter implementieren.
3. Rampe am echten Motor justieren; das Profil bleibt in der Config.
4. 20 Starts hintereinander ohne Reset durchführen (Brownout-Test) und protokollieren.
5. Boot und Reset mit angeschlossener Pumpe 10-mal prüfen: kein Zucken.
6. Fördermenge messen (z. B. 60 s in einen Messbecher) und als Default übernehmen.
7. Luftpumpe mit Duty-Cycle prüfen.
8. Modus `real` freischalten; `docs/control-loop.md`, `docs/hardware.md` und `docs/project-brief.md` (Board-Verifikation, Pin-Map) aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- On-Target: `../.venv/Scripts/pio.exe test -e esp32dev -f test_pump_board`:
  - Ein angeforderter Lauf startet und endet spätestens nach der Maximallaufzeit.
  - Nach einem Fehlerzustand bleibt die Pumpe aus.
- Native: Alle bisherigen Tests bleiben grün; neue Logik (z. B. Fördermengen-Umrechnung) mit Tests.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll: 20 Pumpenstarts ohne Reset oder Brownout; 10 Boots ohne Zucken; gemessene Fördermenge mit Methode in `docs/hardware.md`.
- In `docs/research/esp-do-board.md` gibt es keine ⚠ mehr zu Treiber, Strom und DIP-Zuordnung (gemessen oder durch Ersatzlösung erledigt).
- In `docs/project-brief.md` sind "Board verification" und "Final pin map" erledigt.

## Offene Fragen / Annahmen

- Schafft der Treiber den Anlauf nicht, braucht es ein MOSFET-Modul (neue Hardware, Rückfrage). Dann ändern sich Pins und eventuell Task 05 (Gehäuseplatz).
- Messmittel für den Anlaufstrom: Annahme Beobachtung von Brownout/Reset statt direkter Strommessung, falls keine Stromzange vorhanden ist.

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
