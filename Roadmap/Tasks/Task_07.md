# Task_07: Konfiguration und NVS

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_07.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Alle Schwellen und Zeiten der Regel-Logik als eine validierte Konfiguration mit Defaults bereitstellen und sie dauerhaft in NVS speichern. Ungültige gespeicherte Werte fallen geloggt auf den Default zurück. Alle folgenden Logik-Tasks lesen ihre Parameter von hier.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 06 archiviert.
- **Relevantes Vorwissen:**
  - `docs/control-loop.md`: alle konfigurierbaren Werte und Defaults (Feuchte-Schwellen, Hysterese ±100–150 Counts, Wartezeit 10–20 min, `light_dark_fraction` 0.30, `light_confirm_samples` 2, `light_gate_failsafe`, Luftpumpen-Duty-Cycle).
  - `docs/conventions.md`: NVS-Namespace `autopot`, Keys ≤ 15 Zeichen in `snake_case`; Defaults einmal in der Firmware definiert, beim Laden validiert.
  - Secrets (WLAN, Telegram) liegen ebenfalls in NVS, werden aber nie geloggt oder über die API ausgegeben.

## Umfang

**Gehört dazu:**

- Logik-Komponente `firmware/lib/config/`: Config-Struktur, Defaults, Wertebereiche, Validierung je Feld mit Fallback und Grund.
- Interface `ConfigStore` (lesen/schreiben Schlüssel → Wert) im Logik-Kern; NVS-Adapter in `firmware/src/`.
- Felder für spätere Tasks vorsehen: Kalibrierung trocken/nass, Pumpen-Fördermenge ml/s, Portionsgröße, harte Maximallaufzeit, Betriebsmodus `sim`/`real` (Default `sim`).
- Dokumentation aller Keys mit Default, Bereich und Einheit in `docs/control-loop.md`.

**Gehört nicht dazu:**

- Messung, Light-Gate, Gießen selbst (Tasks 08–10).
- Setzen der Config über die App oder REST (Tasks 15, 19).
- Speichern von WLAN- und Telegram-Daten (Task 14).

## Umsetzungsschritte

1. Tests für Defaults und Validierung schreiben (Red).
2. Config-Struktur mit Defaults und Bereichen implementieren (Green).
3. Fake-`ConfigStore` in `firmware/test/support/` anlegen; Tests für Laden, Speichern und Fallback schreiben.
4. Lade- und Speicherlogik implementieren.
5. NVS-Adapter in `firmware/src/` schreiben und beim Boot laden; Fallbacks loggen (ohne Secrets).
6. Key-Tabelle mit Längenprüfung anlegen.
7. `docs/control-loop.md` und `docs/conventions.md` aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_config/`:
  - Alle Defaults bestehen die eigene Validierung.
  - Ein Wert außerhalb des Bereichs fällt pro Feld auf den Default zurück und liefert einen Grund; andere Felder bleiben erhalten.
  - Speichern und Laden über den Fake-Store ergibt dieselbe Config.
  - Fehlende Keys führen zu Defaults.
  - Kein Key ist länger als 15 Zeichen.
  - Default-Betriebsmodus ist `sim`.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- On-Target-Prüfung: Nach Flash, Reboot und erneutem Reboot zeigt das Log dieselbe geladene Config. Ein absichtlich ungültiger Wert (Bench-Build) wird mit Fallback geloggt.
- `docs/control-loop.md` listet alle Keys mit Default, Bereich und Einheit.

## Offene Fragen / Annahmen

- Konkrete Wertebereiche je Feld stehen nicht in den Docs. Der Agent schlägt plausible Bereiche vor, markiert sie als Annahme und fragt den Nutzer bei kritischen Werten (Maximallaufzeit).
- Für die Fördermenge (ml/s) gilt bis Task 24 der Wert aus `docs/research/pumps.md` als Default.
- Aus Task 06: `firmware/lib/pump_safety/` (`PumpSafety(max_runtime_ms)`) existiert; die harte Maximallaufzeit aus der Config dort übergeben. Plattform ist ESP-IDF 6.1 (`nvs_flash`-API daraus).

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
