import 'package:flutter/material.dart';
import 'package:shared_preferences/shared_preferences.dart';

/// Settings stored on the phone (not on the pot): the pot's address and the theme.
class AppPrefs extends ChangeNotifier {
  AppPrefs(this._prefs);

  static const _hostKey = 'pot_host';
  static const _themeKey = 'theme_mode';

  final SharedPreferences _prefs;

  static Future<AppPrefs> load() async =>
      AppPrefs(await SharedPreferences.getInstance());

  String? get host => _prefs.getString(_hostKey);

  Future<void> setHost(String? host) async {
    if (host == null || host.isEmpty) {
      await _prefs.remove(_hostKey);
    } else {
      await _prefs.setString(_hostKey, host);
    }
    notifyListeners();
  }

  ThemeMode get themeMode => switch (_prefs.getString(_themeKey)) {
    'light' => ThemeMode.light,
    'dark' => ThemeMode.dark,
    _ => ThemeMode.system,
  };

  Future<void> setThemeMode(ThemeMode mode) async {
    await _prefs.setString(_themeKey, mode.name);
    notifyListeners();
  }
}
