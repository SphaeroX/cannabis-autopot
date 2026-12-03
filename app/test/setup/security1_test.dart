import 'dart:convert';
import 'dart:io';
import 'dart:typed_data';

import 'package:autopot/setup/prov_messages.dart';
import 'package:autopot/setup/security1.dart';
import 'package:cryptography/cryptography.dart';
import 'package:flutter_test/flutter_test.dart';

Uint8List hex(String s) => Uint8List.fromList(
  List.generate(
    s.length ~/ 2,
    (i) => int.parse(s.substring(i * 2, i * 2 + 2), radix: 16),
  ),
);

/// Reference vector generated with Espressif's algorithm (app/tool/gen_security1_vector.py).
Map<String, dynamic> loadVector() =>
    jsonDecode(File('test/setup/security1_vector.json').readAsStringSync())
        as Map<String, dynamic>;

Future<SimpleKeyPair> keyPair(String privateHex) =>
    X25519().newKeyPairFromSeed(hex(privateHex));

Uint8List resp0(Map<String, dynamic> v) => encodeSessionResp0(
  devicePublicKey: hex(v['device_public_key'] as String),
  deviceRandom: hex(v['device_random'] as String),
);

void main() {
  test('handshake and payloads match the esp_prov reference vector', () async {
    final v = loadVector();
    final session = Security1(
      v['pop'] as String,
      clientKeyPair: await keyPair(v['client_private_key'] as String),
    );

    final cmd0 = parseSessionCmd0(await session.command0());
    expect(cmd0, hex(v['client_public_key'] as String));

    final cmd1 = await session.handleResponse0(resp0(v));
    expect(parseSessionCmd1(cmd1), hex(v['client_verify_data'] as String));

    await session.handleResponse1(
      encodeSessionResp1(deviceVerify: hex(v['device_verify_data'] as String)),
    );
    expect(session.established, isTrue);

    final payloads = (v['payloads'] as List).cast<String>();
    final expected = (v['encrypted_payloads_after_handshake'] as List)
        .cast<String>();
    // Requests and responses share one keystream: encrypt, encrypt, decrypt in order.
    expect(await session.encrypt(hex(payloads[0])), hex(expected[0]));
    expect(await session.encrypt(hex(payloads[1])), hex(expected[1]));
    expect(await session.decrypt(hex(expected[2])), hex(payloads[2]));
  });

  test('wrong proof of possession fails the device verification', () async {
    final v = loadVector();
    final session = Security1(
      'wrong-pop',
      clientKeyPair: await keyPair(v['client_private_key'] as String),
    );
    await session.command0();
    await session.handleResponse0(resp0(v));
    expect(
      () => session.handleResponse1(
        encodeSessionResp1(
          deviceVerify: hex(v['device_verify_data'] as String),
        ),
      ),
      throwsA(isA<ProvisioningException>()),
    );
  });

  test('device error status in response 0 is reported', () async {
    final v = loadVector();
    final session = Security1(
      v['pop'] as String,
      clientKeyPair: await keyPair(v['client_private_key'] as String),
    );
    await session.command0();
    expect(
      () => session.handleResponse0(
        encodeSessionResp0(
          devicePublicKey: Uint8List(32),
          deviceRandom: Uint8List(16),
          status: 6,
        ),
      ),
      throwsA(isA<ProvisioningException>()),
    );
  });

  test('encrypting before the handshake is an error', () async {
    final session = Security1('x');
    expect(() => session.encrypt([1, 2]), throwsStateError);
  });
}
