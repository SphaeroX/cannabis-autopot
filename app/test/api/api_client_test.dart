import 'dart:convert';
import 'dart:io';
import 'dart:typed_data';

import 'package:autopot/api/api_client.dart';
import 'package:autopot/api/models.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/http.dart' as http;
import 'package:http/testing.dart';

/// Shared contract fixtures (also used by the firmware tests): `<repo>/tests/api/`.
String fixture(String name) => File('../tests/api/$name').readAsStringSync();

ApiClient clientFor(Future<http.Response> Function(http.Request r) handler) =>
    ApiClient(Uri.parse('http://autopot.local'), MockClient(handler));

http.Response json(String body, [int status = 200]) =>
    http.Response(body, status, headers: {'content-type': 'application/json'});

void main() {
  group('status', () {
    test('parses the status fixture', () async {
      final api = clientFor((r) async {
        expect(r.url.path, '/api/v1/status');
        return json(fixture('status.json'));
      });
      final s = await api.getStatus();
      expect(s.apiVersion, 1);
      expect(s.firmwareVersion, '84b084e');
      expect(s.mode, PotMode.sim);
      expect(s.uptimeS, 3600);
      expect(s.clockMinutes, 1215);
      expect(s.status, OverallStatus.normal);
      expect(s.moistureMv, 2100);
      expect(s.moisturePct, 36);
      expect(s.moistureStatus, 'ok');
      expect(s.lightMv, 2200);
      expect(s.lightGate, LightGate.bright);
      expect(s.lightFault, 'none');
      expect(s.wateringState, WateringState.idle);
      expect(s.pumpOn, isFalse);
      expect(s.airPumpOn, isTrue);
      expect(s.pendingWaterMl, 50);
      expect(s.tankEmpty, isFalse);
      expect(s.moistureFault, isFalse);
      expect(s.lightSensorFault, isFalse);
    });

    test('accepts null moisture before the first measurement', () {
      final map = jsonDecode(fixture('status.json')) as Map<String, dynamic>
        ..['moisture_mv'] = null
        ..['moisture_pct'] = null
        ..['moisture_status'] = null;
      final s = PotStatus.fromJson(map);
      expect(s.moistureMv, isNull);
      expect(s.moisturePct, isNull);
    });

    test('rejects a status with a missing or mistyped field', () {
      final map = jsonDecode(fixture('status.json')) as Map<String, dynamic>
        ..remove('tank_empty');
      expect(() => PotStatus.fromJson(map), throwsFormatException);
      final wrong = jsonDecode(fixture('status.json')) as Map<String, dynamic>
        ..['uptime_s'] = 'soon';
      expect(() => PotStatus.fromJson(wrong), throwsFormatException);
    });

    test('unknown enum values do not crash', () {
      final map = jsonDecode(fixture('status.json')) as Map<String, dynamic>
        ..['status'] = 'brand_new';
      expect(PotStatus.fromJson(map).status, OverallStatus.unknown);
    });

    test('network errors become ApiException(offline)', () async {
      final api = clientFor(
        (r) async => throw http.ClientException('no route'),
      );
      await expectLater(
        api.getStatus(),
        throwsA(
          isA<ApiException>().having(
            (e) => e.kind,
            'kind',
            ApiErrorKind.offline,
          ),
        ),
      );
    });
  });

  group('config', () {
    test('parses the config fixture into all keys', () async {
      final api = clientFor((r) async => json(fixture('config.json')));
      final c = await api.getConfig();
      expect(c.values.length, 25);
      expect(c['portion_ml'], 50);
      expect(c['pump_max_run_s'], 30);
      expect(c['moist_thr_mv'], 1900);
    });

    test('successful PUT reports restart_required', () async {
      final api = clientFor((r) async {
        expect(r.method, 'PUT');
        expect(jsonDecode(r.body), {'portion_ml': 70});
        return json(fixture('config_put_ok_response.json'));
      });
      final result = await api.putConfig({'portion_ml': 70});
      expect(result.saved, isTrue);
      expect(result.restartRequired, isTrue);
      expect(result.errors, isEmpty);
    });

    test('400 response lists the field errors', () async {
      final api = clientFor(
        (r) async => json(fixture('config_put_invalid_response.json'), 400),
      );
      final result = await api.putConfig({'portion_ml': 9999});
      expect(result.saved, isFalse);
      expect(result.errors.map((e) => e.key), [
        'portion_ml',
        'nope',
        'settle_s',
        'cycle_s',
      ]);
      expect(result.errors.first.reason, 'out_of_range');
      expect(result.errors.first.min, 5);
      expect(result.errors.first.max, 500);
      expect(result.errorFor('settle_s')!.reason, 'not_an_integer');
    });
  });

  group('sim', () {
    test('parses the sim fixture', () async {
      final api = clientFor((r) async => json(fixture('sim.json')));
      final s = await api.getSim();
      expect(s.speed, 60);
      expect(s.tankMl, 1600);
      expect(s.soilMv, 2100);
      expect(s.lightOverride, 'auto');
      expect(s.fault, 'none');
    });

    test('PUT sends only the given fields and returns accepted', () async {
      final api = clientFor((r) async {
        expect(jsonDecode(r.body), jsonDecode(fixture('sim_put_request.json')));
        return json(fixture('sim_put_response.json'));
      });
      final accepted = await api.putSim(
        const SimChange(
          speed: 600,
          tankEmpty: true,
          lightOverride: 'dark',
          fault: 'moisture',
          soilMv: 2400,
          button: true,
        ),
      );
      expect(accepted, 6);
    });

    test('409 in real mode becomes ApiException(notInSimMode)', () async {
      final api = clientFor(
        (r) async => json(fixture('sim_put_real_mode_response.json'), 409),
      );
      await expectLater(
        api.putSim(const SimChange(speed: 60)),
        throwsA(
          isA<ApiException>().having(
            (e) => e.kind,
            'kind',
            ApiErrorKind.notInSimMode,
          ),
        ),
      );
    });
  });

  group('settings and calibration (Task 19)', () {
    test('parses the config schema fixture', () async {
      final api = clientFor((r) async {
        expect(r.url.path, '/api/v1/config/schema');
        return json(fixture('config_schema.json'));
      });
      final schema = await api.getConfigSchema();
      expect(schema.fields.length, 25);
      final portion = schema['portion_ml']!;
      expect(portion.min, 5);
      expect(portion.max, 500);
      expect(portion.defaultValue, 50);
      expect(portion.unit, 'ml');
      expect(schema['nope'], isNull);
    });

    test('calibration success', () async {
      final api = clientFor((r) async {
        expect(r.method, 'POST');
        expect(r.url.path, '/api/v1/calibration');
        expect(
          jsonDecode(r.body),
          jsonDecode(fixture('calibration_request.json')),
        );
        return json(fixture('calibration_response.json'));
      });
      final result = await api.calibrate(CalibrationPoint.dry);
      expect(result.saved, isTrue);
      expect(result.measuredMv, 2650);
      expect(result.error, isNull);
    });

    test('calibration rejected with a reason', () async {
      final api = clientFor(
        (r) async => json(fixture('calibration_invalid_response.json'), 400),
      );
      final result = await api.calibrate(CalibrationPoint.dry);
      expect(result.saved, isFalse);
      expect(result.error, 'dry_not_above_wet');
      expect(result.measuredMv, 1100);
    });

    test('calibration with a sensor fault', () async {
      final api = clientFor(
        (r) async => json('{"error":"sensor_fault","measured_mv":20}', 409),
      );
      final result = await api.calibrate(CalibrationPoint.wet);
      expect(result.saved, isFalse);
      expect(result.error, 'sensor_fault');
    });

    test('restart', () async {
      final api = clientFor((r) async {
        expect(r.method, 'POST');
        expect(r.url.path, '/api/v1/restart');
        return json(fixture('restart_response.json'));
      });
      expect(await api.restart(), isTrue);
    });
  });

  test('base uri accepts host names and IPs', () {
    expect(
      ApiClient.baseUriFor('autopot.local'),
      Uri.parse('http://autopot.local'),
    );
    expect(
      ApiClient.baseUriFor('192.168.2.121'),
      Uri.parse('http://192.168.2.121'),
    );
    expect(
      ApiClient.baseUriFor('http://10.0.0.5:8080'),
      Uri.parse('http://10.0.0.5:8080'),
    );
  });

  group('pump test (Task 21)', () {
    test('sends the volume and parses the start', () async {
      final api = clientFor((r) async {
        expect(r.method, 'POST');
        expect(r.url.path, '/api/v1/pump-test');
        expect(
          jsonDecode(r.body),
          jsonDecode(fixture('pump_test_request.json')),
        );
        return json(fixture('pump_test_response.json'));
      });
      final result = await api.pumpTest(waterMl: 50);
      expect(result.started, isTrue);
      expect(result.runMs, 25000);
      expect(result.clamped, isFalse);
      expect(result.error, isNull);
    });

    test('sends the override flag', () async {
      final api = clientFor((r) async {
        expect(jsonDecode(r.body), {'water_ml': 80, 'override': true});
        return json(fixture('pump_test_response.json'));
      });
      await api.pumpTest(waterMl: 80, override: true);
    });

    test('blocked and busy are results, not exceptions', () async {
      var body = fixture('pump_test_blocked_response.json');
      final api = clientFor((r) async => json(body, 409));
      final blocked = await api.pumpTest(waterMl: 50);
      expect(blocked.started, isFalse);
      expect(blocked.error, 'blocked');
      expect(blocked.reason, 'tank_empty');
      body = '{"error":"busy"}';
      final busy = await api.pumpTest(waterMl: 50);
      expect(busy.error, 'busy');
      expect(busy.reason, isNull);
    });

    test('a server error throws', () async {
      final api = clientFor((r) async => json('{"error":"timeout"}', 503));
      expect(() => api.pumpTest(waterMl: 50), throwsA(isA<ApiException>()));
    });
  });

  group('OTA upload (Task 22)', () {
    test('streams the image and reports progress', () async {
      final bytes = Uint8List.fromList(List.filled(100000, 7));
      final api = clientFor((r) async {
        expect(r.method, 'POST');
        expect(r.url.path, '/api/v1/ota');
        expect(r.url.query, '');
        expect(r.headers['content-type'], 'application/octet-stream');
        expect(r.bodyBytes.length, 100000);
        return json(fixture('ota_response.json'));
      });
      final progress = <double>[];
      final result = await api.uploadFirmware(bytes, onProgress: progress.add);
      expect(result.updated, isTrue);
      expect(result.version, '0.22.1');
      expect(result.previous, '0.22.0');
      expect(progress.last, 1.0);
      expect(progress, orderedEquals([...progress]..sort()));
    });

    test('force adds the query flag', () async {
      final api = clientFor((r) async {
        expect(r.url.queryParameters['force'], '1');
        return json(fixture('ota_response.json'));
      });
      await api.uploadFirmware(Uint8List(200), force: true);
    });

    test('refusals are results with the reason', () async {
      var answer = json(fixture('ota_needs_confirm_response.json'), 409);
      final api = clientFor((r) async => answer);
      final refused = await api.uploadFirmware(Uint8List(200));
      expect(refused.updated, isFalse);
      expect(refused.error, 'needs_confirm');
      expect(refused.current, '0.22.0');
      expect(refused.newVersion, '0.21.0');
      answer = json('{"error":"image_too_large"}', 413);
      expect(
        (await api.uploadFirmware(Uint8List(200))).error,
        'image_too_large',
      );
      answer = json('{"error":"invalid_image"}', 400);
      expect((await api.uploadFirmware(Uint8List(200))).error, 'invalid_image');
    });

    test('a server error throws', () async {
      final api = clientFor(
        (r) async => json('{"error":"ota_write_failed"}', 500),
      );
      expect(
        () => api.uploadFirmware(Uint8List(200)),
        throwsA(isA<ApiException>()),
      );
    });
  });
}
