import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../core/app_prefs.dart';
import '../history/history_page.dart';
import '../history/history_repository.dart';
import '../l10n/app_localizations.dart';
import '../pump/water_now_card.dart';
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

  /// Default extras on the status tab: "Water now" (Task 21).
  static List<Widget> defaultStatusExtras(
    ApiClient api,
    StatusController status,
  ) => [
    WaterNowCard(
      api: api,
      defaultMl: status.config?['portion_ml'],
      onStarted: status.refresh,
    ),
  ];

  @override
  State<HomeShell> createState() => _HomeShellState();
}

class _HomeShellState extends State<HomeShell> {
  late final ApiClient _api =
      widget.api ?? ApiClient(ApiClient.baseUriFor(widget.host));
  late final StatusController _status = StatusController(_api);
  late final HistoryRepository _history = HistoryRepository(
    _api,
    FileHistoryStorage(widget.host),
  );
  int _tab = 0;

  @override
  void initState() {
    super.initState();
    _status.addListener(_maybeSyncHistory);
    _history.load();
  }

  /// Keeps the trend card fresh: at most one history sync per minute while polling.
  void _maybeSyncHistory() {
    final last = _history.lastSync;
    if (_status.online &&
        (last == null ||
            DateTime.now().difference(last) > const Duration(minutes: 1))) {
      _history.sync();
    }
  }

  @override
  void dispose() {
    _status.removeListener(_maybeSyncHistory);
    _status.dispose();
    _history.dispose();
    if (widget.api == null) _api.close();
    super.dispose();
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final body = switch (_tab) {
      1 =>
        widget.historyTab?.call(context, _api, _status) ??
            HistoryPage(repository: _history, config: _status.config),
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
            widget.statusExtras?.call(context, _api, _status) ??
            HomeShell.defaultStatusExtras(_api, _status),
        trend:
            widget.trend?.call(context, _api, _status) ??
            TrendCard(repository: _history, config: _status.config),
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
