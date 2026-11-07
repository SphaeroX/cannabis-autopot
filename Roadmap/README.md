# cannabis-autopot – Roadmap

Projektübergreifendes Gedächtnis. Agenten lesen diese Datei vor jedem Task und aktualisieren sie, wenn sich etwas ergibt, das über einen einzelnen Task hinausgeht. Regeln für die Arbeit: [AGENTS.md](AGENTS.md).

## Projektziel

Ein vollständig 3D-gedruckter, selbstgießender Topf für eine kleine Cannabispflanze (~3 L Erde), gesteuert von einem fertigen "ESP-DO"-ESP32-Board, mit Flutter-App und Telegram-Alarmen. Die Roadmap führt in vier Phasen zum fertigen Topf: CAD → Firmware mit Simulationsmodus → App → Betrieb mit echter Hardware.

**Was die Software tut:** Die Firmware misst die Bodenfeuchte kapazitiv und gießt portioniert per Peristaltikpumpe aus dem Tank unter dem Topf, aber nur in der Dunkelphase des Grow-Lights (Light-Gate mit Failsafe). Steigt die Feuchte nach dem Gießen nicht, gilt der Tank als leer: Die Pumpe wird gesperrt, die rote LED blinkt und ein Telegram-Alarm geht raus. Ein Refill-Taster quittiert. Eine Luftpumpe belüftet den Tank im Duty-Cycle. Ein **Simulationsmodus** ersetzt Sensoren und Pumpen durch eine simulierte Pflanze (Zeitraffer, Tank leer, Tag/Nacht, Sensorfehler zuschaltbar). Er läuft auf dem Board, ohne etwas zu schalten, und als PC-Programm. Die Flutter-App (Android + iOS) richtet WLAN und Telegram per BLE ein und zeigt danach im lokalen WLAN (REST + mDNS) Status und Verlauf. Außerdem bietet sie Einstellungen, Kalibrierung, Sim-Regler, manuelles Gießen und OTA-Updates.

**Zielgruppe:** Ein einzelner Maker/Hobby-Entwickler für den eigenen Gebrauch (eine Pflanze, ein Topf).

**Nicht-Ziele:** kein eigenes PCB, kein Akku in V1, keine automatische Düngerdosierung und kein Dünger im Tank, kein Cloud-Backend, kein App-Push (Telegram ist der einzige Fernkanal), kein Tank-Füllstandssensor, keine Verwaltung mehrerer Töpfe.

## Aktueller Status

Stand: 2026-11-07 – Roadmap angelegt, noch kein Task begonnen.

| Task | Titel | Status |
|---|---|---|
| 01 | Board und Teile vermessen | offen |
| 02 | CAD-Basis: Tank und Füße | offen |
| 03 | Erdtopf, Filtergitter, Kragen | offen |
| 04 | Tropfring und Pumpen-/Schlauchführung | offen |
| 05 | Elektronikgehäuse und Sensorhalter | offen |
| 06 | Firmware-Durchstich | offen |
| 07 | Konfiguration und NVS | offen |
| 08 | Feuchtemessung und Kalibrierung | offen |
| 09 | Light-Gate | offen |
| 10 | Gießzyklus und Luftpumpe | offen |
| 11 | Leertank, Fehlerreaktionen, Taster, LEDs | offen |
| 12 | Pflanzensimulator und PC-Sim | offen |
| 13 | Sim-Modus auf dem Board | offen |
| 14 | WLAN- und BLE-Provisioning | offen |
| 15 | REST-API v1, mDNS, docs/api.md | offen |
| 16 | Telegram-Alarme | offen |
| 17 | App-Durchstich und BLE-Setup | offen |
| 18 | Dashboard und Sim-Panel | offen |
| 19 | Einstellungen und Kalibrierung | offen |
| 20 | Verlauf end-to-end | offen |
| 21 | Manuelles Gießen / Pumpentest | offen |
| 22 | OTA end-to-end | offen |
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
- **[Roadmap-Planung] Sprache:** Die Roadmap-Dateien sind auf ausdrücklichen Wunsch des Nutzers deutsch. Code, Kommentare, `docs/` und Commit-Messages bleiben englisch.

## Auffälligkeiten & Details

Dinge, die global noch zu beachten sind: Besonderheiten, bekannte Einschränkungen, kleinere Details. Wird laufend ergänzt.

- **Board-Fakten mit ⚠** in `docs/research/esp-do-board.md` sind unbestätigt (Treiber-IC, Strombelastbarkeit, Versorgungsschiene M1/M2, DIP-Zuordnung, Maße). Wer darauf aufbaut, nennt die Annahme ausdrücklich. Task 01 und Task 24 lösen sie auf.
- **GPIO12 nie beim Boot high treiben** (Flash-Spannungs-Strap). GPIO2 hängt am Motor-Selector: prüfen, dass die Pumpe beim Boot nicht zuckt.
- **ADC2 ist mit aktivem WLAN unbrauchbar.** Analoge Sensoren nur an ADC1 (GPIO32–39).
- **RAM ist knapp** (klassischer ESP32 mit WLAN + BLE + TLS). Den BT-Speicher nach dem Provisioning freigeben (Task 14).
- **iOS-Builds brauchen macOS/Xcode.** Entwickelt wird unter Windows. App-Tests laufen plattformunabhängig, echte Geräte-Tests zunächst auf Android (Task 17).
- **Pumpe:** Sie ist bei Boot und nach Fehlern immer AUS, und jeder Lauf hat eine harte Maximallaufzeit (Root-`AGENTS.md`, Boundaries).
