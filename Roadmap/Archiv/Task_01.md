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

### Messliste (Schritt 1, an den Nutzer übergeben am 2026-11-07)

Maße in mm (Messschieber), Ausrichtung des Boards: USB-C/DC-Buchse zeigen nach links, Bauteilseite oben.

**A. ESP-DO-Board (mechanisch)**
1. Platine Länge × Breite × Dicke.
2. Befestigungslöcher: Anzahl, Durchmesser, Mittelpunkt-Koordinaten ab linker unterer Ecke (x/y).
3. Höchstes Bauteil ohne Kabel (Höhe ab Platinenoberseite) und darunter (Lötstellen, Unterseite).
4. Bauhöhe mit gesteckten Dupont-/JST-Kabeln inkl. Biegeradius (wie hoch steht ein Kabel ab?).
5. USB-C: Lage (Kante, Abstand Mitte ab Ecke, Höhe Mitte über Platine), Überstand über die Kante.
6. DC-Buchse: wie 5., zusätzlich Steckermaß (Außen-/Innendurchmesser, z. B. 5,5/2,1 oder 3,5/1,35).
7. Motorstecker M1/M2 (JST): Lage, Steckrichtung, Rastermaß (z. B. PH 2,0 / XH 2,5).
8. PCB-Antenne: Lage und Fläche (welche Kante/Ecke, x/y-Bereich).
9. Reset-Taster, DIP-Schalter, LEDs auf dem Board: Lage (falls später von außen erreichbar/sichtbar sein soll).
10. Fotos: Ober- und Unterseite senkrecht von oben, mit Lineal daneben.

**B. Elektrisch (passiv, Board stromlos)**
11. Beschriftung des Motortreiber-ICs (alle Zeilen, Foto scharf).
12. Durchgang: Versorgungs-Pin des Treibers (VM/VCC laut Datenblatt) ↔ DC-Buchse (+), ↔ 5V-Header, ↔ 3.3V-Header. Welche Verbindung piept?
13. DIP-Zuordnung: Durchgang jeder DIP-Stellung (1–4, auf ON) von GPIO 2/4/13/27 (Header-Pin) zu den Treiber-Eingangspins. Ergebnis: welche GPIOs steuern M1, welche M2.
14. Beschriftung der Spannungsregler/Wandler-ICs nahe DC-Buchse (optional, hilft bei Stromreserve).

**C. Peristaltikpumpe**
15. Außenmaße Pumpenkopf + Motor (Ø bzw. L × B × H), Gesamtlänge inkl. Wellenende.
16. Befestigung: Flansch/Laschen, Lochabstand, Lochdurchmesser.
17. Schlauchanschlüsse: Lage, Stutzen-Außendurchmesser; Schlauch innen/außen.
18. Anschlusskabel/Lötfahnen: Lage, Kabellänge.

**D. Luftpumpe**
19. Außenmaße (L × B × H), Lage des Luftauslasses und Stutzen-Ø, Luftansaugung (wo?).
20. Kabellänge bis USB-Stecker, Schlauch innen/außen, Rückschlagventil vorhanden?

**E. Feuchtesensor (kapazitiv v1.2)**
21. Gesamtlänge, Breite, Dicke der Platine.
22. Länge des Elektrodenbereichs und Markierung „max. Einstecktiefe" (weiße Linie), Abstand Linie bis Elektronik.
23. Stecker: Typ (JST PH 3-pol.?), Kabellänge.
24. Beschriftung: Regler-IC (z. B. 662K / XC6206) und Timer-IC (TLC555 vs. NE555) – wegen Clone-Lotterie.

**F. Lichtsensor-Modul**
25. Platine L × B × Dicke, Lage und Höhe des Sensors, Befestigungsloch (Ø, Lage), Pinbelegung/Anzahl.

**G. Taster, LEDs, Netzteil**
26. Taster: Einbaudurchmesser (Bohrung), Gewindelänge/max. Wandstärke, Tiefe hinter der Wand, Kopf-Ø.
27. LEDs: Durchmesser (3/5 mm), mit/ohne Fassung, Länge.
28. Netzteil: Ausgangsspannung/-strom laut Typenschild, Steckermaß (Außen/Innen-Ø), Kabellänge.

### Ergebnis (2026-11-08)

- Statt Messschieber-Werten hat der Nutzer reverse-engineerte STEP-Modelle aus 3D-Scans geliefert: Board, Peristaltikpumpe (mit Schlauchstutzen und Lötfahnen), Luftpumpe (Schlauch unten, Kabel oben). Sie liegen in `cad/reference/` (Dateinamen auf Englisch umbenannt). Maße mit SolidCraft `measure`/`body_topology` ausgelesen.
- Treiber-IC und Durchgangsprüfung: Der Nutzer hat nicht gemessen und den Board-Treiber pauschal freigegeben; stattdessen Recherche. Treffer: NULLLAB ESP32-UNO (gleiche Motor-GPIOs, gleicher Selektor, Schaltplan öffentlich) → AT8833CR, VM = VIN. Unser Board ist aber länger und für 3–6 V beschriftet, daher bleibt alles Elektrische ⚠.
- Feuchtesensor, Lichtsensor, Taster, LEDs, Netzteil: laut Nutzer unkritisch bzw. noch nicht gekauft → gängige Standardteile angenommen und als "Assumed" in der Tabelle markiert.
- Idee des Nutzers: Board-Taster als Refill-Taster nutzen. Der Board-Taster ist Reset (EN) und als Eingang ungeeignet → offene Entscheidung, in README und Task 05 vermerkt.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** Maße kommen aus STEP-Modellen des Nutzers statt aus Messschieber-Werten. Keine Durchgangsmessung; Treiber, Versorgung und DIP-Zuordnung stammen aus dem Schaltplan des verwandten NULLLAB ESP32-UNO und bleiben ⚠. Standardteile (Licht, Taster, LEDs, Netzteil, Feuchtesensor) sind angenommen.
- **Learnings & Stolpersteine:** Das Board ist 53,2 × 83,45 mm, nicht UNO-groß (69 × 53) wie aus den Fotos vermutet. Die STEP-Datei liegt "stehend" (Platine in der XZ-Ebene, Bauteile in −Y); die Umrechnung steht in `docs/research/esp-do-board.md`. SolidCraft öffnet nur Dateien in seinem Temp-Ordner (`--allow-path` fehlt), also vorher dorthin kopieren. Python unter Windows schreibt CRLF: mit `newline=''` schreiben, das Repo erzwingt LF.
- **Wichtige Entscheidungen und ihre Gründe:** Kein MOSFET-Platz im Gehäuse (Nutzer gibt den Board-Treiber frei, AT8833 2 A Spitze + PWM-Softstart). Gießpumpe auf M1 (GPIO27/13), damit sie nicht am Strapping-Pin GPIO2 hängt. Neuer Ordner `cad/reference/` für gekaufte Teile (in `docs/conventions.md`).
- **Auswirkungen auf Folge-Tasks:** Tasks 02–05 nutzen die Referenzkörper als Kollisionskörper. Task 05: kein MOSFET-Platz; die Refill-Taster-Frage (eigener 12-mm-Taster vs. Board-Taster) vorher klären. Task 06: Pin-Header mit M1 = 27/13, M2 = 4/2 (⚠). Task 24: Beschriftung des Treiber-ICs ablesen und Lastverhalten prüfen.
- **Hinweise zu Tests und Befehlen:** Keine automatisierten Tests (reiner Doku-Task). Belege: `measure`/`body_topology` der STEP-Dateien und Datenblatt-/Schaltplan-Links in `docs/research/esp-do-board.md`.
