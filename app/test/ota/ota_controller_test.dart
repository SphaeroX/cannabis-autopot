import 'package:autopot/api/models.dart';
import 'package:autopot/ota/ota_controller.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mocktail/mocktail.dart';

import '../support/api_fakes.dart';
import 'firmware_image_test.dart' show image;

PotStatus status(String version, int uptime) => statusFixture((j) {
  j['firmware_version'] = version;
  j['uptime_s'] = uptime;
});

const updated = OtaUploadResult(
  updated: true,
  version: '0.22.1',
  previous: '0.22.0',
);

void main() {
  setUpAll(() => registerFallbackValue(image('0.0.1').bytes));
  late MockApiClient api;

  setUp(() => api = MockApiClient());

  void upload(OtaUploadResult result, {bool force = false}) {
    when(
      () => api.uploadFirmware(
        any(),
        force: force,
        onProgress: any(named: 'onProgress'),
      ),
    ).thenAnswer((inv) async {
      final progress =
          inv.namedArguments[#onProgress] as void Function(double)?;
      progress?.call(0.5);
      progress?.call(1);
      return result;
    });
  }

  test('loads the current version and classifies the picked file', () async {
    when(() => api.getStatus()).thenAnswer((_) async => status('0.22.0', 500));
    final c = OtaController(api);
    await c.loadCurrent();
    expect(c.currentVersion, '0.22.0');
    c.select(image('0.22.1'));
    expect(c.phase, OtaPhase.ready);
    expect(c.kind, UpdateKind.newer);
    c.select(image('0.21.0'));
    expect(c.kind, UpdateKind.sameOrOlder);
    expect(c.needsConfirmation, isTrue);
  });

  // Polls without real delays; counts the waits.
  late int waits;
  OtaController controller() {
    waits = 0;
    return OtaController(api, wait: (_) async => waits++);
  }

  test('upload, restart and the new version is confirmed', () async {
    {
      final answers = <Object>[
        status('0.22.0', 500),
        status(
          '0.22.0',
          540,
        ), // old firmware still answers right after the upload
        const ApiException(ApiErrorKind.offline),
        status('0.22.1', 6), // rebooted into the new image
      ];
      when(() => api.getStatus()).thenAnswer((_) async {
        final next = answers.removeAt(0);
        if (next is ApiException) throw next;
        return next as PotStatus;
      });
      upload(updated);
      final c = controller();
      final progress = <double>[];
      final phases = <OtaPhase>[];
      c.addListener(() {
        progress.add(c.progress);
        phases.add(c.phase);
      });
      await c.loadCurrent();
      c.select(image('0.22.1'));
      await c.install();
      expect(progress, containsAllInOrder([0.5, 1.0]));
      expect(
        phases,
        containsAllInOrder([OtaPhase.uploading, OtaPhase.restarting]),
      );
      expect(c.phase, OtaPhase.done);
      expect(c.runningVersion, '0.22.1');
      expect(waits, 3);
    }
  });

  test('a reboot into the old version is reported as rollback', () async {
    {
      final answers = [status('0.22.0', 500), status('0.22.0', 4)];
      when(() => api.getStatus()).thenAnswer((_) async => answers.removeAt(0));
      upload(updated);
      final c = controller();
      await c.loadCurrent();
      c.select(image('0.22.1'));
      await c.install();
      expect(c.phase, OtaPhase.rolledBack);
      expect(c.runningVersion, '0.22.0');
    }
  });

  test('no answer after the restart ends in a timeout', () async {
    {
      var first = true;
      when(() => api.getStatus()).thenAnswer((_) async {
        if (first) {
          first = false;
          return status('0.22.0', 500);
        }
        throw const ApiException(ApiErrorKind.offline);
      });
      upload(updated);
      final c = controller();
      await c.loadCurrent();
      c.select(image('0.22.1'));
      await c.install();
      expect(c.phase, OtaPhase.failed);
      expect(c.error, 'timeout');
      expect(waits, OtaController.maxPolls);
    }
  });

  test('older versions are sent with force; refusals become errors', () async {
    when(() => api.getStatus()).thenAnswer((_) async => status('0.22.0', 500));
    upload(
      const OtaUploadResult(updated: false, error: 'invalid_image'),
      force: true,
    );
    final c = controller();
    await c.loadCurrent();
    c.select(image('0.21.0'));
    await c.install(force: true);
    verify(
      () => api.uploadFirmware(
        any(),
        force: true,
        onProgress: any(named: 'onProgress'),
      ),
    ).called(1);
    expect(c.phase, OtaPhase.failed);
    expect(c.error, 'invalid_image');
  });

  test('an offline pot during the upload is an error', () async {
    when(() => api.getStatus()).thenAnswer((_) async => status('0.22.0', 500));
    when(
      () => api.uploadFirmware(
        any(),
        force: any(named: 'force'),
        onProgress: any(named: 'onProgress'),
      ),
    ).thenThrow(const ApiException(ApiErrorKind.offline));
    final c = controller();
    await c.loadCurrent();
    c.select(image('0.22.1'));
    await c.install();
    expect(c.phase, OtaPhase.failed);
    expect(c.error, 'offline');
  });
}
