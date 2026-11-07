# Task_21: Manuelles Gießen / Pumpentest

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_21.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Aus der App lässt sich gezielt gießen oder die Pumpe testen. Der Befehl respektiert TankEmpty und Sensorfehler und wird nur mit ausdrücklichem Override trotzdem ausgeführt. Jede Laufzeit bleibt durch die harte Maximallaufzeit begrenzt.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 18 archiviert (Tasks 19–20 per Reihenfolge).
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`, Alerts and app: Manuelles Gießen bzw. Pumpentest müssen TankEmpty und Sensorfehler respektieren; der Nutzer darf explizit übersteuern.
  - `docs/conventions.md`: Beispielpfad `/api/v1/pump-test`; `pump_safety` aus Task 06.
  - Offene Frage zur LAN-Authentifizierung aus Task 15.

## Umfang

**Gehört dazu:**

- Firmware-Logik: Anfrage `pump_ms` bzw. `water_ml` mit optionalem `override`; ablehnen bei TankEmpty oder Sensorfehler ohne Override; immer begrenzt; im Sim-Modus wirkt der Lauf auf das Modell.
- Endpunkt `POST /api/v1/pump-test` mit klaren Fehlercodes; `docs/api.md` und `tests/api/` ergänzen.
- App `lib/pump/`: Button mit Bestätigungsdialog; bei Ablehnung ein zweiter, deutlicher Override-Dialog.

**Gehört nicht dazu:**

- Echte Pumpe (Task 24); hier im Sim-Modus geprüft.

## Umsetzungsschritte

1. Firmware-Tests (Ablehnen, Override, Begrenzung) schreiben, dann implementieren.
2. Endpunkt und Fixtures ergänzen.
3. App-Widget-Tests für beide Dialoge schreiben, dann implementieren.
4. Im Trockenlauf testen: bei TankEmpty ablehnen, mit Override ausführen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Firmware `firmware/test/test_pump_command/`:
  - In TankEmpty ohne Override → Ablehnung mit Grund.
  - Mit Override → Ausführung, begrenzt auf die Maximallaufzeit.
  - Anfrage über dem Maximum wird begrenzt, nicht abgelehnt (oder umgekehrt – im Task festlegen und testen).
- App `app/test/pump/`:
  - Ohne Bestätigung wird nichts gesendet.
  - Ablehnung zeigt den Override-Dialog; erst die zweite Bestätigung sendet `override: true`.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Im Trockenlauf steigt die simulierte Feuchte nach einem manuellen Lauf; bei TankEmpty erscheint ohne Override eine Ablehnung.

## Offene Fragen / Annahmen

- LAN-Authentifizierung muss vor diesem Task entschieden sein (Pumpe steuerbar aus dem LAN).
- Begrenzen oder Ablehnen bei zu langer Anfrage: hier festlegen.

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
