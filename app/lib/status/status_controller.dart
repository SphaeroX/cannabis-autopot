import 'dart:async';

import 'package:flutter/foundation.dart';

import '../api/api_client.dart';
import '../api/models.dart';

/// Live state of one pot: polls the status (default every 5 s while the screen is
/// visible), loads the config once, and the sim state in sim mode.
class StatusController extends ChangeNotifier {
  StatusController(this._api, {this.interval = const Duration(seconds: 5)});

  final ApiClient _api;
  final Duration interval;

  PotStatus? status;
  PotConfig? config;
  SimState? sim;
  bool online = false;
  bool loading = true;
  DateTime? lastSeen;
  ApiErrorKind? lastActionError;

  Timer? _timer;
  bool _refreshing = false;
  bool _disposed = false;

  void start() {
    _timer?.cancel();
    refresh();
    _timer = Timer.periodic(interval, (_) => refresh());
  }

  void stop() {
    _timer?.cancel();
    _timer = null;
  }

  Future<void> refresh() async {
    if (_refreshing) return;
    _refreshing = true;
    try {
      final s = await _api.getStatus();
      status = s;
      online = true;
      lastSeen = DateTime.now();
      config ??= await _api.getConfig();
      sim = s.mode == PotMode.sim ? await _api.getSim() : null;
    } on ApiException {
      online = false;
    } finally {
      loading = false;
      _refreshing = false;
      _notify();
    }
  }

  /// Reloads the config on the next refresh (after it was changed in Settings).
  void invalidateConfig() => config = null;

  Future<bool> changeSim(SimChange change) async {
    lastActionError = null;
    try {
      await _api.putSim(change);
      await Future<void>.delayed(
        const Duration(milliseconds: 150),
      ); // applied on the next tick
      await refresh();
      return true;
    } on ApiException catch (e) {
      lastActionError = e.kind;
      _notify();
      return false;
    }
  }

  void _notify() {
    if (!_disposed) notifyListeners();
  }

  @override
  void dispose() {
    _disposed = true;
    stop();
    super.dispose();
  }
}
