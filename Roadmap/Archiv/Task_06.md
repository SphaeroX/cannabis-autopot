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

- **2026-11-08, Start auf Nutzerwunsch** zunächst parallel zum noch laufenden Task 05; Task 05 wurde am selben Tag archiviert, damit regulär der nächste Task.
- **Stand Agent (erledigt, belegt):**
  - `pump_safety` per TDD: 10 native Tests, zuerst rot (Header fehlte), dann grün.
  - Skeleton: `firmware/CMakeLists.txt`, `firmware/src/CMakeLists.txt`, `firmware/src/main.cpp` (Boot-Log mit Version, IDF-Version, Reset-Grund; Motortreiber-Pins zuerst LOW), `firmware/src/board_pins.h`.
  - `.env`-Hook `firmware/scripts/load_env.py`: Build ohne `.env`, mit leerer `.env` und mit Dummy-Werten erfolgreich; normale Build-Ausgabe enthält keinen Wert (grep auf die Dummy-Werte: 0 Treffer). Per `pio run -v` geprüft, dass `AUTOPOT_WIFI_SSID` in `main.cpp` ankommt.
  - `pio run -e esp32dev` baut (Flash 14,3 %), `clang-format --dry-run --Werror` sauber, `pio check -e esp32dev` ohne Defekte (prüft `src/` und `lib/`).
  - Plattform gepinnt: `platformio/espressif32 @ 8.0.0` (ESP-IDF 6.1.0).
- **Stolperstein Python 3.15:** Der erste ESP32-Build scheiterte, weil `.venv` auf Python 3.15 lief und ESP-IDFs `pydantic-core` das nicht unterstützt. `.venv` neu aus PlatformIOs Python 3.11 erzeugt, `~/.platformio/penv/.espidf-6.1.0` gelöscht. Steht in `docs/architecture.md`.
- **Stolperstein cppcheck:** cppcheck 2.11 bricht an den GCC-15-Headern ab; `check_skip_packages = yes` plus `check_src_filters = +<src/> +<lib/>`.

- **Erster Flash (2026-11-08):** CH340-Treiber (WCH CH341SER 4.0) vom Nutzer installiert, Board auf COM3. Boot-Log ok. Neue Board-Fakten: 8 MB Flash (Firmware nutzt vorerst 4 MB), Chip v3.1; siehe `docs/research/esp-do-board.md`.

### Prüfprotokoll des Nutzers (abgeschlossen 2026-11-08)

Board per USB-C anschließen, alle 4 DIP-Schalter ("Motor conduction selector") auf ON, an M1/M2 noch keine Pumpe. Aufdruck: GPIO27/13 = Stecker M2, GPIO4/2 = Stecker M1.

```bash
cd firmware && ../.venv/Scripts/pio.exe run -e esp32dev -t upload -t monitor
```

| # | Prüfung | Erwartet | Ergebnis |
|---|---|---|---|
| 1 | Flash gelingt | `Hard resetting via RTS pin...` | ✅ 2026-11-08, Agent: COM3, Hash verifiziert |
| 2 | Boot-Log | `cannabis-autopot … booting, reset reason: power-on`, `pumps OFF: watering pump M2 (GPIO27/13) and air pump M1 (GPIO4/2) driven LOW`, `bench defaults: wifi=absent telegram=absent` | ✅ Agent: alle drei Zeilen wie erwartet (IDF 6.1.0, Chip v3.1) |
| 3 | Spannung M1 und M2 im Betrieb (Multimeter DC an den 2-Pin-Steckern) | ≈ 0 V | ✅ Nutzer: 0 V (nur USB, ohne Netzteil). Mit Netzteil folgt die Prüfung mit echter Pumpe in Task 24. |
| 4 | Spannung M1/M2 während Reset-Taster gedrückt und beim Loslassen (Zucken?) | ≈ 0 V, kein Ausschlag | ✅ gelöst: blaue LED (GPIO13) blitzt nach dem Loslassen → Boot-Puls über IN2 an M2. Behoben durch DIP 2/4 OFF und nur Vorwärts-Ansteuerung (Nutzerentscheidung); ein kleiner Vorwärts-Ruckler ist akzeptiert, Prüfung mit Pumpe in Task 24. |
| 5 | Nach Reset: Reset-Grund im Log | `power-on` (klassischer ESP32 meldet EN-Reset als Power-On) | ✅ Agent: Reset per RTS → `power-on` |
| 6 | Blaue Board-LED | aus nach dem Boot (GPIO13 LOW). Leuchtet sie trotzdem, hängt sie nicht an GPIO13 oder ist active-low: notieren | ✅ Nutzer: aus im Betrieb und bei gedrücktem Reset; leuchtet kurz nach dem Loslassen (Boot, siehe Befund). |
| 7 | Optional Pin-Zuordnung: LED + 1 kΩ an M1, testweise GPIO27 HIGH (eigener Bench-Build, nicht committen) | LED an M1 leuchtet | entfällt (Zuordnung vom Aufdruck bestätigt) |

### Befund Reset / Boot-Puls (gelöst)

Stand: **alle 4 DIP-Schalter ON** (Nutzer). Laut Aufdruck auf dem Board: DIP 1 = GPIO27, DIP 2 = GPIO13 → Stecker **M2**; DIP 3 = GPIO4, DIP 4 = GPIO2 → Stecker **M1**. Das ist umgekehrt zur bisherigen Annahme; Firmware-Log, `board_pins.h` und Docs sind angepasst (Gießpumpe vorläufig an M2 = GPIO27/13).

Korrigierte Beobachtung (Nutzer): Die blaue LED (GPIO13) ist im Betrieb und bei gedrücktem Reset **aus** und leuchtet **kurz nach dem Loslassen** auf. GPIO13 geht also während ROM-Bootloader/Second-Stage-Bootloader auf HIGH, bevor `app_main` ihn auf LOW setzt (≈ 270 ms nach Reset). Mit DIP 2 ON sieht der Treiber an M2 in dieser Zeit IN2 = HIGH → **kurzer Rückwärtspuls an M2 beim Booten** (Annahme, noch nicht gemessen). Ein Multimeter erfasst so kurze Pulse kaum.

Gemessen bisher nur über USB ohne Netzteil (VM ohne Versorgung): gedrückt 0,7 V, losgelassen 0,1 V; welcher Stecker, ist nicht notiert.

**Entscheidung des Nutzers (2026-11-08):** kein weiterer Messaufwand, Lösung 1 umgesetzt: DIP 2 und 4 OFF (vom Nutzer umgestellt), Firmware nutzt nur GPIO27 (M2, Gießpumpe) und GPIO4 (M1, Luftpumpe), GPIO13 nur noch als Board-LED (LOW). Neu geflasht, Log: `pumps OFF: watering pump M2 (GPIO27) and air pump M1 (GPIO4) driven LOW`. Hinweis für die spätere Anleitung steht in Task 25 und im Root-`README.md` ("Board setup").

**Ursprünglich geplante Messung (nicht mehr nötig):**
- Pulsanzeige statt Multimeter: zwei LEDs antiparallel mit 1 kΩ in Reihe an den Stecker (zeigt beide Richtungen). Alternativ die 5-V-Pumpe selbst, wenn sie unbefestigt ist.
- a) M2 (GPIO27/13), alle DIP ON: Reset drücken, loslassen → blitzt eine LED?
- b) M1 (GPIO4/2), alle DIP ON: dasselbe.
- c) M2 mit DIP 2 (GPIO13) OFF: dasselbe.

**Mögliche Lösungen je nach Ergebnis:**
1. Ein Treibereingang pro Pumpe genügt (beide Pumpen laufen nur vorwärts): DIP 2 (GPIO13) und DIP 4 (GPIO2) OFF, der Treiber hält offene Eingänge über interne Pull-downs LOW (DRV8833-Datenblatt; AT8833 ⚠). Verifizieren mit Messung c.
2. Zeigt M1 keinen Puls und M2 schon, die Gießpumpe an M1 hängen. 
3. GPIO13 schon im Bootloader per Bootloader-Hook auf LOW ziehen (verkürzt den Puls nur, die ROM-Phase bleibt).

## Abschluss-Checkliste## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** ESP-IDF-Skeleton (`firmware/CMakeLists.txt`, `src/CMakeLists.txt`, `src/main.cpp`), Logik-Komponente `lib/pump_safety/` (Default AUS, Laufzeit auf Maximum begrenzt, Selbstabschaltung nach Ablauf; 10 native Tests), Pin-Header `src/board_pins.h`, `.env`-Hook `scripts/load_env.py` (Defines `AUTOPOT_<NAME>`), Plattform gepinnt auf `platformio/espressif32 @ 8.0.0` (ESP-IDF 6.1.0). Abweichung: Statt zwei Treibereingängen pro Pumpe nur noch einer (vorwärts), DIP 2/4 OFF. `pump_safety` ist noch nicht in `main.cpp` verdrahtet (es gibt noch keinen Pumpenlauf); die maximale Laufzeit kommt aus der Config (Task 07).
- **Learnings & Stolpersteine:** (1) `.venv` muss Python ≤ 3.14 sein, sonst scheitert ESP-IDFs Python-Env (`pydantic-core`); `.venv` wurde aus `~/.platformio/python3` (3.11) neu erzeugt. (2) cppcheck 2.11 kann die GCC-15-Header nicht parsen: `check_skip_packages = yes`, `check_src_filters = +<src/> +<lib/>`. (3) Board-Aufdruck: GPIO27/13 = Stecker **M2**, GPIO4/2 = Stecker **M1** (umgekehrt zur alten Annahme). (4) GPIO13 (blaue LED) hat nach Reset einen Pull-up und ist während des Bootens HIGH, bevor `app_main` läuft. (5) Board hat 8 MB Flash (Build nutzt 4 MB), USB-UART CH340 (WCH-Treiber nötig, COM3). (6) EN-Reset meldet `power-on`. (7) `pio run -v` zeigt `.env`-Werte in der Kommandozeile.
- **Wichtige Entscheidungen und ihre Gründe:** Pumpen nur vorwärts mit DIP 1/3 ON, 2/4 OFF: hält den Boot-Pull-up von GPIO13 und den Strapping-Pin GPIO2 vom Treiber fern; die offenen IN2 hält der Treiber per internem Pull-down LOW. Kleiner Vorwärts-Ruckler beim Boot vom Nutzer akzeptiert. `sdkconfig.esp32dev` wird versioniert.
- **Auswirkungen auf Folge-Tasks:** Task 07: Maximallaufzeit der Pumpe beim Nutzer erfragen und an `PumpSafety` übergeben. Task 11: Taster/LEDs dürfen GPIO13 (Board-LED) und GPIO2/12 nicht nutzen; freie Pins aus `docs/research/esp-do-board.md`. Task 20/22: Flash auf 8 MB stellen und eigene Partitionstabelle. Task 24: PWM nur auf IN1 (GPIO27 bzw. GPIO4), Boot-Ruckler mit echter Pumpe prüfen. Task 25: "Board setup" (Treiber, DIP-Stellung, Stecker) in die Anleitung.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native` (≈ 2 s), `run -e esp32dev` (erster Build ≈ 7 min inkl. Download, danach Sekunden), `run -e esp32dev -t upload --upload-port COM3`. Boot-Log ohne Monitor lesen: pyserial aus `.venv`, RTS kurz HIGH = Reset (DTR LOW lassen, sonst Download-Modus).
