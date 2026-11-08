import 'dart:convert';
import 'dart:typed_data';

import 'package:autopot/setup/prov_messages.dart';
import 'package:autopot/setup/protobuf.dart';
import 'package:autopot/setup/provisioning.dart';
import 'package:cryptography/cryptography.dart';
import 'package:cryptography/dart.dart';

/// Simulated pot: the device side of protocomm security 1 plus the network_provisioning
/// endpoints and our custom "telegram" endpoint.
class FakePot implements ProvTransport {
  FakePot({
    required this.pop,
    this.wifiOutcome = 'connected',
    this.telegramReply = 'ok',
  });

  final String pop;
  final String wifiOutcome; // connected | auth_error | not_found
  final String telegramReply;

  final List<String> calls = [];
  String? ssid;
  String? password;
  String? telegram;
  bool applied = false;
  int statusPolls = 0;

  late SimpleKeyPair _deviceKeys;
  late Uint8List _devicePub;
  late Uint8List _clientPub;
  final Uint8List _random = Uint8List.fromList(
    List.generate(16, (i) => 0xf0 + i),
  );
  SecretKey? _key;
  int _offset = 0;

  Future<Uint8List> _crypt(List<int> data) async {
    final out = await DartAesCtr.with256bits(
      macAlgorithm: MacAlgorithm.empty,
    ).encrypt(data, secretKey: _key!, nonce: _random, keyStreamIndex: _offset);
    _offset += data.length;
    return Uint8List.fromList(out.cipherText);
  }

  @override
  Future<Uint8List> exchange(String endpoint, Uint8List request) async {
    calls.add(endpoint);
    switch (endpoint) {
      case 'prov-session':
        final data = ProtoMessage.parse(request);
        final sec1 = ProtoMessage.parse(data.bytes(11));
        if (sec1.has(20)) {
          _clientPub = ProtoMessage.parse(sec1.bytes(20)).bytes(1);
          _deviceKeys = await X25519().newKeyPairFromSeed(List.filled(32, 7));
          _devicePub = Uint8List.fromList(
            (await _deviceKeys.extractPublicKey()).bytes,
          );
          final shared = await X25519().sharedSecretKey(
            keyPair: _deviceKeys,
            remotePublicKey: SimplePublicKey(
              _clientPub,
              type: KeyPairType.x25519,
            ),
          );
          final digest = await Sha256().hash(utf8.encode(pop));
          final sharedBytes = await shared.extractBytes();
          _key = SecretKey(
            List.generate(32, (i) => sharedBytes[i] ^ digest.bytes[i]),
          );
          return encodeSessionResp0(
            devicePublicKey: _devicePub,
            deviceRandom: _random,
          );
        }
        final clientVerify = ProtoMessage.parse(sec1.bytes(22)).bytes(2);
        final decrypted = await _crypt(clientVerify);
        if (!_equal(decrypted, _devicePub)) {
          return encodeSessionResp1(deviceVerify: Uint8List(0), status: 6);
        }
        return encodeSessionResp1(deviceVerify: await _crypt(_clientPub));
      case 'prov-config':
        final payload = ProtoMessage.parse(await _crypt(request));
        final type = payload.integer(1);
        if (type == 2) {
          final cfg = ProtoMessage.parse(payload.bytes(12));
          ssid = utf8.decode(cfg.bytes(1));
          password = utf8.decode(cfg.bytes(2));
          return _crypt(_config(3, 13, ProtoWriter()..varint(1, 0)));
        }
        if (type == 4) {
          applied = true;
          return _crypt(_config(5, 15, ProtoWriter()..varint(1, 0)));
        }
        statusPolls++;
        final status = ProtoWriter()..varint(1, 0);
        if (statusPolls < 2) {
          status.varint(2, 1); // connecting
        } else if (wifiOutcome == 'connected') {
          status
            ..varint(2, 0)
            ..message(
              11,
              (ProtoWriter()..bytes(1, utf8.encode('192.168.2.121'))).toBytes(),
            );
        } else {
          status
            ..varint(2, 3) // ConnectionFailed
            ..varintPresent(
              10,
              wifiOutcome == 'auth_error' ? 0 : 1,
            ); // oneof: sent even if 0
        }
        return _crypt(_config(1, 11, status));
      case 'telegram':
        telegram = utf8.decode(await _crypt(request));
        return _crypt(utf8.encode(telegramReply));
    }
    throw StateError('unknown endpoint $endpoint');
  }

  Uint8List _config(int type, int field, ProtoWriter body) =>
      (ProtoWriter()
            ..varint(1, type)
            ..message(field, body.toBytes()))
          .toBytes();

  static bool _equal(List<int> a, List<int> b) {
    if (a.length != b.length) return false;
    for (var i = 0; i < a.length; i++) {
      if (a[i] != b[i]) return false;
    }
    return true;
  }
}
