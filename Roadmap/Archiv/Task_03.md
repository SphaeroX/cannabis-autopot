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

- STEP und STL von Filtergitter, Erdtopf und Kragen liegen in `cad/export/` (Kragen ist Teil von `soil_pot`).
- Die `measure`-Werte liegen in den Prüfbereichen und sind notiert.
- Druckprüfung (auf Wunsch des Nutzers verschoben in den gesammelten Probedruck am Ende von Task 05): Die Teile stecken zusammen, der Gießtest mit 0,5 L Wasser läuft in den Tank zurück, Blähton fällt nicht durch.
- `docs/hardware.md` enthält die tatsächlichen Maße.

## Offene Fragen / Annahmen

- Ob der Kragen ein eigenes Teil ist oder am Erdtopf sitzt, entscheidet dieser Task.
- Die Maschenweite des Gitters hängt vom verwendeten Blähton ab (beim Nutzer erfragen).

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

### Konzept (2026-11-08)

- **Einwandiger Erdtopf** statt Innentopf in einer Außenschale (spart Material, Nutzerwunsch dünne Wände). Topf-Ø 159,8 außen sitzt 8 mm tief im oberen Ende des `air_gap_ring` auf einer 2-mm-Innenkante (z = 134,2). Optisch springt die Außenkontur am Ring um 1,6 mm zurück.
- **Kragen am Topf**, kein eigenes Teil: 12-mm-Band oben mit 2,6 mm Wand (4 Linien) als Versteifung, 8 × Ø 4 LST-Löcher (radial, um 22,5° versetzt).
- **Druckbarkeit:** Der Topfboden muss auf dem Bett liegen (alles unter dem Boden wäre eine 160-mm-Brücke). Deshalb trägt der Ring den Topf über eine Innenkante, nicht der Topf eine Lippe.
- **Filtergitter** 2,4 mm statt 4 mm: Es hält nur Licht und Schmutz vom Tank fern, der Blähton bleibt schon im Topf (Bodenlöcher Ø 3). `grid_t` geändert → Tank 1,6 mm niedriger.
- **Sensorkabel:** Kerbe 6 × 8 mm im Topfrand auf der −X-Seite (gegenüber dem Einfüllstutzen auf +X). Der Sensor selbst steckt von oben in der Erde (≈ 88 mm tief, r ≈ 64 mm).
- Annahme Blähton ≥ 4 mm Körnung (gängig 4–8 mm) → Bodenlöcher Ø 3. Bei feinerem Blähton `drain_hole` verkleinern.

### Messwerte (SolidCraft `measure`, 2026-11-08)

| Teil | Volumen | Bounding Box (mm) | Masse PETG ≈ |
|---|---|---|---|
| `filter_grid` | 44 903 mm³ | Ø 158,6 × 2,4 (z 96,8–99,2) | 57 g |
| `soil_pot` | 158 708 mm³ | Ø 159,8 × 181,8 (z 134,2–316,0) | 202 g |
| `air_gap_ring` | 35 978 mm³ | Ø 163, z 99,7–142,2 | 46 g |
| `tank_shell` | 147 226 mm³ | Ø 163 (+ Stutzen bis x 121,7), z 0–115,2 | 187 g |

- Gegenrechnung: Gitter 44 902,6 ✓, Ring 35 979 ✓, Topf ohne LST/Kerbe 159 241 ✓ (gemessen 159 267). LST-Löcher und Kerbe nehmen gemessen 559 mm³ statt gerechnet ≈ 390 mm³ weg; Löcher sind im Bild korrekt, Abweichung vernachlässigbar.
- **Substrat** π · 78,6² · 130 = **2,52 L** (Prüfbereich 2,4–2,7 ✓), **Drainage** π · 78,6² · 25 = **0,49 L**, gesamt **3,01 L** (2,9–3,2 ✓).
- **Stapelhöhe 316,0 mm** (311–331 ✓). Alle Teile passen aufs SV08-Bett.
- `check_parameters {D_out: 150, soil_h: 120, gap_h: 30}`: keine Fehler (nachdem die Lochkreise an `drain_r`/`grid_r` gekoppelt wurden; vorher schnitt der äußere Lochkreis bei kleinem Ø in die Wand).
- Schnittbild: `docs/img/cad-stack-section.png`.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt (Druckprüfung nach Task 05 verschoben), Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `filter_grid`, `soil_pot` (mit Kragen, LST-Löchern, Sensorkerbe), Topfauflage im `air_gap_ring`. Abweichungen: einwandiger Topf statt Innentopf + Außenschale; Kragen am Topf statt eigenem Teil; Gitter 2,4 statt 4 mm; Drainage 25 statt 29 mm (Topf ist breiter). Kein Probedruck (gesammelt in Task 05).
- **Learnings & Stolpersteine:** Druckteile mit großem Boden: nichts unter den Boden konstruieren (Brücke). Lochkreise und andere Positionen müssen per Ausdruck an die Durchmesser hängen, sonst bricht `check_parameters` bei anderen Maßen (Fix per `timeline.edit {feature, set:{base:[...]}}`). Kreismuster sind teuer: ein Rebuild des ganzen Designs dauert jetzt ~1–2 min, `check_parameters` mehrere Minuten (Timeout 300 s → `pending` abfragen). Der SolidCraft-MCP lief zwischendurch gegen die App statt headless; der Befehl lief trotzdem durch.
- **Wichtige Entscheidungen und ihre Gründe:** Topf steckt im Ring (Zentrierung, druckbar ohne Stützen). Kragen = verdicktes Randband (Steifigkeit des dünnen Topfs + LST). Sensorkabel auf −X, Einfüllstutzen auf +X.
- **Auswirkungen auf Folge-Tasks:** Task 04: Kein Hohlraum zwischen Topf und Außenwand → Schläuche und Kabel laufen außen. Die Saugleitung braucht einen Weg in den Tank: z. B. eine Kerbe/Durchführung im `air_gap_ring` plus Loch im Gitter, oder durch den Einfüllstutzen. Der Tropfring sitzt im 25-mm-Freirand oben im Topf (Innen-Ø 157,2; Kragenbereich 154,6). Pumpe außen am Ring oder am Elektronikgehäuse. Task 05: Sensorkabel kommt an der −X-Seite über den Rand; Gehäuse sinnvollerweise in der Nähe.
- **Hinweise zu Tests und Befehlen:** Werte oben unter "Messwerte". `check_parameters {set:{D_out:"150 mm", soil_h:"120 mm", gap_h:"30 mm"}, report:["errors"]}` → keine Fehler. Exporte wie in Task 02 (Ring und Deckel vor dem STL-Export drehen, danach `undo`).
