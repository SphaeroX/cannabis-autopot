import 'package:autopot/api/models.dart';
import 'package:autopot/calibration/calibration_page.dart';
import 'package:autopot/core/app_prefs.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/ota/ota_page.dart';
import 'package:autopot/settings/settings_controller.dart';
import 'package:autopot/settings/settings_page.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mocktail/mocktail.dart';
import 'package:shared_preferences/shared_preferences.dart';

import '../support/api_fakes.dart';

ConfigSchema schemaFixture() =>
    ConfigSchema.fromJson(fixtureJson('config_schema.json'));

Widget host(Widget child) => MaterialApp(
  theme: buildTheme(Brightness.dark),
  localizationsDelegates: AppLocalizations.localizationsDelegates,
  supportedLocales: AppLocalizations.supportedLocales,
  home: Scaffold(body: child),
);

void main() {
  setUpAll(registerApiFallbacks);
  late MockApiClient api;

  setUp(() {
    api = MockApiClient();
    when(() => api.getConfig()).thenAnswer((_) async => configFixture());
    when(() => api.getConfigSchema()).thenAnswer((_) async => schemaFixture());
  });

  group('controller', () {
    test('loads config and schema', () async {
      final c = SettingsController(api);
      await c.load();
      expect(c.config!['portion_ml'], 50);
      expect(c.schema!['portion_ml']!.max, 500);
    });

    test('local validation uses the schema ranges', () async {
      final c = SettingsController(api);
      await c.load();
      expect(c.validate('portion_ml', 70), isNull);
      expect(c.validate('portion_ml', 9999), isNotNull);
      expect(c.validate('portion_ml', null), isNotNull);
    });

    test('saving updates the value and asks for a restart', () async {
      when(() => api.putConfig(any())).thenAnswer(
        (_) async => const ConfigPutResult(saved: true, restartRequired: true),
      );
      final c = SettingsController(api);
      await c.load();
      final result = await c.save('portion_ml', 70);
      expect(result.saved, isTrue);
      expect(c.config!['portion_ml'], 70);
      expect(c.restartPending, isTrue);
      verify(() => api.putConfig({'portion_ml': 70})).called(1);
    });

    test('server field errors are returned and nothing changes', () async {
      when(() => api.putConfig(any())).thenAnswer(
        (_) async => const ConfigPutResult(
          saved: false,
          errors: [
            FieldError(
              key: 'portion_ml',
              reason: 'out_of_range',
              min: 5,
              max: 500,
            ),
          ],
        ),
      );
      final c = SettingsController(api);
      await c.load();
      final result = await c.save('portion_ml', 70);
      expect(result.errorFor('portion_ml'), isNotNull);
      expect(c.config!['portion_ml'], 50);
      expect(c.restartPending, isFalse);
    });

    test('restart clears the pending flag', () async {
      when(() => api.putConfig(any())).thenAnswer(
        (_) async => const ConfigPutResult(saved: true, restartRequired: true),
      );
      when(() => api.restart()).thenAnswer((_) async => true);
      final c = SettingsController(api);
      await c.load();
      await c.save('portion_ml', 70);
      expect(await c.restart(), isTrue);
      expect(c.restartPending, isFalse);
    });
  });

  group('settings page', () {
    late AppPrefs prefs;
    setUp(() async {
      SharedPreferences.setMockInitialValues({});
      prefs = AppPrefs(await SharedPreferences.getInstance());
    });

    Future<void> pumpPage(WidgetTester tester) async {
      await tester.pumpWidget(host(SettingsPage(api: api, prefs: prefs)));
      await tester.pumpAndSettle();
    }

    testWidgets('shows grouped values with units', (tester) async {
      await pumpPage(tester);
      expect(
        find.text('WATERING'),
        findsOneWidget,
      ); // group labels are upper case (design)
      expect(find.text('Portion'), findsOneWidget);
      expect(find.text('50 ml'), findsOneWidget);
      expect(find.text('APPEARANCE'), findsOneWidget);
    });

    testWidgets('edit sheet validates locally and disables Save', (
      tester,
    ) async {
      await pumpPage(tester);
      await tester.tap(find.text('Portion'));
      await tester.pumpAndSettle();
      await tester.enterText(find.byKey(const Key('edit-value')), '9999');
      await tester.pumpAndSettle();
      expect(find.text('Allowed: 5 – 500 ml'), findsOneWidget);
      final save = tester.widget<FilledButton>(
        find.byKey(const Key('edit-save')),
      );
      expect(save.onPressed, isNull);
    });

    testWidgets(
      'saving a valid value calls the API and shows the restart hint',
      (tester) async {
        when(() => api.putConfig(any())).thenAnswer(
          (_) async =>
              const ConfigPutResult(saved: true, restartRequired: true),
        );
        await pumpPage(tester);
        await tester.tap(find.text('Portion'));
        await tester.pumpAndSettle();
        await tester.enterText(find.byKey(const Key('edit-value')), '70');
        await tester.pumpAndSettle();
        await tester.tap(find.byKey(const Key('edit-save')));
        await tester.pumpAndSettle();
        verify(() => api.putConfig({'portion_ml': 70})).called(1);
        expect(find.text('70 ml'), findsOneWidget);
        expect(
          find.text('Restart the pot to apply the changes.'),
          findsOneWidget,
        );
      },
    );

    testWidgets('theme can be switched', (tester) async {
      await pumpPage(tester);
      await tester.tap(find.text('Light'));
      await tester.pumpAndSettle();
      expect(prefs.themeMode, ThemeMode.light);
    });

    testWidgets('forget pot clears the stored address', (tester) async {
      await prefs.setHost('autopot.local');
      await pumpPage(tester);
      await tester.scrollUntilVisible(find.text('Forget this pot'), 300);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Forget this pot'));
      await tester.pumpAndSettle();
      expect(prefs.host, isNull);
    });

    testWidgets('firmware update opens the OTA page', (tester) async {
      when(() => api.getStatus()).thenAnswer((_) async => statusFixture());
      await pumpPage(tester);
      await tester.scrollUntilVisible(find.text('Firmware update'), 300);
      await tester.pumpAndSettle();
      await tester.tap(find.text('Firmware update'));
      await tester.pumpAndSettle();
      expect(find.byType(OtaPage), findsOneWidget);
    });
  });

  group('calibration page', () {
    testWidgets('dry and wet readings are taken and shown', (tester) async {
      when(() => api.calibrate(CalibrationPoint.dry)).thenAnswer(
        (_) async => const CalibrationResult(saved: true, measuredMv: 2650),
      );
      when(() => api.calibrate(CalibrationPoint.wet)).thenAnswer(
        (_) async => const CalibrationResult(saved: true, measuredMv: 1250),
      );
      await tester.pumpWidget(host(CalibrationPage(api: api)));
      await tester.tap(find.byKey(const Key('calibrate-dry')));
      await tester.pumpAndSettle();
      expect(find.text('Saved: 2 650 mV'), findsOneWidget);
      await tester.tap(find.byKey(const Key('calibrate-wet')));
      await tester.pumpAndSettle();
      expect(find.text('Saved: 1 250 mV'), findsOneWidget);
    });

    testWidgets('rejected reading shows the reason', (tester) async {
      when(() => api.calibrate(CalibrationPoint.dry)).thenAnswer(
        (_) async => const CalibrationResult(
          saved: false,
          measuredMv: 1100,
          error: 'dry_not_above_wet',
        ),
      );
      await tester.pumpWidget(host(CalibrationPage(api: api)));
      await tester.tap(find.byKey(const Key('calibrate-dry')));
      await tester.pumpAndSettle();
      expect(
        find.textContaining('must be higher than the wet point'),
        findsOneWidget,
      );
    });
  });
}
