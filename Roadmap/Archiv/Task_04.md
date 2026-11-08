# Task_04: Tropfring und Pumpen-/Schlauchführung

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_04.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Den Wasserweg nach oben schließen: Tropfring auf der Erde, Halter für die Peristaltikpumpe, Ansaugleitung aus dem Tank, Schlauch- und Kabelkanäle mit Tropfschlaufen. Danach kann der Nutzer die Pumpe direkt am 5-V-Netzteil anschließen und das Gießen mechanisch prüfen.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 03 archiviert.
- **Relevantes Vorwissen:**
  - `docs/hardware.md`: Tropfring Ø ≤ 122 mm, 8–12 Löcher nach unten/innen, nie zur Wand; Schlauch- und Kabelkanäle mit Tropfschlaufen; gemessene Pumpen- und Schlauchmaße aus Task 01.
  - Die Peristaltikpumpe muss trocken und erreichbar sitzen; die Ansaugung reicht bis kurz über den Tankboden.
  - Die Luftpumpe sitzt außerhalb des Gehäuses (Luftstein und Rückschlagventil im Tank).
  - **Stand nach Task 03:** einwandiger Erdtopf (Ø 159,8, Innen 157,2, Kragenbereich innen 154,6) steckt im `air_gap_ring`; es gibt keinen Zwischenraum für Schläuche. Saug- und Luftschlauch brauchen einen Weg durch den Ring (Kerbe/Durchführung) und durch das Filtergitter (Loch) in den Tank, oder durch den Einfüllstutzen. Tropfring sitzt im 25-mm-Freirand oben im Topf. Sensorkabel liegt auf −X, Einfüllstutzen auf +X. Wände nach den Druckregeln in `docs/hardware.md` (0,6-mm-Düse, so dünn wie möglich).
  - SolidCraft: vor der ersten Modellierung `skill_reference {"skill":"solidcraft-modeling"}` lesen. Exportnamen nach `docs/conventions.md`: `cad/export/<part_name>.step` und `.stl` in `snake_case`. Druckbett Sovol SV08: 350 × 350 × 345 mm.

## Umfang

**Gehört dazu:**

- Tropfring `drip_ring` mit Schlauchanschluss und Lochbild.
- Halter für die Peristaltikpumpe.
- Führung der Ansaugleitung in den Tank und des Luftschlauchs zum Luftstein.
- Kabel- und Schlauchkanäle mit Tropfschlaufen.
- Export, Probedruck, Wassertest durch den Nutzer.

**Gehört nicht dazu:**

- Elektronikgehäuse, Taster/LED-Fenster, Sensorhalter (Task 05).
- Pumpenansteuerung per Firmware (Task 24).

## Umsetzungsschritte

1. Design öffnen und Pumpen- sowie Schlauchmaße aus `docs/hardware.md` als Parameter übernehmen.
2. Tropfring mit Lochbild modellieren; Lochanzahl und -richtung per `body_topology` prüfen.
3. Pumpenhalter modellieren und die Position mit dem späteren Elektronikgehäuse abstimmen (Annahme siehe unten).
4. Ansaug- und Luftschlauchführung durch Gitter/Tank modellieren.
5. Kabel- und Schlauchkanäle mit Tropfschlaufen modellieren.
6. Exportieren. Gedruckt und getestet wird gesammelt nach Task 05.
7. Feedback einarbeiten, `docs/hardware.md` aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Kein Code, daher keine automatisierten Tests. Belegt wird mit SolidCraft `measure` (Volumen, Bounding Box), `body_topology` (Bohrungen, Achsen) und `check_parameters` (das Design baut mit geänderten Parametern fehlerfrei neu). Die Messwerte stehen unter "Notizen zu diesem Task". Dazu kommt das Druck-Feedback des Nutzers.
- Prüfwerte: Ring-Ø ≤ 122 mm; 8–12 Löcher; kein Loch zeigt Richtung Topfwand; der Ring liegt außerhalb der Sensorposition.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- STEP und STL von Tropfring, Pumpenhalter und Kanalteilen liegen in `cad/export/` (Kanalteile entfallen: Durchführung ist in `air_gap_ring` und `filter_grid` integriert).
- Die `body_topology`- und `measure`-Werte sind notiert und liegen im Prüfbereich.
- Druckprüfung (auf Wunsch des Nutzers verschoben in den gesammelten Probedruck am Ende von Task 05): Die Pumpe saugt aus dem Tank, der Ring verteilt gleichmäßig auf die Erde, an der Wand läuft kein Wasser herunter.
- `docs/hardware.md` enthält die tatsächlichen Maße.

## Offene Fragen / Annahmen

- Annahme: Die Pumpe bekommt einen eigenen Halter am Topfrand. Soll sie ins Elektronikgehäuse, wird das hier entschieden und Task 05 angepasst.
- Für den Wassertest läuft die Pumpe direkt an 5 V (ohne Board). Der Nutzer begrenzt die Laufzeit von Hand.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

### Konzept (2026-11-08)

- **Pumpe:** eigener `pump_holder`, als Haken über den Topfrand an der +Y-Seite gehängt (Annahme aus diesem Task bestätigt, nicht im Elektronikgehäuse). Motor zeigt durch die Halterplatte zur Topfwand, Pumpenkopf außen (Schlauchwechsel), Schlauchblock nach oben. Kurzer Weg zum Tropfring.
- **Schläuche in den Tank:** Loch Ø 11 im `air_gap_ring` (+Y, Luftspalthöhe) und Aussparung Ø 14 am Gitterrand (+Y). Saug- und Luftschlauch laufen innen an der Tankwand senkrecht nach unten (innerhalb des Lippenradius 77,9).
- **Tropfring:** hohl, liegt auf der Erde (z = 291), Stutzen nach oben. Tropfschlaufe: Der Schlauch kommt von oben über den Rand, Wasser außen am Schlauch tropft am Bogen ab. Eigene Kanalteile sind nicht nötig: Ringloch und Gitteraussparung sind die Durchführung, außen laufen die Schläuche frei.
- Annahme Schlauch 3 × 5 mm laut Datenblatt; im Scan Ø 4,5 außen.

### Messwerte (SolidCraft, 2026-11-08)

| Teil | Volumen | Bounding Box (mm) | Masse PETG ≈ |
|---|---|---|---|
| `drip_ring` | 10 651 mm³ (gerechnet 10 651) | Ø 108, z 291–309 (inkl. Stutzen) | 14 g |
| `pump_holder` | 14 517 mm³ (gerechnet ≈ 14 521) | x ±27, y 69–106, z 259,3–319,3 | 19 g |
| `air_gap_ring` | 35 855 mm³ (−123 Schlauchloch ✓) | wie Task 03 | 46 g |
| `filter_grid` | 44 615 mm³ (−289 Aussparung) | wie Task 03 | 57 g |

- `body_topology` Tropfring: genau 10 Zylinder r = 0,75 mit Achse Z, z 291,0–292,2 (durch den Boden), auf r = 50 bei 0°, 36°, …, 324°; Stutzen r = 1,8 / Bohrung r = 1,0 bei (0, 50). Prüfwerte: Außen-Ø 108 ≤ 122 ✓, 10 Löcher (8–12) ✓, alle senkrecht nach unten, keines zur Wand ✓, Ringaußenkante r 54 < Sensor r ≈ 64 ✓.
- Pumpen-Referenzmodell eingesetzt: Ohren liegen auf der Platte, Schraublöcher fluchten (x ±21,9, z 292,2), Motorende 2,5 mm vor der Topfwand, Kopf außen, Schläuche zeigen nach oben.
- Kollisionsprüfung: Das erste Hakenbein (gerade) schnitt 520 mm³ in den Kragen → durch ein bogenförmiges Bein (r 75–77, 0,3 mm Spiel) ersetzt. `inspect.interference` meldet danach fälschlich den ganzen Halter; Gegenprobe `solid.combine` (Halter-Kopie minus Topf) lässt das Volumen unverändert → keine Überschneidung.
- `check_parameters {D_out: 150, soil_h: 120, drip_d: 90}`: keine Fehler.
- Bilder: `docs/img/cad-overview.png`, `docs/img/cad-pump-holder.png`.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt (Druckprüfung nach Task 05 verschoben), Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `drip_ring`, `pump_holder`, Schlauchdurchführung in `air_gap_ring` und `filter_grid`. Abweichung: keine eigenen Kanalteile (Durchführung integriert, Schläuche außen frei). Kein Wassertest (gesammelt in Task 05).
- **Learnings & Stolpersteine:** Gerade Teile, die an gekrümmte Wände greifen, kollidieren an den Rändern: Bogen aus zwei Zylindern + `intersect`-Box bauen und per `solid.combine` anfügen. `inspect.interference` liefert bei gekrümmten Kontaktflächen Fehlalarme; Gegenprobe per `solid.combine … cut` an einer Kopie. Referenzteil per `file.insert_step {matrix}` platzieren; zum Verschieben `occurrence.move {move_grounded:true, space:"world", matrix}` (relativ). Bei Drehmatrizen die Achsen-Zuordnung prüfen (erst falsch herum eingesetzt). Der volle Rebuild dauert jetzt mehrere Minuten.
- **Wichtige Entscheidungen und ihre Gründe:** Pumpe außen am Topfrand statt im Elektronikgehäuse: trocken, Schlauch leicht wechselbar, Elektronik getrennt vom Wasser. Seitenaufteilung: Stutzen +X, Pumpe/Schläuche +Y, Sensorkabel −X.
- **Auswirkungen auf Folge-Tasks:** Task 05: Gehäuse nicht an +X (Stutzen) und nicht auf +Y (Pumpe); sinnvoll an −X oder −Y. Pumpenkabel kommt von den Lötfahnen am Motorende hinter der Halterplatte (+Y, z ≈ 289). Luftpumpe (Ø 30 × 65) außen, Luftschlauch zur +Y-Durchführung. `ref_peristaltic_pump` liegt als Kollisionskörper im Design (nicht exportieren).
- **Hinweise zu Tests und Befehlen:** Siehe "Messwerte". `body_topology {body:"drip_ring", faces:"cylinders"}`, `check_parameters {set:{D_out:"150 mm", soil_h:"120 mm", drip_d:"90 mm"}, report:["errors"]}`. Exporte: Ring 180° um X und Halter 90° um Y drehen, STL exportieren, dann `undo`.
