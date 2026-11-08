import 'dart:convert';
import 'dart:typed_data';

import 'package:cryptography/cryptography.dart';
import 'package:cryptography/dart.dart';

import 'prov_messages.dart';

class ProvisioningException implements Exception {
  const ProvisioningException(this.message);
  final String message;
  @override
  String toString() => 'ProvisioningException: $message';
}

/// Client side of ESP protocomm security 1 (same algorithm as Espressif's esp_prov):
/// X25519 key exchange, shared key XOR SHA-256(PoP), AES-256-CTR with the device random as
/// the 128-bit counter block. One keystream is shared by every message in both directions,
/// in the order they are exchanged.
class Security1 {
  Security1(this.pop, {SimpleKeyPair? clientKeyPair})
    : _clientKeyPair = clientKeyPair; // ignore: prefer_initializing_formals

  final String pop;
  SimpleKeyPair? _clientKeyPair;
  Uint8List? _clientPublicKey;
  Uint8List? _devicePublicKey;
  Uint8List? _deviceRandom;
  SecretKey? _key;
  int _keyStreamOffset = 0;
  bool _established = false;

  bool get established => _established;

  static final _aes = DartAesCtr.with256bits(macAlgorithm: MacAlgorithm.empty);

  Future<Uint8List> command0() async {
    _clientKeyPair ??= await X25519().newKeyPair();
    final pub = await _clientKeyPair!.extractPublicKey();
    _clientPublicKey = Uint8List.fromList(pub.bytes);
    return encodeSessionCmd0(_clientPublicKey!);
  }

  /// Processes SessionResp0 and returns SessionCmd1 (encrypted device public key).
  Future<Uint8List> handleResponse0(Uint8List response) async {
    final resp = parseSessionResp0(response);
    if (resp.status != 0) {
      throw ProvisioningException(
        'device rejected the session (status ${resp.status})',
      );
    }
    if (resp.devicePublicKey.length != 32 || resp.deviceRandom.length != 16) {
      throw const ProvisioningException('invalid session response');
    }
    _devicePublicKey = resp.devicePublicKey;
    _deviceRandom = resp.deviceRandom;
    final shared = await X25519().sharedSecretKey(
      keyPair: _clientKeyPair!,
      remotePublicKey: SimplePublicKey(
        resp.devicePublicKey,
        type: KeyPairType.x25519,
      ),
    );
    final key = Uint8List.fromList(await shared.extractBytes());
    if (pop.isNotEmpty) {
      final digest = await Sha256().hash(utf8.encode(pop));
      for (var i = 0; i < key.length; i++) {
        key[i] ^= digest.bytes[i];
      }
    }
    _key = SecretKey(key);
    _keyStreamOffset = 0;
    return encodeSessionCmd1(await _crypt(_devicePublicKey!));
  }

  /// Processes SessionResp1: the device proves it derived the same key (same PoP).
  Future<void> handleResponse1(Uint8List response) async {
    final resp = parseSessionResp1(response);
    if (resp.status != 0) {
      throw ProvisioningException(
        'device verification failed (status ${resp.status})',
      );
    }
    final decrypted = await _crypt(resp.deviceVerify);
    if (!_equal(decrypted, _clientPublicKey!)) {
      throw const ProvisioningException(
        'device verification failed (wrong proof of possession)',
      );
    }
    _established = true;
  }

  Future<Uint8List> encrypt(List<int> data) {
    if (!_established) throw StateError('security session not established');
    return _crypt(data);
  }

  Future<Uint8List> decrypt(List<int> data) {
    if (!_established) throw StateError('security session not established');
    return _crypt(data);
  }

  Future<Uint8List> _crypt(List<int> data) async {
    final box = await _aes.encrypt(
      data,
      secretKey: _key!,
      nonce: _deviceRandom!,
      keyStreamIndex: _keyStreamOffset,
    );
    _keyStreamOffset += data.length;
    return Uint8List.fromList(box.cipherText);
  }

  static bool _equal(List<int> a, List<int> b) {
    if (a.length != b.length) return false;
    var diff = 0;
    for (var i = 0; i < a.length; i++) {
      diff |= a[i] ^ b[i];
    }
    return diff == 0;
  }
}
