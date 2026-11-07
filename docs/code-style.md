# Code Style and Formatting

> When to read: before writing, changing or formatting code.

## Tools

| Area | Formatter | Linter / static analysis | Config (authoritative) |
|---|---|---|---|
| Firmware C/C++ | `clang-format` (from `.venv`) | `pio check` (cppcheck) | [`.clang-format`](../.clang-format), `check_flags` in `firmware/platformio.ini` |
| App Dart | `dart format` | `flutter analyze` with `flutter_lints` | `app/analysis_options.yaml` (created with the app) |

Commands (repo root; on Linux/macOS replace `.venv/Scripts/*.exe` with `.venv/bin/*`):

```bash
git ls-files "firmware/*.cpp" "firmware/*.h" "firmware/*.hpp" | xargs .venv/Scripts/clang-format.exe -i              # format
git ls-files "firmware/*.cpp" "firmware/*.h" "firmware/*.hpp" | xargs .venv/Scripts/clang-format.exe --dry-run --Werror  # check
(cd firmware && ../.venv/Scripts/pio.exe check -e esp32dev)
(cd app && dart format . && flutter analyze)
```

## Mandatory

- Firmware is C++17. The native build uses `-Wall -Wextra -Werror`, so warnings are errors.
- No dynamic allocation in the control path (state machine, sensor reading). Use fixed-size
  buffers, because the classic ESP32 heap is shared with Wi-Fi, BLE and TLS.
- Units in names or types: `_ms`, `_s`, `_mv`, `_ml`, `_pct`, e.g. `settle_delay_ms`.
  ADC values carry `_raw` or `_mv`, never both meanings in one variable.
- Error handling in adapters: check every `esp_err_t`. Use `ESP_ERROR_CHECK` only during
  init. At runtime, log with `ESP_LOGx` and report the fault to the core.
- Dart: no `dynamic` in public APIs. Parse JSON from the pot into typed models with explicit
  validation.

## Recommended

- Prefer `constexpr` and `enum class` over macros for constants and states.
- Keep ISR code minimal (set a flag or queue an event).

---
Maintenance: update immediately when style rules or tool configuration change.
