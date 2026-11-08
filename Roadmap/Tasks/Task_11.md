# Task_11: Leertank, Fehlerreaktionen, Taster, Status-LED

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_11.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die Sicherheitsseite der Regelung: Steigt die Feuchte nach dem Gießen nicht, wird der Tank als leer erkannt, die Pumpe gesperrt und ein Alarm ausgelöst. Sensorfehler sperren ebenfalls. Der Refill-Taster oder ein späterer klarer Feuchteanstieg heben die Sperre auf, und die Board-LED L13 zeigt den Zustand per Blinkmuster.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 10 archiviert (Evaluate-Ereignis `no_rise`).
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`: TankEmpty-Zustand, "Leaving TankEmpty" (Taster quittiert; klarer Anstieg in späterem Zyklus zählt als aufgefüllt), Fehlertabelle.
  - `docs/hardware.md`: einzige Status-LED ist die blaue Board-LED **L13 an GPIO13** (per Blink-Test bestätigt, sichtbar durch ein Fenster im Deckel); Refill-Taster im Deckel. Keine externen LEDs (Nutzerentscheidung 2026-11-08).
  - Interface `Notifier` für Alarm-Ereignisse; der Versand folgt in Task 16.

## Umfang

**Gehört dazu:**

- TankEmpty-Zustand in `firmware/lib/watering/` (oder eigene Komponente `firmware/lib/safety/`), Pumpensperre, Ausstieg per Taster oder Anstieg.
- Reaktion auf Sensorfehler (Feuchte, Licht) aus Tasks 08/09: Pumpe sperren bzw. Failsafe, Alarm-Ereignis.
- Taster-Entprellung als Logik, LED-Muster als reine Ausgabe-Logik (ein Blinkmuster je Zustand für die eine LED, z. B. Normalbetrieb = kurzer Blitz alle paar Sekunden, TankEmpty/Fehler = schnelles Blinken; Muster mit dem Nutzer abstimmen).
- Interface `Notifier` (Ereignis auslösen/aufgehoben) und Fake; Ereignisse feuern einmal pro Eintritt, nicht bei jeder Messung.
- Adapter in `firmware/src/` für Taster-GPIO und die Board-LED (GPIO13, `kOnboardLed`) (echte Hardware, auch im Sim-Modus aktiv).

**Gehört nicht dazu:**

- Telegram-Versand (Task 16), Anzeige in der App (Task 18).
- Manuelles Override (Task 21).

## Umsetzungsschritte

1. Tests für `no_rise` → TankEmpty und Pumpensperre schreiben, dann implementieren.
2. Tests für den Ausstieg per Tasterquittung und per klarem Anstieg schreiben, dann implementieren.
3. Tests für Sensorfehler → Sperre und Alarm schreiben, dann implementieren.
4. Tests für Taster-Entprellung und LED-Muster schreiben, dann implementieren.
5. Tests für "Alarm einmal pro Eintritt, Aufhebung meldet resolved" schreiben, dann implementieren.
6. Taster- und LED-Adapter in `firmware/src/` schreiben (Pins aus dem Pin-Header).
7. Auf dem Board prüfen: Tasterdruck wird geloggt, L13 zeigt die Testmuster.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_watering/` (bzw. `test_safety/`):
  - `no_rise` → TankEmpty, danach startet kein Pumpenlauf mehr.
  - Tasterquittung in TankEmpty → zurück zum normalen Zyklus.
  - Klarer Feuchteanstieg (über Schwelle) in TankEmpty → gilt als aufgefüllt.
  - Feuchtesensorfehler → Pumpe gesperrt, Alarm-Ereignis.
  - Prellen unter der Entprellzeit erzeugt keinen Tastendruck.
  - Das Muster für TankEmpty unterscheidet sich klar vom Normalbetrieb (eine LED).
  - Ein anhaltender Zustand löst den Notifier genau einmal aus.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll des Nutzers: Tasterdruck erscheint im Log, L13 blinkt in jedem Zustand im vorgesehenen Muster.

## Offene Fragen / Annahmen

- "Klarer Anstieg" braucht eine Schwelle. Annahme: mindestens das Doppelte der Hysterese, als Config-Feld.
- Langes Drücken des Tasters für einen Reset des Provisionings wird ggf. in Task 14 ergänzt.
- Aus Task 10: `WateringController` meldet `kNoRise` (→ TankEmpty) und hat den Eingang `pump_allowed` (false sperrt sofort, auch mitten im Lauf); `measure_now()` erzwingt eine Messung.
- Aus Task 09: `LightGateOutput.fault` (`kNoDayNightChange`, `kSaturated`) löst den Alarm aus; bei dauerhaft dunklem Sensor bleibt Gießen erlaubt, der Alarm kommt trotzdem.
- Aus Task 08: `MoistureReading.status` liefert `kTooLow`, `kTooHigh` oder `kReadError` als Sensorfehler (`firmware/lib/moisture/`).
- Aus Task 06: GPIO13 ist die blaue Board-LED (beim Boot HIGH), GPIO2/12 sind Strapping-Pins, GPIO27/4 sind die Pumpen. GPIO13 ist jetzt die Status-LED (DIP 2 bleibt OFF). Den Taster auf einen anderen freien Pin legen und mit dem Nutzer abstimmen; in `firmware/src/board_pins.h` und `docs/hardware.md` eintragen.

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
