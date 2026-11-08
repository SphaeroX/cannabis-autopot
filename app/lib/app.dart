import 'package:flutter/material.dart';

import 'core/app_prefs.dart';
import 'l10n/app_localizations.dart';
import 'setup/ble_driver.dart';
import 'setup/setup_page.dart';
import 'ui/theme.dart';

/// Root widget: themes, localisation, and the choice between "connect / set up" and the
/// main tabs, depending on whether the phone knows a pot address.
class AutopotApp extends StatelessWidget {
  const AutopotApp({
    super.key,
    required this.prefs,
    required this.bleDriver,
    this.home,
  });

  final AppPrefs prefs;
  final BleSetupDriver bleDriver;

  /// Builds the main screen for a known pot (injected so later tasks and tests can supply
  /// the full tab shell).
  final Widget Function(BuildContext context, String host)? home;

  @override
  Widget build(BuildContext context) {
    return ListenableBuilder(
      listenable: prefs,
      builder: (context, _) => MaterialApp(
        title: 'Autopot',
        debugShowCheckedModeBanner: false,
        theme: buildTheme(Brightness.light),
        darkTheme: buildTheme(Brightness.dark),
        themeMode: prefs.themeMode,
        localizationsDelegates: AppLocalizations.localizationsDelegates,
        supportedLocales: AppLocalizations.supportedLocales,
        home: prefs.host == null
            ? _NoPotPage(prefs: prefs, bleDriver: bleDriver)
            : (home?.call(context, prefs.host!) ??
                  _PlaceholderHome(prefs: prefs)),
      ),
    );
  }
}

class _NoPotPage extends StatelessWidget {
  const _NoPotPage({required this.prefs, required this.bleDriver});
  final AppPrefs prefs;
  final BleSetupDriver bleDriver;

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Scaffold(
      appBar: AppBar(title: Text(l.connectTitle)),
      body: Center(
        child: FilledButton(
          key: const Key('open-setup'),
          onPressed: () => Navigator.of(context).push(
            MaterialPageRoute<void>(
              builder: (_) => SetupPage(
                driver: bleDriver,
                onDone: (host) {
                  prefs.setHost(host);
                  Navigator.of(context).popUntil((r) => r.isFirst);
                },
              ),
            ),
          ),
          child: Text(l.connectSetupNew),
        ),
      ),
    );
  }
}

class _PlaceholderHome extends StatelessWidget {
  const _PlaceholderHome({required this.prefs});
  final AppPrefs prefs;

  @override
  Widget build(BuildContext context) =>
      Scaffold(body: Center(child: Text(prefs.host ?? '')));
}
