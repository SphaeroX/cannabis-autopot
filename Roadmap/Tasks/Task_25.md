# Task_25: Endmontage und echter Testlauf

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_25.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Der fertige Topf läuft mit Pflanze im Echtbetrieb: Alle gedruckten Teile sind montiert, die Elektronik ist eingebaut, ein echter Gießzyklus und ein echter Leertank-Alarm sind nachgewiesen. Eine Betriebsanleitung beschreibt Pflege und Regeln. Damit ist V1 fertig.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Tasks 05 (alle CAD-Teile) und 24 (Modus `real` vollständig) archiviert.
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`, Operating rules: nur Wasser in den Tank, kein Flüssigdünger; Tankwasser etwa alle 2 Wochen wechseln, Rücklauf verwerfen.
  - `docs/hardware.md`: Kabel- und Schlauchkanäle mit Tropfschlaufen, Gehäuse über Wasserniveau.
  - Alle Prüfprotokolle und Erkenntnisse der Tasks 01–24 im Archiv.

## Umfang

**Gehört dazu:**

- Endmontage: Teile, Pumpen, Sensoren, Taster, Verkabelung, Dichtheitstest.
- Echtbetrieb mit Substrat und Pflanze über mindestens 48 h im Modus `real`.
- Echter Leertank-Test: Tank leeren → TankEmpty, L13 im Alarm-Muster, Telegram, Banner in der App; nachfüllen, Taster → normaler Betrieb.
- Nachkalibrierung des eingebauten Sensors, falls nötig.
- Betriebsanleitung `docs/user-guide.md` (englisch): Einrichtung per App, Pflege, Regeln, Alarme und ihre Bedeutung, Fehlersuche.
- Root-`README.md` aktualisieren (echte Fotos optional, Status V1). Die Abschnitte "Board setup" (CH340-Treiber, **DIP 1/3 ON, 2/4 OFF**, Stecker M2 = Gießpumpe, M1 = Luftpumpe) aus Task 06 übernehmen bzw. in die Anleitung ausbauen (Nutzerwunsch).

**Gehört nicht dazu:**

- Neue Funktionen; Erweiterungen (Akku, Füllstandssensor) als spätere Ideen in `docs/project-brief.md` notieren.

## Umsetzungsschritte

1. Montageanleitung aus den CAD-Tasks zusammenstellen und den Nutzer bei der Montage begleiten.
2. Aus Task 13 nachholen: L13-Blinkmuster durch das Deckelfenster prüfen (TankEmpty 1 Hz, Fehler Doppelblitz, Pumpen 4 Hz, normal kurzer Blitz alle 5 s).
3. Dichtheitstest mit gefülltem Tank vor dem Einbau der Elektronik. Dabei die offene Druckprüfung aus Task 05 abhaken (Liste in `Roadmap/README.md`, "Druckprüfung offen").
3. Kalibrierung im eingebauten Zustand prüfen und ggf. per App anpassen.
4. 48-h-Echtbetrieb starten; Verlauf und Ereignisse aus der App auswerten.
5. Leertank-Test durchführen und protokollieren.
6. Alle Test-Suiten und Builds laufen lassen.
7. `docs/user-guide.md` schreiben, Root-`README.md` und `docs/project-brief.md` aktualisieren (alle offenen Entscheidungen erledigt oder als spätere Version markiert).

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Keine neuen automatisierten Tests nötig, sofern kein Code geändert wird. Jede Code-Änderung (z. B. Nachjustierung) folgt TDD.
- Vollständige Regression: `cd firmware && ../.venv/Scripts/pio.exe test -e native` und `cd app && flutter test` sind grün.
- Prüfprotokoll des Echtbetriebs im Task (Datum, Zeitraum, Ereignisse).

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Im 48-h-Echtbetrieb gab es mindestens einen Gießvorgang in der Dunkelphase, der Verlauf zeigt den Feuchteanstieg, und kein Wasser ist ausgelaufen.
- Prüfprotokoll: Leerer Tank führt zu TankEmpty, L13 im Alarm-Muster, genau einer Telegram-Nachricht und dem Banner in der App; nach dem Auffüllen und Tasterdruck läuft der Betrieb normal weiter.
- `docs/user-guide.md` existiert. In `docs/project-brief.md` steht keine offene Entscheidung mehr ohne Vermerk.

## Offene Fragen / Annahmen

- Ob echte Fotos ins Repo sollen (Größe, privat): mit dem Nutzer klären.
- Pflanzengesundheit wird nicht automatisch bewertet; der Nutzer beurteilt den Echtbetrieb.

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
