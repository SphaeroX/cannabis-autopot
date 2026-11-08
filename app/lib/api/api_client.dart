import 'dart:async';
import 'dart:convert';
import 'dart:typed_data';

import 'package:http/http.dart' as http;

import 'models.dart';

/// Client for the pot's REST API v1 (docs/api.md). Pure Dart (also used by tool/ scripts).
class ApiClient {
  ApiClient(
    this.baseUri, [
    http.Client? client,
    this.timeout = const Duration(seconds: 6),
  ]) : _http = client ?? http.Client();

  final Uri baseUri;
  final Duration timeout;
  final http.Client _http;

  /// "autopot.local", "192.168.2.121" or a full "http://host:port" URL.
  static Uri baseUriFor(String host) =>
      host.contains('://') ? Uri.parse(host) : Uri(scheme: 'http', host: host);

  Uri _uri(String path, [Map<String, String>? query]) =>
      baseUri.replace(path: '/api/v1/$path', queryParameters: query);

  Future<http.Response> _send(Future<http.Response> request) async {
    try {
      return await request.timeout(timeout);
    } on TimeoutException {
      throw const ApiException(ApiErrorKind.offline, 'timeout');
    } on http.ClientException catch (e) {
      throw ApiException(ApiErrorKind.offline, e.message);
    } on Exception catch (e) {
      throw ApiException(ApiErrorKind.offline, e.toString());
    }
  }

  Map<String, dynamic> _object(http.Response r) {
    try {
      final decoded = jsonDecode(utf8.decode(r.bodyBytes));
      if (decoded is Map<String, dynamic>) return decoded;
    } on FormatException {
      // fall through
    }
    throw ApiException(
      ApiErrorKind.badResponse,
      'HTTP ${r.statusCode}: not a JSON object',
    );
  }

  T _parse<T>(http.Response r, T Function(Map<String, dynamic>) parse) {
    if (r.statusCode == 409) {
      throw const ApiException(ApiErrorKind.notInSimMode);
    }
    if (r.statusCode != 200) {
      throw ApiException(ApiErrorKind.server, 'HTTP ${r.statusCode}');
    }
    try {
      return parse(_object(r));
    } on FormatException catch (e) {
      throw ApiException(ApiErrorKind.badResponse, e.message);
    }
  }

  static const _jsonHeaders = {'Content-Type': 'application/json'};

  Future<PotStatus> getStatus() async =>
      _parse(await _send(_http.get(_uri('status'))), PotStatus.fromJson);

  Future<PotConfig> getConfig() async =>
      _parse(await _send(_http.get(_uri('config'))), PotConfig.fromJson);

  Future<ConfigPutResult> putConfig(Map<String, int> changes) async {
    final r = await _send(
      _http.put(
        _uri('config'),
        headers: _jsonHeaders,
        body: jsonEncode(changes),
      ),
    );
    if (r.statusCode == 200) {
      final j = _object(r);
      return ConfigPutResult(
        saved: j['saved'] == true,
        restartRequired: j['restart_required'] == true,
      );
    }
    if (r.statusCode == 400) {
      final j = _object(r);
      final fields = (j['fields'] as List<dynamic>? ?? const [])
          .whereType<Map<String, dynamic>>()
          .map(FieldError.fromJson)
          .toList();
      return ConfigPutResult(saved: false, errors: fields);
    }
    throw ApiException(ApiErrorKind.server, 'HTTP ${r.statusCode}');
  }

  Future<SimState> getSim() async =>
      _parse(await _send(_http.get(_uri('sim'))), SimState.fromJson);

  /// Returns the number of accepted commands.
  Future<int> putSim(SimChange change) async {
    final r = await _send(
      _http.put(
        _uri('sim'),
        headers: _jsonHeaders,
        body: jsonEncode(change.toJson()),
      ),
    );
    return _parse(r, (j) => j['accepted'] as int? ?? 0);
  }

  Future<ConfigSchema> getConfigSchema() async => _parse(
    await _send(_http.get(_uri('config/schema'))),
    ConfigSchema.fromJson,
  );

  /// Takes a fresh measurement on the pot as the dry or wet calibration point.
  Future<CalibrationResult> calibrate(CalibrationPoint point) async {
    final r = await _send(
      _http.post(
        _uri('calibration'),
        headers: _jsonHeaders,
        body: jsonEncode({'point': point.name}),
      ),
    );
    final j = _object(r);
    if (r.statusCode == 200) {
      return CalibrationResult(
        saved: true,
        measuredMv: j['measured_mv'] as int?,
      );
    }
    if (r.statusCode == 400 || r.statusCode == 409) {
      return CalibrationResult(
        saved: false,
        measuredMv: j['measured_mv'] as int?,
        error: (j['reason'] ?? j['error']) as String?,
      );
    }
    throw ApiException(ApiErrorKind.server, 'HTTP ${r.statusCode}');
  }

  /// Manual watering. Blocked (tank empty, sensor fault) and busy come back as results;
  /// repeat with [override] after the user confirmed the risk.
  Future<PumpTestResult> pumpTest({
    required int waterMl,
    bool override = false,
  }) async {
    final r = await _send(
      _http.post(
        _uri('pump-test'),
        headers: _jsonHeaders,
        body: jsonEncode({'water_ml': waterMl, 'override': override}),
      ),
    );
    if (r.statusCode == 200) {
      final j = _object(r);
      return PumpTestResult(
        started: j['started'] == true,
        runMs: j['run_ms'] as int? ?? 0,
        clamped: j['clamped'] == true,
      );
    }
    if (r.statusCode == 409) {
      final j = _object(r);
      return PumpTestResult(
        started: false,
        error: j['error'] as String? ?? 'blocked',
        reason: j['reason'] as String?,
      );
    }
    throw ApiException(ApiErrorKind.server, 'HTTP ${r.statusCode}');
  }

  /// Uploads a firmware image to the free OTA slot. The pot restarts after a 200.
  /// [onProgress] gets 0..1 while the body is handed to the socket.
  Future<OtaUploadResult> uploadFirmware(
    Uint8List bytes, {
    bool force = false,
    void Function(double progress)? onProgress,
  }) async {
    final request = _UploadRequest(
      _uri('ota', force ? {'force': '1'} : null),
      bytes,
      onProgress,
    );
    final http.Response r;
    try {
      r = await http.Response.fromStream(
        await _http.send(request).timeout(const Duration(minutes: 3)),
      );
    } on TimeoutException {
      throw const ApiException(ApiErrorKind.offline, 'timeout');
    } on http.ClientException catch (e) {
      throw ApiException(ApiErrorKind.offline, e.message);
    } on Exception catch (e) {
      throw ApiException(ApiErrorKind.offline, e.toString());
    }
    if (r.statusCode == 200) {
      final j = _object(r);
      return OtaUploadResult(
        updated: j['updated'] == true,
        version: j['version'] as String?,
        previous: j['previous'] as String?,
      );
    }
    if (r.statusCode == 400 || r.statusCode == 409 || r.statusCode == 413) {
      final j = _object(r);
      return OtaUploadResult(
        updated: false,
        error: j['error'] as String? ?? 'server',
        current: j['current'] as String?,
        newVersion: j['new'] as String?,
      );
    }
    throw ApiException(ApiErrorKind.server, 'HTTP ${r.statusCode}');
  }

  Future<bool> restart() async {
    final r = await _send(_http.post(_uri('restart')));
    return _parse(r, (j) => j['restarting'] == true);
  }

  Future<HistoryPageData> getHistory({
    required int since,
    int limit = 100,
  }) async => _parse(
    await _send(
      _http.get(_uri('history', {'since': '$since', 'limit': '$limit'})),
    ),
    HistoryPageData.fromJson,
  );

  void close() => _http.close();
}

/// POST with a raw body that is pulled chunk by chunk, so the progress follows the socket
/// (backpressure) instead of jumping to 100 % at once.
class _UploadRequest extends http.BaseRequest {
  _UploadRequest(Uri url, this.bytes, this.onProgress) : super('POST', url) {
    headers['Content-Type'] = 'application/octet-stream';
    contentLength = bytes.length;
  }

  static const _chunk = 16 * 1024;
  final Uint8List bytes;
  final void Function(double progress)? onProgress;

  @override
  http.ByteStream finalize() {
    super.finalize();
    return http.ByteStream(_chunks());
  }

  Stream<List<int>> _chunks() async* {
    for (var offset = 0; offset < bytes.length; offset += _chunk) {
      final end = offset + _chunk < bytes.length
          ? offset + _chunk
          : bytes.length;
      yield bytes.sublist(offset, end);
      onProgress?.call(end / bytes.length);
    }
    if (bytes.isEmpty) onProgress?.call(1);
  }
}
