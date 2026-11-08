import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../core/app_prefs.dart';
import '../l10n/app_localizations.dart';
import '../settings/settings_page.dart';
import '../status/status_controller.dart';
import '../status/status_page.dart';

/// Builds the content of the History and Settings tabs (filled in by later tasks).
typedef TabBuilder = Widget Function(
  BuildContext context,
  ApiClient api,
  StatusController status,
);

/// Main screen for a known pot: bottom navigation with Status, History and Settings.
class HomeShell extends StatefulWidget {
  const HomeShell({
    super.key,
    required this.host,
    required this.prefs,
    this.api,
    this.historyTab,
    this.settingsTab,
    this.statusExtras,
    this.trend,
  });

  final String host;
  final AppPrefs prefs;
  final ApiClient? api;
  final TabBuilder? historyTab;
  final TabBuilder? settingsTab;
  final List<Widget> Function(
    BuildContext context,
    ApiClient api,
    StatusController status,
  )?
  statusExtras;
  final TabBuilder? trend;

  @override
  State<HomeShell> createState() => _HomeShellState();
}

class _HomeShellState extends State<HomeShell> {
  late final ApiClient _api =
      widget.api ?? ApiClient(ApiClient.baseUriFor(widget.host));
  late final StatusController _status = StatusController(_api);
  int _tab = 0;

  @override
  void dispose() {
    _status.dispose();
    if (widget.api == null) _api.close();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final body = switch (_tab) {
      1 =>
        widget.historyTab?.call(context, _api, _status) ??
            Center(child: Text(l.historyComingSoon)),
      2 =>
        widget.settingsTab?.call(context, _api, _status) ??
            SettingsPage(
              api: _api,
              prefs: widget.prefs,
              onSaved: _status.invalidateConfig,
            ),
      _ => StatusPage(
        controller: _status,
        host: widget.host,
        extraActions:
            widget.statusExtras?.call(context, _api, _status) ?? const [],
        trend: widget.trend?.call(context, _api, _status),
      ),
    };
    return Scaffold(
      body: SafeArea(child: body),
      bottomNavigationBar: NavigationBar(
        selectedIndex: _tab,
        onDestinationSelected: (i) => setState(() => _tab = i),
        destinations: [
          NavigationDestination(
            icon: const Icon(Icons.eco_outlined),
            label: l.navStatus,
          ),
          NavigationDestination(
            icon: const Icon(Icons.show_chart),
            label: l.navHistory,
          ),
          NavigationDestination(
            icon: const Icon(Icons.tune),
            label: l.navSettings,
          ),
        ],
      ),
    );
  }
}
