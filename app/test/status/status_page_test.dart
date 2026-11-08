import 'package:autopot/api/models.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/status/status_controller.dart';
import 'package:autopot/status/status_page.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:mocktail/mocktail.dart';

import '../support/api_fakes.dart';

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
    when(() => api.getStatus()).thenAnswer((_) async => statusFixture());
    when(() => api.getConfig()).thenAnswer((_) async => configFixture());
    when(() => api.getSim()).thenAnswer((_) async => simFixture());
    when(() => api.putSim(any())).thenAnswer((_) async => 1);
  });

  Future<void> pumpStatus(WidgetTester tester) async {
    final controller = StatusController(
      api,
      interval: const Duration(hours: 1),
    );
    await tester.pumpWidget(
      host(StatusPage(controller: controller, host: 'autopot.local')),
    );
    await tester.pumpAndSettle();
  }

  Future<void> tearDownPage(WidgetTester tester) async {
    await tester.pumpWidget(const SizedBox());
  }

  testWidgets('shows moisture, raw value, tiles and the sim panel', (
    tester,
  ) async {
    await pumpStatus(tester);
    expect(find.text('36 %'), findsOneWidget);
    expect(find.text('2 100 mV raw · threshold 1 900 mV'), findsOneWidget);
    expect(find.text('Connected · autopot.local'), findsOneWidget);
    expect(find.text('Healthy'), findsOneWidget);
    expect(find.text('Bright'), findsWidgets);
    expect(find.text('1 600 ml'), findsOneWidget); // sim tank
    expect(
      find.text('Dry · waters in the next dark phase (50 ml)'),
      findsOneWidget,
    );
    await tester.scrollUntilVisible(find.text('Press refill button'), 200);
    expect(find.text('Time-lapse'), findsOneWidget);
    await tearDownPage(tester);
  });

  testWidgets('tank empty shows the banner and chip', (tester) async {
    when(() => api.getStatus()).thenAnswer(
      (_) async => statusFixture((j) {
        j['status'] = 'tank_empty';
        j['tank_empty'] = true;
      }),
    );
    await pumpStatus(tester);
    expect(find.text('Tank empty'), findsWidgets);
    expect(
      find.text(
        'Watering is blocked. Refill the tank, then press the refill button.',
      ),
      findsOneWidget,
    );
    await tearDownPage(tester);
  });

  testWidgets('unreachable pot shows the offline banner', (tester) async {
    when(() => api.getStatus())
        .thenThrow(const ApiException(ApiErrorKind.offline));
    await pumpStatus(tester);
    expect(find.text('Pot not reachable'), findsOneWidget);
    expect(find.text('Offline · cannot reach autopot.local'), findsOneWidget);
    await tearDownPage(tester);
  });

  testWidgets('real mode hides the sim panel', (tester) async {
    when(() => api.getStatus())
        .thenAnswer((_) async => statusFixture((j) => j['mode'] = 'real'));
    await pumpStatus(tester);
    expect(find.text('Time-lapse'), findsNothing);
    expect(find.text('OK'), findsOneWidget); // tank tile without sim volume
    await tearDownPage(tester);
  });

  testWidgets('sim panel sends tank empty and refill button', (tester) async {
    await pumpStatus(tester);
    await tester.ensureVisible(find.text('Empty tank'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Empty tank'));
    await tester.pumpAndSettle();
    var sent =
        verify(() => api.putSim(captureAny())).captured.last as SimChange;
    expect(sent.toJson(), {'tank_empty': true});

    await tester.ensureVisible(find.text('Press refill button'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('Press refill button'));
    await tester.pumpAndSettle();
    sent = verify(() => api.putSim(captureAny())).captured.last as SimChange;
    expect(sent.toJson(), {'button': true});

    await tester.ensureVisible(find.text('×600'));
    await tester.pumpAndSettle();
    await tester.tap(find.text('×600'));
    await tester.pumpAndSettle();
    sent = verify(() => api.putSim(captureAny())).captured.last as SimChange;
    expect(sent.toJson(), {'speed': 600});
    await tearDownPage(tester);
  });
}
