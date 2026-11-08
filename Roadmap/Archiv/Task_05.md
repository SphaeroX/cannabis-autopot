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

- STEP und STL von Gehäuse, Deckel, Sensorhalter und Lichtsensor-Clip liegen in `cad/export/` (v2: Sensorhülse und Lichtsensor-Mulde sind Teil von `rim_band_main`; dazu `pump_pod`, `rim_band_short`). ✓
- **Gesammelte Druckprüfung aller CAD-Teile** (Nutzerwunsch: erst alles konstruieren, dann drucken; Material PETG). Der Nutzer bestätigt:
  - Task 02: Tank bei Wasserprobe dicht, Deckel passt, Belüftung offen, Ring-Lippe passt in den Tank.
  - Task 03: Teile stecken zusammen, Gießtest mit 0,5 L läuft in den Tank zurück, Blähton fällt nicht durch.
  - Task 04: Pumpe saugt aus dem Tank, Tropfring verteilt gleichmäßig, an der Wand läuft kein Wasser herunter.
  - Task 05: Board, Taster und LEDs passen; USB-C und DC sind steckbar; der Sensor sitzt in der vorgesehenen Tiefe.
- Fällt die Druckprüfung durch, werden die Korrekturen hier eingearbeitet und die betroffenen Exporte neu erzeugt.
- `docs/hardware.md` beschreibt das Gehäuse. In `docs/project-brief.md` sind die beiden CAD-Entscheidungen als erledigt markiert. ✓ (2026-11-08)

## Offene Fragen / Annahmen

- Belüftung gegen Kondenswasser und Spritzschutz: Umfang mit dem Nutzer klären.
- Task 01 hat entschieden: kein MOSFET-Platz (siehe `Roadmap/README.md`).
- Refill-Taster: eigener 12-mm-Einbautaster (entschieden in Task 01, siehe `Roadmap/README.md`).

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

### Konzept (2026-11-08)

- **Gehäuse an −X**, über den Topfrand gehängt (Deckwand = Hakenarm, Bogenbein wie beim Pumpenhalter), Oberkante bündig mit dem Rand. Board steht senkrecht, Bauteile nach außen, DC/USB-Kante oben → Antenne liegt am höchsten (z 302–314, Erdoberfläche 291) und die Stecker kommen von oben. Die Sensorkabel-Kerbe im Topfrand trifft ein Loch in der Rückwand.
- **Belüftung/Spritzschutz** (offene Frage): einfach gehalten. Schlitz unten (Kabel + Kondenswasser ab), oben die Steckeröffnungen als Abzug. Keine Dichtung; das Gehäuse sitzt außen am Topf, Gießwasser kommt nur innen über den Tropfring.
- **Deckel** vorne, Stecklippe; Taster und LEDs unten im Deckel, wo hinter dem Board Platz ist (Tasterkörper ~20 mm tief).
- **Feuchtesensor:** Hülse bei 215° schützt die Sensorelektronik in der Erde, Sensor wird von unten eingeschoben bis zum Anschlag (Oberkante z 271), Kabel nach oben. Annahme Sensorlänge 98 mm, Elektrodenmitte 30 mm über der Spitze ⚠ (Sensor noch nicht gekauft).
- **Lichtsensor-Clip** bei −Y auf dem Rand, Tasche nach oben.
- **Luftpumpe:** hängt mit ihrer Öse an einem Zapfen an der −Y-Seite des Gehäuses.
- Druckausrichtung: Gehäuse kopfüber (Deckwand auf dem Bett, Boden wird eine 38-mm-Brücke mit Schlitz), Deckel flach, Sensorhülse kopfüber, Clip auf der Seite. STL sind bereits so gedreht.

### Messwerte (SolidCraft, 2026-11-08)

| Teil | Volumen | Bounding Box (mm) | Masse PETG ≈ |
|---|---|---|---|
| `electronics_housing` | 28 136 mm³ (Rechnung ≈ 28 131) | x −118,3…−68,7, y −40…30 (inkl. Zapfen), z 209,1–318,3 | 36 g |
| `housing_lid` | 12 701 mm³ (Rechnung 12 701) | 60 × 109,3 × 5,3 | 16 g |
| `sensor_holder` | 12 723 mm³ (Rechnung ≈ 12 675) | z 236–318,3, bei 215° | 16 g |
| `light_sensor_clip` | 1 141 mm³ (Rechnung ≈ 1 144) | 16 × 18,4 × 17,3 | 1,5 g |

(Tabelle oben = erste Fassung; ersetzt durch v2, siehe unten.)

- **Board-Referenz** (`cad/reference/esp_do_board.step`) im Gehäuse eingesetzt (`ref_board`): `inspect.interference` Board ↔ Gehäuse = 0 Überschneidungen. Board-Löcher vs. Abstandshalter (y/z): (19,09/247,61) vs (19,1/247,65), (−8,86/247,80) vs (−8,9/247,85), (24,41/299,65) vs (24,4/299,65), (−23,82/298,68) vs (−23,8/298,65) → alle < 0,05 mm. DC-Buchse (−94,38/18,8) vs. Öffnung (−94,4/18,8). Innenraum 57,4 × 36,6 × 106 ≥ Board 53,2 × 83,45 + 30 mm Kabelraum + 20 mm unten ✓.
- Gehäuseunterkante z 209,1 > Max-Wasserlinie z 84,8 ✓.
- Sensor-Elektrodenmitte: Oberkante 271 − 98 + 30 = z 203 = Erdoberfläche 291 − 88 ✓.
- `check_parameters {D_out: 150, soil_h: 120, sens_depth: 80}`: keine Fehler.
- Bild: `docs/img/cad-housing.png`.

### Überarbeitung v2 nach Design-Review des Nutzers (2026-11-08)

Nutzerwünsche: stützenfrei drucken, Stromstecker von unten, Optik wie ein Markenprodukt mit verdeckten Kabel-/Schlauchwegen, Pumpe 90° gedreht (ein Schlauch nach oben, einer nach unten). Entscheidungen: Module am Rand behalten ("Einhaken ist cool"), Pumpenplatz vom Agenten gewählt, alles schwarz.

- **Randband** (`rim_band_main`, `rim_band_short`) als gemeinsames Gestaltungselement: U-Profil über dem Topfrand mit Kabelkanal 6,2 × 6 mm. Module (Gehäuse, Pumpengehäuse) tragen ein Stück desselben Profils, dazwischen Bandsegmente → oben ein durchgehender Ring. Feuchtesensor-Hülse (jetzt 225°) und Lichtsensor-Mulde (270°) sind in das Hauptsegment integriert; die separaten Teile `sensor_holder` und `light_sensor_clip` entfallen.
- **Elektronikgehäuse v2:** runde Rückseite am Topf, Board gedreht (DC/USB unten, Stecker verschwinden 21 mm im Gehäuse), Kabel kommen aus dem Bandkanal von oben. Taster/LEDs unten im Deckel. ⚠ Antenne liegt jetzt unten nahe der nassen Erde → WLAN in Task 14/25 prüfen.
- **Pumpengehäuse v2** (`pump_pod`, ersetzt `pump_holder`): Peristaltikpumpe 90° gedreht hinter Trennwand, Kopf hinter Frontfenster, Schläuche übereinander (oben durch das Band zum Tropfring, unten in den geschlossenen Schlauchschacht zum Ring). Luftpumpe hängt darunter im selben Gehäuse; Boden offen (Luft, keine Brücke).
- **Stützenfrei:** 45°-Fasen unter Tankauflage, Ring-Auflage, Kragenstufe; Topffuß passend gefast (1,5 mm, flache Auflage bleibt); große waagerechte Löcher als Tropfen (Motorloch, Fenster); Ring-Schlauchloch durch eine oben offene Kerbe ersetzt; Trennwand bis zur Decke gezogen. Brücken: Gehäuseboden 36 mm, Bandboden 6,2 mm.
- Schlauchweg neu bei 112,9° (Ringkerbe + Gitteraussparung), Tropfring-Stutzen auf 115°.

Messwerte v2: `electronics_housing` 31 108 mm³ (40 g), `housing_lid` 12 412 mm³ (16 g), `pump_pod` 64 377 mm³ (83 g), `rim_band_main` 34 521 mm³ (45 g), `rim_band_short` 3 110 mm³ (4 g). Board-Referenz: keine Kollision, Löcher ≤ 0,05 mm auf den Abstandshaltern, DC-Buchse 21,3 mm über der Bodenöffnung. Pumpen-Referenz: keine Kollision (nur die 40-mm-Schlauchstummel des Scans stoßen durch die Seitenwand). `inspect.interference` aller Teile: 0 Überschneidungen (vorher 7 mm³ Schacht ↔ Ring, behoben). `check_parameters {D_out: 160, soil_h: 120}`: alles baut außer dem Kabeldurchgang `Hs2CableGate` im Gehäuse (Kernel-Boolean scheitert; bei Standardmaßen ok). Bei Maßänderung diesen Schnitt neu setzen.

### Luftpumpe nachgezogen (2026-11-08, Nutzerhinweis)

- Die Luftpumpe fehlte im Modell (nur ein Zapfen im Pumpengehäuse, nie mit dem Scan geprüft) und saß weit vom Board. Neu: **Luftpumpen-Schacht** direkt neben dem Elektronikgehäuse (210,5°), Teil von `rim_band_main`. Pumpe hängt mit der Öse ihrer Silikonhülle lose auf einem Stift Ø 3,5 (Öse Ø 5) mit Halteknopf Ø 6 → schwingungsentkoppelt, 3 mm Luft rundum. Kabel durch fluchtende Löcher direkt ins Gehäuse. Eigene Luftschlauch-Röhre Ø 10 bis zur neuen Ring-/Gitteraussparung bei 210,5°.
- Pumpengehäuse ohne Luftpumpe verkürzt (Unterkante z 245 statt 170), Zapfen entfernt.
- Kernel: Die Verbindung Schacht ↔ Elektronikgehäuse scheiterte („implausible result volume“, „no result“), daher hängt der Schacht am Randband (0,3 mm Spalt zum Gehäuse). Die Röhre musste vor dem Verschmelzen in den Bauverlauf eingefügt werden (`timeline.roll_to`), danach dauerte der Neuaufbau ~12 min.
- Prüfung: Scan der Luftpumpe (`ref_air_pump`) eingesetzt; Stift läuft frei durch die Öse, Pumpenkörper ohne Kontakt; gemeldete Berührungen nur durch das steife Kabelstück des Scans (real flexibel, läuft zum Kabelloch). Schnittbild `docs/img/cad-air-pump-bay.png`. Volumen: `rim_band_main` 57 140 mm³ (74 g), `pump_pod` 45 360 mm³ (59 g).

### Abschluss (2026-11-08, auf Anweisung des Nutzers)

Der Nutzer hat das CAD-Thema abgenommen ("passt alles so") und Task 05 ohne vorherigen Probedruck abschließen lassen. Er druckt alle Teile jetzt selbst. **Die gesammelte Druckprüfung der Tasks 02–05 ist damit nicht durchgeführt, sondern an den Nutzer übergeben** (offener Punkt in `Roadmap/README.md`, Prüfung spätestens in Task 25 bei Dichtheitstest und Endmontage). Befunde aus dem Druck werden als Korrektur am Design `cad/autopot.sc` eingearbeitet.

### Stand

Konstruktion aller Teile (Tasks 02–05) ist fertig. **Offen: die gesammelte Druckprüfung durch den Nutzer** (siehe Akzeptanzkriterien). Bis dahin bleibt dieser Task als `RUN_` liegen.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, außer der gesammelten Druckprüfung (vom Nutzer übernommen, siehe "Abschluss"), Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** Elektronikgehäuse + Deckel, Pumpengehäuse (ersetzt den Pumpenhalter aus Task 04), Randband in zwei Segmenten mit integrierter Feuchtesensor-Hülse, Lichtsensor-Mulde und Luftpumpen-Schacht. Nach Design-Review des Nutzers komplett überarbeitet (v2, siehe oben), Luftpumpe nachgezogen. Abweichung: Druckprüfung nicht durchgeführt, an den Nutzer übergeben.
- **Learnings & Stolpersteine:** Der SolidCraft-Kernel scheitert bei deckungsgleichen Flächen (gleicher Radius, gleiche Ebene) und bei Vereinigungen mit nur hauchdünner Berührung ("implausible result volume", "no result"). Abhilfe: Flächen 0,05–1 mm versetzen, Überlappung statt Berührung, Schnitte nicht genau auf Kanalhöhe legen, Teile früher im Bauverlauf verschmelzen (`timeline.roll_to`, danach dauert der Neuaufbau ~10 min). Schräge Werkzeuge als eigenen Körper bauen, mit `solid.move` drehen, mit `solid.combine` abziehen. Der volle Rebuild dauert mehrere Minuten; lange Aufrufe mit `pending` abwarten.
- **Wichtige Entscheidungen und ihre Gründe:** Module bleiben am Rand eingehakt (Nutzerwunsch), Randband als gemeinsames Gestaltungselement mit Kabelkanal; Board mit DC/USB nach unten (Stecker verdeckt); Luftpumpe entkoppelt an der Silikon-Öse neben dem Board (kurzes Kabel); alles stützenfrei, schwarzes PETG.
- **Auswirkungen auf Folge-Tasks:** Task 14/25: WLAN-Empfang prüfen, die Board-Antenne liegt jetzt unten nahe der feuchten Erde (⚠). Task 25: Druckprüfung und Dichtheitstest nachholen. Kabelwege für die Verdrahtung: alle Sensor- und Pumpenkabel im Bandkanal ins Gehäuse, Luftpumpenkabel durch das Seitenloch, DC/USB von unten. Pin-Belegung siehe `firmware/src/board_pins.h` und `docs/hardware.md`.
- **Hinweise zu Tests und Befehlen:** Design im SolidCraft-Temp-Ordner öffnen (Kopie von `cad/autopot.sc`). Referenzkörper `ref_board`, `ref_peristaltic_pump`, `ref_air_pump` nie exportieren. STL in Drucklage: Ring, Gehäuse, Pumpengehäuse, Bandsegmente 180° um X; Deckel −90° um Y; Einfülldeckel 135° um Y; danach `undo`. `check_parameters` bei anderem Topf-Ø: nur `Hs2CableGate` bricht (bekannt).
