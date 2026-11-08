# Task_05: Elektronikgehäuse und Sensorhalter

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_05.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die letzte CAD-Baugruppe liefern: ein Gehäuse für das ESP-DO-Board über dem Wasserniveau mit Taster, LED-Fenster und Anschlusszugang sowie Halter für Feuchte- und Lichtsensor. Danach ist der Topf vollständig druckbar und die offene Entscheidung "Electronics housing" ist gelöst.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 01 (Board-Maße, MOSFET-Entscheidung) und Task 04 archiviert.
- **Relevantes Vorwissen:**
  - `docs/hardware.md`, Abschnitt "Electronics housing": vollständig über dem Wasserniveau, PCB-Antenne fern vom nassen Substrat, USB-C und DC-Buchse erreichbar. Das alte 60 × 40-mm-Bulge passt nicht (Board gemessen 53,2 × 83,45 mm plus Kabel, ≥ 30 mm Platz über gesteckten Dupont-Kabeln). Referenzkörper: `cad/reference/esp_do_board.step`, `peristaltic_pump_body.step`, `air_pump_body.step`; Maße in `docs/hardware.md` ("Measured part dimensions").
  - Lichtsensor-Clip am Rand (dort, wo das Grow-Light hinfällt); Feuchtesensor ≈ 88 mm tief, r ≈ 64 mm, außerhalb des Tropfrings.
  - `Roadmap/README.md`: Entscheidung zur MOSFET-Reserve aus Task 01; Pumpenposition aus Task 04.
  - **Stand nach Task 04:** Seitenaufteilung Einfüllstutzen +X, Pumpenhalter + Schlauchdurchführung +Y, Sensorkabel-Kerbe −X. Das Gehäuse gehört an −X oder −Y. Pumpenkabel kommt hinter der Halterplatte (+Y, z ≈ 289) heraus. Kollisionskörper im Design: `ref_peristaltic_pump`; für das Board `cad/reference/esp_do_board.step` einsetzen (`file.insert_step` mit `matrix`). Druckregeln: 0,6-mm-Düse, Wände 1,3 / 2,0 mm.
  - SolidCraft: vor der ersten Modellierung `skill_reference {"skill":"solidcraft-modeling"}` lesen. Exportnamen nach `docs/conventions.md`: `cad/export/<part_name>.step` und `.stl` in `snake_case`. Druckbett Sovol SV08: 350 × 350 × 345 mm.

## Umfang

**Gehört dazu:**

- Elektronikgehäuse mit Board-Befestigung (gemessenes Lochbild), Kabeldurchführungen, Belüftung gegen Kondenswasser. Kein MOSFET-Platz (Entscheidung Task 01).
- Taster-Bohrung und LED-Fenster (rot/grün) von außen sichtbar.
- Feuchtesensor-Halter bzw. -Führung in definierter Tiefe.
- Lichtsensor-Clip am Rand.
- Export, Probedruck, Probeeinbau von Board, Taster und LEDs.

**Gehört nicht dazu:**

- Verkabelung und Firmware (ab Task 06).
- Endmontage mit Pflanze (Task 25).

## Umsetzungsschritte

1. Board-Maße und Lochbild als Parameter übernehmen.
2. Gehäuseposition festlegen: oberhalb der Max-Wasserlinie, Antenne nach außen bzw. oben.
3. Gehäuse mit Deckel, Befestigung, Durchführungen und Zugang zu USB-C/DC modellieren.
4. Taster- und LED-Öffnungen modellieren.
5. Feuchtesensor-Halter (Tiefe, Radius) und Lichtsensor-Clip modellieren.
6. Exportieren; der Nutzer druckt und baut Board, Taster und LEDs probehalber ein.
7. Feedback einarbeiten. In `docs/hardware.md` den Abschnitt zum Gehäuse und die Geometrie aktualisieren und in `docs/project-brief.md` die offenen Entscheidungen "Electronics housing" und "Final CAD dimensions" schließen.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Kein Code, daher keine automatisierten Tests. Belegt wird mit SolidCraft `measure` (Volumen, Bounding Box), `body_topology` (Bohrungen, Achsen) und `check_parameters` (das Design baut mit geänderten Parametern fehlerfrei neu). Die Messwerte stehen unter "Notizen zu diesem Task". Dazu kommt das Druck-Feedback des Nutzers.
- Prüfwerte: Innenraum ≥ Board-Maße plus Kabelfreiraum; Gehäuseunterkante liegt über der Max-Wasserlinie; die Sensor-Elektrodenmitte liegt bei ≈ 88 mm Tiefe.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- STEP und STL von Gehäuse, Deckel, Sensorhalter und Lichtsensor-Clip liegen in `cad/export/`.
- **Gesammelte Druckprüfung aller CAD-Teile** (Nutzerwunsch: erst alles konstruieren, dann drucken; Material PETG). Der Nutzer bestätigt:
  - Task 02: Tank bei Wasserprobe dicht, Deckel passt, Belüftung offen, Ring-Lippe passt in den Tank.
  - Task 03: Teile stecken zusammen, Gießtest mit 0,5 L läuft in den Tank zurück, Blähton fällt nicht durch.
  - Task 04: Pumpe saugt aus dem Tank, Tropfring verteilt gleichmäßig, an der Wand läuft kein Wasser herunter.
  - Task 05: Board, Taster und LEDs passen; USB-C und DC sind steckbar; der Sensor sitzt in der vorgesehenen Tiefe.
- Fällt die Druckprüfung durch, werden die Korrekturen hier eingearbeitet und die betroffenen Exporte neu erzeugt.
- `docs/hardware.md` beschreibt das Gehäuse. In `docs/project-brief.md` sind die beiden CAD-Entscheidungen als erledigt markiert.

## Offene Fragen / Annahmen

- Belüftung gegen Kondenswasser und Spritzschutz: Umfang mit dem Nutzer klären.
- Task 01 hat entschieden: kein MOSFET-Platz (siehe `Roadmap/README.md`).
- Refill-Taster: eigener 12-mm-Einbautaster (entschieden in Task 01, siehe `Roadmap/README.md`).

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
