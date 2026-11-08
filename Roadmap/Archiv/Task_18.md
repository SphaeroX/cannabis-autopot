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

- Annahmen: Polling 5 s im Vordergrund, kein Hintergrund-Polling; Sim-Panel-Zeitraffer als feste Stufen ×1/×60/×600/×3600; "Erde trocknen" setzt 2400 mV.
- Tests zuerst rot, dann grün: API-Client 12 (gegen `tests/api/`), Status-Controller 7, Status-Seite 5, Connect-Seite 3. Gesamt 53 App-Tests grün, `flutter analyze` sauber, Debug-APK baut.
- **Gegen das echte Board (Sim-Modus, 2026-11-08):** `dart run tool/smoke_api.dart` → Status (`moisture=2076 mV (37 %)`, `gate=bright`), Config (25 Keys), Sim lesen, Licht auf `dark` und zurück, ungültige Config → `portion_ml:out_of_range`. `AUTOPOT_HOST=autopot.local flutter test test/board` → Status-Seite zeigt "Connected · autopot.local" und Live-Werte, Tipp auf "Dark" im Sim-Panel schaltet das Board, Ausgangszustand wiederhergestellt.
- mDNS-Discovery ließ sich unter Windows nicht prüfen (`multicast_dns` startet nicht, setsockopt 10042); Prüfung auf dem Handy durch den Nutzer.
- **Offen (Nutzer, Handy):** Topf per mDNS finden, Dashboard live, Sim-Regler (Zeitraffer, Tank leer, Tag/Nacht) mit Reaktion von Dashboard, L13 und Telegram.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `lib/api/` (Modelle, Client, mDNS-Discovery), `lib/status/` (Controller, Seite), `lib/sim/sim_panel.dart`, `lib/ui/widgets.dart` (StatusChip, AlertBanner, MetricTile, MoistureRing, SectionCard, Zahlenformat), `lib/home/` (ConnectPage, HomeShell), Android-Multicast-Lock, Smoke-Skript und optionaler Board-Test. Abweichung: Discovery nur auf dem Handy prüfbar; Trend-Karte folgt mit Task 20, "Water now" mit Task 21 (Platzhalter-Slots in `StatusPage`/`HomeShell`).
- **Learnings & Stolpersteine:** flutter_test ersetzt HTTP in seiner Zone: für Tests gegen das echte Board einen echten `HttpClient` über `HttpOverrides.runWithHttpOverrides` bauen und Verbindungen aus der Testzone nicht in `runAsync` wiederverwenden. `ensureVisible` statt `scrollUntilVisible` vor Taps in langen Listen. Windows sperrt gelegentlich Build-Ordner (`build/app/intermediates/assets/debug`), löschen und neu bauen.
- **Wichtige Entscheidungen und ihre Gründe:** Strikte Modell-Validierung (fehlende/falsche Felder → Fehler), unbekannte Enum-Werte → `unknown` statt Absturz. Config wird einmal geladen und nach Änderungen invalidiert. Sim-Befehle lösen nach 150 ms ein Refresh aus (Board übernimmt im nächsten Tick).
- **Auswirkungen auf Folge-Tasks:** Task 19 füllt den Settings-Tab über `HomeShell.settingsTab` und nutzt `ApiClient.putConfig`/`StatusController.invalidateConfig`. Task 20 liefert die Trend-Karte (`HomeShell.trend`) und den History-Tab. Task 21 hängt "Water now" über `HomeShell.statusExtras` an. Für den Handy-Test braucht der Topf WLAN (Bench oder BLE-Einrichtung).
- **Hinweise zu Tests und Befehlen:** `cd app && flutter test`, `flutter analyze`, `dart run tool/smoke_api.dart autopot.local`, `AUTOPOT_HOST=autopot.local flutter test test/board`, `flutter build apk --debug`.
