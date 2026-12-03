import 'package:autopot/api/models.dart';
import 'package:autopot/status/status_controller.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mocktail/mocktail.dart';

import '../support/api_fakes.dart';

void main() {
  setUpAll(registerApiFallbacks);

  late MockApiClient api;

  setUp(() {
    api = MockApiClient();
    when(() => api.getStatus()).thenAnswer((_) async => statusFixture());
    when(() => api.getConfig()).thenAnswer((_) async => configFixture());
    when(() => api.getSim()).thenAnswer((_) async => simFixture());
  });

  test('refresh loads status, config and (in sim mode) sim', () async {
    final c = StatusController(api);
    await c.refresh();
    expect(c.online, isTrue);
    expect(c.status!.moistureMv, 2100);
    expect(c.config!['moist_thr_mv'], 1900);
    expect(c.sim!.speed, 60);
    verify(() => api.getConfig()).called(1);
  });

  test('config is loaded once, status every refresh', () async {
    final c = StatusController(api);
    await c.refresh();
    await c.refresh();
    verify(() => api.getStatus()).called(2);
    verify(() => api.getConfig()).called(1);
  });

  test('real mode does not ask for sim state', () async {
    when(() => api.getStatus())
        .thenAnswer((_) async => statusFixture((j) => j['mode'] = 'real'));
    final c = StatusController(api);
    await c.refresh();
    expect(c.sim, isNull);
    verifyNever(() => api.getSim());
  });

  test(
    'network failure marks the pot offline but keeps the last status',
    () async {
      final c = StatusController(api);
      await c.refresh();
      when(() => api.getStatus())
          .thenThrow(const ApiException(ApiErrorKind.offline));
      await c.refresh();
      expect(c.online, isFalse);
      expect(c.status, isNotNull);
      expect(c.lastSeen, isNotNull);
    },
  );

  test('sim change is sent and followed by a refresh', () async {
    when(() => api.putSim(any())).thenAnswer((_) async => 1);
    final c = StatusController(api);
    await c.refresh();
    await c.changeSim(const SimChange(tankEmpty: true));
    final sent =
        verify(() => api.putSim(captureAny())).captured.single as SimChange;
    expect(sent.toJson(), {'tank_empty': true});
    verify(() => api.getStatus()).called(2);
  });

  test('failed sim change is reported as error', () async {
    when(() => api.putSim(any()))
        .thenThrow(const ApiException(ApiErrorKind.notInSimMode));
    final c = StatusController(api);
    await c.refresh();
    expect(await c.changeSim(const SimChange(speed: 600)), isFalse);
    expect(c.lastActionError, ApiErrorKind.notInSimMode);
  });

  test('polling refreshes periodically until stopped', () async {
    final c = StatusController(api, interval: const Duration(milliseconds: 20));
    c.start();
    await Future<void>.delayed(const Duration(milliseconds: 75));
    c.stop();
    final calls = verify(() => api.getStatus()).callCount;
    expect(calls, greaterThanOrEqualTo(3));
    await Future<void>.delayed(const Duration(milliseconds: 50));
    verifyNever(() => api.getStatus());
  });
}
