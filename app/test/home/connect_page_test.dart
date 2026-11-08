import 'package:autopot/api/discovery.dart';
import 'package:autopot/core/app_prefs.dart';
import 'package:autopot/home/connect_page.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:shared_preferences/shared_preferences.dart';

import '../support/fake_ble_driver.dart';

class FakeDiscovery implements PotDiscovery {
  FakeDiscovery(this.result);
  final List<DiscoveredPot> result;
  int calls = 0;
  @override
  Future<List<DiscoveredPot>> discover({
    Duration timeout = const Duration(seconds: 4),
  }) async {
    calls++;
    return result;
  }
}

Future<AppPrefs> prefs() async {
  SharedPreferences.setMockInitialValues({});
  return AppPrefs(await SharedPreferences.getInstance());
}

Widget host(Widget child) => MaterialApp(
  theme: buildTheme(Brightness.dark),
  localizationsDelegates: AppLocalizations.localizationsDelegates,
  supportedLocales: AppLocalizations.supportedLocales,
  home: child,
);

void main() {
  testWidgets('found pot can be chosen and is stored', (tester) async {
    final p = await prefs();
    final discovery = FakeDiscovery(const [
      DiscoveredPot(name: 'Cannabis Autopot', host: '192.168.2.121', port: 80),
    ]);
    await tester.pumpWidget(
      host(
        ConnectPage(prefs: p, discovery: discovery, bleDriver: FakeBleDriver()),
      ),
    );
    await tester.pumpAndSettle();
    expect(find.text('Cannabis Autopot'), findsOneWidget);
    await tester.tap(find.text('Cannabis Autopot'));
    await tester.pumpAndSettle();
    expect(p.host, '192.168.2.121');
  });

  testWidgets('manual address is stored', (tester) async {
    final p = await prefs();
    await tester.pumpWidget(
      host(
        ConnectPage(
          prefs: p,
          discovery: FakeDiscovery(const []),
          bleDriver: FakeBleDriver(),
        ),
      ),
    );
    await tester.pumpAndSettle();
    expect(
      find.text(
        'No pot found on this network. Enter its address or set up a new pot.',
      ),
      findsOneWidget,
    );
    await tester.enterText(
      find.byKey(const Key('manual-address')),
      ' autopot.local ',
    );
    await tester.tap(find.text('Connect'));
    await tester.pumpAndSettle();
    expect(p.host, 'autopot.local');
  });

  testWidgets('search again repeats the discovery', (tester) async {
    final p = await prefs();
    final discovery = FakeDiscovery(const []);
    await tester.pumpWidget(
      host(
        ConnectPage(prefs: p, discovery: discovery, bleDriver: FakeBleDriver()),
      ),
    );
    await tester.pumpAndSettle();
    await tester.tap(find.text('Search again'));
    await tester.pumpAndSettle();
    expect(discovery.calls, 2);
  });
}
