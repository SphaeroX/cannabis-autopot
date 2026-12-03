import 'dart:typed_data';

import 'package:autopot/setup/protobuf.dart';
import 'package:flutter_test/flutter_test.dart';

void main() {
  test('encodes varints, bytes and nested messages', () {
    final inner = ProtoWriter()..bytes(1, [0xaa, 0xbb]);
    final writer = ProtoWriter()
      ..varint(2, 1)
      ..message(11, inner.toBytes())
      ..varint(3, 300);
    expect(writer.toBytes(), [
      0x10, 0x01, // field 2 varint 1
      0x5a, 0x04, 0x0a, 0x02, 0xaa, 0xbb, // field 11 len 4 { field 1 len 2 }
      0x18, 0xac, 0x02, // field 3 varint 300
    ]);
  });

  test('omits zero varints like proto3 but keeps empty messages', () {
    final writer = ProtoWriter()
      ..varint(1, 0)
      ..message(14, Uint8List(0));
    expect(writer.toBytes(), [0x72, 0x00]);
  });

  test('writes oneof scalars even when zero', () {
    expect((ProtoWriter()..varintPresent(10, 0)).toBytes(), [0x50, 0x00]);
    expect(ProtoMessage.parse([0x50, 0x00]).has(10), isTrue);
  });

  test('reads fields back with defaults for missing ones', () {
    final bytes =
        (ProtoWriter()
              ..varint(1, 3)
              ..bytes(2, [1, 2, 3])
              ..varint(5, 150))
            .toBytes();
    final message = ProtoMessage.parse(bytes);
    expect(message.integer(1), 3);
    expect(message.bytes(2), [1, 2, 3]);
    expect(message.integer(5), 150);
    expect(message.integer(9), 0);
    expect(message.bytes(9), isEmpty);
    expect(message.has(9), isFalse);
    expect(message.has(2), isTrue);
  });

  test('rejects truncated input', () {
    expect(() => ProtoMessage.parse([0x0a, 0x05, 0x01]), throwsFormatException);
    expect(() => ProtoMessage.parse([0x08]), throwsFormatException);
  });

  test('skips unknown wire types it can read', () {
    final bytes = [
      0x0d,
      1,
      2,
      3,
      4,
      0x08,
      0x07,
    ]; // fixed32 field 1, then varint field 1
    expect(ProtoMessage.parse(bytes).integer(1), 7);
  });
}
