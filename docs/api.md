# Local REST API v1

> When to read: before changing an endpoint, a JSON field or the app's API client.
> Firmware (`firmware/lib/api/`, `firmware/src/http_api.cpp`), app and this file change
> together. Example payloads (the contract tests use them): [`tests/api/`](../tests/api/).

## Basics

- **Transport:** plain HTTP on port 80 in the local network, JSON bodies
  (`Content-Type: application/json`, `Cache-Control: no-store`). Request bodies ≤ 1 KB.
- **Discovery (mDNS):** hostname **`autopot.local`**, services **`_autopot._tcp`** and
  `_http._tcp` on port 80 with TXT records `api=v1`, `path=/api/v1`.
- **Available** once the pot has joined the Wi-Fi (after BLE provisioning or with bench
  credentials, see `docs/architecture.md`).
- **Authentication: none** (owner's decision, 2026-11-08), also for the pump test and OTA:
  anyone on the home LAN can use the API. The pump stays protected by its hard maximum
  runtime and the TankEmpty/sensor-fault lock.
- **Secrets never appear** in any response (Wi-Fi, Telegram token/chat id, PoP).
- Field names are `snake_case` with unit suffixes (`_mv`, `_ml`, `_s`, `_pct`, `_min`).
- Unknown paths: `404` (ESP-IDF default body).

## Errors

All error bodies are JSON objects with an `error` code:

| HTTP | `error` | When |
|---|---|---|
| 400 | `invalid_json` | body is not a flat JSON object (nested objects/arrays are not accepted) |
| 400 | `invalid_config` / `invalid_sim` | one or more fields rejected; `fields` lists them (see below) |
| 400 | `read_failed` | the request body could not be read |
| 409 | `not_in_sim_mode` | `/sim` while `op_mode` is `real` |
| 409 | `sensor_fault` | calibration while the moisture sensor reports a fault |
| 409 | `blocked`, `busy` | pump test refused (see `POST /api/v1/pump-test`) |
| 503 | `busy`, `timeout` | calibration or pump test already queued / no answer from the control task |
| 413 | `body_too_large` | body ≥ 1 KB |
| 500 | `save_failed`, `queue_full`, `overflow` | internal error |

Field list entries: `{"key": "...", "reason": "unknown_key" | "not_an_integer" |
"out_of_range" | "invalid_value"}`; `out_of_range` adds `min` and `max`. PUT requests are
all-or-nothing: if any field is rejected, nothing is changed. Example:
[`config_put_invalid_response.json`](../tests/api/config_put_invalid_response.json).

## `GET /api/v1/status`

Current state, updated every 100 ms by the control task. Example: [`status.json`](../tests/api/status.json).

| Field | Type | Meaning |
|---|---|---|
| `api_version` | int | `1` |
| `firmware_version` | string | app version from the build (git describe) |
| `mode` | `"sim"` \| `"real"` | operating mode (`op_mode`) |
| `uptime_s` | int | seconds since boot |
| `clock_minutes` | int | local minutes after midnight used by the light gate; sim mode: simulated day; real mode: SNTP, `-1` until synced |
| `status` | `"normal"` \| `"watering"` \| `"tank_empty"` \| `"fault"` | overall state (same as the status LED) |
| `moisture_mv` | int \| null | last moisture median; `null` before the first measurement |
| `moisture_pct` | int \| null | 0–100 for display; `null` without a valid calibration or with a sensor fault |
| `moisture_status` | `"ok"` \| `"too_low"` \| `"too_high"` \| `"read_error"` \| null | sensor classification of the last measurement |
| `light_mv` | int | last light sample (brighter = higher) |
| `light_gate` | `"bright"` \| `"dark"` \| `"failsafe"` | light gate state |
| `light_fault` | `"none"` \| `"no_day_night_change"` \| `"saturated"` | light sensor plausibility |
| `watering_state` | `"idle"` \| `"pumping"` \| `"waiting"` \| `"cooldown"` | watering state machine |
| `pump_on` | bool | watering pump running |
| `air_pump_on` | bool | air pump duty cycle currently on |
| `pending_water_ml` | int | water deferred until the next dark phase |
| `tank_empty` | bool | TankEmpty (pump blocked until refill) |
| `moisture_fault` | bool | moisture sensor fault (pump blocked) |
| `light_sensor_fault` | bool | light sensor fault (alarm, failsafe) |

## `GET /api/v1/config`

All configuration keys with their **saved** values (integers, same keys as in NVS). Keys,
defaults, ranges and units: `docs/control-loop.md`, "Configuration keys". Enums:
`op_mode` 0 = sim, 1 = real; `light_failsafe` 0 = time window, 1 = block. Example (defaults):
[`config.json`](../tests/api/config.json).

## `PUT /api/v1/config`

Partial object with any subset of the keys. Values are validated against the ranges; on
success the config is saved to NVS and **applies after a restart**.

- `200` [`{"saved": true, "restart_required": true}`](../tests/api/config_put_ok_response.json)
- `400` `invalid_config` with `fields`, e.g. for
  [`config_put_invalid_request.json`](../tests/api/config_put_invalid_request.json)

## `GET /api/v1/config/schema`

Ranges, defaults and units of every config key, so clients validate with the firmware's
own table (`config_fields()`). Example: [`config_schema.json`](../tests/api/config_schema.json).
Fields: `key`, `min`, `max`, `default`, `unit` (`mV`, `s`, `min`, `ms`, `ml`, `ml/min`,
`%`, `count`, `enum`).

## `POST /api/v1/calibration`

Body `{"point": "dry" | "wet"}` ([`calibration_request.json`](../tests/api/calibration_request.json)).
The control task takes a **fresh** moisture measurement (≤ 5 s), checks it against the
other point (dry must be above wet by ≥ 300 mV, value inside the key's range) and saves it
as `moist_dry_mv` / `moist_wet_mv`; applies after a restart.

- `200` [`{"point": "dry", "measured_mv": 2650, "saved": true, "restart_required": true}`](../tests/api/calibration_response.json)
- `400` `{"error": "calibration_invalid", "reason": "dry_not_above_wet" | "span_too_small" | "out_of_range", "measured_mv": …}`
  ([example](../tests/api/calibration_invalid_response.json)); malformed body:
  `invalid_json` or `invalid_calibration` with `fields`
- `409` `{"error": "sensor_fault", "measured_mv": …}`
- `503` `busy` / `timeout` (another calibration is running or the control task did not answer)

## `POST /api/v1/restart`

Restarts the pot 0.5 s after answering `200` [`{"restarting": true}`](../tests/api/restart_response.json).
Use it after config or calibration changes.

## `POST /api/v1/pump-test`

Manual watering / pump test. Body: exactly one of `water_ml` (1–500) or `pump_ms`
(1–600000), optional `override` (bool, default `false`); unknown keys are rejected with
`400 invalid_config` and a `fields` list. Example request:
[`pump_test_request.json`](../tests/api/pump_test_request.json).

- `water_ml` is converted with `pump_flow_mlmin`. Every run is **capped** (not refused) at
  the hard maximum `pump_max_run_s` (≤ 30 s); `clamped: true` says so.
- Without `override`, TankEmpty and a moisture-sensor fault refuse the run. With
  `override: true` it runs anyway and keeps running while the lock is active (still capped).
- A manual run is not evaluated afterwards (no TankEmpty detection) and is booked in the
  history as `run_ms × flow`. In sim mode it waters the model.

| HTTP | Body | When |
|---|---|---|
| 200 | `{"started": true, "run_ms", "water_ml", "clamped", "override"}` | started; [`pump_test_response.json`](../tests/api/pump_test_response.json) (`water_ml` 0 for a `pump_ms` request) |
| 409 | `{"error": "blocked", "reason": "tank_empty" \| "moisture_fault"}` | locked, no override; [`pump_test_blocked_response.json`](../tests/api/pump_test_blocked_response.json) |
| 409 | `{"error": "busy"}` | the pump runs or a run is waiting for its evaluation |

## `GET /api/v1/history?since=<seq>&limit=<n>`

Stored samples (one every 10 minutes of control time; in sim mode time-lapsed), oldest
first, with `seq > since`. `since` defaults to 0, `limit` to and at most 100 (at least 1);
invalid numbers fall back to the defaults. Example: [`history.json`](../tests/api/history.json).

| Field | Type | Meaning |
|---|---|---|
| `records[]` | object | `seq`, `ts`, `moisture_mv` (-1 = none yet), `light_mv`, `pumped_ml` (since the previous record), `dark`, `pump`, `tank_empty`, `moisture_fault`, `light_fault` |
| `next` | int | seq of the last record in this page (`since` for the next page); 0 for an empty page |
| `more` | bool | newer records remain |
| `newest` | int | newest seq on the pot; lower than the client's last seq = the pot's history was erased |

`ts` is wall-clock seconds (UTC) from SNTP at boot plus control time, so in sim mode the
timeline runs time-lapsed. In sim mode a timeline that ran ahead of the wall clock continues
after the newest stored record when the pot restarts (`history_time_base`), so `ts` does not
jump back. In real mode, and after switching from sim to real, `ts` follows the wall clock
and can be lower than older sim records: clients chart only the newest continuous run of
records (the app's `chartWindow` stops at the first backward step). `ts` 0 = time unknown
(recorded before the clock was synced); clients leave such records out of time-based charts.

## `GET /api/v1/sim`

Simulator state (sim mode only, else `409`). Example: [`sim.json`](../tests/api/sim.json).

| Field | Type | Meaning |
|---|---|---|
| `speed` | int | time-lapse factor (1–3600) |
| `tank_ml` | int | simulated tank volume |
| `soil_mv` | int | simulated soil reading |
| `light_override` | `"auto"` \| `"bright"` \| `"dark"` | light override (auto = 18/6 photoperiod) |
| `fault` | `"none"` \| `"moisture"` \| `"light_sat"` \| `"light_open"` | injected fault |

## `PUT /api/v1/sim`

Sim mode only (else `409 not_in_sim_mode`). Any subset of:

| Field | Type | Effect |
|---|---|---|
| `speed` | int 1–3600 | time-lapse factor |
| `tank_ml` | int 0–5000 | set the tank volume (capped at the tank capacity) |
| `tank_empty` | bool | `true` → tank 0 ml, `false` → tank full (1600 ml) |
| `soil_mv` | int 0–3300 | set the soil reading |
| `light_override` | string | as in GET |
| `fault` | string | as in GET (`none` clears all faults) |
| `button` | bool | `true` presses the refill button once |

Changes are queued and applied by the control task within one tick (100 ms).
Response `200` `{"accepted": <number of commands>}`; example request/response:
[`sim_put_request.json`](../tests/api/sim_put_request.json),
[`sim_put_response.json`](../tests/api/sim_put_response.json).

## `POST /api/v1/ota[?force=1]`

Firmware update (Task 22). Body: the raw `firmware.bin` (`Content-Type:
application/octet-stream`, `Content-Length` required), streamed into the free OTA slot.
Example: `curl -X POST http://autopot.local/api/v1/ota --data-binary @firmware.bin`.

1. Size: 0 bytes → `400 empty_image`; larger than the slot (3 MB) → `413 image_too_large`
   (answered before the body is read).
2. Header: the first bytes must be an ESP32 app image of project `cannabis_autopot`;
   otherwise `400 invalid_image`.
3. Version (`esp_app_desc_t.version`, semantic `x.y.z`): newer → installed. Same, older or
   not comparable → `409 needs_confirm` with `current` and `new`, unless `force=1` (or
   `force=true`). Example: [`ota_needs_confirm_response.json`](../tests/api/ota_needs_confirm_response.json).
4. Written and verified (`esp_ota_end`) → `200`, the pot restarts after 1 s. Example:
   [`ota_response.json`](../tests/api/ota_response.json).

Refused uploads are read to the end before the answer, so clients get the JSON instead of
a connection reset. Other errors: `500 ota_begin_failed` / `ota_write_failed` /
`ota_switch_failed` / `no_ota_slot`; the running firmware stays active.

After the restart the new image runs as "pending verify". Its self-test (Wi-Fi connected,
REST server running, control loop ticking) marks it valid; if that does not happen within
2 minutes, or the image crashes before, the bootloader returns to the previous slot.
Clients check `firmware_version` in `GET /api/v1/status` after the restart (uptime lower
than before = restarted).

---
Maintenance: update together with firmware and app whenever an endpoint or field changes.
