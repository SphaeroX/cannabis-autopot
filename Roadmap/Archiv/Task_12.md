# Task_12: Pflanzensimulator und PC-Sim

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_12.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Eine simulierte Pflanze als hardwarefreie Logik, gegen die die echte Regel-Logik laufen kann. Die Erde trocknet im Zeitraffer, Gießen macht sie feucht, der Tank leert sich, und Tag/Nacht sowie Sensorfehler lassen sich einschalten. Dazu kommt ein PC-Programm, das mehrere simulierte Tage in Sekunden durchspielt. Das ist die Grundlage für den Trockenlauf auf dem Board und in der App.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 11 archiviert (komplette Regel-Logik mit Interfaces).
- **Relevantes Vorwissen:**
  - Vom Nutzer gewünschte Sim-Regler: Zeitraffer, Tank leer, Tag/Nacht, Sensorfehler (siehe `Roadmap/README.md`).
  - Interfaces aus Tasks 08–11: `SensorReader`, `PumpDriver`, Licht-Eingang, Zeitquelle, `Notifier`.
  - Logik in `firmware/lib/` darf keine ESP-IDF-Header enthalten; Zeit wird injiziert.

## Umfang

**Gehört dazu:**

- Logik-Komponente `firmware/lib/plant_sim/`: Modell für Bodenfeuchte (Austrocknung pro Stunde, im Licht stärker), Gießwirkung mit Verzögerung (Feuchtefront), Tankvolumen sinkt beim Pumpen, Rücklauf-Anteil kehrt zurück, leerer Tank → kein Anstieg.
- Licht-Modell: Photoperiode (z. B. 18/6, konfigurierbar) plus manueller Override hell/dunkel/auto.
- Zeitraffer-Faktor über eine beschleunigte Zeitquelle; Fehlerinjektion (Feuchtesensor abgesteckt, Lichtsensor gesättigt oder offen).
- Sim-Adapter, die die Interfaces über das Modell bedienen.
- PC-Programm: eigenes PlatformIO-Env (Annahme `sim`, native, mit eigenem `main`), das Logik plus Modell laufen lässt und eine Zeitleiste bzw. CSV ausgibt.

**Gehört nicht dazu:**

- Sim-Modus auf dem Board (Task 13).
- Sim-Steuerung über REST oder App (Tasks 15, 18).
- REST-Server im PC-Programm (siehe offene Fragen).

## Umsetzungsschritte

1. Tests für das Austrocknungsmodell schreiben, dann implementieren.
2. Tests für Gießwirkung mit Verzögerung und Tankverbrauch schreiben, dann implementieren.
3. Tests für das Licht-Modell und den Override schreiben, dann implementieren.
4. Tests für den Zeitraffer und die Fehlerinjektion schreiben, dann implementieren.
5. Sim-Adapter schreiben und einen End-to-End-Test "mehrere Tage" (Regel-Logik + Modell) schreiben.
6. PC-Env und `main` für die PC-Sim anlegen; Ausgabe als Zeitleiste/CSV.
7. `docs/architecture.md` (Sim-Komponente, neues Env) und `docs/testing.md` (Befehl für die PC-Sim) aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_plant_sim/`:
  - Ohne Gießen steigt die simulierte Feuchte-mV monoton (wird trockener), im Licht schneller.
  - Nach einem Pumpenlauf sinkt die mV erst nach der Verzögerung.
  - Pumpen senkt das Tankvolumen, bei 0 bleibt die Feuchte unverändert.
  - Zeitraffer-Faktor 60 lässt 1 simulierte Stunde in 1 Minute vergehen.
  - Injizierte Fehler liefern die Werte, die die Fehlererkennung aus Tasks 08/09 auslösen.
  - End-to-End über 3 simulierte Tage: mindestens ein Gießvorgang, nur in Dunkelphasen; bei leerem Tank erfolgt TankEmpty mit genau einem Alarm-Ereignis.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Das PC-Programm läuft mit dem dokumentierten Befehl und gibt für 3 simulierte Tage eine Zeitleiste mit Gießvorgängen und TankEmpty aus.

## Offene Fragen / Annahmen

- Modellparameter (Austrocknungsrate, Verzögerung, Rücklauf-Anteil) sind plausible Schätzungen, keine Messungen. Sie werden als Config bzw. Konstanten benannt und in Task 23 ggf. mit echten Werten abgeglichen.
- Der Nutzer wünscht, dass die App auch ohne Board gegen die PC-Sim testen kann. Dafür braucht das PC-Programm einen HTTP-Server, also eine neue Abhängigkeit (z. B. eine Header-only-HTTP-Lib). Das wird in Task 15 beim Nutzer erfragt, nicht hier.
- Aus Tasks 10/11: Interfaces `SensorReader` (`moisture.h`), `PumpDriver` (`watering.h`), `Notifier` (`safety.h`); Komponenten `WateringController`, `LightGate`, `SafetySupervisor`, `AirPumpSchedule`.
- Ort des PC-`main` (Annahme `firmware/sim/`) und Env-Name werden hier festgelegt und in `docs/architecture.md` dokumentiert.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Annahmen: Modellparameter (Austrocknung 30/10 mV/h, 6 mV pro ml, 10 min Feuchtefront, 20 % Rücklauf, Tank 1600 ml, Licht 2200/50 mV, Photoperiode 18/6 ab 06:00, Start 20:00 mit trockener Erde 2100 mV) sind Schätzungen. PC-`main` in `firmware/sim/`, Env `sim`.
- 14 native Tests in `firmware/test/test_plant_sim/`, zuerst rot (Header fehlten), dann im ersten Lauf grün, darunter zwei 3-Tage-End-to-End-Läufe. Gesamt 124 Tests grün. Build (`esp32dev`, `sim`), Format, `pio check` sauber.
- PC-Sim-Ausgabe (Auszug, `pio run -e sim -t exec`): Tag 0 20:00 trocken aber hell → zurückgestellt; Tag 1 00:01 dunkel → 2 Portionen à 50 ml, jeweils "moisture rose"; Tag 1 20:00 Tank geleert; Tag 2 00:01 Pumpe läuft, 00:16 "NO RISE" → `ALARM TANK EMPTY RAISED`, danach "pump blocked". Summary: 3 Pumpenläufe, 96 ml, 1 Alarm.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `firmware/lib/plant_sim/` (`PlantModel`, `AcceleratedClock`, `SimSensorReader`, `SimLightSensor`, `SimPumpDriver`), `firmware/lib/runtime/` (`Runtime` verbindet Light-Gate, Controller, Supervisor, Luftpumpe), Interface `LightSensor` in `light_gate.h`, PC-Programm `firmware/sim/main.cpp` mit Env `sim` (Zeitleiste oder `--csv`, Optionen `--days`, `--empty-tank-h`). Abweichung: Die Laufzeit-Verdrahtung (`Runtime`) liegt schon hier als hardwarefreie Komponente, damit PC-Sim und Board dieselbe Schleife nutzen; Task 13 braucht in `src/` nur noch Adapter und den Takt.
- **Learnings & Stolpersteine:** LED-Blinken und Tasten-Entprellung müssen in Echtzeit laufen, nicht in Zeitraffer-Zeit; deshalb liefert `Runtime` nur den `SystemStatus` und erwartet einen bereits entprellten Tastendruck. `build_src_filter = -<*> +<../sim/>` funktioniert für ein eigenes Native-Programm neben `src/`. Wiederholte Routine-Ereignisse in der Zeitleiste nur bei Änderung oder alle 3 h ausgeben, sonst unlesbar.
- **Wichtige Entscheidungen und ihre Gründe:** Modell in `double` (Simulator, keine Regel-Logik). Wasser kommt in Minutenschritten an (Warteschlange mit 16 Plätzen, fester Speicher). Rücklauf geht sofort bei Ankunft zurück in den Tank (vereinfacht).
- **Auswirkungen auf Folge-Tasks:** Task 13: `Runtime` + `PlantModel` + Sim-Adapter auf dem Board verdrahten; Takt aus `esp_timer` über `AcceleratedClock`; LED/Taster in Echtzeit. Task 15/18: Sim-Regler (Zeitraffer, Tank, Licht, Fehler) entsprechen den `PlantModel`-Settern. Task 23: Modellparameter mit echten Messungen abgleichen.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_plant_sim`; PC-Sim: `../.venv/Scripts/pio.exe run -e sim -t exec`, Optionen über `.pio/build/sim/program.exe --days 5 --empty-tank-h -1 --csv`.
