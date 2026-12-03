# Task_16: Telegram-Alarme

> ## ⚠️ PFLICHT – BEVOR DU IRGENDETWAS ANDERES TUST
>
> 1. **Lies als Allererstes die Datei `AGENTS.md` im übergeordneten Ordner `Roadmap/`** (von hier: `../AGENTS.md`) und befolge sie strikt.
> 2. **Deine allererste Aktion** ist, diese Datei in `RUN_Task_16.md` umzubenennen, um den Task als laufend zu markieren. Das passiert **noch bevor irgendein Code geschrieben** wird.

## Ziel

Alarme erreichen den Nutzer auch unterwegs: Leerer Tank, Sensorfehler und ein unplausibler Lichtsensor lösen eine Telegram-Nachricht aus, entprellt und ohne Spam. Eine Entwarnung kommt, wenn der Zustand aufgehoben ist. Im Trockenlauf kommt eine echte Nachricht mit `[SIM]`-Präfix an.

## Kontext & Abhängigkeiten

- **Voraussetzung:** Task 15 archiviert (WLAN, Uhrzeit, Telegram-Daten in NVS aus Task 14).
- **Relevantes Vorwissen:**
  - `docs/architecture.md`: Telegram-Client über `esp_http_client` mit TLS und Zertifikats-Bundle.
  - `docs/control-loop.md`: Telegram ist der einzige Push-Kanal unterwegs.
  - `Notifier`-Ereignisse aus Task 11 (Eintritt/Aufhebung).

## Umfang

**Gehört dazu:**

- Logik-Komponente `firmware/lib/alarm_policy/`: Entprellung, Rate-Limit, Wiederholung nach N Stunden bei anhaltendem Zustand, Entwarnung.
- Nachrichtentexte (englisch, ohne Secrets), `[SIM]`-Präfix im Sim-Modus.
- Telegram-Adapter in `firmware/src/` (`esp_http_client`, `esp_crt_bundle`), kleine Warteschlange bei fehlendem WLAN.
- Verdrahtung `Notifier` → `alarm_policy` → Telegram-Adapter.

**Gehört nicht dazu:**

- Lokale Alarmanzeige in der App (Task 18).

## Umsetzungsschritte

1. Tests für Entprellung und Rate-Limit schreiben, dann `alarm_policy` implementieren.
2. Tests für Wiederholung und Entwarnung schreiben, dann implementieren.
3. Tests für Nachrichtentexte (inkl. `[SIM]`, keine Secrets) schreiben, dann implementieren.
4. Telegram-Adapter mit TLS-Bundle schreiben; Token nie loggen.
5. Warteschlange für Nachrichten ohne Verbindung ergänzen.
6. Im Trockenlauf "Tank leer" auslösen und den Empfang auf dem Handy vom Nutzer bestätigen lassen.
7. Heap während TLS beobachten und Werte notieren; `docs/architecture.md` aktualisieren.

## Tests

Alle Tests dieses Tasks werden permanent in den Test-Ordnern des Projekts abgelegt: `firmware/test/`, `app/test/` oder `tests/` im Hauptverzeichnis für komponentenübergreifende Tests (siehe `AGENTS.md`, Abschnitt 5).

- Native Tests in `firmware/test/test_alarm_policy/`:
  - Ein Ereignis erzeugt genau eine Nachricht, auch wenn es mehrfach gemeldet wird.
  - Mehr als X Nachrichten pro Stunde werden zurückgehalten.
  - Ein anhaltender Zustand wird nach N Stunden erneut gemeldet.
  - Die Aufhebung erzeugt eine Entwarnung.
  - Im Sim-Modus beginnen Texte mit `[SIM]`; kein Text enthält Token oder Chat-ID.

## Akzeptanzkriterien

Der Task gilt erst als fertig, wenn alle Punkte erfüllt und durch Tests oder einen konkreten Befehl belegt sind:

- `cd firmware && ../.venv/Scripts/pio.exe test -e native` ist grün, `../.venv/Scripts/pio.exe run -e esp32dev` baut, `clang-format --dry-run --Werror` ist sauber und `pio check -e esp32dev` meldet keine neuen Defekte.
- Prüfprotokoll: Im Trockenlauf kommt nach "Tank leer" genau eine Telegram-Nachricht an, nach Tasterquittung eine Entwarnung.
- Prüfprotokoll: Das serielle Log enthält weder Token noch Chat-ID.

## Offene Fragen / Annahmen

- Aus Task 15: Das Board ist im Bench-Betrieb über `.env` im WLAN (`autopot.local`); TLS-Heap prüfen (verbunden ≈ 174 KB frei, App 1,29 MB). Die Alarmzustände stehen auch in `GET /api/v1/status`.
- Aus Task 14: Token/Chat-ID liegen in NVS-Namespace `secrets` (`tg_token`, `tg_chat`), gesetzt über den BLE-Endpunkt `telegram`; Bench-Fallback `AUTOPOT_TELEGRAM_BOT_TOKEN`/`AUTOPOT_TELEGRAM_CHAT_ID`. `Notifier`-Implementierung ersetzt `LogNotifier` in `src/control_loop.cpp`.
- Werte für Rate-Limit und Wiederholungsintervall: Annahme max. 6 pro Stunde, Wiederholung alle 12 h. Mit dem Nutzer bestätigen.
- RAM-Engpass bei TLS: Wird der Heap knapp, Puffergrößen anpassen und das Ergebnis in `Roadmap/README.md` festhalten.

## Notizen zu diesem Task

Taskspezifische Informationen während der Arbeit hier festhalten. Taskübergreifendes gehört in `Roadmap/README.md`.

- Nutzer 2026-11-08: Rate-Limit 6/h und Wiederholung alle 12 h bestätigt. Annahme: Entprellung 30 s (Echtzeit).
- 10 native Tests in `firmware/test/test_alarm_policy/`, zuerst rot, dann im ersten Lauf grün. Gesamt 182 Tests grün. Build (RAM 20,4 %, App 1,45 MB mit TLS), `sim`, Format, `pio check` sauber.
- Board ohne Telegram-Daten (2026-11-08, Bench-WLAN): `telegram: not configured …`; `PUT /sim tank_empty` → 14,4 s `ALARM tank empty RAISED`, 44,5 s `push (not configured): [SIM] Autopot: tank empty. …` (genau 30 s Entprellung); `PUT /sim button` → 60,3 s `alarm tank empty resolved` und `push … [SIM] Autopot: tank refilled, watering resumes.`
- **Prüfprotokoll mit Telegram 2026-11-08** (Bot-Daten vom Nutzer in `.env`):
  - Log: `bench defaults: wifi=present telegram=present`, `telegram: credentials from .env bench defaults`.
  - `PUT /sim tank_empty` → 14,3 s `ALARM tank empty RAISED`, 44,3 s `push: [SIM] Autopot: tank empty. …`, 48,1 s `telegram: sent (93 chars), free heap 162252, min 117464`.
  - `PUT /sim button` → 60,4 s `alarm tank empty resolved`, `push: [SIM] Autopot: tank refilled, watering resumes.`, 61,5 s `telegram: sent (47 chars)`.
  - **Nutzer bestätigt:** genau diese zwei Nachrichten auf dem Handy erhalten.
  - Token und Chat-ID: 0 Treffer im seriellen Log und im Build-Log (grep).
  - Heap: minimal 117 KB frei während TLS, danach ≈ 162 KB; keine Puffer-Anpassung nötig.

## Abschluss-Checkliste

Reihenfolge und Details stehen in `AGENTS.md`, Abschnitt "Abschluss- und Archivierungs-Workflow".

- [x] Alle Akzeptanzkriterien erfüllt, Tests liegen permanent in den Test-Ordnern (siehe `AGENTS.md`, Abschnitt 5) und laufen grün
- [x] Abschnitt "Erkenntnisse für Folge-Agenten" unten ausgefüllt
- [x] Folge-Tasks und `Roadmap/README.md` geprüft und bei Bedarf angepasst
- [x] Datei ohne `RUN_` nach `Roadmap/Archiv/` verschoben

## Erkenntnisse für Folge-Agenten

Vor der Archivierung vom Agenten auszufüllen. Schreibe so, dass ein Agent, der diesen Task nie gesehen hat, davon bei späteren Tasks profitiert:

- **Umgesetzt (und Abweichungen vom Plan):** `firmware/lib/alarm_policy/` (`AlarmPolicy`: Entprellung 30 s, eine Nachricht pro Eintritt, Erinnerung alle 12 h, Entwarnung nur nach gemeldetem Alarm, max. 6 pro rollender Stunde; `format_alarm_message` mit `[SIM]`-Präfix), `firmware/src/telegram.*` (Worker-Task, Queue mit 8 Nachrichten, HTTPS über `esp_http_client` + Zertifikats-Bundle, wartet auf WLAN, Wiederholung alle 30 s), `PushNotifier` im Control-Loop statt `LogNotifier`, `network_is_connected()`. Abweichung: keine.
- **Learnings & Stolpersteine:** Die Alarm-Policy läuft auf Echtzeit, nicht auf Zeitraffer-Zeit (sonst würden 30 s Entprellung bei ×600 zu 50 ms). Nach dem Löschen von `managed_components/` muss CMake neu konfigurieren (`touch firmware/CMakeLists.txt`), sonst fehlen `mdns.h` und `network_provisioning/manager.h`. Telegram nimmt eine Nachricht erst an, wenn man dem Bot einmal geschrieben hat.
- **Wichtige Entscheidungen und ihre Gründe:** 4xx-Antworten (außer 429) werden verworfen, weil Wiederholen bei falschem Token nicht hilft; Netzfehler, 5xx und 429 werden alle 30 s wiederholt. URL, Token und Chat-ID werden nie geloggt, nur Länge und Heap.
- **Auswirkungen auf Folge-Tasks:** Task 17: Die App setzt Token/Chat-ID über den BLE-Endpunkt `telegram` (NVS `secrets` hat Vorrang vor `.env`). Für den App-Test die Bench-Werte aus `.env` entfernen, sonst überspringt die Firmware die BLE-Einrichtung. Task 18: Alarme lokal über `GET /api/v1/status`. Task 25: Echtbetrieb ohne `[SIM]`.
- **Hinweise zu Tests und Befehlen:** `cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_alarm_policy`. Board: `curl -X PUT -d '{"tank_empty": true}' http://autopot.local/api/v1/sim`, nach 30 s kommt die Nachricht; `{"tank_empty": false, "button": true}` schickt die Entwarnung.
