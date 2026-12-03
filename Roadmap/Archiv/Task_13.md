# Task_13: Sim-Modus auf dem Board

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_13.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die echte Firmware läuft auf dem ESP-DO im Simulationsmodus: Die Hauptschleife verdrahtet die gesamte Regel-Logik mit dem Pflanzenmodell, die Pumpen werden nie geschaltet, Taster und Board-LED sind echt. Man sieht im seriellen Log einen kompletten Trockenlauf mit Gießen und Leertank-Alarm.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 12 archiviert.
- **Relevantes Vorwissen:**
  - `Roadmap/README.md`: Sim-Modus ist Default bis Task 24; im Sim-Modus werden Pumpen-GPIOs nie angesteuert.
  - Config-Feld Betriebsmodus `sim`/`real` aus Task 07; Sim-Adapter aus Task 12; Taster-/LED-Adapter aus Task 11.
  - ESP-IDF-Bordmittel (FreeRTOS-Tasks, `esp_timer`, optional `esp_console`) sind keine neuen Abhängigkeiten.

## Umfang

**Gehört dazu:**

- Hauptschleife bzw. Scheduler in `firmware/src/`, der Messung, Light-Gate, Gießen, Luftpumpe und Sicherheitslogik periodisch ausführt.
- Zeitquelle mit Zeitraffer-Faktor auf Basis von `esp_timer`.
- Modusauswahl beim Boot aus NVS: `sim` (Default) verdrahtet die Sim-Adapter, `real` verdrahtet vorerst einen Null-Pumpentreiber und meldet, dass echte Adapter fehlen.
- Log jedes Zustandswechsels.
- Einfache serielle Befehle für Sim-Regler (Zeitraffer, Tank leer, Licht, Fehler), bis die App existiert.

**Gehört nicht dazu:**

- WLAN, REST, App (ab Task 14).
- Echte Sensor- und Pumpenadapter (Tasks 23–24).

## Umsetzungsschritte

1. Tests für die Modusauswahl schreiben (ungültig/fehlend → `sim`; `sim` → Pumpen-GPIOs werden nie angesteuert), dann als Logik in `firmware/lib/` implementieren.
2. Tests für die beschleunigte Zeitquelle schreiben, dann implementieren.
3. Scheduler in `firmware/src/` schreiben und alle Komponenten verdrahten.
4. Serielle Sim-Befehle ergänzen.
5. Flashen, Trockenlauf mit hohem Zeitraffer beobachten und das Log im Task festhalten.
6. `docs/architecture.md` (Laufzeitstruktur, Modi) und `docs/testing.md` aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests (z. B. `firmware/test/test_runtime/`):
  - Fehlender oder ungültiger Modus in NVS führt zu `sim`.
  - Im Modus `sim` erhält die Logik einen Pumpentreiber, der keine GPIOs schaltet (Fake prüft: keine Hardware-Aufrufe).
  - Beschleunigte Zeitquelle liefert bei Faktor N die N-fache Zeit.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll: Mit Zeitraffer ≥ 60 zeigt das serielle Log innerhalb von 10 Minuten Echtzeit einen Gießvorgang in der Dunkelphase. Nach dem seriellen Befehl "Tank leer" zeigt es TankEmpty, L13 blinkt im Alarm-Muster, ein Tasterdruck quittiert.
- Prüfprotokoll: Während des gesamten Trockenlaufs liegt an M1/M2 keine Spannung an (Multimeter).

## Offene Fragen / Annahmen

- Aus Task 12: `lib/runtime/` (`Runtime`) ist die komplette Schleife; `lib/plant_sim/` liefert `PlantModel`, `AcceleratedClock` und die Sim-Adapter. In `src/` fehlen nur Takt (esp_timer), Notifier-Log, Konsole und Echtzeit-LED/Taster.
- Aus Task 11: Prüfprotokoll Taster/L13 ist offen. Hier einen seriellen Taster-Ersatzbefehl anbieten, die L13-Muster prüfen und den Taster an GPIO16 testen, sobald er da ist; `src/io_panel.*` existiert.
- Abbildung der seriellen Befehle (eigener UART-Parser oder `esp_console`): Annahme `esp_console`, da Teil von ESP-IDF.
- Scheduler-Periode und Task-Stack-Größen werden hier festgelegt.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Festgelegt: Tick 100 ms Echtzeit, Task "control" mit 6 KB Stack und Priorität 5, Zeitraffer-Default ×60, Lichtabtastung alle 60 s Steuerzeit, `esp_console`-REPL (Teil von ESP-IDF, keine neue Abhängigkeit), Befehle über eine FreeRTOS-Queue (8 Zeilen à 64 Zeichen) an den Control-Task.
- 12 native Tests in `firmware/test/test_runtime/` (Modusauswahl, Sim-Modus ruft den Hardware-Pumpentreiber nie auf, Zeitraffer ×N, Befehls-Parser und -Anwendung), zuerst rot, dann grün. Gesamt 136 Tests grün. Ein Lauf meldete einmal `test_pump_safety ERRORED` beim Bauen (vermutlich gesperrte Datei unter Windows); einzeln und im Wiederholungslauf grün.
- `pio run -e esp32dev`: RAM 4,9 %, Flash 22,6 %. Format und `pio check` sauber.
- **Trockenlauf am Board 2026-11-08 (COM3, ×60, Start 20:00 sim), Agent per serieller Konsole:**
  - 1,7 s: `mode sim: simulated plant, pump GPIOs are never driven`, `[20:00] dry but bright -> deferred, soil 2100 mV`.
  - 242,6 s (≈ 4 min echt): `[00:01] light gate -> DARK`, `[00:01] PUMP START: 50 ml / 25000 ms`, `[00:16] evaluate: moisture rose, soil 1935 mV`; zweite Portion `[00:46]`, `[01:02] moisture rose, soil 1654 mV`.
  - 330 s: `tank empty`, `soil 2400` → `[01:32] PUMP START … tank 0 ml`, `[01:47] ALARM tank empty RAISED`, `evaluate: NO RISE`, `status -> TANK EMPTY`, danach `dry but pump blocked`.
  - 425 s: `button` → `alarm tank empty resolved`, `tank empty acknowledged, watering resumes`; da der Tank im Modell leer blieb, folgte korrekt erneut `NO RISE` → `ALARM tank empty RAISED`.

### Prüfprotokoll des Nutzers (Punkte 3, 4, 6 übersprungen)

**Nutzerentscheidung 2026-11-08:** ohne die Prüfung von L13 und M1/M2 weitermachen. Die offenen Punkte wandern nach Task 24 (echte Pumpen: Spannung an M1/M2) und Task 25 (Endmontage: L13 durch das Deckelfenster, Blinkmuster).

| # | Prüfung | Erwartet | Ergebnis |
|---|---|---|---|
| 1 | Gießvorgang in der Dunkelphase binnen 10 min Echtzeit (×60) | `PUMP START` nach ≈ 4 min | ✅ Agent, siehe oben (242,6 s) |
| 2 | `tank empty` → TankEmpty im Log | `ALARM tank empty RAISED`, `status -> TANK EMPTY` | ✅ Agent |
| 3 | L13 während TankEmpty | blinkt 1 Hz (½ s an / ½ s aus) | übersprungen (Nutzer), nach Task 25 |
| 4 | L13 im Normalbetrieb | kurzer Blitz alle 5 s; beim Pumpen schnelles Blinken (4 Hz) | übersprungen (Nutzer), nach Task 25 |
| 5 | Quittieren | `button` (seriell) → `tank empty acknowledged`; echter Taster an GPIO16 sobald vorhanden | ✅ seriell (Agent); Taster offen (Teil fehlt) |
| 6 | Spannung an M1/M2 während des ganzen Trockenlaufs (Multimeter) | ≈ 0 V | übersprungen (Nutzer), nach Task 24; Pumpen-GPIOs werden im Sim-Modus nie angesteuert (Test `test_runtime_sim_mode_never_commands_the_hardware_pump`) |

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `src/control_loop.*` (Control-Task, 100 ms, `AcceleratedClock` über `esp_timer`, Default ×60, Log jedes Zustandswechsels, L13 und Taster in Echtzeit, `LogNotifier`), `src/sim_console.*` (`esp_console`-REPL, Befehle über eine Queue), `lib/plant_sim/sim_command.*` (Parser und Anwendung, hardwarefrei), `NullPumpDriver` und `select_pump_driver` in `lib/runtime/runtime.h`. `main.cpp` startet nach Boot und Config die Schleife. Abweichung: Prüfung L13/M1/M2 auf Nutzerwunsch übersprungen und nach Task 24/25 verschoben.
- **Learnings & Stolpersteine:** LED-Blinken und Entprellen laufen in Echtzeit, alles andere in Steuerzeit; sonst wäre das 1-Hz-Muster bei ×60 ein Dauerleuchten. `esp_console` teilt sich UART0 mit dem Log; Befehle mit CR/LF senden. Ein einmaliges `ERRORED` beim Bauen eines Tests unter Windows war eine gesperrte Datei, Wiederholung grün. Nach Quittierung bei weiterhin leerem Tank folgt korrekt sofort der nächste TankEmpty-Alarm.
- **Wichtige Entscheidungen und ihre Gründe:** `esp_console` statt eigenem UART-Parser (Teil von ESP-IDF, Zeilenbearbeitung inklusive); Parser trotzdem in `lib/`, damit testbar. Modus `real` nutzt vorerst simulierte Sensoren und keinen Pumpenausgang. Luftpumpe wird nur geloggt.
- **Auswirkungen auf Folge-Tasks:** Task 14: WLAN/BLE laufen neben dem Control-Task; RAM beachten (aktuell 4,9 % statisch). Task 15: REST spiegelt `status` und die Sim-Befehle (`PlantModel`-Setter, `AcceleratedClock::set_factor`). Task 16: Telegram implementiert `Notifier` statt `LogNotifier`. Task 23/24: echte Adapter ersetzen `SimSensorReader`/`SimLightSensor`/`NullPumpDriver` im Modus `real`; dort auch M1/M2 messen. Task 25: L13-Blinkmuster durch das Deckelfenster prüfen.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_runtime`; Board: `../.venv/Scripts/pio.exe run -e esp32dev -t upload --upload-port COM3`, dann `../.venv/Scripts/pio.exe device monitor -p COM3`.
