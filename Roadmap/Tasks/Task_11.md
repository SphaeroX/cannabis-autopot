# Task_11: Leertank, Fehlerreaktionen, Taster, LEDs

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_11.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die Sicherheitsseite der Regelung: Steigt die Feuchte nach dem Gießen nicht, wird der Tank als leer erkannt, die Pumpe gesperrt und ein Alarm ausgelöst. Sensorfehler sperren ebenfalls. Der Refill-Taster oder ein späterer klarer Feuchteanstieg heben die Sperre auf, und die LEDs zeigen den Zustand.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 10 archiviert (Evaluate-Ereignis `no_rise`).
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`: TankEmpty-Zustand, "Leaving TankEmpty" (Taster quittiert; klarer Anstieg in späterem Zyklus zählt als aufgefüllt), Fehlertabelle.
  - `docs/hardware.md`: rote LED blinkt bei leerem Tank, grüne LED zeigt Status; Refill-Taster in der Gehäusewand.
  - Interface `Notifier` für Alarm-Ereignisse; der Versand folgt in Task 16.

## Umfang

**Gehört dazu:**

- TankEmpty-Zustand in `firmware/lib/watering/` (oder eigene Komponente `firmware/lib/safety/`), Pumpensperre, Ausstieg per Taster oder Anstieg.
- Reaktion auf Sensorfehler (Feuchte, Licht) aus Tasks 08/09: Pumpe sperren bzw. Failsafe, Alarm-Ereignis.
- Taster-Entprellung als Logik, LED-Muster als reine Ausgabe-Logik (Muster je Zustand).
- Interface `Notifier` (Ereignis auslösen/aufgehoben) und Fake; Ereignisse feuern einmal pro Eintritt, nicht bei jeder Messung.
- Adapter in `firmware/src/` für Taster-GPIO und LED-GPIOs (echte Hardware, auch im Sim-Modus aktiv).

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
7. Auf dem Board prüfen: Tasterdruck wird geloggt, LEDs zeigen die Testmuster.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_watering/` (bzw. `test_safety/`):
  - `no_rise` → TankEmpty, danach startet kein Pumpenlauf mehr.
  - Tasterquittung in TankEmpty → zurück zum normalen Zyklus.
  - Klarer Feuchteanstieg (über Schwelle) in TankEmpty → gilt als aufgefüllt.
  - Feuchtesensorfehler → Pumpe gesperrt, Alarm-Ereignis.
  - Prellen unter der Entprellzeit erzeugt keinen Tastendruck.
  - Rote LED blinkt in TankEmpty, grüne zeigt den Normalbetrieb.
  - Ein anhaltender Zustand löst den Notifier genau einmal aus.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll des Nutzers: Tasterdruck erscheint im Log, rote und grüne LED leuchten bzw. blinken nach Muster.

## Offene Fragen / Annahmen

- "Klarer Anstieg" braucht eine Schwelle. Annahme: mindestens das Doppelte der Hysterese, als Config-Feld.
- Langes Drücken des Tasters für einen Reset des Provisionings wird ggf. in Task 14 ergänzt.
- Aus Task 08: `MoistureReading.status` liefert `kTooLow`, `kTooHigh` oder `kReadError` als Sensorfehler (`firmware/lib/moisture/`).
- Aus Task 06: GPIO13 ist die blaue Board-LED (beim Boot HIGH), GPIO2/12 sind Strapping-Pins, GPIO27/4 sind die Pumpen. Taster und LEDs auf andere freie Pins legen und mit dem Nutzer abstimmen; in `firmware/src/board_pins.h` und `docs/hardware.md` eintragen.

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
