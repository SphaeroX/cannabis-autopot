# Tech Stack and Architecture

> When to read: before structural changes, new components or new dependencies.

## Repository layout (monorepo)

| Folder | Content |
|---|---|
| `firmware/` | PlatformIO project, ESP-IDF, C++17 |
| `app/` | Flutter app (created by the first implementation step) |
| `cad/` | SolidCraft design file(s) plus exported STEP/STL of every printed part (created with the first CAD work) |
| `docs/` | Project documentation; `docs/research/` holds background research |

## Firmware

- **Framework:** ESP-IDF via PlatformIO (`firmware/platformio.ini`), language **C++17**.
  The board is the "ESP-DO" (classic ESP32, `board = esp32dev`).
  - Platform pinned to **`platformio/espressif32 @ 8.0.0`** (ESP-IDF 6.1.0, Xtensa GCC 15.2).
    Change it only on purpose and rebuild everything.
  - Project layout: `firmware/CMakeLists.txt` (ESP-IDF project), `firmware/src/CMakeLists.txt`
    (main component, globs `src/`), entry point `app_main` in `firmware/src/main.cpp`.
    Logic components in `firmware/lib/` are built by PlatformIO's library finder when
    `src/` includes them.
  - Generated `firmware/sdkconfig.esp32dev` is versioned so builds are reproducible. It is
    generated from **`firmware/sdkconfig.defaults`** (8 MB flash, custom partition table,
    BLE-only Bluetooth with NimBLE, protocomm security 1). After changing the defaults, delete
    `sdkconfig.esp32dev` and rebuild (existing values are not overwritten otherwise).
  - **Partition table** `firmware/partitions.csv` (Task 14): nvs 0x9000 (24 KB, unchanged
    offset), otadata, phy_init, **ota_0 / ota_1 3 MB each** (Task 22), `history` 1.9 MB raw
    data partition (subtype 0x40) reserved for the measurement ring buffer (Task 20).
- **Architecture: logic core + hardware adapters.**
  - `firmware/lib/<component>/` holds **hardware-independent logic**:
    - the watering state machine
    - empty-tank detection
    - the light gate
    - filters, calibration math and config validation

    No ESP-IDF includes are allowed here, so the code compiles and is tested on the PC
    (`native` env).
  - `firmware/src/` holds ESP-IDF adapters and wiring:
    - ADC with `adc_cali`, motor PWM (LEDC), GPIO/button/status LED
    - NVS config, Wi-Fi, BLE provisioning, HTTP REST server, mDNS
    - Telegram client (`esp_http_client` over TLS with the certificate bundle), see
      "Alarms and Telegram" below
    - OTA (upload over the REST API into the free slot with `esp_ota_ops`, rollback)

    Adapters talk to the core through small interfaces (time source, sensor reader,
    pump driver, notifier, config store), so the core can be tested with fakes.
  - Components so far: `lib/pump_safety/` (hard runtime cap), `lib/config/` (config
    struct, field table, validation, load/save via the `ConfigStore` interface),
    `lib/moisture/` (median, mV → %, calibration check, fault classification, measurement
    via the `SensorReader` interface: power, settle delay, read mV), `lib/light_gate/`
    (rolling 24 h maximum, dark confirmation, plausibility, failsafe window),
    `lib/watering/` (state machine, `PumpDriver` interface, soft start), `lib/air_pump/`
    (duty cycle), `lib/safety/` (TankEmpty, fault block, `Notifier` interface, button
    debounce, status LED blink patterns). Adapter `src/io_panel.*` reads the refill button
    and drives the status LED L13.
  - `lib/runtime/` (`Runtime`) wires light gate, watering controller, safety supervisor and
    air pump to the interfaces (`SensorReader`, `LightSensor`, `PumpDriver`, `Notifier`).
    It runs on control time (possibly accelerated); LED blinking and button debouncing use
    real time and stay with the caller. Light is sampled every 60 s of control time.
- **Simulation** (`lib/plant_sim/`, hardware-free):
  - `PlantModel`: soil drying (30 mV/h with light, 10 mV/h dark), pumped water arrives at
    the sensor after 10 min (2 mV per absorbed ml: the ~1700 mV sensor range spans ~850 ml,
    so the plant uses ~300 ml/day as in `docs/research/pot-size.md`; a 50 ml portion lowers
    the reading by ~80 mV; a full tank lasts ~5½ days, checked with the PC sim over 8 days), tank volume (1600 ml of 1650), 20 % runoff back
    to the tank (only the other 80 % wets the soil), photoperiod 18/6 from 06:00 with override, fault injection (moisture
    unplugged 20 mV, light saturated 3300 mV / open 0 mV). All values are estimates.
  - `AcceleratedClock` (time-lapse factor, continuous across changes) and the adapters
    `SimSensorReader`, `SimLightSensor`, `SimPumpDriver` (never touch hardware).
  - PC program `firmware/sim/main.cpp`, PlatformIO env **`sim`** (native, `build_src_filter`
    takes only `sim/`): runs `Runtime` + `PlantModel` and prints a timeline or CSV.
- **Runtime on the board** (Task 13):
  - `app_main` (boot, pins LOW, NVS, config) then `start_control_loop(config)`
    (`src/control_loop.*`): one FreeRTOS task "control" (6 KB stack, priority 5) ticks every
    100 ms real time. Control time = `AcceleratedClock` over `esp_timer` (default ×60).
    Per tick: apply queued console commands, debounce the refill button (real time), then
    in sim mode `step_sim` (`lib/runtime/sim_step.*`): one model advance + `Runtime::tick`,
    but while the pump runs steps of 100 ms control time, so the pumped volume, soft start
    and hard maximum stay exact at ×600/×3600 (one real tick is 60 s/360 s of control time
    there; before this fix the pump delivered nothing and the evaluation raised a false
    TankEmpty). Real mode: `Runtime::tick`. Then manual runs, log every state change with the simulated time,
    drive the status LED L13 with `led_on(status, real time)`.
  - **Modes** (`op_mode`): `sim` (default) wires the simulated plant; the pump GPIOs are
    never driven. `real` uses `NullPumpDriver` and logs that the hardware adapters are
    missing (sensors stay simulated) until Tasks 23/24. `select_pump_driver` makes the choice.
  - **Serial sim console** (`src/sim_console.*`): `esp_console` REPL on UART0 (prompt
    `autopot>`), commands `speed`, `tank`, `soil`, `light`, `fault`, `button`, `status`
    (`help` lists them). Lines go through a FreeRTOS queue to the control task; parsing and
    applying are hardware-free (`lib/plant_sim/sim_command.*`).
  - Alarms are logged by `LogNotifier` (Telegram in Task 16). The air pump schedule is
    only logged (no air pump output yet). Adapter
    `src/nvs_config_store.*` implements `ConfigStore` on NVS; `app_main` initialises NVS
    (erases and re-inits on `NO_FREE_PAGES`/`NEW_VERSION_FOUND`), loads and logs the config.
- **Provisioning** (Task 14, `src/network.*`, logic in `lib/connectivity/`):
  - `wifi_provisioning` is no longer part of ESP-IDF 6.1; its successor
    **`espressif/network_provisioning` 1.3.2** comes from the ESP Component Registry
    (`firmware/src/idf_component.yml`, resolved versions in `firmware/dependencies.lock`).
  - Decision at boot: stored Wi-Fi credentials → connect; else bench credentials from `.env`
    (`AUTOPOT_WIFI_SSID/PASSWORD`, kept in Wi-Fi RAM storage only, never persisted) →
    connect; else BLE provisioning.
  - BLE: device name `AUTOPOT_XXXX` (last two MAC bytes), **security 1 with a proof of
    possession**: `PROV_POP` from `.env` (not logged) or `pot-` + last four MAC bytes in hex
    (printed in the boot log). Custom endpoint **`telegram`**: payload
    `"<bot_token>\n<chat_id>"`, reply `ok`/`error`; stored in the NVS namespace **`secrets`**
    (`tg_token`, `tg_chat`), separate from the config namespace.
  - The BT memory is released when provisioning ends or is not needed (`FREE_BTDM`);
    re-provisioning therefore needs a restart. Free heap is logged (≈ 190 KB before start,
    ≈ 133 KB while BLE provisioning runs).
  - Reconnect with exponential backoff 1 s → 60 s; SNTP (`pool.ntp.org`) with
    `TZ = CET-1CEST,M3.5.0,M10.5.0/3` (Europe/Berlin) once connected. The light gate gets
    local minutes from SNTP in `real` mode (`-1` until synced), the simulated day in `sim`.
  - Reset: hold the refill button 10 s or type `wifi_reset` in the console → Wi-Fi and
    Telegram credentials are erased (`esp_wifi_restore`, NVS `secrets`), restart.
- **Local API:** REST/JSON over HTTP on the LAN, discovered via mDNS. It serves the app's
  status, history, config, manual pump and OTA endpoints. Contract: [api.md](api.md).
  - `lib/api/` (hardware-free, Task 15): `json_flat.*` (flat JSON reader/writer, fixed
    buffers, no heap; the API only uses flat objects, so no JSON library is needed) and
    `api.*` (status/config/sim payloads, all-or-nothing PUT validation, field error lists).
  - `src/http_api.*`: `esp_http_server` (part of ESP-IDF) on port 80, started on the first
    `IP_EVENT_STA_GOT_IP`; mDNS (`espressif/mdns`) as `autopot.local`, `_autopot._tcp`.
  - `src/api_state.h`: the control task writes a status/sim snapshot under a mutex every
    tick; handlers copy it. Sim PUTs are queued as `SimCommand`s and applied by the control
    task. Config PUTs are saved to NVS and apply after a restart.

## Alarms and Telegram (Task 16)

- `SafetySupervisor` raises/resolves alarms once per change (`Notifier`). The board's
  `PushNotifier` (`src/control_loop.cpp`) logs them and feeds `lib/alarm_policy/`
  (`AlarmPolicy`, real time): 30 s debounce, one message per raise, reminder every 12 h,
  all-clear only after an announced raise, at most 6 messages per rolling hour (due ones
  wait). Texts: `format_alarm_message`, English, `[SIM] ` prefix in sim mode, no secrets.
- `src/telegram.*`: worker task (8 KB stack, priority 4) with a queue of 8 messages; POST
  `https://api.telegram.org/bot<token>/sendMessage` via `esp_http_client` with
  `esp_crt_bundle_attach`; waits for Wi-Fi (`network_is_connected()`), retries every 30 s on
  network/5xx/429 errors, drops on other 4xx. Credentials: NVS `secrets` (`tg_token`,
  `tg_chat`) or the `.env` bench defines. Token, URL and chat id are never logged.

## App

- **Flutter (Dart), Android + iOS**, one codebase. Created in Task 17 with
  `flutter create --org com.sphaerox --project-name autopot --platforms android,ios`
  (application id **`com.sphaerox.autopot`**). SDK constraint `>=3.13.0 <4.0.0`, Flutter
  `>=3.47.0` (developed with 3.47.9 stable). Test device: Android; iOS is covered by the
  shared Dart tests only (no Mac).
- Talks BLE only for setup. Afterwards it uses HTTP to the pot on the local network.
- Notifications in the app are local only, shown while it can reach the pot. There is no push service.
- **State management:** Flutter's own `ChangeNotifier`/`ListenableBuilder`, no package.
- **Structure** (`app/lib/`, by feature): `ui/theme.dart` (design tokens → two `ThemeData`
  + `AutopotColors` extension), `l10n/` (English ARB, `gen-l10n`), `core/app_prefs.dart`
  (pot address and theme on the phone), `setup/` (BLE provisioning), later `status/`,
  `sim/`, `settings/`, `calibration/`, `history/`, `pump/`, `ota/`, `api/`.
- **BLE provisioning in Dart** (`lib/setup/`): `protobuf.dart` (minimal proto3 writer/reader),
  `prov_messages.dart` (protocomm session/sec1 and network_config messages, field numbers
  from the `.proto` files), `security1.dart` (X25519 + SHA-256(PoP) XOR + AES-256-CTR with
  the device random as full 128-bit counter, **one keystream for all messages in both
  directions**, as in Espressif's `esp_prov`), `provisioning.dart` (session → Wi-Fi config →
  `telegram` endpoint → apply → status polling), `ble_driver.dart` (flutter_blue_plus:
  scan for `AUTOPOT_*`, service `1775244d-6b43-439b-877c-060f2d9bed07`, endpoints found by
  their 0x2901 user descriptors, write-then-read per exchange, MTU 512 on Android).
  The security-1 implementation is checked against a vector generated with the ESP-IDF
  Python and Espressif's algorithm (`app/tool/gen_security1_vector.py`).
- **Status and discovery (Task 18):** `lib/api/` (pure Dart: `models.dart` strict typed
  parsing, `api_client.dart` on `http`, `discovery.dart` mDNS browse of `_autopot._tcp`
  → SRV → A record), `lib/status/` (`StatusController` polls every 5 s while visible, loads
  the config once and the sim state in sim mode; `StatusPage`: header with connection line
  and chips, alert banners, moisture ring with threshold tick and next action, 2 × 2 tiles),
  `lib/sim/sim_panel.dart` (time-lapse ×1/×60/×600/×3600, empty/fill tank, light override,
  faults, dry soil, refill button), `lib/home/` (`ConnectPage`: discovery list, manual
  address, "set up a new pot"; `HomeShell`: Status / History / Settings tabs).
  Android holds a Wi-Fi multicast lock while browsing (`MainActivity.kt`, channel
  `autopot/multicast`). `multicast_dns` cannot start on Windows (socket option error
  10042), so discovery is only checked on the phone.
- **Settings and calibration (Task 19):** `lib/settings/` (`SettingsController` loads config
  and `GET /config/schema`, validates with the firmware's own ranges, saves single keys;
  `SettingsPage`: Appearance on the phone, Watering, Light gate, Air pump, Sensor, Device,
  bottom sheet per value with local and server field errors, restart hint and button,
  "Forget this pot"), `lib/calibration/calibration_page.dart` (dry/wet readings via
  `POST /calibration`). Firmware: calibration requests go through a queue to the control
  task, which measures fresh, validates (`apply_calibration`) and saves to NVS;
  `POST /restart` restarts after 0.5 s. Config changes apply after a restart.
- **OTA (Task 22):** firmware `lib/ota/` (semantic version parse/compare, app header
  check `read_image_version`, size and downgrade rules `check_ota`, self-test decision),
  adapter `src/ota_update.*` (`POST /api/v1/ota` streams 4 KB chunks with
  `OTA_WITH_SEQUENTIAL_WRITES`; self-test task on a "pending verify" image checks Wi-Fi,
  `http_api_running()` and the control-loop heartbeat `ApiState::loop_ticks`, then
  `esp_ota_mark_app_valid_cancel_rollback` or `..._invalid_rollback_and_reboot` after
  120 s). `CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE=y` (bootloader must be flashed once over
  USB). Version: `PROJECT_VER` in `firmware/CMakeLists.txt`. Test build with a failing
  self-test: `PLATFORMIO_BUILD_FLAGS=-DAUTOPOT_OTA_SELFTEST_FAIL`. No pull from a release
  server and no signed images (non-goals). App `lib/ota/` (`FirmwareImage` reads the version
  from the file, `OtaController` upload → restart → version check, `OtaPage` from Settings →
  Device; older/unknown versions need a confirmation and are sent with `force=1`).
  `ApiClient.uploadFirmware` streams the body from a generator so progress follows the socket.
- **Manual watering (Task 21):** `WateringController::start_manual` (run not evaluated,
  override keeps it running while `pump_allowed` is false), `Runtime::request_manual`
  (TankEmpty / moisture fault lock, busy, cap), `POST /api/v1/pump-test` through a length-1
  queue pair to the control task (like calibration). App `lib/pump/WaterNowCard` on the
  status tab (`HomeShell.defaultStatusExtras`): amount dialog with the configured portion,
  then a second, red override dialog when the pot refuses.
- **History (Task 20):** firmware `lib/history/` (16-byte `HistoryRecord` with CRC-8,
  `HistoryLog` ring buffer over the `history` partition through `FlashBackend`: entering a
  sector erases it, torn records are skipped and never rewritten, seq → slot is computed,
  mount reads 1 KB blocks; `HistorySampler` every 10 min control time with the pumped ml),
  adapter `src/history_store.*` (`esp_partition`), `GET /api/v1/history`. 480 sectors ×
  256 records ≈ 122 000 records (> 2 years). App `lib/history/` (`HistoryRepository` syncs
  pages since the last seq, dedupes, detects an erased pot, keeps ≤ 20 000 records in a
  JSON file per pot; `HistoryPage` with 24 h / 7 d / 30 d, moisture line in % with
  calibration, watering dots, dark phases as a band; `TrendCard` on the status screen).
- **Android build:** BLE/location permissions and cleartext HTTP in `AndroidManifest.xml`;
  `android/build.gradle.kts` compiles all library plugins against API 36 (flutter_blue_plus
  1.34.5 targets 33, its AndroidX dependencies need ≥ 34).

### Accepted app packages (owner, 2026-11-08, Task 17; pinned exactly in `app/pubspec.yaml`)

| Package | Version | Use |
|---|---|---|
| `flutter_blue_plus` | 1.34.5 | BLE scan/connect/GATT for provisioning (also requests the Android BLE permissions) |
| `cryptography` | 2.9.0 | X25519, SHA-256, AES-CTR for protocomm security 1 |
| `http` | 1.6.0 | REST client |
| `multicast_dns` | 0.3.3+1 | mDNS discovery of `_autopot._tcp` |
| `shared_preferences` | 2.5.6 | pot address and theme on the phone |
| `path_provider` | 2.1.6 | local history storage |
| `fl_chart` | 1.3.0 | history charts |
| `file_picker` | 13.3.2 | choosing the firmware file for OTA |
| `intl` | 0.20.3 | localisation (with `flutter_localizations`) |
| `flutter_lints` (dev) | 6.0.0 | lints |
| `mocktail` (dev) | 1.0.5 | mocks in tests |

`permission_handler` was approved but removed again: version 13 requires Android SDK 37,
and `flutter_blue_plus` handles the BLE permission requests itself.

## CAD

- Modelled with **SolidCraft** (driven by the agent through its tool interface).
- Versioned: the native design file **`cad/autopot.sc`** (one design, one body per printed
  part) plus STEP and STL exports per printed part in `cad/export/`. Reference bodies of
  bought parts live in `cad/reference/`.
  G-code is not versioned.
- Geometry baseline and constraints: [hardware.md](hardware.md).

## Environment

- **Python tooling venv:** `.venv/` in the repo root holds PlatformIO and clang-format
  (pinned in `requirements-dev.txt`). Always run them from `.venv`, never from a global
  install. Windows: `.venv/Scripts/pio.exe`; Linux/macOS: `.venv/bin/pio`.
  - **Create `.venv` with Python ≤ 3.14.** PlatformIO builds ESP-IDF's own Python env
    with the interpreter that runs `pio`, and ESP-IDF 6.1 needs `pydantic-core`, which
    does not support Python 3.15 yet (the build fails with "No module named
    'idf_component_manager'"). On this machine `.venv` is created from PlatformIO's bundled
    Python 3.11: `~/.platformio/python3/python.exe -m venv .venv`, then the usual
    `pip install -r requirements-dev.txt`. After switching the interpreter, delete
    `~/.platformio/penv/.espidf-*` so PlatformIO recreates it.
- **Flutter SDK:** the global Flutter stable install (3.47 at setup). Pin the version in
  `app/pubspec.yaml` (`environment`) when the app is created.
- **Secrets:** at runtime, Wi-Fi and Telegram credentials live only in NVS and are entered
  through the app.
  - For bench development, optional defaults come from the root `.env`. The template is
    [`.env.example`](../.env.example) and lists the variables.
  - The PlatformIO hook `firmware/scripts/load_env.py` (`extra_scripts = pre:…`, env
    `esp32dev` only) turns every non-empty known variable into a define
    `AUTOPOT_<NAME>` (string). It prints only variable names. Builds without `.env` or
    with empty values work unchanged. A verbose build (`pio run -v`) shows the compiler
    command line and therefore the values: do not share verbose logs of bench builds.
  - Never hard-code or log secrets.

## Accepted dependencies

| Dependency | Version | Source | Why | Accepted |
|---|---|---|---|---|
| `espressif/network_provisioning` | ==1.3.2 | ESP Component Registry | BLE Wi-Fi provisioning (successor of the IDF-internal `wifi_provisioning`) | owner, 2026-11-08 (Task 14) |
| `espressif/json_generator` | ^2.0.0 (transitive) | ESP Component Registry | required by `network_provisioning` | with the above |
| `espressif/mdns` | ==1.14.1 | ESP Component Registry | discovery as `autopot.local` / `_autopot._tcp` (mDNS left ESP-IDF in 6.x) | owner, 2026-11-08 (Task 15) |

`espressif/cjson` was approved as well (Task 15) but is **not used**: the API needs only flat
objects, handled by `lib/api/json_flat.*`, which also runs in the native tests.

## First implementation steps (not executed during setup)

1. ~~Firmware ESP-IDF skeleton~~ done in Task 06 (see Firmware above).
2. App: `flutter create --org <reverse-domain> --platforms android,ios app`, then add
   `mocktail` as a dev dependency and keep `flutter_lints`.
3. CAD: create the SolidCraft design and the `cad/` folder.

## Open decisions

See [project-brief.md](project-brief.md#open-decisions).

---
Maintenance: update immediately when stack, structure or dependencies change.
