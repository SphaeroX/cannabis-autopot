import 'dart:typed_data';

/// Minimal protobuf (proto3 wire format) for the handful of ESP provisioning messages.
/// Only varint and length-delimited fields are written; readers skip fixed32/64.
class ProtoWriter {
  final BytesBuilder _out = BytesBuilder();

  void _varintRaw(int value) {
    var v = value;
    while (v >= 0x80) {
      _out.addByte((v & 0x7f) | 0x80);
      v >>= 7;
    }
    _out.addByte(v);
  }

  void _tag(int field, int wireType) => _varintRaw((field << 3) | wireType);

  /// Varint field; zero is the proto3 default and is omitted.
  void varint(int field, int value) {
    if (value == 0) return;
    _tag(field, 0);
    _varintRaw(value);
  }

  /// Varint that is always written, also when zero: oneof members carry presence
  /// (protobuf-c serialises them even with value 0).
  void varintPresent(int field, int value) {
    _tag(field, 0);
    _varintRaw(value);
  }

  /// Bytes/string field; empty is the proto3 default and is omitted.
  void bytes(int field, List<int> value) {
    if (value.isEmpty) return;
    _tag(field, 2);
    _varintRaw(value.length);
    _out.add(value);
  }

  /// Sub-message; always written (also when empty) because it selects a oneof member.
  void message(int field, List<int> encoded) {
    _tag(field, 2);
    _varintRaw(encoded.length);
    _out.add(encoded);
  }

  Uint8List toBytes() => _out.toBytes();
}

/// A parsed message: the last value per field number.
class ProtoMessage {
  ProtoMessage._(this._ints, this._bytes);

  final Map<int, int> _ints;
  final Map<int, Uint8List> _bytes;

  static ProtoMessage parse(List<int> data) {
    final ints = <int, int>{};
    final bytes = <int, Uint8List>{};
    var i = 0;

    int readVarint() {
      var result = 0;
      var shift = 0;
      while (true) {
        if (i >= data.length) throw const FormatException('truncated varint');
        final b = data[i++];
        result |= (b & 0x7f) << shift;
        if (b < 0x80) return result;
        shift += 7;
        if (shift > 63) throw const FormatException('varint too long');
      }
    }

    while (i < data.length) {
      final tag = readVarint();
      final field = tag >> 3;
      switch (tag & 7) {
        case 0:
          ints[field] = readVarint();
        case 2:
          final len = readVarint();
          if (len < 0 || i + len > data.length) {
            throw const FormatException('truncated field');
          }
          bytes[field] = Uint8List.fromList(data.sublist(i, i + len));
          i += len;
        case 1:
          i += 8;
        case 5:
          i += 4;
        default:
          throw const FormatException('unsupported wire type');
      }
      if (i > data.length) throw const FormatException('truncated field');
    }
    return ProtoMessage._(ints, bytes);
  }

  bool has(int field) => _ints.containsKey(field) || _bytes.containsKey(field);
  int integer(int field) => _ints[field] ?? 0;
  Uint8List bytes(int field) => _bytes[field] ?? Uint8List(0);
}
