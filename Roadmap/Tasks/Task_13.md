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
