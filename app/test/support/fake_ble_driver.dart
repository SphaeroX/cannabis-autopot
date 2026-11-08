import 'dart:async';

import 'package:autopot/setup/ble_driver.dart';

import 'fake_pot.dart';

class FakeBleDriver implements BleSetupDriver {
  FakeBleDriver({
    this.state = BleAvailability.ready,
    FakePot? pot,
    this.failConnect = false,
  }) : pot = pot ?? FakePot(pop: 'pot-bb84d9d8');

  BleAvailability state;
  final FakePot pot;
  final bool failConnect;
  final StreamController<List<FoundPot>> _results =
      StreamController.broadcast();
  bool scanning = false;
  bool disconnected = false;

  static const found = FoundPot(name: 'AUTOPOT_D9D8', id: 'AA:BB', rssi: -50);

  void emit(List<FoundPot> pots) => _results.add(pots);

  @override
  Future<BleAvailability> availability() async => state;

  @override
  Stream<List<FoundPot>> scan() {
    scanning = true;
    return _results.stream;
  }

  @override
  Future<void> stopScan() async => scanning = false;

  @override
  Future<ConnectedPot> connect(FoundPot pot) async {
    if (failConnect) throw StateError('connect failed');
    return ConnectedPot(this.pot, () async => disconnected = true);
  }
}
