import 'package:autopot/setup/provisioning.dart';

import '../support/fake_pot.dart';

import 'package:flutter_test/flutter_test.dart';

const request = ProvisioningRequest(
  pop: 'pot-bb84d9d8',
  ssid: 'HomeNet',
  password: 'secret-pass',
  telegramToken: '123456:ABC-def',
  telegramChatId: '-100123',
);

void main() {
  test('provisions wifi and telegram and reports the IP', () async {
    final pot = FakePot(pop: request.pop);
    final result = await Provisioner(
      pot,
      statusInterval: Duration.zero,
    ).run(request);
    expect(result.success, isTrue);
    expect(result.ipAddress, '192.168.2.121');
    expect(pot.ssid, 'HomeNet');
    expect(pot.password, 'secret-pass');
    expect(pot.telegram, '123456:ABC-def\n-100123');
    expect(pot.applied, isTrue);
    // telegram must go out before apply: provisioning ends once wifi is up
    expect(
      pot.calls.indexOf('telegram'),
      lessThan(pot.calls.lastIndexOf('prov-config')),
    );
  });

  test('without telegram data the telegram endpoint is skipped', () async {
    final pot = FakePot(pop: request.pop);
    const noTelegram = ProvisioningRequest(
      pop: 'pot-bb84d9d8',
      ssid: 'HomeNet',
      password: 'pw',
    );
    final result = await Provisioner(
      pot,
      statusInterval: Duration.zero,
    ).run(noTelegram);
    expect(result.success, isTrue);
    expect(pot.calls, isNot(contains('telegram')));
  });

  test('wrong pop fails with a pop error', () async {
    final pot = FakePot(pop: 'other-pop');
    final result = await Provisioner(
      pot,
      statusInterval: Duration.zero,
    ).run(request);
    expect(result.success, isFalse);
    expect(result.error, ProvisioningError.wrongPop);
  });

  test('wrong wifi password is reported', () async {
    final pot = FakePot(pop: request.pop, wifiOutcome: 'auth_error');
    final result = await Provisioner(
      pot,
      statusInterval: Duration.zero,
    ).run(request);
    expect(result.error, ProvisioningError.wifiAuth);
  });

  test('unknown network is reported', () async {
    final pot = FakePot(pop: request.pop, wifiOutcome: 'not_found');
    final result = await Provisioner(
      pot,
      statusInterval: Duration.zero,
    ).run(request);
    expect(result.error, ProvisioningError.wifiNotFound);
  });

  test('rejected telegram data is reported before wifi is applied', () async {
    final pot = FakePot(pop: request.pop, telegramReply: 'error');
    final result = await Provisioner(
      pot,
      statusInterval: Duration.zero,
    ).run(request);
    expect(result.error, ProvisioningError.telegramRejected);
    expect(pot.applied, isFalse);
  });

  test('local validation rejects bad input before connecting', () {
    expect(validateProvisioning(request), isEmpty);
    expect(
      validateProvisioning(
        const ProvisioningRequest(pop: '', ssid: '', password: 'x'),
      ),
      containsAll([ProvisioningField.pop, ProvisioningField.ssid]),
    );
    expect(
      validateProvisioning(
        const ProvisioningRequest(
          pop: 'p',
          ssid: 's',
          password: 'x',
          telegramToken: 'no colon',
          telegramChatId: '1',
        ),
      ),
      contains(ProvisioningField.telegramToken),
    );
    expect(
      validateProvisioning(
        const ProvisioningRequest(
          pop: 'p',
          ssid: 's',
          password: 'x',
          telegramToken: '1:a',
          telegramChatId: 'abc',
        ),
      ),
      contains(ProvisioningField.telegramChatId),
    );
    expect(
      validateProvisioning(
        ProvisioningRequest(pop: 'p', ssid: 'a' * 33, password: ''),
      ),
      contains(ProvisioningField.ssid),
    );
  });
}
