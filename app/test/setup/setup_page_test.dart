import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/setup/ble_driver.dart';
import 'package:autopot/setup/setup_page.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';

import '../support/fake_ble_driver.dart';

Widget host(Widget child) => MaterialApp(
  theme: buildTheme(Brightness.dark),
  localizationsDelegates: AppLocalizations.localizationsDelegates,
  supportedLocales: AppLocalizations.supportedLocales,
  home: child,
);

void main() {
  testWidgets('full setup: pick pot, fill form, provisioning succeeds', (
    tester,
  ) async {
    final driver = FakeBleDriver();
    String? doneHost;
    await tester.pumpWidget(
      host(
        SetupPage(
          driver: driver,
          onDone: (h) => doneHost = h,
          statusInterval: Duration.zero,
        ),
      ),
    );
    await tester.pump();
    driver.emit([FakeBleDriver.found]);
    await tester.pump();
    await tester.tap(find.byKey(const Key('pot-AA:BB')));
    await tester.pumpAndSettle();

    await tester.enterText(find.byKey(const Key('setup-pop')), 'pot-bb84d9d8');
    await tester.enterText(find.byKey(const Key('setup-ssid')), 'HomeNet');
    await tester.enterText(
      find.byKey(const Key('setup-password')),
      'secret-pass',
    );
    await tester.enterText(find.byKey(const Key('setup-token')), '123456:ABC');
    await tester.enterText(find.byKey(const Key('setup-chat')), '42');
    await tester.ensureVisible(find.byKey(const Key('setup-start')));
    await tester.runAsync(() async {
      await tester.tap(find.byKey(const Key('setup-start')));
      await Future<void>.delayed(const Duration(milliseconds: 500));
    });
    await tester.pumpAndSettle();

    expect(find.text('The pot is online at 192.168.2.121'), findsOneWidget);
    expect(driver.pot.telegram, '123456:ABC\n42');
    await tester.tap(find.byKey(const Key('setup-open-dashboard')));
    expect(doneHost, '192.168.2.121');
  });

  testWidgets('empty form shows field errors', (tester) async {
    final driver = FakeBleDriver();
    await tester.pumpWidget(host(SetupPage(driver: driver, onDone: (_) {})));
    await tester.pump();
    driver.emit([FakeBleDriver.found]);
    await tester.pump();
    await tester.tap(find.byKey(const Key('pot-AA:BB')));
    await tester.pumpAndSettle();
    await tester.ensureVisible(find.byKey(const Key('setup-start')));
    await tester.tap(find.byKey(const Key('setup-start')));
    await tester.pumpAndSettle();
    expect(find.text('Check this value'), findsWidgets);
  });

  testWidgets('bluetooth off shows the hint', (tester) async {
    await tester.pumpWidget(
      host(
        SetupPage(
          driver: FakeBleDriver(state: BleAvailability.off),
          onDone: (_) {},
        ),
      ),
    );
    await tester.pumpAndSettle();
    expect(
      find.text('Bluetooth is off. Turn it on to set up the pot.'),
      findsOneWidget,
    );
  });
}
