# Task_01: Board und Teile vermessen

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_01.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Echte Maße und elektrische Grunddaten aller gekauften Komponenten erfassen. Danach beruhen CAD (Gehäuse, Halter, Kanäle) und der Pin-Header auf gemessenen Fakten statt auf Produktfotos.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Keine. Dies ist der erste Task. Board, beide Pumpen und beide Sensoren liegen beim Nutzer vor.
- **Relevantes Vorwissen:**
  - `docs/research/esp-do-board.md`: alle ⚠-Punkte (Maße, Treiber-IC, Versorgungsschiene M1/M2, DIP-Zuordnung GPIO 2/4/13/27).
  - `docs/hardware.md`: Stückliste, Pin-Regeln, Geometrie-Tabelle, offene Entscheidung Elektronikgehäuse.
  - `docs/research/pumps.md` und `docs/research/soil-moisture-sensor.md`: erwartete Teiledaten.
  - Messen kann nur der Nutzer (Messschieber, Multimeter, Fotos). Der Agent leitet an, wertet aus und dokumentiert.

## Umfang

**Gehört dazu:**

- Mechanik: Board-Außenmaße, Lochbild und Bohrungsdurchmesser, Bauhöhe mit gesteckten Kabeln, Lage von USB-C, DC-Buchse, Motorsteckern und PCB-Antenne.
- Peristaltikpumpe (Maße, Befestigung, Schlauch innen/außen), Luftpumpe, Feuchtesensor (Elektrodenlänge, maximale Einstecktiefe), Lichtsensor-Modul, Taster (Einbaudurchmesser), LEDs, Netzteilstecker.
- Elektrisch passiv: Treiber-IC-Beschriftung ablesen und Datenblatt suchen (Dauer- und Spitzenstrom), Versorgungsschiene des Treibers und DIP-Zuordnung GPIO → M1/M2 per Durchgangsprüfung.

**Gehört nicht dazu:**

- Firmware flashen oder Code schreiben (ab Task 06).
- Pumpe unter Last messen, Einschaltstrom prüfen (Task 24).
- Endgültige Pinbelegung (vorläufig in Task 06, final nach Task 24).
- CAD-Modellierung (ab Task 02).

## Umsetzungsschritte

1. Aus `docs/hardware.md` und `docs/research/esp-do-board.md` eine Messliste aller CAD- und elektrisch relevanten Größen erstellen und dem Nutzer geben.
2. Messwerte und Fotos vom Nutzer entgegennehmen und bei Unklarem nachfragen.
3. Treiber-IC identifizieren, Datenblatt suchen, Dauer- und Spitzenstrom sowie den Versorgungs-Pin notieren.
4. Versorgungsschiene des Treibers (DC-Buchse/5 V oder 3,3 V) und DIP-Zuordnung vom Nutzer per Durchgangsmessung bestätigen lassen.
5. In `docs/research/esp-do-board.md` jedes bestätigte ⚠ durch den Messwert ersetzen. Unbestätigtes bleibt ⚠ mit Begründung.
6. In `docs/hardware.md` eine Tabelle "Measured part dimensions" mit allen CAD-relevanten Maßen und deren Quelle (Messung/Datenblatt) anlegen.
7. Bewerten, ob der Treiber laut Datenblatt den 3-A-Anlauf der Pumpe schafft. Entscheidung "MOSFET-Modul im Gehäuse vorsehen: ja/nein" mit Grund in `Roadmap/README.md` festhalten.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Kein Code, daher keine automatisierten Tests. Belegt wird durch die dokumentierten Messwerte mit Quellenangabe (Messung des Nutzers oder Datenblatt-Link).

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `docs/hardware.md` enthält eine Maßtabelle für Board, Peristaltikpumpe, Luftpumpe, Feuchtesensor, Lichtsensor, Taster, LEDs und Netzteilstecker.
- In `docs/research/esp-do-board.md` sind Treiber-IC-Typ, Versorgungsschiene und DIP-Zuordnung gemessen oder bleiben mit Begründung ⚠.
- `Roadmap/README.md` enthält die Entscheidung zur MOSFET-Reserve mit Begründung.
- `git diff --stat` zeigt nur Änderungen unter `docs/` und `Roadmap/`.

## Offene Fragen / Annahmen

- Annahme: Der Nutzer hat Messschieber und Multimeter.
- Ist der Treiber-IC unbeschriftet, bleibt die Strombelastbarkeit ⚠ bis Task 24. Das Gehäuse (Task 05) sieht dann vorsorglich Platz für ein MOSFET-Modul vor.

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
