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

- Entscheidungen: Firmware kommt per Dateiauswahl in die App (`file_picker` 13.3.2, freigegeben) und wird mit `POST /api/v1/ota` hochgeladen. Keine Authentifizierung (Entscheidung des Besitzers). Versionen semantisch über `PROJECT_VER` (jetzt `0.22.0`), vorher war die Version der Git-Hash und damit nicht vergleichbar.
- Tests: Firmware `test/test_ota/` (12: Versionen, Header, Größe, Downgrade, Selbsttest) und 2 neue in `test_api` (Fixtures `tests/api/ota_*.json`); App `test/ota/` (4 Image, 6 Controller, 6 Seite), 4 Client-Tests, 1 Einstellungen-Test; gesamt 113 App-Tests grün.
- **Prüfprotokoll am Board (2026-11-08):** USB-Flash 0.22.0 (neuer Bootloader mit Rollback). OTA 0.22.0 → 0.22.1 per curl (31 s, Status zeigt 0.22.1); 0.22.1 → 0.22.2; 0.22.0 ohne `force` → `409 needs_confirm`; Zufallsdaten → `400 invalid_image`. **Defektes Image** 0.22.3 (`-DAUTOPOT_OTA_SELFTEST_FAIL`): seriell `self-test failed ... rolling back` → `Rollback to previously worked partition` → Status wieder 0.22.2. Zurück auf 0.22.0 mit `force=1`. App-Client live (`tool/smoke_ota.dart`): Fortschritt ≈ 3 %/s, 0.22.2 nach Neustart erkannt; ohne `force` `needs_confirm`, mit `force` 0.22.0.
- Gefundener Fehler am Board: Bei Ablehnung nach dem Header schloss der Server die Verbindung, während der Client noch sendete; der Client sah einen Reset statt der Antwort. Behoben: Restkörper lesen und verwerfen, dann antworten.
- Die App meldet "fertig", sobald die neue Version läuft; der Selbsttest kann danach noch bis 2 min zurückrollen (Hinweis im Text).

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** Firmware `lib/ota/` (Logik), `src/ota_update.*` (Upload, Selbsttest), Rollback im Bootloader, `PROJECT_VER`, Heartbeat `loop_ticks`, `http_api_running()`. App `lib/ota/` (Image-Prüfung, Controller, Seite in Einstellungen → Gerät), `ApiClient.uploadFirmware` mit echtem Fortschritt, `tool/smoke_ota.dart`. Abweichung: kein `esp_https_ota` (Pull), sondern Upload per POST, weil es keinen Update-Server gibt.
- **Learnings & Stolpersteine:** Bootloader-Optionen (Rollback) brauchen einmal einen USB-Flash. `sdkconfig.esp32dev` übernimmt neue Defaults nicht von selbst, wenn die Option dort schon als 'not set' steht: dort mit ändern. `http.StreamedRequest` hat keinen Gegendruck (Fortschritt springt auf 100 %); ein `BaseRequest` mit `async*`-Generator folgt dem Socket. file_picker 13 hat eine statische API (`FilePicker.pickFile`, `readAsBytes`). Heredocs mit Anführungszeichen in Git Bash brechen: Dateien mit dem Write-Tool schreiben.
- **Wichtige Entscheidungen und ihre Gründe:** Upload statt Pull (kein Server, privates Repo). Selbsttest: WLAN + REST + Control-Loop, 120 s Frist; ohne WLAN nach einem Update lieber zurückrollen, weil sonst kein weiteres OTA möglich wäre. Gleiche oder ältere Versionen nur mit Bestätigung (`force`).
- **Auswirkungen auf Folge-Tasks:** Tasks 23–25: Updates können jetzt per App statt USB laufen; vor jedem ausgegebenen Image `PROJECT_VER` erhöhen. Wird WLAN nach einem Update am Aufstellort nicht innerhalb von 2 min erreicht, rollt das Board zurück (gewollt). Die `history`-Partition bleibt bei OTA unberührt.
- **Hinweise zu Tests und Befehlen:** Firmware: `../.venv/Scripts/pio.exe test -e native -f test_ota -f test_api`. Board: `curl -X POST http://autopot.local/api/v1/ota --data-binary @.pio/build/esp32dev/firmware.bin` (`?force=1` für gleiche/ältere Version). Defektes Test-Image: `PLATFORMIO_BUILD_FLAGS=-DAUTOPOT_OTA_SELFTEST_FAIL ../.venv/Scripts/pio.exe run -e esp32dev`. App: `flutter test test/ota`, `dart run tool/smoke_ota.dart <host> <bin> [force]`.
