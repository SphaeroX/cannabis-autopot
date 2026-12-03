// Optional test against a real pot in sim mode. Skipped unless AUTOPOT_HOST is set:
//   cd app && AUTOPOT_HOST=autopot.local flutter test test/board
import 'dart:io';

import 'package:autopot/api/api_client.dart';
import 'package:autopot/api/models.dart';
import 'package:autopot/l10n/app_localizations.dart';
import 'package:autopot/status/status_controller.dart';
import 'package:autopot/status/status_page.dart';
import 'package:autopot/ui/theme.dart';
import 'package:flutter/material.dart';
import 'package:flutter_test/flutter_test.dart';
import 'package:http/io_client.dart';

final host = Platform.environment['AUTOPOT_HOST'];

void main() {
  testWidgets('status page renders the live pot and the sim panel works', (
    tester,
  ) async {
    // flutter_test replaces HTTP in its zone; build a real client with default overrides.
    final real = HttpOverrides.runWithHttpOverrides(
      HttpClient.new,
      _RealHttp(),
    );
    final api = ApiClient(ApiClient.baseUriFor(host!), IOClient(real));
    final controller = StatusController(
      api,
      interval: const Duration(hours: 1),
    );
    await tester.runAsync(() async {
      await tester.pumpWidget(
        MaterialApp(
          theme: buildTheme(Brightness.dark),
          localizationsDelegates: AppLocalizations.localizationsDelegates,
          supportedLocales: AppLocalizations.supportedLocales,
          home: Scaffold(
            body: StatusPage(
              controller: controller,
              host: host!,
              autoStart: false,
            ),
          ),
        ),
      );
      await controller.refresh();
    });
    await tester.pump();
    expect(find.text('Connected · $host'), findsOneWidget);
    expect(find.textContaining('mV raw'), findsOneWidget);
    expect(controller.sim, isNotNull, reason: 'pot must be in sim mode');

    final before = controller.sim!.lightOverride;
    final next = before == 'dark' ? 'bright' : 'dark';
    final segment = find.text(next == 'dark' ? 'Dark' : 'Bright').last;
    await tester.ensureVisible(segment);
    await tester.pumpAndSettle();
    await tester.tap(segment);
    // the request runs in the test zone: alternate real waiting and the test clock
    for (var i = 0; i < 40 && controller.sim!.lightOverride != next; i++) {
      await tester.runAsync(
        () => Future<void>.delayed(const Duration(milliseconds: 100)),
      );
      await tester.pump(const Duration(milliseconds: 200));
    }
    expect(controller.sim!.lightOverride, next);

    // restore the previous light setting (best effort)
    // fresh client: the page's connection belongs to the test zone's fake clock
    await tester.runAsync(() async {
      final fresh = ApiClient(
        ApiClient.baseUriFor(host!),
        IOClient(
          HttpOverrides.runWithHttpOverrides(HttpClient.new, _RealHttp()),
        ),
      );
      await fresh.putSim(SimChange(lightOverride: before));
      fresh.close();
    });
    await tester.pumpWidget(const SizedBox());
    api.close();
  }, skip: host == null);
}

class _RealHttp extends HttpOverrides {}
