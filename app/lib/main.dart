import 'package:flutter/material.dart';

import 'app.dart';
import 'core/app_prefs.dart';
import 'setup/ble_driver.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  final prefs = await AppPrefs.load();
  runApp(AutopotApp(prefs: prefs, bleDriver: FlutterBluePlusDriver()));
}
