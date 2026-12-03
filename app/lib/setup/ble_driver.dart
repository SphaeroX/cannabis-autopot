import 'dart:async';
import 'dart:io';
import 'dart:typed_data';

import 'package:flutter_blue_plus/flutter_blue_plus.dart';

import 'provisioning.dart';

/// A pot found over BLE (advertised name `AUTOPOT_XXXX`).
class FoundPot {
  const FoundPot({required this.name, required this.id, this.rssi = 0});
  final String name;
  final String id;
  final int rssi;
}

enum BleAvailability { ready, off, permissionDenied, unsupported }

class ConnectedPot {
  ConnectedPot(this.transport, this._disconnect);
  final ProvTransport transport;
  final Future<void> Function() _disconnect;
  Future<void> disconnect() => _disconnect();
}

/// Everything the setup flow needs from Bluetooth; faked in tests.
abstract class BleSetupDriver {
  Future<BleAvailability> availability();
  Stream<List<FoundPot>> scan();
  Future<void> stopScan();
  Future<ConnectedPot> connect(FoundPot pot);
}

const potNamePrefix = 'AUTOPOT_';

/// Default ESP provisioning service (network_provisioning scheme_ble.c, little endian there).
final Guid provServiceUuid = Guid('1775244d-6b43-439b-877c-060f2d9bed07');
final Guid _userDescriptionUuid = Guid('2901');

/// flutter_blue_plus implementation (Android/iOS).
class FlutterBluePlusDriver implements BleSetupDriver {
  final Map<String, BluetoothDevice> _devices = {};

  @override
  Future<BleAvailability> availability() async {
    if (!await FlutterBluePlus.isSupported) return BleAvailability.unsupported;
    // flutter_blue_plus requests BLUETOOTH_SCAN/CONNECT (Android 12+) or location
    // (Android ≤ 11) itself when scanning starts; a denial surfaces as a scan error.
    final state = await FlutterBluePlus.adapterState
        .where((s) => s != BluetoothAdapterState.unknown)
        .first
        .timeout(
          const Duration(seconds: 3),
          onTimeout: () => BluetoothAdapterState.unknown,
        );
    return state == BluetoothAdapterState.on
        ? BleAvailability.ready
        : BleAvailability.off;
  }

  @override
  Stream<List<FoundPot>> scan() {
    FlutterBluePlus.startScan(
      timeout: const Duration(seconds: 20),
      androidUsesFineLocation: false,
    );
    return FlutterBluePlus.scanResults.map((results) {
      final pots = <FoundPot>[];
      for (final r in results) {
        final name = r.advertisementData.advName.isNotEmpty
            ? r.advertisementData.advName
            : r.device.platformName;
        if (!name.startsWith(potNamePrefix)) continue;
        _devices[r.device.remoteId.str] = r.device;
        pots.add(FoundPot(name: name, id: r.device.remoteId.str, rssi: r.rssi));
      }
      return pots;
    });
  }

  @override
  Future<void> stopScan() => FlutterBluePlus.stopScan();

  @override
  Future<ConnectedPot> connect(FoundPot pot) async {
    final device = _devices[pot.id] ?? BluetoothDevice.fromId(pot.id);
    await device.connect(
      timeout: const Duration(seconds: 15),
      autoConnect: false,
    );
    if (Platform.isAndroid) {
      await device.requestMtu(512);
    }
    final services = await device.discoverServices();
    final endpoints = <String, BluetoothCharacteristic>{};
    for (final service in services) {
      if (service.uuid != provServiceUuid) continue;
      for (final c in service.characteristics) {
        for (final d in c.descriptors) {
          if (d.uuid == _userDescriptionUuid) {
            endpoints[String.fromCharCodes(await d.read())] = c;
          }
        }
      }
    }
    if (!endpoints.containsKey('prov-session') ||
        !endpoints.containsKey('prov-config')) {
      await device.disconnect();
      throw StateError('provisioning service not found');
    }
    return ConnectedPot(_BleTransport(endpoints), device.disconnect);
  }
}

class _BleTransport implements ProvTransport {
  _BleTransport(this._endpoints);
  final Map<String, BluetoothCharacteristic> _endpoints;

  @override
  Future<Uint8List> exchange(String endpoint, Uint8List request) async {
    final c = _endpoints[endpoint];
    if (c == null) throw StateError('endpoint $endpoint not available');
    await c.write(request, withoutResponse: false);
    return Uint8List.fromList(await c.read());
  }
}
