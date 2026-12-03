// ignore_for_file: avoid_print
import 'dart:io';

import 'package:autopot/api/api_client.dart';
import 'package:autopot/api/models.dart';

/// Live OTA check against a pot (Task 22):
///   `dart run tool/smoke_ota.dart <host> <firmware.bin> [force]`
/// Uploads with progress, then polls the status until the pot runs the new version.
Future<void> main(List<String> args) async {
  if (args.length < 2) {
    print('usage: dart run tool/smoke_ota.dart <host> <firmware.bin> [force]');
    exit(2);
  }
  final api = ApiClient(ApiClient.baseUriFor(args[0]));
  try {
    final before = await api.getStatus();
    print('running ${before.firmwareVersion}, uptime ${before.uptimeS} s');
    final bytes = await File(args[1]).readAsBytes();
    var lastTenth = -1;
    final watch = Stopwatch()..start();
    final result = await api.uploadFirmware(
      bytes,
      force: args.length > 2 && args[2] == 'force',
      onProgress: (p) {
        final tenth = (p * 10).floor();
        if (tenth != lastTenth) {
          lastTenth = tenth;
          print('  ${(p * 100).round()} % after ${watch.elapsed.inSeconds} s');
        }
      },
    );
    print(
      'upload: updated=${result.updated} version=${result.version} '
      'error=${result.error} after ${watch.elapsed.inSeconds} s',
    );
    if (!result.updated) return;
    var last = before.uptimeS;
    for (var i = 0; i < 60; i++) {
      await Future<void>.delayed(const Duration(seconds: 2));
      PotStatus s;
      try {
        s = await api.getStatus();
      } on ApiException {
        continue;
      }
      if (s.uptimeS >= last) {
        last = s.uptimeS;
        continue;
      }
      print('after restart: ${s.firmwareVersion} (uptime ${s.uptimeS} s)');
      return;
    }
    print('no restart seen within 2 minutes');
  } on ApiException catch (e) {
    print('error: $e');
  } finally {
    api.close();
  }
}
