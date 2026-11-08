# Task_09: Light-Gate

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_09.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Entscheiden, ob gerade die Dunkelphase des Grow-Lights ist, damit nur im Dunkeln gegossen wird. Dazu gehören ein sicheres Verhalten bei defektem oder unplausiblem Lichtsensor und das konfigurierbare Failsafe-Zeitfenster.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 07 archiviert.
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`, Watering cycle Schritt 2: "Dunkel" = unter 30 % des rollierenden 24-h-Maximums (`light_dark_fraction`), zusätzlich absolute Fallback-Grenzen, Bestätigung durch 2 aufeinanderfolgende Messungen (`light_confirm_samples`).
  - Fehlertabelle: unplausibel (kein Tag/Nacht-Wechsel in 24 h oder gesättigt) → Alarm und Failsafe `time_window` (Default) oder `block`; offener Kreis liest 0 V = dunkel → Gießen bleibt erlaubt.
  - Zeit wird immer injiziert (Fake-Clock).

## Umfang

**Gehört dazu:**

- Logik-Komponente `firmware/lib/light_gate/`: rollierendes 24-h-Maximum, Dunkel-Entscheidung mit Bestätigung, absolute Grenzen, Plausibilitätsprüfung, Failsafe-Modi `time_window` und `block`.
- Ausgabe: Gate-Zustand (dunkel/hell/failsafe) plus Fehlerflag für den Alarm.

**Gehört nicht dazu:**

- Licht-ADC-Adapter (Task 23).
- Alarm versenden (Tasks 11, 16).

## Umsetzungsschritte

1. Tests für das rollierende 24-h-Maximum mit Fake-Clock schreiben, dann implementieren.
2. Tests für die Dunkel-Schwelle und Bestätigung über 2 Messungen schreiben, dann implementieren.
3. Tests für die absoluten Fallback-Grenzen schreiben, dann implementieren.
4. Tests für die Plausibilität (24 h ohne Wechsel, Sättigung) schreiben, dann implementieren.
5. Tests für Failsafe `time_window` und `block` sowie offenen Kreis schreiben, dann implementieren.
6. Neue Config-Felder (Zeitfenster) über Task-07-Mechanik ergänzen; `docs/control-loop.md` präzisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_light_gate/`:
  - Ein Wert unter 30 % des 24-h-Maximums zählt erst nach 2 Bestätigungen als dunkel.
  - Werte, die älter als 24 h sind, fallen aus dem Maximum.
  - Die absoluten Grenzen greifen, wenn noch kein 24-h-Verlauf existiert.
  - 24 h ohne Wechsel bzw. Sättigung setzen das Fehlerflag; im Modus `time_window` ist nur im konfigurierten Fenster gießen erlaubt, im Modus `block` nie.
  - 0 V (offener Kreis) zählt als dunkel.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.

## Offene Fragen / Annahmen

- Aus Task 07: Config-Felder `light_dark_pct`, `light_confirm`, `light_failsafe` existieren; neue Felder (Zeitfenster, absolute Grenzen) in `kFields` in `firmware/lib/config/config.cpp` ergänzen und `kConfigFieldCount` erhöhen.
- Absolute Fallback-Grenzen haben noch keine Werte. Annahme: Platzhalter-Defaults; die Kalibrierung erfolgt in Task 23 mit dem echten Grow-Light.
- Zeitfenster-Format (Start/Ende in lokaler Zeit): Woher kommt die Uhrzeit vor SNTP? Annahme: Ohne gültige Uhrzeit gilt der Failsafe als nicht verfügbar und es wird nach Modus `block` verfahren. Mit Task 14 (SNTP) erneut prüfen.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- 19 native Tests in `firmware/test/test_light_gate/`, zuerst rot (Header fehlte). Erster Lauf: 4 neue Tests rot, weil ihr Aufbau 25 h konstant hell fütterte. Das ist selbst "24 h ohne Tag/Nacht-Wechsel", die Logik ging korrekt in den Failsafe. Aufbau dieser Tests auf eine echte Tag/Nacht-Historie umgestellt (`feed_day_with_night`), geprüftes Verhalten unverändert; danach grün. Gesamt 71 Tests grün.
- 4 neue Config-Felder: `light_dark_mv` (300), `light_sat_mv` (3000), `fs_win_start` (60 = 01:00), `fs_win_end` (300 = 05:00). Werte sind Annahmen.
- Build, `clang-format --dry-run --Werror`, `pio check` sauber; keine `esp_`-Includes in `lib/light_gate`.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `firmware/lib/light_gate/`: Klasse `LightGate` mit `update(light_mv, now_ms, minutes_of_day)` liefert `LightGateOutput {state, fault, watering_allowed}`; dazu `rolling_max_mv` und `light_gate_settings(const Config&)`. 24-h-Maximum in 24 Stunden-Buckets. Dunkel = unter absoluter Grenze **oder** (ab 24 h Verlauf) unter `light_dark_pct` % des Maximums; Bestätigung über `light_confirm`; ein heller Wert beendet Dunkel sofort. Fehler `kNoDayNightChange` / `kSaturated` nach 24 h ohne bestätigten Wechsel. Präzisierung: "offener Kreis = dunkel, Gießen erlaubt" und "kein Wechsel in 24 h = Failsafe" widersprachen sich bei einem dauerhaft dunklen Sensor. Lösung: Fehler bei dauerhaft dunkel = Gießen bleibt erlaubt, Fehlerflag für den Alarm; Fehler bei hell/gesättigt = Failsafe.
- **Learnings & Stolpersteine:** Konstante Testdaten über 24 h lösen selbst den Plausibilitätsfehler aus; Tests für die Dunkel-Schwelle brauchen eine echte Tag/Nacht-Historie. Der erste bestätigte Zustand nach dem Boot zählt nicht als Wechsel (sonst würde "dauerhaft dunkel" nie als Fehler erkannt). Lange Python-Heredocs mit Anführungszeichen in Git Bash scheiterten; Skript als Datei schreiben.
- **Wichtige Entscheidungen und ihre Gründe:** Stunden-Buckets statt Ringpuffer pro Messung: fester Speicher (24 Einträge), unabhängig vom Messintervall. Absolute Dunkel-Grenze gilt immer, damit 0 V auch mit vollständigem Verlauf dunkel ist. Ohne gültige Uhrzeit verhält sich `time_window` wie `block` (Annahme aus dem Task).
- **Auswirkungen auf Folge-Tasks:** Task 10 gießt nur bei `watering_allowed`; "trocken + hell" merkt `pending_water_ml`. Task 11 löst bei `fault != kNone` den Alarm aus (einmal pro Eintritt). Task 12: Licht-Modell liefert mV (hell hoch, dunkel niedrig) und Fehlerinjektion (gesättigt >= 3000 mV, offen 0 mV). Task 14: SNTP + Zeitzone liefern `minutes_of_day` (bis dahin -1). Task 23: `light_dark_mv`/`light_sat_mv` mit echtem Sensor und Grow-Light kalibrieren. Task 19: Zeitfenster in der App einstellbar.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_light_gate` (etwa 15 s, viele simulierte Stunden).
