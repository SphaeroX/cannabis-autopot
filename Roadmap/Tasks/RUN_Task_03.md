# Task_03: Erdtopf, Filtergitter, Kragen

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_03.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Den Pflanzbehälter samt Drainage und Rücklauf liefern, der passgenau auf Tank und Luftspalt-Füße steckt. Danach lässt sich der Topf ohne Elektronik bepflanzen und von Hand gießen.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 02 archiviert (Tank, Füße, Parameter; Entscheidung zur Lage der Füße in `Roadmap/README.md`).
- **Relevantes Vorwissen:**
  - `docs/hardware.md`: Erdtopf Ø 149 innen × 175 mm ≈ 3,05 L; Blähton-Drainage 29 mm (≈ 0,5 L); Filtergitter/Tankdeckel 4 mm; Kragen/Ringauflage 12 mm; LST-Ankerlöcher im Kragen.
  - Wasserweg: Substrat → Blähton → Filtergitter → Luftspalt → Tank. Der Rücklauf muss frei in den Tank tropfen.
  - Feuchtesensor-Position (≈ 88 mm tief, r ≈ 64 mm, außerhalb des Tropfrings) früh als Aussparung vormerken.
  - SolidCraft: vor der ersten Modellierung `skill_reference {"skill":"solidcraft-modeling"}` lesen. Exportnamen nach `docs/conventions.md`: `cad/export/<part_name>.step` und `.stl` in `snake_case`. Druckbett Sovol SV08: 350 × 350 × 345 mm.

## Umfang

**Gehört dazu:**

- Filtergitter/Tankdeckel mit Löchern, die Blähton zurückhalten und Wasser durchlassen.
- Erdtopf mit Bodenablauf, Steckverbindung zu Füßen/Tank.
- Kragen bzw. Ringauflage mit LST-Ankerlöchern.
- Vorgemerkte Durchführung bzw. Position für Feuchtesensor und Kabel.
- Export, Probedruck, Feedback einarbeiten.

**Gehört nicht dazu:**

- Tropfring, Pumpenhalter, Schlauchkanäle (Task 04).
- Elektronikgehäuse, Sensorhalter, Lichtsensor-Clip (Task 05).

## Umsetzungsschritte

1. Bestehendes Design öffnen und die Parameter aus Task 02 übernehmen.
2. Filtergitter/Tankdeckel modellieren; Lochgröße und Lochmuster festlegen.
3. Erdtopf modellieren und das Erdvolumen (ohne Drainageschicht) mit `measure` prüfen.
4. Kragen mit LST-Löchern modellieren.
5. Steckverbindungen zwischen Tank, Füßen, Gitter und Erdtopf modellieren und Spielmaße festlegen.
6. Sensor- und Kabelposition als Aussparung oder Markierung vorbereiten.
7. Exportieren. Gedruckt wird gesammelt nach Task 05.
8. Feedback einarbeiten, `docs/hardware.md` aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Kein Code, daher keine automatisierten Tests. Belegt wird mit SolidCraft `measure` (Volumen, Bounding Box), `body_topology` (Bohrungen, Achsen) und `check_parameters` (das Design baut mit geänderten Parametern fehlerfrei neu). Die Messwerte stehen unter "Notizen zu diesem Task". Dazu kommt das Druck-Feedback des Nutzers.
- Prüfwerte: Substratvolumen 2,4–2,7 L plus Drainage ≈ 0,5 L (gesamt 2,9–3,2 L); Gesamthöhe des Stapels 311–331 mm; Lochgröße im Gitter kleiner als die kleinste Blähtonkugel (mit dem Nutzer klären).

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- STEP und STL von Filtergitter, Erdtopf und Kragen liegen in `cad/export/`.
- Die `measure`-Werte liegen in den Prüfbereichen und sind notiert.
- Druckprüfung (auf Wunsch des Nutzers verschoben in den gesammelten Probedruck am Ende von Task 05): Die Teile stecken zusammen, der Gießtest mit 0,5 L Wasser läuft in den Tank zurück, Blähton fällt nicht durch.
- `docs/hardware.md` enthält die tatsächlichen Maße.

## Offene Fragen / Annahmen

- Ob der Kragen ein eigenes Teil ist oder am Erdtopf sitzt, entscheidet dieser Task.
- Die Maschenweite des Gitters hängt vom verwendeten Blähton ab (beim Nutzer erfragen).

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
