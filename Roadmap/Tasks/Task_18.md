# Task_18: Dashboard und Sim-Panel

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_18.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die App findet den Topf im WLAN und zeigt live Feuchte, Licht, Zustand und Alarme. Im Sim-Modus lassen sich alle Sim-Regler aus der App bedienen: Zeitraffer, Tank leer, Tag/Nacht, Sensorfehler. Damit ist der vom Nutzer gewünschte Trockenlauf mit App vollständig.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Tasks 15 (REST, mDNS, Fixtures) und 17 archiviert.
- **Relevantes Vorwissen:**
  - `docs/api.md` und `tests/api/*.json`: Vertrag für `/api/v1/status` und `/api/v1/sim`.
  - `docs/architecture.md`: App-Benachrichtigungen nur lokal, solange der Topf erreichbar ist; kein Push.
  - Paketwahl aus Task 17; für mDNS und HTTP ggf. weitere Pakete → Rückfrage.

## Umfang

**Gehört dazu:**

- mDNS-Discovery mit manueller IP-Eingabe als Fallback.
- API-Client für Status und Sim; Parser, getestet gegen die gemeinsamen Fixtures aus `tests/api/`.
- Dashboard (`lib/status/`): Feuchte, Licht, Zustand, Modus, Pumpenzustand, Uptime; regelmäßiges Abfragen; Banner bei TankEmpty und Sensorfehlern.
- Sim-Panel (`lib/sim/`): nur sichtbar im Modus `sim`; Zeitraffer-Regler, Tank-leer-Schalter, Licht hell/dunkel/auto, Fehlerschalter.
- Verbindungsverlust anzeigen.

**Gehört nicht dazu:**

- Einstellungen und Kalibrierung (Task 19), Verlauf (Task 20), Pumpentest (Task 21).

## Umsetzungsschritte

1. Benötigte Pakete (mDNS, HTTP) vorschlagen und Freigabe einholen.
2. Parser-Tests gegen `tests/api/status.json` schreiben, dann den Parser implementieren.
3. API-Client-Tests mit gemocktem HTTP schreiben, dann implementieren.
4. Discovery-Tests mit gemocktem mDNS schreiben, dann implementieren.
5. Widget-Tests für Dashboard und Banner schreiben, dann implementieren.
6. Widget-Tests für das Sim-Panel (sichtbar nur in `sim`, sendet korrekte PUTs) schreiben, dann implementieren.
7. Trockenlauf mit Board und App durchführen und protokollieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Tests in `app/test/status/`, `app/test/sim/`, `app/test/discovery/`:
  - Parser liest alle Fixtures aus `tests/api/` korrekt.
  - Bei TankEmpty zeigt das Dashboard das Alarm-Banner.
  - Das Sim-Panel ist im Modus `real` nicht sichtbar.
  - "Tank leer" im Sim-Panel sendet `PUT /api/v1/sim` mit `tank_empty: true`.
  - Ohne Antwort vom Topf erscheint der Hinweis zur Verbindung.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Die App findet den Topf per mDNS. Mit dem Sim-Panel werden Zeitraffer, Tank leer und Tag/Nacht gesetzt; Dashboard, Board-LED L13 und Telegram reagieren wie erwartet.

## Offene Fragen / Annahmen

- Polling-Intervall: Annahme 5 s im Vordergrund, kein Hintergrund-Polling.
- Läuft die PC-Sim mit REST (Entscheidung aus Task 15), wird der Trockenlauf zusätzlich ohne Board durchgeführt.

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
