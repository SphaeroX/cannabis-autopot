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

- Entscheidungen: Zu lange Anfragen werden **begrenzt, nicht abgelehnt** (`clamped: true`), harte Grenze 30 s. Keine LAN-Authentifizierung (Entscheidung des Besitzers). Ein manueller Lauf wird nicht ausgewertet (kein TankEmpty daraus) und blockiert mit `busy`, solange die Pumpe läuft oder eine Auswertung aussteht.
- Tests liegen in `firmware/test/test_runtime/` (6 Tests manueller Lauf), `test_api/` (3, Fixtures `tests/api/pump_test_*.json`) und `test_watering/` (`pumped_ml`), statt in einem eigenen `test_pump_command/` (die Logik gehört zu Runtime/Watering). Gesamt 219 Firmware-Tests grün. App: `test/pump/water_now_test.dart` (7), Client-Tests (4), `test/home/home_shell_test.dart` (1); gesamt 92 App-Tests grün.
- **Am Board (Sim, 2026-11-08):** `{"water_ml":50}` → 200, 25 000 ms; `{"pump_ms":120000}` → 200, 30 000 ms, `clamped`; zweiter Aufruf während des Laufs → 409 `busy`; ungültig → 400. TankEmpty erzwungen → 409 `blocked/tank_empty`, mit `override` → 200. Trockenlauf: Feuchte 2301 → 2017 mV nach dem Einsickern, Tank −51 ml. `dart run tool/smoke_api.dart` prüft den Client live.
- Gefundene Fehler: Verlauf buchte bei begrenztem Lauf die angefragte statt der gepumpten Menge (jetzt `pumped_ml(run_ms, flow)` mit Test). Im Dialog wurde der TextEditingController während der Schließanimation entsorgt (vom Widget-Test gefunden, eigener Dialog-State).
- `pio check`: der eine HIGH-Befund ist das `#error` im verwalteten `network_provisioning`-Header (cppcheck kennt sdkconfig nicht), seit Task 15 bekannt, kein neuer Defekt.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** Firmware: `WateringController::start_manual`/`busy`, `Runtime::request_manual` (Sperre, Override, Begrenzung), `pumped_ml`, `parse_pump_test_json`/`write_pump_test_response`, Endpunkt `POST /api/v1/pump-test` über Queue-Paar zum Control-Task, Verlaufsbuchung. App: `ApiClient.pumpTest`, `PumpTestResult`, `lib/pump/water_now_card.dart` (Mengen-Dialog mit `portion_ml`, roter Override-Dialog), standardmäßig auf dem Status-Tab. Abweichung: Tests nicht in `test_pump_command/`, sondern bei den betroffenen Komponenten.
- **Learnings & Stolpersteine:** WinError 4551 kann eine Suite dauerhaft blockieren; dann hilft nur `.pio/build/native` löschen (in `docs/testing.md`). Endlos-Spinner hinter einem Dialog lässt `pumpAndSettle` hängen: Busy-Zustand vor dem zweiten Dialog zurücksetzen. Nach einem Refill per Taster startet der Regler sofort einen Lauf, das Board meldet dann eine Weile `busy`.
- **Wichtige Entscheidungen und ihre Gründe:** Begrenzen statt Ablehnen, damit eine zu große Menge trotzdem gießt und die App den Hinweis zeigt. Der Override gilt nur für den einen Lauf; er hält die Pumpe auch bei aktiver Sperre bis zur Maximallaufzeit an.
- **Auswirkungen auf Folge-Tasks:** Task 22 (OTA): ebenfalls ohne Auth; gleiches Queue-/Fehlermuster nutzen. Task 24: die echte Pumpe muss denselben `PumpDriver` bedienen; manuelle Läufe dort mit Messbecher prüfen (Fördermenge `pump_flow_mlmin`). Task 25: Override-Dialog im Echtbetrieb einmal bewusst testen.
- **Hinweise zu Tests und Befehlen:** Firmware: `../.venv/Scripts/pio.exe test -e native -f test_runtime -f test_api -f test_watering`. Board: `curl -X POST http://autopot.local/api/v1/pump-test -d '{"water_ml":50}'`. App: `flutter test test/pump test/api`, `dart run tool/smoke_api.dart <host>`.
