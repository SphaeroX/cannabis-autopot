# Task_02: CAD-Basis: Tank und Füße

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_02.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Das parametrische SolidCraft-Design anlegen und das erste druckbare Bauteil liefern: den Wassertank mit belüftetem Einfüllstutzen und die Füße bzw. Abstandshalter, die den Luftspalt zwischen Wasser und Erdtopf sichern. Alle weiteren CAD-Tasks bauen auf diesen Parametern auf.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 01 archiviert (gemessene Teilemaße in `docs/hardware.md`).
- **Relevantes Vorwissen:**
  - `docs/hardware.md`, Geometrie-Tabelle: Außenschale Ø 163 / 3 mm; Tank Ø 157 innen, Kammer 95 mm, max. Wasser 83 mm ≈ 1,6 L; Filtergitter/Tankdeckel 4 mm; Luftspalt 35 mm (Pflicht: der Topf steht nie im Wasser); Gesamthöhe ≈ 321 mm. Die Werte sind Startwerte.
  - 45°-Einfüllstutzen mit belüftetem Deckel ist Pflicht, sonst kämpft die Pumpe gegen Unterdruck.
  - `docs/architecture.md`, Abschnitt CAD: native Design-Datei plus STEP/STL pro Teil werden versioniert, G-Code nicht.
  - SolidCraft: vor der ersten Modellierung `skill_reference {"skill":"solidcraft-modeling"}` lesen. Exportnamen nach `docs/conventions.md`: `cad/export/<part_name>.step` und `.stl` in `snake_case`. Druckbett Sovol SV08: 350 × 350 × 345 mm.

## Umfang

**Gehört dazu:**

- Ordner `cad/` und `cad/export/` anlegen. SolidCraft-Design mit benannten Parametern für alle Geometrie-Startwerte aus `docs/hardware.md`.
- Tankschale mit Boden, Standfläche und Schnittstelle (Auflagekante) für Filtergitter/Tankdeckel.
- 45°-Einfüllstutzen mit Deckel inklusive Belüftung.
- Füße bzw. Abstandshalter für den 35-mm-Luftspalt.
- Export von STEP und STL der fertigen Teile, Probedruck durch den Nutzer, Feedback einarbeiten.

**Gehört nicht dazu:**

- Filtergitter, Erdtopf, Kragen (Task 03).
- Tropfring, Pumpenhalter, Schlauchführung (Task 04).
- Elektronikgehäuse und Sensorhalter (Task 05).

## Umsetzungsschritte

1. `skill_reference` für SolidCraft lesen und `inspect_design` ausführen.
2. Parameter anlegen (Durchmesser, Wandstärken, Höhen, Luftspalt) und dabei die Herleitung der Volumina vorab notieren.
3. Tankschale modellieren und mit `measure` das Wasservolumen bis zur Max-Linie (83 mm) prüfen.
4. Einfüllstutzen 45° und belüfteten Deckel modellieren.
5. Füße/Abstandshalter für den Luftspalt modellieren und die Schnittstelle zum Erdtopf festlegen (siehe offene Fragen).
6. Mit `check_parameters` prüfen, dass das Design bei geänderten Durchmessern neu baut.
7. Teile nach `cad/export/` exportieren (z. B. `tank_shell`, `fill_cap`, `air_gap_feet`). Der Nutzer druckt und testet Dichtheit und Passung.
8. Druck-Feedback einarbeiten, neu exportieren und die geänderten Maße in `docs/hardware.md` eintragen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Kein Code, daher keine automatisierten Tests. Belegt wird mit SolidCraft `measure` (Volumen, Bounding Box), `body_topology` (Bohrungen, Achsen) und `check_parameters` (das Design baut mit geänderten Parametern fehlerfrei neu). Die Messwerte stehen unter "Notizen zu diesem Task". Dazu kommt das Druck-Feedback des Nutzers.
- Prüfwerte: Wasservolumen bis zur Max-Linie 1,5–1,7 L; Bounding Box jedes Teils passt auf das SV08-Bett; die Wand des Einfüllstutzens hat keine Durchbrüche außer der Belüftung.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- Design-Datei liegt in `cad/`, STEP und STL jedes Teils in `cad/export/`.
- `measure`-Werte (Volumen, Bounding Box) sind unter "Notizen zu diesem Task" notiert und liegen im Prüfbereich.
- Der Nutzer hat den Probedruck bestätigt: Der Tank ist bei einer Wasserprobe dicht, der Deckel passt, die Belüftung ist offen.
- `docs/hardware.md` enthält die tatsächlichen Maße, `docs/architecture.md` den Dateinamen des Designs.

## Offene Fragen / Annahmen

- Ob die Luftspalt-Füße am Erdtopf hängen oder als eigenes Teil auf dem Tankrand stehen, entscheidet dieser Task. Die Entscheidung kommt in `Roadmap/README.md`, Task 03 baut darauf auf.
- Druckmaterial und Dichtheit: Annahme PETG mit ausreichend Wandlinien. Mit dem Nutzer klären.
- Name und Format der nativen SolidCraft-Datei werden hier festgelegt.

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
