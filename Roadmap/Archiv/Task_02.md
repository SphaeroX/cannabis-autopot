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
- ~~Der Nutzer hat den Probedruck bestätigt: Der Tank ist bei einer Wasserprobe dicht, der Deckel passt, die Belüftung ist offen.~~ (Druckprüfung auf Wunsch des Nutzers verschoben: gesammelter Probedruck aller CAD-Teile am Ende von Task 05, siehe dort)
- `docs/hardware.md` enthält die tatsächlichen Maße, `docs/architecture.md` den Dateinamen des Designs.

## Offene Fragen / Annahmen

- Ob die Luftspalt-Füße am Erdtopf hängen oder als eigenes Teil auf dem Tankrand stehen, entscheidet dieser Task. Die Entscheidung kommt in `Roadmap/README.md`, Task 03 baut darauf auf.
- Druckmaterial und Dichtheit: Annahme PETG mit ausreichend Wandlinien. Mit dem Nutzer klären.
- Name und Format der nativen SolidCraft-Datei werden hier festgelegt.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

### Konzept (2026-11-08)

- Stapelbauweise: `tank_shell` (Boden) → Filtergitter liegt auf der Innenkante (Task 03) → `air_gap_ring` steht auf dem Tankrand, seine Lippe greift 4,5 mm in den Tank und hält das Gitter → Erdtopf (Task 03) steht auf der Ringoberkante. Der Luftspalt von 35 mm ergibt sich aus der Ringhöhe, unabhängig vom Topf.
- Nutzerwunsch während des Tasks: druckoptimiert für 0,6-mm-Düse, Wände so dünn wie möglich. Umgesetzt: Tankwand 2,0 (3 Linien), sonst 1,3 (2 Linien), Boden 1,8 (6 × 0,3), Deckel oben 1,2.
- Einfüllstutzen: 45°, Ø 24 innen, Achshöhe per Formel `floor_t + chamber_h - ledge_h - sp_od*0.70711 - 2 mm`, damit die Rohroberkante 2 mm unter der Gitterkante bleibt (bei Berührung bricht das Boolean im Kernel).

### Messwerte (SolidCraft `measure`, Stand 2026-11-08)

| Teil | Volumen | Bounding Box (mm) | Masse PETG ≈ |
|---|---|---|---|
| `tank_shell` | 148 845 mm³ | x −81,5…121,7, y ±81,5, z 0…115,2 (inkl. Stutzen) | 190 g |
| `fill_cap` | 2 415 mm³ | 29,6 × 29,6 × 15 (Druckposition) | 3 g |
| `air_gap_ring` | 28 411 mm³ | Ø 163 × 34,5 (Lippe + Ring) | 36 g |

- Analytische Gegenrechnung: Deckel 2 414,9 mm³ und Ring 28 411 mm³ stimmen exakt; Tank ohne Stutzen 145 708 mm³ + Stutzen ≈ 3 100 mm³.
- Wasservolumen bis Max-Linie (83 mm über Boden): π · 79,5² · 83 = **1,648 L** (Prüfbereich 1,5–1,7 L ✓).
- Alle Teile passen auf das SV08-Bett (größtes: Tank 203 × 163 × 115 mm).
- `check_parameters` mit `D_out` 150, `chamber_h` 85, `gap_h` 30, `sp_id` 28: keine Fehler, Stutzen und Deckel wandern mit.
- Schnittbild: `docs/img/cad-tank-section.png`.
- Erstmaterial vorher (3-mm-Wände): Tank 235 922 mm³ → jetzt −37 %.

### Entscheidungen des Nutzers (2026-11-08)

- Material: **PETG** (bestätigt).
- Erst alle CAD-Teile fertig konstruieren, dann alles zusammen drucken. Die Druckprüfung dieses Tasks (Dichtheit, Deckel, Belüftung, Ring-Lippe) ist in die gesammelte Druckprüfung am Ende von Task 05 verschoben.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt (Druckprüfung nach Task 05 verschoben), Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `tank_shell` (mit 45°-Stutzen und Gitterkante), `fill_cap` (Steckdeckel mit Ø-2,5-Belüftung), `air_gap_ring` (Abstandsring als Füße-Ersatz). Abweichung: Wände nach Nutzerwunsch auf 0,6-mm-Düse ausgedünnt (2,0 / 1,3 mm statt 3 mm), Tank innen damit Ø 159 statt 157. Kein Probedruck; Druckprüfung gesammelt in Task 05.
- **Learnings & Stolpersteine:** Alles aus Primitiven (`solid.cylinder` mit Ausdrücken, auch schräge Achse `[1,0,1]`) statt Skizzen: voll parametrisch, schnell. Booleans scheitern bei deckungsgleichen Flächen: Schnitt-/Join-Zylinder mit gleichem Ø wie eine vorhandene Wand vermeiden (Gitterkante darum Ø `D_in + wall`) und Rohre nicht an Kanten tangieren lassen (Stutzenhöhe per Formel). Reihenfolge zählt: Stutzenrohr vor dem Tank-Hohlraum joinen, dann schneidet der Hohlraum den inneren Überstand weg. `inspect.section {plane:"XZ", flip:true}` + Frontansicht zeigt den Schnitt.
- **Wichtige Entscheidungen und ihre Gründe:** Luftspalt per eigenem Ring statt Füßen am Topf: hält das Gitter, trägt die Last über die Tankwand statt über das Gitter, kurze Druckteile, Topf zum Nachfüllen/Reinigen abnehmbar. Stutzenöffnung (tiefster Rand ≈ 96 mm) liegt über der Max-Linie.
- **Auswirkungen auf Folge-Tasks:** Task 03: Gitter Ø ≈ 158,6 (0,2 Spiel zu Ø 159) × 4 auf der Kante bei z = 96,8; Erdtopf steht auf der Ringoberkante z = 135,8, Außen-Ø 163 bleibt. Task 04: Schläuche (Pumpensaugleitung, Luft) brauchen einen Weg in den Tank, z. B. Kerbe/Durchführung im Ring oder durch den Stutzen. Task 05: gesammelte Druckprüfung.
- **Hinweise zu Tests und Befehlen:** Werte in "Messwerte" oben. Prüfen mit `measure {summary:true}`, `check_parameters {set:{D_out:"150 mm", chamber_h:"85 mm", gap_h:"30 mm", sp_id:"28 mm"}}` (keine Fehler). Design aus `cad/autopot.sc` in den SolidCraft-Temp-Ordner kopieren und dort öffnen.
