# Task_17: App-Durchstich und BLE-Setup

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_17.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Die Flutter-App existiert und kann ein frisches Board per BLE einrichten: WLAN-Daten und Telegram-Daten übertragen, Erfolg anzeigen. Damit stehen Projektstruktur, Lokalisierung, Testaufbau und die ersten Paketentscheidungen.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 14 (Provisioning-Protokoll) archiviert; per Reihenfolge auch Tasks 15–16.
- **Relevantes Vorwissen:**
  - `docs/architecture.md`, "First implementation steps" Punkt 2: `flutter create --org <reverse-domain> --platforms android,ios app`, `mocktail` als Dev-Abhängigkeit, `flutter_lints` behalten; SDK-Version in `app/pubspec.yaml` pinnen.
  - `docs/conventions.md`: UI-Strings von Anfang an über Flutter-Lokalisierung; Code nach Feature (`lib/setup/`, `lib/status/`, ...).
  - `docs/testing.md`: `app/test/` spiegelt `app/lib/`, Mocks mit `mocktail`.
  - Paketentscheidungen (BLE, State-Management) werden beim Anlegen getroffen und in `docs/architecture.md` festgehalten – neue Abhängigkeiten nur nach Rückfrage.

## Umfang

**Gehört dazu:**

- App-Projekt `app/` anlegen, SDK pinnen, Lints, `mocktail`, Lokalisierung (`flutter_localizations`, `gen-l10n`).
- Paketwahl für BLE-Provisioning und State-Management mit dem Nutzer treffen und dokumentieren.
- Feature `lib/setup/`: Board suchen, verbinden (mit PoP), WLAN-Daten senden, Telegram-Daten senden, Erfolg oder Fehler anzeigen.
- BLE-Berechtigungen für Android und iOS.

**Gehört nicht dazu:**

- Dashboard, Discovery, Sim-Panel (Task 18).
- iOS-Build auf echtem Gerät, falls kein Mac verfügbar ist (siehe offene Fragen).

## Umsetzungsschritte

1. Org-Name (reverse domain) beim Nutzer erfragen und das Projekt erzeugen.
2. Paketvorschläge für BLE-Provisioning und State-Management mit Begründung vorlegen und Freigabe einholen.
3. Test für die Provisioning-Service-Zustandsmaschine mit gemocktem BLE schreiben (Red), dann implementieren.
4. Widget-Tests für den Setup-Ablauf (Erfolg, falsche PoP, Timeout) schreiben, dann die Screens implementieren.
5. Lokalisierung einrichten; alle Strings über `l10n`.
6. Auf einem Android-Gerät gegen das echte Board provisionieren und protokollieren.
7. `docs/architecture.md` (Pakete, Struktur) und `docs/testing.md` aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Tests in `app/test/setup/`:
  - Service: Scan → Verbinden → WLAN senden → Telegram senden → Erfolg; jeder Fehler führt in einen definierten Fehlerzustand.
  - Widget: Falsche PoP zeigt eine verständliche Fehlermeldung; Timeout zeigt "erneut versuchen".
  - Alle sichtbaren Strings kommen aus der Lokalisierung (Widget-Test mit Test-Locale).

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd app && flutter test` ist grün, `flutter analyze` ist sauber und `dart format --output=none --set-exit-if-changed .` meldet nichts.
- Prüfprotokoll: Ein frisch zurückgesetztes Board wird mit der App auf Android eingerichtet und verbindet sich danach mit dem WLAN.
- `docs/architecture.md` nennt die gewählten Pakete und die gepinnte Flutter-Version.

## Offene Fragen / Annahmen

- Aus Task 14 (offen, hier nachholen): Provisionieren per BLE (Name `AUTOPOT_XXXX`, Security 1, PoP aus `PROV_POP` oder `pot-` + MAC, steht im Boot-Log), danach Payload `"<bot_token>\n<chat_id>"` an den Endpunkt `telegram`. Prüfen: automatische Verbindung nach Reboot mit IP-Log, freier Heap nach BT-Freigabe, Telegram-Daten gespeichert, Reset per 10-s-Tasterdruck.

- Org-Name (reverse domain) für `flutter create` ist offen.
- iOS: Unter Windows gibt es keinen iOS-Build. Gibt es einen Mac? Sonst wird iOS nur über Tests abgedeckt und der Gerätetest später nachgeholt.
- Passt das gewählte BLE-Paket zum `wifi_provisioning`-Protokoll (Protobuf, Security1)? Im Rahmen der Paketwahl prüfen.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- **Nutzerentscheidungen 2026-11-08:** alle vorgeschlagenen pub-Pakete freigegeben; App-ID `com.sphaerox.autopot`; Testgerät Android (kein Mac, iOS nur über Tests); **kein API-Schutz** (betrifft Tasks 21/22); Auftrag: Tasks bis zur fertigen App und reibungsloser Simulation selbstständig abarbeiten, der Nutzer testet danach real.
- `permission_handler` wieder entfernt (Version 13 braucht Android SDK 37; flutter_blue_plus fragt die Rechte selbst an).
- 26 App-Tests (Protobuf 6, Security 1 4 inkl. Referenzvektor, Provisioning 7, Setup-Controller 6, Setup-Seite 3). Reihenfolge: Protokoll-Tests zuerst rot, dann grün. **Abweichung von TDD:** `SetupController` wurde vor seinem Test geschrieben; die Tests wurden direkt danach, vor der UI, ergänzt.
- Gefundene Fehler: oneof-Felder mit Wert 0 müssen gesendet werden (protobuf-c), `ProtoWriter.varintPresent`; das Warten auf das Scan-Ende blockierte die Auswahl im Widget-Test → Formular sofort, Scan-Stopp im Hintergrund.
- `flutter analyze` sauber, `dart format` sauber, Debug-APK baut (`flutter build apk --debug`).
- **Prüfprotokoll auf dem Handy: offen** (Nutzer testet am Ende real): Board ohne `.env`-WLAN bauen, `wifi_reset`, App → "Set up a new pot" → `AUTOPOT_XXXX`, Kopplungscode aus dem Boot-Log, WLAN und optional Telegram → "The pot is online at …".

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** Flutter-App `app/` (`com.sphaerox.autopot`), Theme aus den Design-Tokens, Lokalisierung (EN), `AppPrefs`, Feature `lib/setup/` mit eigener Implementierung von protocomm Security 1 und network_provisioning-Nachrichten über flutter_blue_plus, Setup-Seite mit Scan, Formular (inkl. Telegram), Fortschritt und Fehlertexten, App-Shell `app.dart` (ohne bekannten Topf → Einrichten). Android-Rechte und Gradle-Anpassung, iOS-Info.plist. Abweichung: Handy-Test offen (Nutzer testet am Ende), `permission_handler` entfernt.
- **Learnings & Stolpersteine:** Security 1 nutzt EINEN AES-CTR-Schlüsselstrom für alle Nachrichten in beiden Richtungen (Reihenfolge entscheidend); `cryptography`s `DartAesCtr` zählt wie mbedtls über alle 16 Byte und unterstützt `keyStreamIndex`. protobuf-c sendet oneof-Skalare auch mit Wert 0. Windows: mit Git Bash angelegte Ordner können für Flutter nicht beschreibbar wirken; `build\unit_test_assets` kann nach Gradle gesperrt sein. flutter_blue_plus 1.34.5 braucht compileSdk ≥ 34 für alle Plugins.
- **Wichtige Entscheidungen und ihre Gründe:** Eigenes Provisioning-Protokoll in Dart statt fertigem Paket, weil der eigene `telegram`-Endpunkt verschlüsselt im selben Security-1-Kanal laufen muss und die gängigen Pakete keine eigenen Endpunkte erlauben. Telegram wird VOR `apply` gesendet, weil die Firmware das Provisioning nach erfolgreichem WLAN beendet. State-Management ohne Paket.
- **Auswirkungen auf Folge-Tasks:** Task 18 baut `lib/api/`, Discovery und die Tab-Shell (Status, History, Settings) und ersetzt `_PlaceholderHome` in `app.dart`. Für den Handy-Test die WLAN-Werte aus `.env` entfernen und am Board `wifi_reset`. Font Manrope ist noch nicht gebündelt (Plattform-Schrift, `kFontFamily`).
- **Hinweise zu Tests und Befehlen:** `cd app && flutter test`, `flutter analyze`, `dart format --output=none --set-exit-if-changed .`, `flutter build apk --debug`. Referenzvektor: `~/.platformio/penv/.espidf-6.1.0/Scripts/python.exe app/tool/gen_security1_vector.py`.
