import 'package:flutter/foundation.dart';

import '../api/api_client.dart';
import '../api/models.dart';
import 'firmware_image.dart';

export 'firmware_image.dart' show FirmwareImage, UpdateKind;

enum OtaPhase { idle, ready, uploading, restarting, done, rolledBack, failed }

/// Firmware update flow (Task 22): pick → check → upload with progress → wait for the
/// restart → compare the running version with the uploaded one.
class OtaController extends ChangeNotifier {
  OtaController(
    this._api, {
    Future<void> Function(Duration)? wait,
    this.pollInterval = const Duration(seconds: 2),
  }) : _wait = wait ?? Future<void>.delayed;

  /// 2 minutes at the default interval: covers the reboot and the pot's own self-test start.
  static const maxPolls = 60;

  final ApiClient _api;
  final Future<void> Function(Duration) _wait;
  final Duration pollInterval;

  OtaPhase phase = OtaPhase.idle;
  String? currentVersion;
  FirmwareImage? image;
  UpdateKind? kind;
  double progress = 0;

  /// offline | timeout | needs_confirm | invalid_image | image_too_large | empty_image | …
  String? error;

  /// Version running after the restart.
  String? runningVersion;
  int _lastUptime = 0;
  bool _disposed = false;

  bool get needsConfirmation =>
      kind == UpdateKind.sameOrOlder || kind == UpdateKind.unknownVersion;

  bool get canInstall =>
      image != null &&
      (kind == UpdateKind.newer || needsConfirmation) &&
      phase != OtaPhase.uploading &&
      phase != OtaPhase.restarting;

  void _notify() {
    if (!_disposed) notifyListeners();
  }

  Future<void> loadCurrent() async {
    try {
      final s = await _api.getStatus();
      currentVersion = s.firmwareVersion;
      _lastUptime = s.uptimeS;
      if (image != null) kind = classifyUpdate(currentVersion!, image!);
    } on ApiException {
      error = 'offline';
    }
    _notify();
  }

  void select(FirmwareImage picked) {
    image = picked;
    kind = classifyUpdate(currentVersion ?? '', picked);
    phase = OtaPhase.ready;
    error = null;
    progress = 0;
    runningVersion = null;
    _notify();
  }

  Future<void> install({bool force = false}) async {
    final img = image;
    if (img == null) return;
    phase = OtaPhase.uploading;
    progress = 0;
    error = null;
    _notify();
    final OtaUploadResult result;
    try {
      result = await _api.uploadFirmware(
        img.bytes,
        force: force,
        onProgress: (p) {
          progress = p;
          _notify();
        },
      );
    } on ApiException catch (e) {
      _fail(e.kind == ApiErrorKind.offline ? 'offline' : 'server');
      return;
    }
    if (!result.updated) {
      _fail(result.error ?? 'server');
      return;
    }
    phase = OtaPhase.restarting;
    _notify();
    await _awaitRestart(result.version ?? img.version ?? '');
  }

  Future<void> _awaitRestart(String expected) async {
    for (var i = 0; i < maxPolls; i++) {
      await _wait(pollInterval);
      if (_disposed) return;
      final PotStatus s;
      try {
        s = await _api.getStatus();
      } on ApiException {
        continue; // rebooting
      }
      if (s.uptimeS >= _lastUptime) {
        _lastUptime = s.uptimeS; // the old firmware still runs
        continue;
      }
      runningVersion = s.firmwareVersion;
      currentVersion = s.firmwareVersion;
      phase = s.firmwareVersion == expected
          ? OtaPhase.done
          : OtaPhase.rolledBack;
      _notify();
      return;
    }
    _fail('timeout');
  }

  void _fail(String code) {
    phase = OtaPhase.failed;
    error = code;
    _notify();
  }

  @override
  void dispose() {
    _disposed = true;
    super.dispose();
  }
}
