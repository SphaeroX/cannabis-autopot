import 'dart:convert';
import 'dart:typed_data';

import 'protobuf.dart';

// Field numbers from ESP-IDF protocomm (session.proto, sec1.proto) and
// espressif/network_provisioning (network_config.proto, network_constants.proto).

const _secScheme1 = 1;
const _fSecVer = 2;
const _fSec1 = 11;
const _fSec1Msg = 1;
const _fSc0 = 20, _fSr0 = 21, _fSc1 = 22, _fSr1 = 23;
const _msgCmd0 = 0, _msgResp0 = 1, _msgCmd1 = 2, _msgResp1 = 3;

Uint8List _sessionData(int msgType, int payloadField, ProtoWriter payload) {
  final sec1 = ProtoWriter()
    ..varint(_fSec1Msg, msgType)
    ..message(payloadField, payload.toBytes());
  return (ProtoWriter()
        ..varint(_fSecVer, _secScheme1)
        ..message(_fSec1, sec1.toBytes()))
      .toBytes();
}

ProtoMessage _sec1Payload(List<int> data, int field) {
  final session = ProtoMessage.parse(data);
  if (session.integer(_fSecVer) != _secScheme1) {
    throw const FormatException('not a security 1 session message');
  }
  final sec1 = ProtoMessage.parse(session.bytes(_fSec1));
  if (!sec1.has(field)) {
    throw const FormatException('unexpected session message');
  }
  return ProtoMessage.parse(sec1.bytes(field));
}

Uint8List encodeSessionCmd0(List<int> clientPublicKey) =>
    _sessionData(_msgCmd0, _fSc0, ProtoWriter()..bytes(1, clientPublicKey));

Uint8List parseSessionCmd0(List<int> data) =>
    _sec1Payload(data, _fSc0).bytes(1);

Uint8List encodeSessionCmd1(List<int> clientVerify) =>
    _sessionData(_msgCmd1, _fSc1, ProtoWriter()..bytes(2, clientVerify));

Uint8List parseSessionCmd1(List<int> data) =>
    _sec1Payload(data, _fSc1).bytes(2);

Uint8List encodeSessionResp0({
  required List<int> devicePublicKey,
  required List<int> deviceRandom,
  int status = 0,
}) => _sessionData(
  _msgResp0,
  _fSr0,
  ProtoWriter()
    ..varint(1, status)
    ..bytes(2, devicePublicKey)
    ..bytes(3, deviceRandom),
);

({int status, Uint8List devicePublicKey, Uint8List deviceRandom})
parseSessionResp0(List<int> data) {
  final m = _sec1Payload(data, _fSr0);
  return (
    status: m.integer(1),
    devicePublicKey: m.bytes(2),
    deviceRandom: m.bytes(3),
  );
}

Uint8List encodeSessionResp1({
  required List<int> deviceVerify,
  int status = 0,
}) => _sessionData(
  _msgResp1,
  _fSr1,
  ProtoWriter()
    ..varint(1, status)
    ..bytes(3, deviceVerify),
);

({int status, Uint8List deviceVerify}) parseSessionResp1(List<int> data) {
  final m = _sec1Payload(data, _fSr1);
  return (status: m.integer(1), deviceVerify: m.bytes(3));
}

// --- network_config.proto (endpoint "prov-config") ------------------------------

const _typeCmdGetStatus = 0, _typeCmdSetConfig = 2, _typeCmdApply = 4;

Uint8List _config(int type, int field, ProtoWriter body) =>
    (ProtoWriter()
          ..varint(1, type)
          ..message(field, body.toBytes()))
        .toBytes();

Uint8List encodeSetWifiConfig(String ssid, String password) => _config(
  _typeCmdSetConfig,
  12,
  ProtoWriter()
    ..bytes(1, utf8.encode(ssid))
    ..bytes(2, utf8.encode(password)),
);

Uint8List encodeApplyWifiConfig() => _config(_typeCmdApply, 14, ProtoWriter());

Uint8List encodeGetWifiStatus() =>
    _config(_typeCmdGetStatus, 10, ProtoWriter());

int parseSetWifiConfigStatus(List<int> data) =>
    ProtoMessage.parse(ProtoMessage.parse(data).bytes(13)).integer(1);

int parseApplyWifiConfigStatus(List<int> data) =>
    ProtoMessage.parse(ProtoMessage.parse(data).bytes(15)).integer(1);

/// WifiStationState: 0 connected, 1 connecting, 2 disconnected, 3 connection failed.
/// failReason: 0 auth error, 1 network not found.
class WifiStatus {
  const WifiStatus({
    required this.status,
    required this.state,
    this.failReason,
    this.ip,
  });

  final int status;
  final int state;
  final int? failReason;
  final String? ip;

  static const connected = 0, connecting = 1, disconnected = 2, failed = 3;
}

WifiStatus parseWifiStatus(List<int> data) {
  final resp = ProtoMessage.parse(ProtoMessage.parse(data).bytes(11));
  final connected = resp.has(11) ? ProtoMessage.parse(resp.bytes(11)) : null;
  return WifiStatus(
    status: resp.integer(1),
    state: resp.integer(2),
    failReason: resp.has(10) ? resp.integer(10) : null,
    ip: connected == null ? null : utf8.decode(connected.bytes(1)),
  );
}
