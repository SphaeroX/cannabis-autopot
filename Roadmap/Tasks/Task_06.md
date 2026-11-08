# Task_06: Firmware-Durchstich

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_06.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Ein lauffähiges ESP-IDF-Skeleton, das auf dem Board bootet, mit einer ersten echten Logik-Komponente samt grünem `native`-Test. Damit ist bewiesen, dass Toolchain, TDD-Schleife, Build und Flash zusammenpassen. Ab hier gilt außerdem: Die Pumpe ist beim Boot sicher AUS.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 01 archiviert (gemessene Board-Daten, DIP-Zuordnung). Die CAD-Tasks 02–05 sind für diesen Task inhaltlich nicht nötig, aber per Reihenfolge erledigt.
- **Relevantes Vorwissen:**
  - `docs/architecture.md`: "First implementation steps" Punkt 1 (CMake-Dateien, Plattformversion pinnen), Logik-Kern plus Adapter, `.env`-Hook per `extra_scripts`.
  - `firmware/platformio.ini` existiert mit den Envs `esp32dev` und `native`; `firmware/test/` ist leer.
  - `docs/testing.md` (Befehle, MinGW unter Windows), `docs/code-style.md`, `docs/conventions.md` (Namespace `autopot`, Pins in genau einem Header).
  - Boundaries in der Root-`AGENTS.md`: Pumpe AUS bei Boot und nach Fehlern, harte Maximallaufzeit, GPIO12 nie high beim Boot.

## Umfang

**Gehört dazu:**

- `firmware/CMakeLists.txt`, `firmware/src/CMakeLists.txt`, `firmware/src/main.cpp` mit `app_main` und Boot-Log.
- Erste Logik-Komponente `firmware/lib/pump_safety/`: Pumpe default AUS, angeforderte Laufzeit auf eine harte Maximallaufzeit begrenzen.
- Pin-Header (z. B. `firmware/src/board_pins.h`) mit den Werten aus Task 01 (M1 = GPIO27/13 Gießpumpe, M2 = GPIO4/2 Luftpumpe, ⚠ aus verwandtem Schaltplan; Zuordnung beim ersten Lauf bestätigen, z. B. GPIO13 = blaue Board-LED). Unbestätigtes ist im Kommentar als Annahme markiert und in `docs/hardware.md` gespiegelt.
- GPIO-Init beim Boot: Motortreiber-Pins definiert LOW.
- `extra_scripts`-Hook, der optionale `.env`-Werte als Build-Flags übergibt. Ohne `.env` baut die Firmware trotzdem.
- Plattformversion `espressif32` nach dem ersten erfolgreichen Build in `platformio.ini` pinnen.

**Gehört nicht dazu:**

- Messlogik, Config, NVS (Tasks 07–08).
- WLAN, BLE, REST (ab Task 14).
- Echte Pumpenansteuerung mit PWM (Task 24).

## Umsetzungsschritte

1. Test `firmware/test/test_pump_safety/test_main.cpp` schreiben und rot sehen (Red).
2. `pump_safety` minimal implementieren (Green), danach refaktorieren.
3. CMake-Dateien und `main.cpp` anlegen; `pio run -e esp32dev` bauen.
4. Pin-Header anlegen und die Motortreiber-Pins beim Boot auf LOW setzen.
5. `extra_scripts`-Hook schreiben: liest `.env`, falls vorhanden, und loggt keine Werte.
6. Flashen (`-t upload`) und das Boot-Log am Monitor prüfen.
7. Plattformversion pinnen. `docs/architecture.md` und `docs/hardware.md` (vorläufige Pins) aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Unity-Tests in `firmware/test/test_pump_safety/`:
  - Ausgangszustand ist AUS.
  - Angeforderte Laufzeit über dem Maximum wird auf das Maximum begrenzt.
  - Laufzeit 0 oder negativ führt zu AUS.
  - Nach Ablauf der Maximallaufzeit meldet die Logik AUS, auch ohne Stopp-Befehl (Zeit injiziert).

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Der Build gelingt mit und ohne `.env`; die Build-Ausgabe enthält keine Secret-Werte.
- Prüfprotokoll des Nutzers: Das Board bootet, das Log zeigt die Boot-Meldung, die Motortreiber-Ausgänge bleiben beim Boot und Reset ohne Spannung (Multimeter oder LED an M1/M2).
- `espressif32` ist in `platformio.ini` auf eine feste Version gepinnt.

## Offene Fragen / Annahmen

- Bleiben Pins aus Task 01 unbestätigt, nutzt der Header die Silkscreen-Werte und markiert sie als Annahme.
- Name des Pin-Headers: Annahme `board_pins.h`; final in `docs/conventions.md` festhalten.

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
