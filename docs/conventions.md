# Naming Conventions and Practices

> When to read: when naming things, organising files, committing, or adding components.

## Language

- Code, comments, docs, commit messages, UI strings: **English**.
- App UI strings go through Flutter localisation from the start, so a German translation
  can be added without code changes.

## Naming

- Firmware (C++):
  - Files `snake_case.cpp/.h`.
  - Types `PascalCase`, functions and variables `snake_case`.
  - Constants `kPascalCase`, enum values `kPascalCase`.
  - Namespace `autopot`.
- ESP-IDF log tags: one per module, e.g. `static const char* TAG = "watering";`.
- NVS: namespace `autopot` for the config, namespace `secrets` for credentials (`tg_token`,
  `tg_chat`; Wi-Fi credentials are stored by the Wi-Fi driver itself). Keys ≤ 15 characters
  (an NVS limit) in `snake_case`, e.g. `moist_dry_mv`.
- REST API: paths in `kebab-case` under `/api/v1/` (e.g. `/api/v1/pump-test`), JSON fields
  in `snake_case` with unit suffixes (`moisture_mv`, `pump_ms`).
- Dart: files `snake_case.dart`, types `PascalCase`, members `camelCase`
  (standard Dart style). Code is organised by feature (`lib/status/`, `lib/setup/`, ...).
- CAD exports: `cad/export/<part_name>.step` and `.stl`, with `part_name` in `snake_case`
  (e.g. `drip_ring`, `soil_pot`, `tank_shell`).
- Bought parts as reference bodies (not printed): `cad/reference/<part_name>.step`
  (e.g. `esp_do_board`, `peristaltic_pump_body`, `air_pump_body`). Reverse-engineered from
  3D scans by the owner; use them as clearance bodies in the SolidCraft design.

## Structure

- New firmware logic → a new component in `firmware/lib/<component>/` with its test
  folder `firmware/test/test_<component>/`.
- Hardware access → `firmware/src/` behind an interface declared in the logic component.
- **Pin numbers and hardware constants live in exactly one firmware header**,
  `firmware/src/board_pins.h` (namespace `autopot::pins`, `kPascalCase` constants of type
  `gpio_num_t`), and are mirrored in `docs/hardware.md`.
- **The API contract between firmware and app** (endpoints, JSON fields, BLE provisioning
  data) is documented in `docs/api.md` when the first endpoint is created. Change firmware,
  app and that file together.

## Practices

- Config defaults (thresholds, delays) are defined once in firmware (`config_fields()` in
  `firmware/lib/config/config.cpp`), persisted in NVS and validated on load. Invalid stored
  values fall back to the defaults, are logged and erased (unset key = default). Defaults
  are not written to NVS, so a firmware update with new defaults applies to unset keys.
  Every key is listed in `docs/control-loop.md`; a native test enforces ≤ 15 characters.
- Safety first for actuators: the pump defaults to OFF at boot and after any fault. A
  watchdog or maximum runtime caps every pump run.
- Secrets: never in source, logs, REST responses or commits. Bench defaults come only from `.env`.
- Firmware version: semantic `x.y.z` in `PROJECT_VER` (`firmware/CMakeLists.txt`). Bump it
  for every image that is handed out; OTA installs only newer versions without a
  confirmation.

## Git

- **Conventional Commits** with scope:
  - Format: `type(scope): summary`
  - Types: `feat`, `fix`, `test`, `refactor`, `docs`, `chore`, `build`
  - Scopes: `firmware`, `app`, `cad`, `docs`, `repo`
  - Example: `feat(firmware): detect empty tank after pump cycle`
- Branch: `main`. Use feature branches (`feat/<topic>`) for larger changes.

---
Maintenance: update immediately when conventions or components are added.
