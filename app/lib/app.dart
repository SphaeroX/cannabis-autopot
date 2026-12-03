import 'package:flutter/material.dart';

import 'api/discovery.dart';
import 'core/app_prefs.dart';
import 'home/connect_page.dart';
import 'home/home_shell.dart';
import 'l10n/app_localizations.dart';
import 'setup/ble_driver.dart';
import 'ui/theme.dart';

/// Root widget: themes, localisation, and the choice between "connect / set up" and the
/// main tabs, depending on whether the phone knows a pot address.
class AutopotApp extends StatelessWidget {
  const AutopotApp({
    super.key,
    required this.prefs,
    required this.bleDriver,
    required this.discovery,
    this.home,
  });

  final AppPrefs prefs;
  final BleSetupDriver bleDriver;
  final PotDiscovery discovery;

  /// Main screen for a known pot; defaults to [HomeShell].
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
            ? ConnectPage(
                prefs: prefs,
                discovery: discovery,
                bleDriver: bleDriver,
              )
            : KeyedSubtree(
                key: ValueKey(prefs.host),
                child:
                    home?.call(context, prefs.host!) ??
                    HomeShell(host: prefs.host!, prefs: prefs),
              ),
      ),
    );
  }
}
