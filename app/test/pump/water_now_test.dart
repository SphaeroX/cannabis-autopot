import 'package:autopot/api/models.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/pump/water_now_card.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mocktail/mocktail.dart';

import '../support/api_fakes.dart';

Widget host(Widget child) => MaterialApp(
  theme: buildTheme(Brightness.dark),
  localizationsDelegates: AppLocalizations.localizationsDelegates,
  supportedLocales: AppLocalizations.supportedLocales,
  home: Scaffold(body: ListView(children: [child])),
);

const started = PumpTestResult(started: true, runMs: 25000);

void main() {
  late MockApiClient api;
  late int refreshed;

  setUp(() {
    api = MockApiClient();
    refreshed = 0;
  });

  Future<void> open(WidgetTester tester, {int? portion = 50}) async {
    await tester.pumpWidget(
      host(
        WaterNowCard(
          api: api,
          defaultMl: portion,
          onStarted: () => refreshed++,
        ),
      ),
    );
    await tester.tap(find.byKey(const Key('water-now')));
    await tester.pumpAndSettle();
  }

  testWidgets('confirm uses the configured portion', (tester) async {
    when(() => api.pumpTest(waterMl: 50, override: false))
        .thenAnswer((_) async => started);
    await open(tester);
    expect(find.widgetWithText(TextField, '50'), findsOneWidget);
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    verify(() => api.pumpTest(waterMl: 50, override: false)).called(1);
    expect(find.textContaining('50 ml'), findsOneWidget);
    expect(refreshed, 1);
  });

  testWidgets('the amount can be changed and is validated', (tester) async {
    when(() => api.pumpTest(waterMl: 120, override: false))
        .thenAnswer((_) async => started);
    await open(tester);
    await tester.enterText(find.byType(TextField), '0');
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    verifyNever(
      () => api.pumpTest(
        waterMl: any(named: 'waterMl'),
        override: any(named: 'override'),
      ),
    );
    await tester.enterText(find.byType(TextField), '120');
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    verify(() => api.pumpTest(waterMl: 120, override: false)).called(1);
  });

  testWidgets('cancel sends nothing', (tester) async {
    await open(tester, portion: null);
    expect(find.widgetWithText(TextField, '50'), findsOneWidget);
    await tester.tap(find.byKey(const Key('water-cancel')));
    await tester.pumpAndSettle();
    verifyZeroInteractions(api);
  });

  testWidgets('blocked asks for an override and repeats with it', (
    tester,
  ) async {
    when(() => api.pumpTest(waterMl: 50, override: false)).thenAnswer(
      (_) async => const PumpTestResult(
        started: false,
        error: 'blocked',
        reason: 'tank_empty',
      ),
    );
    when(() => api.pumpTest(waterMl: 50, override: true))
        .thenAnswer((_) async => started);
    await open(tester);
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('water-override')), findsOneWidget);
    await tester.tap(find.byKey(const Key('water-override')));
    await tester.pumpAndSettle();
    verify(() => api.pumpTest(waterMl: 50, override: true)).called(1);
    expect(refreshed, 1);
  });

  testWidgets('declining the override does not pump', (tester) async {
    when(() => api.pumpTest(waterMl: 50, override: false)).thenAnswer(
      (_) async => const PumpTestResult(
        started: false,
        error: 'blocked',
        reason: 'moisture_fault',
      ),
    );
    await open(tester);
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('water-cancel')));
    await tester.pumpAndSettle();
    verifyNever(() => api.pumpTest(waterMl: 50, override: true));
    expect(refreshed, 0);
  });

  testWidgets('busy and offline show a message', (tester) async {
    when(() => api.pumpTest(waterMl: 50, override: false)).thenAnswer(
      (_) async => const PumpTestResult(started: false, error: 'busy'),
    );
    await open(tester);
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('water-message')), findsOneWidget);

    when(() => api.pumpTest(waterMl: 50, override: false))
        .thenThrow(const ApiException(ApiErrorKind.offline));
    await tester.tap(find.byKey(const Key('water-now')));
    await tester.pumpAndSettle();
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    expect(find.byKey(const Key('water-message')), findsOneWidget);
    expect(refreshed, 0);
  });

  testWidgets('a clamped run says so', (tester) async {
    when(() => api.pumpTest(waterMl: 50, override: false)).thenAnswer(
      (_) async =>
          const PumpTestResult(started: true, runMs: 30000, clamped: true),
    );
    await open(tester);
    await tester.tap(find.byKey(const Key('water-confirm')));
    await tester.pumpAndSettle();
    expect(find.textContaining('30 s'), findsOneWidget);
  });
}
