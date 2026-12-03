import 'package:flutter/material.dart';

import 'api/discovery.dart';
import 'app.dart';
import 'core/app_prefs.dart';
import 'core/platform.dart';
import 'setup/ble_driver.dart';

Future<void> main() async {
  WidgetsFlutterBinding.ensureInitialized();
  final prefs = await AppPrefs.load();
  runApp(
    AutopotApp(
      prefs: prefs,
      bleDriver: FlutterBluePlusDriver(),
      discovery: MdnsPotDiscovery(multicastLock: androidMulticastLock),
    ),
  );
}
