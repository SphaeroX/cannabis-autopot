# cannabis-autopot – Roadmap

Projektübergreifendes Gedächtnis. Agenten lesen diese Datei vor jedem Task und aktualisieren sie, wenn sich etwas ergibt, das über einen einzelnen Task hinausgeht. Regeln für die Arbeit: [AGENTS.md](AGENTS.md).

## Projektziel

Ein vollständig 3D-gedruckter, selbstgießender Topf für eine kleine Cannabispflanze (~3 L Erde), gesteuert von einem fertigen "ESP-DO"-ESP32-Board, mit Flutter-App und Telegram-Alarmen. Die Roadmap führt in vier Phasen zum fertigen Topf: CAD → Firmware mit Simulationsmodus → App → Betrieb mit echter Hardware.

**Was die Software tut:** Die Firmware misst die Bodenfeuchte kapazitiv und gießt portioniert per Peristaltikpumpe aus dem Tank unter dem Topf, aber nur in der Dunkelphase des Grow-Lights (Light-Gate mit Failsafe). Steigt die Feuchte nach dem Gießen nicht, gilt der Tank als leer: Die Pumpe wird gesperrt, die Status-LED auf dem Board blinkt und ein Telegram-Alarm geht raus. Ein Refill-Taster quittiert. Eine Luftpumpe belüftet den Tank im Duty-Cycle. Ein **Simulationsmodus** ersetzt Sensoren und Pumpen durch eine simulierte Pflanze (Zeitraffer, Tank leer, Tag/Nacht, Sensorfehler zuschaltbar). Er läuft auf dem Board, ohne etwas zu schalten, und als PC-Programm. Die Flutter-App (Android + iOS) richtet WLAN und Telegram per BLE ein und zeigt danach im lokalen WLAN (REST + mDNS) Status und Verlauf. Außerdem bietet sie Einstellungen, Kalibrierung, Sim-Regler, manuelles Gießen und OTA-Updates.

**Zielgruppe:** Ein einzelner Maker/Hobby-Entwickler für den eigenen Gebrauch (eine Pflanze, ein Topf).

**Nicht-Ziele:** kein eigenes PCB, kein Akku in V1, keine automatische Düngerdosierung und kein Dünger im Tank, kein Cloud-Backend, kein App-Push (Telegram ist der einzige Fernkanal), kein Tank-Füllstandssensor, keine Verwaltung mehrerer Töpfe.

## Aktueller Status

Stand: 2026-11-08 – Tasks 01–22 erledigt: Firmware komplett im Sim-Modus inkl. OTA mit Rollback; App komplett (BLE-Einrichtung, Dashboard, Sim-Panel, Einstellungen, Kalibrierung, Verlauf, "Jetzt gießen", Firmware-Update), gegen das echte Board geprüft. Als Nächstes: Handy-Test durch den Nutzer, danach Tasks 23–25 mit echter Hardware.

| Task | Titel | Status |
|---|---|---|
| 01 | Board und Teile vermessen | erledigt |
| 02 | CAD-Basis: Tank und Füße | erledigt |
| 03 | Erdtopf, Filtergitter, Kragen | erledigt |
| 04 | Tropfring und Pumpen-/Schlauchführung | erledigt |
| 05 | Elektronikgehäuse und Sensorhalter | erledigt |
| 06 | Firmware-Durchstich | erledigt |
| 07 | Konfiguration und NVS | erledigt |
| 08 | Feuchtemessung und Kalibrierung | erledigt |
| 09 | Light-Gate | erledigt |
| 10 | Gießzyklus und Luftpumpe | erledigt |
| 11 | Leertank, Fehlerreaktionen, Taster, Status-LED | erledigt |
| 12 | Pflanzensimulator und PC-Sim | erledigt |
| 13 | Sim-Modus auf dem Board | erledigt |
| 14 | WLAN- und BLE-Provisioning | erledigt |
| 15 | REST-API v1, mDNS, docs/api.md | erledigt |
| 16 | Telegram-Alarme | erledigt |
| 17 | App-Durchstich und BLE-Setup | erledigt (Handy-Test am Ende) |
| 18 | Dashboard und Sim-Panel | erledigt |
| 19 | Einstellungen und Kalibrierung | erledigt |
| 20 | Verlauf end-to-end | erledigt |
| 21 | Manuelles Gießen / Pumpentest | erledigt |
| 22 | OTA end-to-end | erledigt |
| 23 | Echte Sensoren | offen |
| 24 | Echte Pumpen | offen |
| 25 | Endmontage und echter Testlauf | offen |

Status ist `offen`, `läuft` (Datei trägt das Präfix `RUN_`) oder `erledigt` (Datei liegt in `Archiv/`). Die Tabelle wird beim Archivieren eines Tasks aktualisiert.

## Taskübergreifende Entwicklungsinfos

Globale Informationen, Architekturentscheidungen und Wissen, das für das gesamte Projekt gilt. Wird laufend ergänzt; jeden Eintrag mit dem Task kennzeichnen, aus dem er stammt.

- **[Roadmap-Planung] Stack und Regeln** stehen in der Root-`AGENTS.md` und in `docs/`: ESP-IDF via PlatformIO (C++17), Flutter (Android + iOS), SolidCraft-CAD, TDD verpflichtend, Python-Tooling nur aus `.venv`. Diese Datei wiederholt das nicht, sondern sammelt, was während der Tasks entsteht.
- **[Roadmap-Planung] Test-Orte:** Firmware-Tests in `firmware/test/test_<component>/`, App-Tests in `app/test/` (Tool-Konventionen, siehe `docs/testing.md`). Der Root-Ordner `tests/` ist nur für komponentenübergreifende Tests und Fixtures da, z. B. gemeinsame JSON-Beispiele für den API-Vertrag (`tests/api/`).
- **[Roadmap-Planung] Simulation zuerst:** Die gesamte Regel-Logik wird zuerst gegen eine simulierte Pflanze entwickelt und geprüft (Tasks 12–13). Echte Sensoren und Pumpen kommen erst in Tasks 23–24. Bis dahin ist der Sim-Modus der Default. Im Sim-Modus werden die Pumpen-GPIOs nie angesteuert.
- **[Roadmap-Planung] Messwert-Verlauf:** Ringpuffer im Flash auf dem Board (~7 Tage). Die App holt ihn ab und speichert länger (Task 20).
- **[Roadmap-Planung] Neue Abhängigkeiten** (PlatformIO-Libs, ESP-IDF-Komponenten außerhalb von ESP-IDF, pub-Pakete) nur nach Rückfrage beim Nutzer. Angenommene Abhängigkeiten in `docs/architecture.md` festhalten.
- **[Task 01] Referenzkörper für CAD:** Board, Peristaltikpumpe und Luftpumpe liegen als reverse-engineerte STEP-Modelle (3D-Scan des Nutzers) in `cad/reference/`. Maße stehen in `docs/hardware.md` ("Measured part dimensions"). SolidCraft darf nur in seinem Temp-Ordner öffnen: Dateien vorher dorthin kopieren.
- **[Task 01] Board ist 53,2 × 83,45 mm** (nicht UNO-Format 69 × 53). Lochbild 4 × Ø 3,2, unsymmetrisch. DC-Buchse (5,5 × 2,1) und USB-C an derselben Schmalseite, PCB-Antenne vermutlich auch dort.
- **[Task 01] Motortreiber und Pins (⚠ aus dem Schaltplan des verwandten Boards NULLLAB ESP32-UNO):** AT8833 (DRV8833-Typ), VM aus der DC-Buchse. GPIO27/13 → Gießpumpe, GPIO4/2 → Luftpumpe. **Korrektur Task 06:** Laut Aufdruck heißt der Stecker für GPIO27/13 **M2** und der für GPIO4/2 **M1**.
- **[Task 01] Entscheidung MOSFET-Reserve: nein.** Der Nutzer hat den Board-Treiber für beide Pumpen freigegeben. Begründung: AT8833/DRV8833 liefert 1,5 A RMS / 2 A Spitze pro Brücke bei 5 V, die Pumpe zieht im Lauf 0,4 A. Den 3-A-Anlauf begrenzt der PWM-Softstart; trippt der Überstromschutz (2–3,3 A) doch, schaltet der Treiber nur kurz ab und läuft wieder an. Das Gehäuse (Task 05) sieht keinen MOSFET-Platz vor. Der Nutzer testet den Anlauf in Task 24 unter Laborbedingungen (Labornetzteil mit Strombegrenzung); das Risiko eines defekten Boards trägt er bewusst. Falls Task 24 doch einen Treiberengpass zeigt, kommt ein kleines Modul außen an das Gehäuse (Rückfrage beim Nutzer).
- **[Task 01] Standardteile noch nicht gekauft:** Lichtsensor (ALS-PT19-Breakout), 12-mm-Taster und das Netzteil (5 V ≥ 3 A, 5,5 × 2,1) sind als typische Teile angenommen. Beim Kauf Maße in `docs/hardware.md` prüfen.
- **[Task 02] Stapelbauweise und Luftspalt:** Tank → Filtergitter auf der Innenkante → `air_gap_ring` (eigenes Teil auf dem Tankrand, Lippe hält das Gitter) → Erdtopf steht auf der Ringoberkante (z = 135,8 mm). Der Erdtopf braucht also keine Füße; Task 03 baut auf dieser Schnittstelle auf.
- **[Task 02] Druckregeln (Nutzerwunsch, Material PETG):** 0,6-mm-Düse, Wände so dünn wie möglich als Vielfache der Linienbreite (≈ 0,65 mm): wasserdicht 3 Linien = 2,0 mm, sonst 2 Linien = 1,3 mm, Böden/Deckel 4–6 Lagen à 0,3 mm. Steht in `docs/hardware.md`.
- **[Task 02] Druckprüfung gesammelt (Nutzerwunsch):** Tasks 02–05 werden komplett konstruiert und erst danach gemeinsam in PETG gedruckt. Die Druckprüfungen von 02–04 sind in die Akzeptanzkriterien von Task 05 verschoben; 02–04 werden nach CAD-Prüfung (measure, check_parameters) archiviert.
- **[Task 03] Topf-Aufbau:** einwandiger `soil_pot` (Ø 159,8) mit Kragenband und LST-Löchern steckt 8 mm tief im `air_gap_ring` auf einer Innenkante. Kein Zwischenraum zwischen Topf und Außenwand: Schläuche und Kabel laufen außen. Stapelhöhe 316 mm. Einfüllstutzen +X, Sensorkabel-Kerbe −X.
- **[Task 03] Parametrik:** Positionen (Lochkreise usw.) immer als Ausdruck an Durchmesser koppeln; Rebuild des Designs dauert inzwischen 1–2 min, `check_parameters` mehrere Minuten.
- **[Task 04] Seitenaufteilung am Topf:** Einfüllstutzen +X, Pumpenhalter (über den Rand gehängt) und Schlauchdurchführung (Ring + Gitter) +Y, Sensorkabel −X. Pumpe sitzt außen, nicht im Elektronikgehäuse.
- **[Task 04] Kollisionsprüfung:** `inspect.interference` liefert an gekrümmten Kontaktflächen Fehlalarme; Gegenprobe mit `solid.combine` (cut) an einer Kopie.
- **[Task 05 v2] Gestaltung:** Randband (U-Profil mit Kabelkanal) als durchgehendes Element oben; Elektronikgehäuse (−X) und Pumpengehäuse (+Y, Peristaltik- + Luftpumpe) hängen mit runder Rückseite am Topf und tragen ein Bandstück. Alle Kabel laufen im Bandkanal ins Gehäuse, Schläuche im Schacht bei 112,9°. DC/USB von unten. Alles stützenfrei (Fasen, Tropfenlöcher), schwarzes PETG. ⚠ Board-Antenne jetzt unten nahe der Erde: WLAN in Task 14/25 prüfen.
- **[Task 05] Luftpumpe:** hängt entkoppelt an der Öse ihrer Silikonhülle in einem Schacht direkt neben dem Elektronikgehäuse (210,5°, Teil von `rim_band_main`); eigene Luftschlauch-Röhre zur Ring-/Gitterkerbe bei 210,5°. Pumpengehäuse (+Y) enthält nur noch die Peristaltikpumpe.
- **[Task 05, erste Fassung, ersetzt]** Elektronik am Topf: Gehäuse an −X über den Rand gehängt, Board steht mit DC/USB-Kante oben (Antenne oben, Stecker von oben), Taster + LEDs im Deckel unten. Feuchtesensor-Hülse bei 215° (Elektrodenmitte 88 mm tief), Lichtsensor-Clip bei −Y, Luftpumpe hängt an einem Zapfen am Gehäuse. Kabelwege für Task 06 ff.: Sensorkabel durch die Randkerbe direkt ins Gehäuse, alle übrigen Kabel durch den Bodenschlitz.
- **[Task 02] CAD-Datei:** ein Design `cad/autopot.sc`, ein Körper pro Druckteil. SolidCraft speichert/öffnet nur in seinem Temp-Ordner: dort arbeiten, danach nach `cad/` kopieren. STEP in Einbaulage, STL in Drucklage (Bodies vor dem STL-Export mit `solid.move` drehen, danach `undo`).
- **[Roadmap-Planung] Sprache:** Die Roadmap-Dateien sind auf ausdrücklichen Wunsch des Nutzers deutsch. Code, Kommentare, `docs/` und Commit-Messages bleiben englisch.

## Auffälligkeiten & Details

Dinge, die global noch zu beachten sind: Besonderheiten, bekannte Einschränkungen, kleinere Details. Wird laufend ergänzt.

- **Board-Fakten mit ⚠** in `docs/research/esp-do-board.md` sind unbestätigt (Treiber-IC, Strombelastbarkeit, Versorgungsschiene M1/M2, Maße; DIP-Zuordnung seit Task 06 vom Aufdruck bestätigt). Wer darauf aufbaut, nennt die Annahme ausdrücklich. Task 01 und Task 24 lösen sie auf.
- **GPIO12 nie beim Boot high treiben** (Flash-Spannungs-Strap). GPIO2 hängt am Motor-Selector: prüfen, dass die Pumpe beim Boot nicht zuckt.
- **ADC2 ist mit aktivem WLAN unbrauchbar.** Analoge Sensoren nur an ADC1 (GPIO32–39).
- **RAM ist knapp** (klassischer ESP32 mit WLAN + BLE + TLS). Den BT-Speicher nach dem Provisioning freigeben (Task 14).
- **iOS-Builds brauchen macOS/Xcode.** Entwickelt wird unter Windows. App-Tests laufen plattformunabhängig, echte Geräte-Tests zunächst auf Android (Task 17).
- **Status-LED (entschieden 2026-11-08):** keine externen 5-mm-LEDs. Einzige Anzeige ist die blaue Board-LED **L13 an GPIO13** (per Blink-Test bestätigt: GPIO13 blinkt L13, GPIO2 nicht). Sie sitzt direkt über der roten Power-LED und ist durch ein Fenster im Gehäusedeckel sichtbar. Zustände werden per Blinkmuster unterschieden (Task 11). Sie blitzt beim Booten kurz auf (Pull-up), das ist harmlos.
- **Refill-Taster (entschieden 2026-11-08):** eigener 12-mm-Einbautaster in der Gehäusewand. Der Board-Taster ist Reset (EN), nicht als Eingang lesbar, und ein Neustart sieht auf dem klassischen ESP32 aus wie ein Power-On. Der Nutzer hat zugestimmt.
- **[Task 05] Druckprüfung offen:** Tasks 02–05 wurden ohne Probedruck abgeschlossen (Nutzerentscheidung). Der Nutzer druckt alles in schwarzem PETG. Zu prüfen: Tank dicht, Deckel und Belüftung, Ring-Lippe und Topf-Sitz, Blähton hält, Schlauchwege, Board/Taster passen, L13 durch das Deckelfenster sichtbar, Stecker von unten steckbar, Luftpumpe hängt frei. Befunde → Korrektur in `cad/autopot.sc`; spätestens in Task 25 abhaken.
- **[Task 06] Erster Flash bestätigt:** USB-UART ist ein CH340 (Windows braucht den WCH-Treiber CH341SER, Board = COM3). Flash ist **8 MB**, die Firmware nutzt bisher nur 4 MB (Warnung `Detected size(8192k) larger…` im Boot-Log). Für Verlauf (Task 20) und OTA (Task 22) die Flash-Größe in `sdkconfig` auf 8 MB stellen und eine eigene Partitionstabelle anlegen. Ein Reset über EN/RTS meldet `power-on`, nicht `external pin`. **Motorstecker laut Aufdruck: GPIO27/13 (DIP 1/2) = M2, GPIO4/2 (DIP 3/4) = M1** (umgekehrt zur alten Annahme). GPIO13 (blaue LED) hat nach Reset einen Pull-up und blitzt beim Booten. **Entscheidung (Nutzer): Pumpen nur vorwärts, DIP 1/3 ON, DIP 2/4 OFF**; Gießpumpe an M2 (GPIO27), Luftpumpe an M1 (GPIO4). Ein kleiner Vorwärts-Ruckler beim Boot ist akzeptiert (Prüfung mit echter Pumpe in Task 24). In der späteren Anleitung (Task 25) erwähnen.
- **[Task 07] Pumpen-Maximallaufzeit 30 s** (Nutzerentscheidung) ist eine feste Firmware-Obergrenze (`kPumpRuntimeCeilingS`); die Config kann sie nur senken. Config-Keys stehen in `docs/control-loop.md`; ungesetzte Keys = Default, ungültige werden geloggt und gelöscht.
- **[Task 13] Sim-Konsole auf dem Board:** `pio device monitor -p COM3`, Prompt `autopot>`, Befehle `speed`, `tank`, `soil`, `light`, `fault`, `button`, `status`, `help`. Start bei Sim-Zeit 20:00 mit ×60; erstes Gießen nach ≈ 4 min echt. Bis die App existiert, ist das der Weg, die Regelung am Board zu beobachten.
- **[Nach Task 22] Simulation im Zeitraffer:** Bei ×600/×3600 deckt ein Takt 60 s/360 s Steuerzeit ab; `step_sim` taktet deshalb während des Pumpens in 100-ms-Schritten (vorher pumpte die Sim-Pumpe dort nichts und es kam ein falsches TankEmpty). Verlaufszeitstempel laufen im Sim-Modus nach einem Neustart weiter, die App zeigt nur den neuesten zusammenhängenden Abschnitt. Wasserverbrauch des Modells auf ≈ 0,3 L/Tag angehoben (2 mV pro ml statt 6, vom Besitzer freigegeben): Erde 20–60 %, voller Tank ≈ 5½ Tage.
- **[Task 15] Windows blockiert gelegentlich frisch gebaute Test-Programme** (`WinError 4551`, Anwendungssteuerung): eine zufällige Suite zeigt `ERRORED` ohne Compilerfehler. Einzeln mit `-f` wiederholen. Nach Änderungen an `firmware/src/idf_component.yml` ggf. `firmware/managed_components/` löschen (PermissionError).
- **[Task 16] Bench-Betrieb:** `.env` enthält WLAN und Telegram; damit baut jede Firmware die Werte ein und überspringt die BLE-Einrichtung. Für den App-Test (Task 17) WLAN-Werte aus `.env` entfernen und am Board `wifi_reset` ausführen.
- **[Task 17] Entscheidungen:** App-ID `com.sphaerox.autopot`; Testgerät Android (iOS nur Tests); **kein API-Schutz** (Nutzer, auch für Pumpe und OTA); pub-Pakete in `docs/architecture.md`. Für den Handy-Test WLAN-Werte aus `.env` entfernen, Board neu flashen, `wifi_reset`.
- **Pumpe:** Sie ist bei Boot und nach Fehlern immer AUS, und jeder Lauf hat eine harte Maximallaufzeit (Root-`AGENTS.md`, Boundaries).
