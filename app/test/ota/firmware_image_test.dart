import 'dart:typed_data';

import 'package:autopot/ota/firmware_image.dart';
import 'package:flutter_test/flutter_test.dart';

/// First bytes of an ESP32 app image, laid out like firmware/test/test_ota.
Uint8List imageBytes(
  String version, {
  String project = 'cannabis_autopot',
  int size = 4096,
}) {
  final b = Uint8List(size);
  if (size < 112) return b;
  b[0] = 0xE9;
  ByteData.sublistView(b).setUint32(32, 0xABCD5432, Endian.little);
  b.setRange(48, 48 + version.length, version.codeUnits);
  b.setRange(80, 80 + project.length, project.codeUnits);
  return b;
}

FirmwareImage image(String version, {int size = 4096}) => FirmwareImage(
  name: 'firmware.bin',
  bytes: imageBytes(version, size: size),
);

void main() {
  test('reads the version from the image header', () {
    expect(readImageVersion(imageBytes('0.22.1')), '0.22.1');
  });

  test('rejects foreign, broken and short images', () {
    final foreign = imageBytes('0.22.1')..[0] = 0;
    expect(readImageVersion(foreign), isNull);
    expect(readImageVersion(imageBytes('0.22.1', project: 'other')), isNull);
    expect(readImageVersion(imageBytes('0.22.1', size: 100)), isNull);
  });

  test('parses and compares semantic versions like the firmware', () {
    expect(parseVersion('0.22.0'), (0, 22, 0));
    expect(parseVersion('v1.2.3-dirty'), (1, 2, 3));
    expect(parseVersion('cc7bd84'), isNull);
    expect(parseVersion('1.2'), isNull);
    expect(compareVersions('0.22.1', '0.22.0'), greaterThan(0));
    expect(compareVersions('0.21.9', '0.22.0'), lessThan(0));
    expect(compareVersions('0.22.0', '0.22.0'), 0);
    expect(compareVersions('abc', '0.22.0'), isNull);
  });

  test('classifies an update', () {
    expect(classifyUpdate('0.22.0', image('0.22.1')), UpdateKind.newer);
    expect(classifyUpdate('0.22.0', image('0.22.0')), UpdateKind.sameOrOlder);
    expect(classifyUpdate('0.22.0', image('0.21.0')), UpdateKind.sameOrOlder);
    expect(
      classifyUpdate('cc7bd84', image('0.22.1')),
      UpdateKind.unknownVersion,
    );
    expect(
      classifyUpdate(
        '0.22.0',
        FirmwareImage(name: 'x.bin', bytes: Uint8List(500)),
      ),
      UpdateKind.invalid,
    );
    expect(
      classifyUpdate(
        '0.22.0',
        FirmwareImage(name: 'x.bin', bytes: Uint8List(0)),
      ),
      UpdateKind.empty,
    );
    expect(
      classifyUpdate('0.22.0', image('0.22.1', size: otaSlotBytes + 1)),
      UpdateKind.tooLarge,
    );
  });
}
