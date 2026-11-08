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

- STEP und STL von Tropfring, Pumpenhalter und Kanalteilen liegen in `cad/export/`.
- Die `body_topology`- und `measure`-Werte sind notiert und liegen im Prüfbereich.
- Druckprüfung (auf Wunsch des Nutzers verschoben in den gesammelten Probedruck am Ende von Task 05): Die Pumpe saugt aus dem Tank, der Ring verteilt gleichmäßig auf die Erde, an der Wand läuft kein Wasser herunter.
- `docs/hardware.md` enthält die tatsächlichen Maße.

## Offene Fragen / Annahmen

- Annahme: Die Pumpe bekommt einen eigenen Halter am Topfrand. Soll sie ins Elektronikgehäuse, wird das hier entschieden und Task 05 angepasst.
- Für den Wassertest läuft die Pumpe direkt an 5 V (ohne Board). Der Nutzer begrenzt die Laufzeit von Hand.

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
