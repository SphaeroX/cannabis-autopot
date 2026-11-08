import 'package:autopot/api/models.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/ota/ota_controller.dart';
import 'package:autopot/ota/ota_page.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mocktail/mocktail.dart';

import '../support/api_fakes.dart';
import 'firmware_image_test.dart' show image;

Widget host(Widget child) => MaterialApp(
  theme: buildTheme(Brightness.dark),
  localizationsDelegates: AppLocalizations.localizationsDelegates,
  supportedLocales: AppLocalizations.supportedLocales,
  home: child,
);

PotStatus status(String version, int uptime) => statusFixture((j) {
  j['firmware_version'] = version;
  j['uptime_s'] = uptime;
});

void main() {
  setUpAll(() => registerFallbackValue(image('0.0.1').bytes));
  late MockApiClient api;
  late List<PotStatus> answers;
  FirmwareImage? picked;

  setUp(() {
    api = MockApiClient();
    answers = [status('0.22.0', 500)];
    when(() => api.getStatus()).thenAnswer(
      (_) async => answers.length > 1 ? answers.removeAt(0) : answers.first,
    );
    picked = image('0.22.1');
  });

  Future<void> open(WidgetTester tester) async {
    await tester.pumpWidget(
      host(
        OtaPage(
          api: api,
          pickFile: () async => picked,
          controller: OtaController(api, wait: (_) async {}),
        ),
      ),
    );
    await tester.pumpAndSettle();
    expect(find.textContaining('0.22.0'), findsOneWidget);
    await tester.tap(find.byKey(const Key('ota-pick')));
    await tester.pumpAndSettle();
  }

  void uploads(OtaUploadResult result, {required bool force}) => when(
    () => api.uploadFirmware(
      any(),
      force: force,
      onProgress: any(named: 'onProgress'),
    ),
  ).thenAnswer((_) async => result);

  testWidgets('newer image: install, restart, new version shown', (
    tester,
  ) async {
    uploads(
      const OtaUploadResult(
        updated: true,
        version: '0.22.1',
        previous: '0.22.0',
      ),
      force: false,
    );
    await open(tester);
    expect(find.textContaining('0.22.1'), findsWidgets);
    answers = [status('0.22.1', 5)];
    await tester.tap(find.byKey(const Key('ota-install')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('ota-done')), findsOneWidget);
    expect(find.textContaining('0.22.1'), findsWidgets);
  });

  testWidgets('older image needs a confirmation and is sent with force', (
    tester,
  ) async {
    picked = image('0.21.0');
    uploads(
      const OtaUploadResult(
        updated: true,
        version: '0.21.0',
        previous: '0.22.0',
      ),
      force: true,
    );
    await open(tester);
    await tester.tap(find.byKey(const Key('ota-install')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('ota-confirm')), findsOneWidget);
    answers = [status('0.21.0', 5)];
    await tester.tap(find.byKey(const Key('ota-confirm')));
    await tester.pumpAndSettle();
    verify(
      () => api.uploadFirmware(
        any(),
        force: true,
        onProgress: any(named: 'onProgress'),
      ),
    ).called(1);
    expect(find.byKey(const Key('ota-done')), findsOneWidget);
  });

  testWidgets('cancelling the confirmation uploads nothing', (tester) async {
    picked = image('0.22.0');
    await open(tester);
    await tester.tap(find.byKey(const Key('ota-install')));
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('ota-cancel')));
    await tester.pumpAndSettle();
    verifyNever(
      () => api.uploadFirmware(
        any(),
        force: any(named: 'force'),
        onProgress: any(named: 'onProgress'),
      ),
    );
  });

  testWidgets('an invalid file cannot be installed', (tester) async {
    picked = FirmwareImage(
      name: 'photo.jpg',
      bytes: image('x', size: 50).bytes,
    );
    await open(tester);
    expect(find.byKey(const Key('ota-error')), findsOneWidget);
    final button = tester.widget<FilledButton>(
      find.byKey(const Key('ota-install')),
    );
    expect(button.onPressed, isNull);
  });

  testWidgets('a server refusal is shown as a message', (tester) async {
    uploads(
      const OtaUploadResult(updated: false, error: 'invalid_image'),
      force: false,
    );
    await open(tester);
    await tester.tap(find.byKey(const Key('ota-install')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('ota-error')), findsOneWidget);
  });

  testWidgets('a rollback is reported', (tester) async {
    uploads(
      const OtaUploadResult(
        updated: true,
        version: '0.22.1',
        previous: '0.22.0',
      ),
      force: false,
    );
    await open(tester);
    answers = [status('0.22.0', 4)];
    await tester.tap(find.byKey(const Key('ota-install')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('ota-rolled-back')), findsOneWidget);
  });
}
