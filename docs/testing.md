# Testing Strategy

> When to read: before writing tests or changing test configuration.

## Test suites

- **Firmware: Unity via PlatformIO.**
  - Unity is ESP-IDF's own test framework and is built into `pio test`.
  - The `native` env runs the logic core on the PC in seconds, which makes the TDD loop fast.
  - On-target tests (`esp32dev` env) are added later for the adapters.
- **App: `flutter_test` + `mocktail`.**
  - `flutter_test` is the Flutter standard for unit and widget tests.
  - `mocktail` mocks the BLE/HTTP clients without code generation.
- **CAD:** no automated tests. Verify every stage in SolidCraft with `measure`
  (volume, bounding box) against the values in `docs/hardware.md`.

## TDD loop (mandatory, see AGENTS.md)

1. Red: write the test, run it, see it fail for the expected reason.
2. Green: write the minimal code that passes it.
3. Refactor: clean up while the tests stay green.

## Commands

Firmware (run inside `firmware/`; on Linux/macOS use `../.venv/bin/pio`):

```bash
../.venv/Scripts/pio.exe test -e native                       # all logic tests
../.venv/Scripts/pio.exe test -e native -f test_watering      # one test folder
../.venv/Scripts/pio.exe test -e esp32dev -f test_adc_board   # on-target (board connected)
```

App (run inside `app/`):

```bash
flutter test                                        # all
flutter test test/status/status_parser_test.dart    # one file
flutter test --plain-name "reports tank empty"      # one test
flutter test --coverage                             # coverage to coverage/lcov.info
```

**Prerequisite on Windows:** `pio test -e native` needs a host GCC/G++ on `PATH`.
Installed: WinLibs MinGW-w64 (GCC 16.2, `winget install BrechtSanders.WinLibs.POSIX.UCRT`),
whose `mingw64\bin` is on the user `PATH`. Shells opened before the install do not see it yet.
With no tests, the expected output is `Nothing to build ... put your test suites`.
The first native build per session takes about a minute; later runs are faster.

**Static analysis:** `pio check -e esp32dev` runs cppcheck on `src/` and `lib/` only
(`check_src_filters`). `check_skip_packages = yes` is required: the bundled cppcheck 2.11
cannot parse the GCC 15 headers of the ESP-IDF 6.1 toolchain ("syntax error" in
`c++config.h`).

**Bench builds with extra defines:** `PLATFORMIO_BUILD_FLAGS=-D<NAME> ../.venv/Scripts/pio.exe run -e esp32dev -t upload`
(bash syntax). Used flags: `AUTOPOT_BENCH_INVALID_CONFIG` writes `pump_max_run_s=999` to NVS
at boot to exercise the config fallback. Reflash a normal build afterwards.

**PC simulation** (Task 12): `../.venv/Scripts/pio.exe run -e sim -t exec` prints a 3-day
timeline (start 20:00, tank emptied after 24 h). Run the built program directly for
options: `.pio/build/sim/program.exe --days 5 --empty-tank-h -1` or `--csv`.

**Dry run on the board** (Task 13): flash the normal build, then
`../.venv/Scripts/pio.exe device monitor -p COM3` (115200). The log starts at sim time 20:00
with ×60 time-lapse; the dark phase (00:00) and the first watering come after ≈ 4 real
minutes. Commands at the `autopot>` prompt: `speed 600`, `tank empty`, `soil 2400`,
`light dark`, `fault moisture`, `button`, `status`, `help`.

**Wi-Fi / provisioning on the board** (Task 14): without stored credentials the boot log
shows `BLE provisioning started` with the BLE name and the PoP. Bench Wi-Fi: put
`WIFI_SSID`/`WIFI_PASSWORD` into `.env`, rebuild, flash; the log shows the SSID with the
password masked. `wifi_reset` in the console erases the credentials and restarts. An
end-to-end provisioning test needs a client (Espressif "ESP BLE Provisioning" app or the
project app, Task 17).

**REST API on the board** (Task 15, needs Wi-Fi): `curl http://autopot.local/api/v1/status`,
`curl -X PUT -d "{\"tank_empty\": true}" http://autopot.local/api/v1/sim`. Contract tests:
`pio test -e native -f test_api` compares the JSON with the fixtures in `tests/api/`.

**Windows "WinError 4551" (application control policy):** Windows Smart App Control
sometimes blocks a freshly built native test program, so a random suite shows `ERRORED`
without a compiler error. Re-run that suite with `-f test_<name>`; it is not a test failure.
If the same suite stays blocked, delete `firmware/.pio/build/native` (PowerShell
`Remove-Item -Recurse -Force .pio\build\native`) and run it again.
Smart App Control can also block Flutter's unsigned `flutter_tester.exe`
(`~/flutter/bin/cache/artifacts/engine/windows-x64/`), so every `flutter test` file fails to
load with "An Application Control policy ... has blocked execution" (seen 2026-11-09). That
needs the owner to allow the Flutter SDK in Windows Security; agents never change security
settings.

**Component manager "PermissionError"** (often on `espressif__json_generator\include`): delete
`firmware/managed_components/` and run `touch firmware/CMakeLists.txt` so CMake reconfigures and
fetches the components again; otherwise `mdns.h` / `network_provisioning/manager.h` are missing.

**App on Windows (quirks):** folders created with Git Bash (`mkdir -p`) can carry ACLs that
`flutter gen-l10n` rejects ("doesn't allow reading and writing"); create app folders with
PowerShell or the editor. If `flutter test` cannot delete `build\unit_test_assets` (locked
after a Gradle build), remove that folder and run again. Debug APK:
`cd app && flutter build apk --debug`.

**App against a real pot (sim mode):** `cd app && dart run tool/smoke_api.dart autopot.local`
(API client), `dart run tool/smoke_ota.dart autopot.local <firmware.bin> [force]` (OTA upload
with progress and the version after the restart), `AUTOPOT_HOST=autopot.local flutter test test/board` (status page and sim panel
on live data; skipped without the variable). App unit/widget tests use the shared fixtures
in `tests/api/`.

**Security-1 reference vector:** `~/.platformio/penv/.espidf-6.1.0/Scripts/python.exe
app/tool/gen_security1_vector.py` regenerates `app/test/setup/security1_vector.json`
(ESP-IDF's Python ships `cryptography`).

## Continuous integration (GitHub Actions)

`.github/workflows/ci.yml` runs on every push to `main`, every pull request and by hand
(`workflow_dispatch`), on Linux runners:

- **App:** `dart format` check, `flutter analyze`, `flutter test` (Flutter 3.47.9 stable,
  same as the dev machine; bump both together).
- **Firmware tests:** clang-format check and `pio test -e native` (tools from
  `requirements-dev.txt` in a `.venv`, like locally).
- **Firmware build:** `pio run -e esp32dev` without `.env` (no bench defaults); the
  `firmware.bin` is kept 14 days as the artifact `firmware-bin` (usable for OTA).

CI is the reference when the Windows machine cannot run a suite (Smart App Control).
Results: `gh run list` / `gh run view --log-failed`.

## Which tests to run

- Changes in `firmware/lib/<component>/` → `pio test -e native -f test_<component>`.
- Changes in a shared header or interface used by several components → `pio test -e native`.
- Changes in `firmware/src/` (adapters) → build `pio run -e esp32dev`, plus the related
  on-target test if one exists.
- Changes in `app/lib/<feature>/` → the tests in `app/test/<feature>/`. Shared models or
  API client → `flutter test`.

## Definition of done (mechanically checkable)

1. The affected tests are green (commands above).
2. Firmware: `pio run -e esp32dev` builds. Formatting is clean
   (`clang-format --dry-run --Werror`, see `docs/code-style.md`). `pio check -e esp32dev`
   reports no new defects.
3. App: `dart format --output=none --set-exit-if-changed .` and `flutter analyze` are clean.
4. No existing test was changed, deleted or weakened unless explicitly requested.
5. Docs in `docs/` reflect the change.

## Hard rules

- A failing test means the implementation gets fixed, not the test.
- At most 3 repair attempts per failing test. Then stop and report: which test, what was
  tried, the suspected cause.
- If an existing test really is wrong, state the reason and wait for approval.
- Logic in `firmware/lib/` must not depend on ESP-IDF headers. If a test needs hardware,
  introduce an interface and a fake instead.

## Structure and naming

- Firmware:
  - `firmware/test/test_<component>/test_main.cpp`, one folder per component (PlatformIO convention).
  - Test functions are named `test_<unit>_<behaviour>`, e.g. `test_empty_tank_detects_no_moisture_rise`.
- App: `app/test/` mirrors `app/lib/`, and files end in `_test.dart`. `test()` names describe
  the behaviour in plain English.
- Fakes:
  - Firmware fakes (clock, sensor, pump, notifier) live in `firmware/test/support/`.
  - App mocks are `mocktail` classes next to the tests or in `app/test/support/`.
- Time is always injected (fake clock), never read directly in logic, so the 10–20 min
  delays are testable instantly.

---
Maintenance: update immediately when test suites, commands or strategy change.
