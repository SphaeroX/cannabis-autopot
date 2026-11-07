# Task_22: OTA end-to-end

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_22.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Neue Firmware lässt sich aus der App aufspielen, mit zwei OTA-Slots und automatischem Rollback bei einem defekten Image. Danach muss das Board für Updates nicht mehr per USB-C angeschlossen werden.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Tasks 20 (Partitionstabelle mit zwei OTA-Slots) und 21 archiviert.
- **Relevantes Vorwissen:**
  - `docs/architecture.md`: OTA mit `esp_https_ota`, zwei OTA-Slots.
  - Partitionstabelle aus Task 20; Firmware-Version im Status (Task 15).
  - Entscheidung zur LAN-Authentifizierung (Task 15/21).

## Umfang

**Gehört dazu:**

- Firmware: Upload-Endpunkt (z. B. `POST /api/v1/ota`) mit Größenprüfung, Schreiben in den freien Slot, Umschalten, Neustart.
- Rollback: `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE`, Selbsttest nach Boot (WLAN, API, Logik) markiert das Image gültig, sonst Rollback.
- Versionsvergleich als Logik (kein Downgrade ohne Bestätigung).
- App `lib/ota/`: Datei `.bin` auswählen, Version anzeigen, hochladen mit Fortschritt, Ergebnis nach Neustart prüfen.
- `docs/api.md` und `docs/architecture.md` ergänzen.

**Gehört nicht dazu:**

- Bezug von Firmware aus einem Release-Server oder GitHub (privates Repo).

## Umsetzungsschritte

1. Entscheiden, wie die Firmware in die App kommt (Annahme: Datei auswählen und lokal hochladen); Paket für die Dateiauswahl freigeben lassen.
2. Tests für den Versionsvergleich und die Größenprüfung schreiben, dann implementieren.
3. Tests für die Selbsttest-Entscheidung (gültig/Rollback) schreiben, dann implementieren.
4. Upload-Endpunkt und Rollback in `firmware/src/` umsetzen; sdkconfig dokumentieren.
5. App-Tests für Upload-Ablauf und Fehleranzeige schreiben, dann implementieren.
6. Update A → B und ein absichtlich defektes Image (Selbsttest schlägt fehl) auf dem Board durchspielen und protokollieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Firmware `firmware/test/test_ota/`:
  - Neuere Version wird akzeptiert, ältere nur mit Bestätigung.
  - Zu große oder leere Images werden abgelehnt.
  - Ein fehlgeschlagener Selbsttest führt zur Entscheidung Rollback.
- App `app/test/ota/`:
  - Fortschritt und Abschluss werden angezeigt; Fehler des Servers erscheinen als Meldung.
  - Nach dem Neustart wird die neue Version im Status geprüft.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Ein Update per App von Version A auf B gelingt. Ein defektes Image wird nach dem Neustart automatisch zurückgerollt, und der Status zeigt wieder Version A.

## Offene Fragen / Annahmen

- Signierte Images (Secure Boot) sind nicht geplant; ggf. als spätere Option in `docs/project-brief.md` vermerken.
- Der Upload braucht die Authentifizierung aus Task 15/21, sonst kann jeder im LAN Firmware aufspielen.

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
