import 'dart:io';

import 'package:flutter/services.dart';

const _multicast = MethodChannel('autopot/multicast');

/// Android multicast lock for mDNS browsing (see MainActivity.kt); no-op elsewhere.
Future<void> androidMulticastLock(bool acquire) async {
  if (!Platform.isAndroid) return;
  try {
    await _multicast.invokeMethod<void>(acquire ? 'acquire' : 'release');
  } on PlatformException {
    // browsing still works on many devices without the lock
  }
}
