// Typed models of the REST API v1 (docs/api.md). Pure Dart; parsing is strict: a missing or
// mistyped field throws FormatException, unknown enum strings map to `unknown`.

enum PotMode { sim, real, unknown }

enum OverallStatus { normal, watering, tankEmpty, fault, unknown }

enum LightGate { bright, dark, failsafe, unknown }

enum WateringState { idle, pumping, waiting, cooldown, unknown }

T _req<T>(Map<String, dynamic> json, String key) {
  if (!json.containsKey(key)) throw FormatException('missing field "$key"');
  final value = json[key];
  if (value is! T) throw FormatException('field "$key" has the wrong type');
  return value;
}

T? _opt<T>(Map<String, dynamic> json, String key) {
  if (!json.containsKey(key)) throw FormatException('missing field "$key"');
  final value = json[key];
  if (value == null) return null;
  if (value is! T) throw FormatException('field "$key" has the wrong type');
  return value;
}

E _enum<E extends Enum>(
  List<E> values,
  String raw,
  E fallback, [
  Map<String, E> aliases = const {},
]) {
  if (aliases.containsKey(raw)) return aliases[raw]!;
  for (final v in values) {
    if (v.name == raw) return v;
  }
  return fallback;
}

class PotStatus {
  const PotStatus({
    required this.apiVersion,
    required this.firmwareVersion,
    required this.mode,
    required this.uptimeS,
    required this.clockMinutes,
    required this.status,
    required this.moistureMv,
    required this.moisturePct,
    required this.moistureStatus,
    required this.lightMv,
    required this.lightGate,
    required this.lightFault,
    required this.wateringState,
    required this.pumpOn,
    required this.airPumpOn,
    required this.pendingWaterMl,
    required this.tankEmpty,
    required this.moistureFault,
    required this.lightSensorFault,
  });

  factory PotStatus.fromJson(Map<String, dynamic> j) => PotStatus(
    apiVersion: _req<int>(j, 'api_version'),
    firmwareVersion: _req<String>(j, 'firmware_version'),
    mode: _enum(PotMode.values, _req<String>(j, 'mode'), PotMode.unknown),
    uptimeS: _req<int>(j, 'uptime_s'),
    clockMinutes: _req<int>(j, 'clock_minutes'),
    status: _enum(
      OverallStatus.values,
      _req<String>(j, 'status'),
      OverallStatus.unknown,
      {'tank_empty': OverallStatus.tankEmpty},
    ),
    moistureMv: _opt<int>(j, 'moisture_mv'),
    moisturePct: _opt<int>(j, 'moisture_pct'),
    moistureStatus: _opt<String>(j, 'moisture_status'),
    lightMv: _req<int>(j, 'light_mv'),
    lightGate: _enum(
      LightGate.values,
      _req<String>(j, 'light_gate'),
      LightGate.unknown,
    ),
    lightFault: _req<String>(j, 'light_fault'),
    wateringState: _enum(
      WateringState.values,
      _req<String>(j, 'watering_state'),
      WateringState.unknown,
    ),
    pumpOn: _req<bool>(j, 'pump_on'),
    airPumpOn: _req<bool>(j, 'air_pump_on'),
    pendingWaterMl: _req<int>(j, 'pending_water_ml'),
    tankEmpty: _req<bool>(j, 'tank_empty'),
    moistureFault: _req<bool>(j, 'moisture_fault'),
    lightSensorFault: _req<bool>(j, 'light_sensor_fault'),
  );

  final int apiVersion;
  final String firmwareVersion;
  final PotMode mode;
  final int uptimeS;
  final int clockMinutes;
  final OverallStatus status;
  final int? moistureMv;
  final int? moisturePct;
  final String? moistureStatus;
  final int lightMv;
  final LightGate lightGate;
  final String lightFault;
  final WateringState wateringState;
  final bool pumpOn;
  final bool airPumpOn;
  final int pendingWaterMl;
  final bool tankEmpty;
  final bool moistureFault;
  final bool lightSensorFault;
}

/// All config keys with integer values (same keys as NVS, docs/control-loop.md).
class PotConfig {
  PotConfig(Map<String, int> values) : values = Map.unmodifiable(values);

  factory PotConfig.fromJson(Map<String, dynamic> j) {
    final values = <String, int>{};
    j.forEach((k, v) {
      if (v is! int) throw FormatException('config "$k" is not an integer');
      values[k] = v;
    });
    return PotConfig(values);
  }

  final Map<String, int> values;
  int? operator [](String key) => values[key];
}

class FieldError {
  const FieldError({
    required this.key,
    required this.reason,
    this.min,
    this.max,
  });

  factory FieldError.fromJson(Map<String, dynamic> j) => FieldError(
    key: _req<String>(j, 'key'),
    reason: _req<String>(j, 'reason'),
    min: j['min'] is int ? j['min'] as int : null,
    max: j['max'] is int ? j['max'] as int : null,
  );

  final String key;
  final String
  reason; // unknown_key | not_an_integer | out_of_range | invalid_value
  final int? min;
  final int? max;
}

class ConfigPutResult {
  const ConfigPutResult({
    required this.saved,
    this.restartRequired = false,
    this.errors = const [],
  });

  final bool saved;
  final bool restartRequired;
  final List<FieldError> errors;

  FieldError? errorFor(String key) {
    for (final e in errors) {
      if (e.key == key) return e;
    }
    return null;
  }
}

class SimState {
  const SimState({
    required this.speed,
    required this.tankMl,
    required this.soilMv,
    required this.lightOverride,
    required this.fault,
  });

  factory SimState.fromJson(Map<String, dynamic> j) => SimState(
    speed: _req<int>(j, 'speed'),
    tankMl: _req<int>(j, 'tank_ml'),
    soilMv: _req<int>(j, 'soil_mv'),
    lightOverride: _req<String>(j, 'light_override'),
    fault: _req<String>(j, 'fault'),
  );

  final int speed;
  final int tankMl;
  final int soilMv;
  final String lightOverride; // auto | bright | dark
  final String fault; // none | moisture | light_sat | light_open
}

/// PUT /api/v1/sim; only non-null fields are sent.
class SimChange {
  const SimChange({
    this.speed,
    this.tankMl,
    this.tankEmpty,
    this.soilMv,
    this.lightOverride,
    this.fault,
    this.button,
  });

  final int? speed;
  final int? tankMl;
  final bool? tankEmpty;
  final int? soilMv;
  final String? lightOverride;
  final String? fault;
  final bool? button;

  Map<String, Object> toJson() => {
    'speed': ?speed,
    'tank_empty': ?tankEmpty,
    'tank_ml': ?tankMl,
    'light_override': ?lightOverride,
    'fault': ?fault,
    'soil_mv': ?soilMv,
    'button': ?button,
  };
}

/// One entry of GET /api/v1/config/schema.
class ConfigFieldSpec {
  const ConfigFieldSpec({
    required this.key,
    required this.min,
    required this.max,
    required this.defaultValue,
    required this.unit,
  });

  factory ConfigFieldSpec.fromJson(Map<String, dynamic> j) => ConfigFieldSpec(
    key: _req<String>(j, 'key'),
    min: _req<int>(j, 'min'),
    max: _req<int>(j, 'max'),
    defaultValue: _req<int>(j, 'default'),
    unit: _req<String>(j, 'unit'),
  );

  final String key;
  final int min;
  final int max;
  final int defaultValue;
  final String unit; // mV | s | min | ms | ml | ml/min | % | count | enum

  bool accepts(int value) => value >= min && value <= max;
}

class ConfigSchema {
  ConfigSchema(this.fields) : _byKey = {for (final f in fields) f.key: f};

  factory ConfigSchema.fromJson(Map<String, dynamic> j) {
    final raw = j['fields'];
    if (raw is! List) throw const FormatException('missing field "fields"');
    return ConfigSchema([
      for (final f in raw) ConfigFieldSpec.fromJson(f as Map<String, dynamic>),
    ]);
  }

  final List<ConfigFieldSpec> fields;
  final Map<String, ConfigFieldSpec> _byKey;
  ConfigFieldSpec? operator [](String key) => _byKey[key];
}

enum CalibrationPoint { dry, wet }

class CalibrationResult {
  const CalibrationResult({required this.saved, this.measuredMv, this.error});
  final bool saved;
  final int? measuredMv;

  /// null on success; dry_not_above_wet | span_too_small | out_of_range | sensor_fault
  final String? error;
}

/// Result of POST /api/v1/ota (Task 22).
class OtaUploadResult {
  const OtaUploadResult({
    required this.updated,
    this.version,
    this.previous,
    this.error,
    this.current,
    this.newVersion,
  });
  final bool updated;
  final String? version;
  final String? previous;

  /// null when updated; needs_confirm | invalid_image | image_too_large | empty_image
  final String? error;

  /// For needs_confirm: running and uploaded version.
  final String? current;
  final String? newVersion;
}

/// Result of POST /api/v1/pump-test (manual watering, Task 21).
class PumpTestResult {
  const PumpTestResult({
    required this.started,
    this.runMs = 0,
    this.clamped = false,
    this.error,
    this.reason,
  });
  final bool started;

  /// Granted runtime; capped by the pot's hard maximum.
  final int runMs;

  /// The request was longer than the hard maximum.
  final bool clamped;

  /// null when started; blocked | busy
  final String? error;

  /// For blocked: tank_empty | moisture_fault
  final String? reason;
}

/// One stored sample (GET /api/v1/history). `ts` 0 = time unknown (before SNTP sync).
class HistoryRecord {
  const HistoryRecord({
    required this.seq,
    required this.ts,
    required this.moistureMv,
    required this.lightMv,
    required this.pumpedMl,
    required this.dark,
    required this.pump,
    required this.tankEmpty,
    required this.moistureFault,
    required this.lightFault,
  });

  factory HistoryRecord.fromJson(Map<String, dynamic> j) => HistoryRecord(
    seq: _req<int>(j, 'seq'),
    ts: _req<int>(j, 'ts'),
    moistureMv: _req<int>(j, 'moisture_mv'),
    lightMv: _req<int>(j, 'light_mv'),
    pumpedMl: _req<int>(j, 'pumped_ml'),
    dark: _req<bool>(j, 'dark'),
    pump: _req<bool>(j, 'pump'),
    tankEmpty: _req<bool>(j, 'tank_empty'),
    moistureFault: _req<bool>(j, 'moisture_fault'),
    lightFault: _req<bool>(j, 'light_fault'),
  );

  final int seq;
  final int ts;
  final int moistureMv; // -1 = no measurement yet
  final int lightMv;
  final int pumpedMl;
  final bool dark;
  final bool pump;
  final bool tankEmpty;
  final bool moistureFault;
  final bool lightFault;

  Map<String, Object> toJson() => {
    'seq': seq,
    'ts': ts,
    'moisture_mv': moistureMv,
    'light_mv': lightMv,
    'pumped_ml': pumpedMl,
    'dark': dark,
    'pump': pump,
    'tank_empty': tankEmpty,
    'moisture_fault': moistureFault,
    'light_fault': lightFault,
  };
}

class HistoryPageData {
  const HistoryPageData({
    required this.records,
    required this.next,
    required this.more,
    required this.newest,
  });

  factory HistoryPageData.fromJson(Map<String, dynamic> j) {
    final raw = j['records'];
    if (raw is! List) throw const FormatException('missing field "records"');
    return HistoryPageData(
      records: [
        for (final r in raw) HistoryRecord.fromJson(r as Map<String, dynamic>),
      ],
      next: _req<int>(j, 'next'),
      more: _req<bool>(j, 'more'),
      newest: _req<int>(j, 'newest'),
    );
  }

  final List<HistoryRecord> records;
  final int next;
  final bool more;
  final int newest;
}

enum ApiErrorKind { offline, notInSimMode, badResponse, server }

class ApiException implements Exception {
  const ApiException(this.kind, [this.detail]);
  final ApiErrorKind kind;
  final String? detail;
  @override
  String toString() =>
      'ApiException($kind${detail == null ? '' : ': $detail'})';
}
