import 'package:autopot/setup/ble_driver.dart';
import 'package:autopot/setup/provisioning.dart';
import 'package:autopot/setup/setup_controller.dart';
import 'package:flutter_test/flutter_test.dart';

import '../support/fake_ble_driver.dart';
import '../support/fake_pot.dart';

const good = ProvisioningRequest(
  pop: 'pot-bb84d9d8',
  ssid: 'HomeNet',
  password: 'secret-pass',
);

void main() {
  test('bluetooth off leads to the unavailable phase', () async {
    final c = SetupController(FakeBleDriver(state: BleAvailability.off));
    await c.start();
    expect(c.phase, SetupPhase.unavailable);
    expect(c.availability, BleAvailability.off);
  });

  test(
    'scan lists pots, selecting one stops the scan and shows the form',
    () async {
      final driver = FakeBleDriver();
      final c = SetupController(driver);
      await c.start();
      expect(c.phase, SetupPhase.scanning);
      driver.emit([FakeBleDriver.found]);
      await Future<void>.delayed(Duration.zero);
      expect(c.pots, [FakeBleDriver.found]);
      await c.select(FakeBleDriver.found);
      expect(driver.scanning, isFalse);
      expect(c.phase, SetupPhase.form);
    },
  );

  test('invalid input stays in the form and marks the fields', () async {
    final c = SetupController(FakeBleDriver());
    await c.start();
    await c.select(FakeBleDriver.found);
    final ok = await c.submit(
      const ProvisioningRequest(pop: '', ssid: '', password: ''),
    );
    expect(ok, isFalse);
    expect(c.phase, SetupPhase.form);
    expect(
      c.invalid,
      containsAll([ProvisioningField.pop, ProvisioningField.ssid]),
    );
  });

  test(
    'successful provisioning ends in done with the IP and disconnects',
    () async {
      final driver = FakeBleDriver();
      final c = SetupController(driver, statusInterval: Duration.zero);
      await c.start();
      await c.select(FakeBleDriver.found);
      expect(await c.submit(good), isTrue);
      expect(c.phase, SetupPhase.done);
      expect(c.result!.ipAddress, '192.168.2.121');
      expect(driver.disconnected, isTrue);
      expect(driver.pot.ssid, 'HomeNet');
    },
  );

  test('wrong pairing code ends in failed with wrongPop', () async {
    final driver = FakeBleDriver(pot: FakePot(pop: 'other'));
    final c = SetupController(driver, statusInterval: Duration.zero);
    await c.start();
    await c.select(FakeBleDriver.found);
    expect(await c.submit(good), isFalse);
    expect(c.phase, SetupPhase.failed);
    expect(c.result!.error, ProvisioningError.wrongPop);
    c.backToForm();
    expect(c.phase, SetupPhase.form);
  });

  test('connection failure is reported as transport error', () async {
    final c = SetupController(
      FakeBleDriver(failConnect: true),
      statusInterval: Duration.zero,
    );
    await c.start();
    await c.select(FakeBleDriver.found);
    expect(await c.submit(good), isFalse);
    expect(c.result!.error, ProvisioningError.transport);
  });
}
