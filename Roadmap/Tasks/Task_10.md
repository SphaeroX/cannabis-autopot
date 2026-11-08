# Task_10: Gießzyklus und Luftpumpe

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_10.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die zentrale Regelung: Ist die Erde zu trocken und ist es dunkel, wird portioniert mit Softstart gegossen, danach gewartet und neu gemessen. Ist es hell, wird der Bedarf gemerkt. Dazu kommen die Hysterese, die harte Maximallaufzeit und der Duty-Cycle der Luftpumpe.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Tasks 08 und 09 archiviert.
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`, Watering cycle Schritte 3–6: Gießen in Portionen mit PWM-Softstart; trocken aber hell → `pending_water_ml` merken und in der nächsten Dunkelphase gießen; 10–20 min auf die Feuchtefront warten, neu messen; Hysterese gegen Flattern.
  - Air pump: konfigurierbarer Duty-Cycle (an/aus Minuten), standardmäßig nie dauerhaft an.
  - `firmware/lib/pump_safety/` aus Task 06 begrenzt jeden Pumpenlauf.

## Umfang

**Gehört dazu:**

- Logik-Komponente `firmware/lib/watering/`: Zustandsmaschine (Idle → Measure → Pumping → Waiting → Evaluate → Cooldown) mit injizierter Zeit.
- Interface `PumpDriver` (Leistung 0–100 %, Softstart-Rampe als Profil) und Fake.
- Portionsgröße in ml über Fördermenge ml/s in eine Laufzeit umrechnen; jeder Lauf läuft über `pump_safety`.
- Ergebnis von Evaluate als Ereignis: `moisture_rose` oder `no_rise` (die Reaktion auf `no_rise` folgt in Task 11).
- Logik-Komponente `firmware/lib/air_pump/`: Duty-Cycle an/aus.

**Gehört nicht dazu:**

- TankEmpty-Zustand, Fehlerreaktionen, Taster, Status-LED (Task 11).
- Echte PWM-Ansteuerung (Task 24).

## Umsetzungsschritte

1. Tests für "trocken + dunkel → eine Portion" schreiben, dann Zustandsmaschine minimal implementieren.
2. Tests für "trocken + hell → pending, Gießen in der nächsten Dunkelphase" schreiben, dann implementieren.
3. Tests für Hysterese und "nass → kein Gießen" schreiben, dann implementieren.
4. Tests für Wartezeit, Re-Messung und das Evaluate-Ereignis schreiben, dann implementieren.
5. Tests für Softstart-Rampe und Maximallaufzeit schreiben, dann implementieren.
6. Tests für den Luftpumpen-Duty-Cycle schreiben, dann `air_pump` implementieren.
7. `docs/control-loop.md` um Zustände und Übergänge ergänzen (z. B. als Tabelle).

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_watering/` und `firmware/test/test_air_pump/`:
  - Trocken und dunkel → genau eine Portion, danach Waiting.
  - Trocken und hell → kein Pumpen, `pending_water_ml` gesetzt; beim nächsten bestätigten Dunkel wird gegossen.
  - Werte innerhalb der Hysterese lösen nicht abwechselnd Gießen/Nicht-Gießen aus.
  - Nach der Wartezeit liefert Evaluate `moisture_rose` bzw. `no_rise` je nach Fake-Messung.
  - Kein Pumpenlauf überschreitet die harte Maximallaufzeit, auch bei großer Portion.
  - Die Leistung steigt beim Start rampenförmig.
  - Luftpumpe folgt an/aus-Minuten; mit Default-Config ist sie nie dauerhaft an.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.

## Offene Fragen / Annahmen

- Anzahl Portionen pro Zyklus und Portionsgröße: Annahme eine Portion pro Zyklus, Größe aus der Config. Mit dem Nutzer bestätigen.
- Rampenform (linear, Dauer) ist eine Annahme; die Feinjustierung erfolgt in Task 24.
- Aus Task 09: `LightGate::update(...)` liefert `watering_allowed` (dunkel bestätigt oder Failsafe-Fenster); nur dann pumpen, sonst `pending_water_ml` merken (`firmware/lib/light_gate/`).
- Aus Task 08: Messung per `measure_moisture(reader, moisture_settings(config))` aus `firmware/lib/moisture/`; Entscheidung in mV (`median_mv` gegen `moist_thr_mv` ± `moist_hyst_mv`), nur bei `SensorStatus::kOk`.
- Aus Task 07: Laufzeit = `portion_ml` / `pump_flow_mlmin`. Die harte Obergrenze ist 30 s (`kPumpRuntimeCeilingS`, Nutzerentscheidung); eine längere Portion wird in mehrere Läufe geteilt oder auf 30 s begrenzt (mit dem Nutzer klären). Default 50 ml ≈ 25 s.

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
