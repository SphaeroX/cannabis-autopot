import 'dart:async';

import 'package:flutter/foundation.dart';

import 'ble_driver.dart';
import 'provisioning.dart';

enum SetupPhase { checking, unavailable, scanning, form, running, done, failed }

/// State of the "set up a new pot" flow: check Bluetooth, scan, fill the form, provision.
class SetupController extends ChangeNotifier {
  SetupController(
    this._driver, {
    this.statusInterval = const Duration(seconds: 1),
  });

  final BleSetupDriver _driver;
  final Duration statusInterval;

  SetupPhase phase = SetupPhase.checking;
  BleAvailability availability = BleAvailability.ready;
  List<FoundPot> pots = const [];
  FoundPot? selected;
  Set<ProvisioningField> invalid = const {};
  ProvisioningStep? step;
  ProvisioningResult? result;
  StreamSubscription<List<FoundPot>>? _scan;
  bool _disposed = false;

  Future<void> start() async {
    _set(SetupPhase.checking);
    availability = await _driver.availability();
    if (availability != BleAvailability.ready) {
      _set(SetupPhase.unavailable);
      return;
    }
    pots = const [];
    _set(SetupPhase.scanning);
    await _scan?.cancel();
    _scan = _driver.scan().listen((found) {
      pots = found;
      _notify();
    });
  }

  /// Shows the form right away; stopping the scan runs in the background.
  Future<void> select(FoundPot pot) async {
    selected = pot;
    final scan = _scan;
    _scan = null;
    _set(SetupPhase.form);
    unawaited(scan?.cancel());
    await _driver.stopScan();
  }

  /// Validates and provisions. Returns true on success.
  Future<bool> submit(ProvisioningRequest request) async {
    invalid = validateProvisioning(request);
    if (invalid.isNotEmpty || selected == null) {
      _notify();
      return false;
    }
    result = null;
    _set(SetupPhase.running);
    ConnectedPot? connection;
    try {
      connection = await _driver.connect(selected!);
      result = await Provisioner(
        connection.transport,
        statusInterval: statusInterval,
        onStep: (s) {
          step = s;
          _notify();
        },
      ).run(request);
    } on Object catch (e) {
      result = ProvisioningResult.failure(
        ProvisioningError.transport,
        e.toString(),
      );
    } finally {
      try {
        await connection?.disconnect();
      } on Object {
        // the pot may already have closed BLE after provisioning
      }
    }
    _set(result!.success ? SetupPhase.done : SetupPhase.failed);
    return result!.success;
  }

  void backToForm() => _set(SetupPhase.form);

  void _set(SetupPhase p) {
    phase = p;
    _notify();
  }

  void _notify() {
    if (!_disposed) notifyListeners();
  }

  @override
  void dispose() {
    _disposed = true;
    _scan?.cancel();
    super.dispose();
  }
}
