# cannabis-autopot

Self-watering, fully 3D-printed pot for one small cannabis plant. The pieces are:
- an ESP32 board ("ESP-DO") running ESP-IDF firmware, with a peristaltic pump and a capacitive moisture sensor
- a Flutter app for setup and monitoring (BLE setup, local Wi-Fi)
- Telegram alarms
- CAD in SolidCraft

Monorepo: `firmware/`, `app/`, `cad/`, `docs/`. Everything in the repo is written in English.

## Top rules

1. **Test-Driven Development is mandatory.** Always write a failing test first, then the
   minimal code, then refactor (Red, Green, Refactor). Use Unity (`pio test`) for firmware
   and `flutter_test` + `mocktail` for the app. No production code without a failing test
   first. Bug fixes start with a test that reproduces the bug.
   - Never change, delete or weaken existing tests to get green. Fix the implementation.
     If a test is genuinely wrong, explain why and wait for approval.
   - Repair budget: at most 3 attempts per failing test. Then stop and report the test,
     what was tried and the suspected cause.
   - Run the targeted tests for your change first (mapping in `docs/testing.md`). Run the
     full suite only when shared code changed.
   - Done means the checklist in `docs/testing.md` ("Definition of done") passes.
2. **Keep docs current.** When stack, architecture, pins/hardware, control behaviour,
   conventions, style or testing change, update the matching file in `docs/` in the same
   step. A task is not done until `docs/` is correct.
3. **Use the project venv for Python tooling.** PlatformIO and clang-format run only from
   `.venv` (`.venv/Scripts/…` on Windows, `.venv/bin/…` elsewhere). Install only with
   `.venv/Scripts/python.exe -m pip install -r requirements-dev.txt`. Never install or run
   them globally. Flutter uses the installed stable SDK.
4. **Firmware logic stays hardware-free.** Code in `firmware/lib/` must not include
   ESP-IDF headers. Hardware lives in `firmware/src/` behind interfaces, so the logic
   is tested on the PC.

## Commands

```bash
.venv/Scripts/python.exe -m pip install -r requirements-dev.txt     # tooling (repo root)
cd firmware && ../.venv/Scripts/pio.exe test -e native               # firmware logic tests
cd firmware && ../.venv/Scripts/pio.exe test -e native -f test_<component>   # one component
cd firmware && ../.venv/Scripts/pio.exe run -e esp32dev              # build firmware
cd firmware && ../.venv/Scripts/pio.exe run -e esp32dev -t upload    # flash via USB-C
cd firmware && ../.venv/Scripts/pio.exe check -e esp32dev            # static analysis
cd app && flutter test                                               # app tests
cd app && flutter analyze && dart format .                           # app lint + format
```

C/C++ formatting commands are in `docs/code-style.md`. Native firmware tests need a host
GCC on Windows (see `docs/testing.md`).

## Roadmap

Work on roadmap tasks follows [Roadmap/AGENTS.md](Roadmap/AGENTS.md). Open and running
task files are in `Roadmap/Tasks/`, the project status is in `Roadmap/README.md`. The
roadmap files are written in German at the owner's request; everything else stays English.

## Documentation (load only what you need)

- [docs/project-brief.md](docs/project-brief.md): read when goal, scope, non-goals or open decisions are unclear.
- [docs/architecture.md](docs/architecture.md): read before structural changes, new components, dependencies or the first scaffolding steps.
- [docs/control-loop.md](docs/control-loop.md): read before touching watering, light-gate, empty-tank, alarm or air-pump logic.
- [docs/hardware.md](docs/hardware.md): read before assigning pins, driving pumps, choosing power parts or changing CAD dimensions.
- [docs/wiring.md](docs/wiring.md): read when plugging or soldering cables to the board, or when a pin assignment changes (keep it in sync).
- [docs/testing.md](docs/testing.md): read before writing tests or changing test configuration.
- [docs/code-style.md](docs/code-style.md): read before writing or formatting code.
- [docs/app-design.md](docs/app-design.md): read before building or styling app screens (themes, colours, type, components).
- [docs/conventions.md](docs/conventions.md): read when naming things, adding components, defining API/NVS keys or committing.
- `docs/research/`: background evidence. Read the matching file when a decision touches it:
  - [pot-size](docs/research/pot-size.md)
  - [esp-do-board](docs/research/esp-do-board.md)
  - [soil-moisture-sensor](docs/research/soil-moisture-sensor.md)
  - [pumps](docs/research/pumps.md)
  - [market-comparison](docs/research/market-comparison.md)

## Boundaries

- Secrets (Wi-Fi, Telegram) are read only from NVS at runtime or from `.env` for bench
  builds. Never hard-code, log or commit them. Add every new variable to `.env.example`.
- Board facts marked ⚠ in `docs/research/esp-do-board.md` are unverified. Do not build on
  them silently; state the assumption.
- The pump must default to OFF at boot and after faults, and every run needs a hard maximum runtime.
- Never drive GPIO12 high at boot (flash-voltage strap on the classic ESP32).
- No new dependencies (PlatformIO libraries, ESP-IDF components, pub packages) without
  asking first. Record accepted ones in `docs/architecture.md`.
- Use Conventional Commits with scope (`feat(firmware): …`), see `docs/conventions.md`.
- The legacy repo (HermieTheTermi/cannabis-autopot) is reference material only. Do not copy
  its custom-PCB, battery or EasyEDA material into this project.
