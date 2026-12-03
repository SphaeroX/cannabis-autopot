import 'package:flutter/foundation.dart';

import '../api/api_client.dart';
import '../api/models.dart';

/// Settings tab state: the pot's saved config plus its schema (ranges, units, defaults),
/// so the app validates with the firmware's own ranges instead of copies.
class SettingsController extends ChangeNotifier {
  SettingsController(this._api);

  final ApiClient _api;

  PotConfig? config;
  ConfigSchema? schema;
  bool loading = false;
  ApiErrorKind? loadError;
  bool restartPending = false;
  bool _disposed = false;

  Future<void> load() async {
    loading = true;
    loadError = null;
    _notify();
    try {
      final results = await Future.wait([
        _api.getConfig(),
        _api.getConfigSchema(),
      ]);
      config = results[0] as PotConfig;
      schema = results[1] as ConfigSchema;
    } on ApiException catch (e) {
      loadError = e.kind;
    } finally {
      loading = false;
      _notify();
    }
  }

  /// null if [value] is acceptable for [key]; otherwise a non-null reason code.
  String? validate(String key, int? value) {
    if (value == null) return 'number';
    final spec = schema?[key];
    if (spec != null && !spec.accepts(value)) return 'range';
    return null;
  }

  Future<ConfigPutResult> save(String key, int value) async {
    final result = await _api.putConfig({key: value});
    if (result.saved && config != null) {
      config = PotConfig({...config!.values, key: value});
      restartPending = result.restartRequired || restartPending;
      _notify();
    }
    return result;
  }

  Future<bool> restart() async {
    try {
      final ok = await _api.restart();
      if (ok) restartPending = false;
      _notify();
      return ok;
    } on ApiException {
      return false;
    }
  }

  void _notify() {
    if (!_disposed) notifyListeners();
  }

  @override
  void dispose() {
    _disposed = true;
    super.dispose();
  }
}
