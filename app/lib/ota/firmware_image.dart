import 'dart:convert';
import 'dart:typed_data';

/// Size of one OTA slot on the pot (firmware/partitions.csv).
const otaSlotBytes = 0x300000;

const _imageMagic = 0xE9;
const _appDescMagic = 0xABCD5432;
const _appDescOffset = 32; // esp_image_header_t (24) + segment header (8)
const _versionOffset = _appDescOffset + 16;
const _projectOffset = _versionOffset + 32;
const _headBytes = _projectOffset + 32;
const _projectName = 'cannabis_autopot';

/// A picked firmware file (`firmware.bin` from `pio run -e esp32dev`).
class FirmwareImage {
  FirmwareImage({required this.name, required this.bytes})
    : version = readImageVersion(bytes);

  final String name;
  final Uint8List bytes;

  /// From the image's app descriptor; null when the file is not a pot firmware.
  final String? version;

  int get size => bytes.length;
}

String _cString(Uint8List b, int offset) {
  final field = b.sublist(offset, offset + 32);
  final end = field.indexOf(0);
  return latin1.decode(end < 0 ? field : field.sublist(0, end));
}

/// Same rules as `read_image_version` in firmware/lib/ota.
String? readImageVersion(Uint8List bytes) {
  if (bytes.length < _headBytes || bytes[0] != _imageMagic) return null;
  final magic = ByteData.sublistView(bytes)
      .getUint32(_appDescOffset, Endian.little);
  if (magic != _appDescMagic) return null;
  if (_cString(bytes, _projectOffset) != _projectName) return null;
  return _cString(bytes, _versionOffset);
}

final _versionPattern = RegExp(r'^v?(\d+)\.(\d+)\.(\d+)([-+].*)?$');

/// "1.2.3" with optional leading `v` and `-…`/`+…` suffix, like the firmware.
(int, int, int)? parseVersion(String text) {
  final m = _versionPattern.firstMatch(text);
  if (m == null) return null;
  return (int.parse(m[1]!), int.parse(m[2]!), int.parse(m[3]!));
}

/// <0, 0, >0; null when either version is not semantic.
int? compareVersions(String a, String b) {
  final va = parseVersion(a);
  final vb = parseVersion(b);
  if (va == null || vb == null) return null;
  for (final (x, y) in [(va.$1, vb.$1), (va.$2, vb.$2), (va.$3, vb.$3)]) {
    if (x != y) return x.compareTo(y);
  }
  return 0;
}

enum UpdateKind {
  newer,
  sameOrOlder, // needs a confirmation (sent with force)
  unknownVersion, // same
  invalid,
  empty,
  tooLarge,
}

UpdateKind classifyUpdate(String current, FirmwareImage image) {
  if (image.size == 0) return UpdateKind.empty;
  if (image.size > otaSlotBytes) return UpdateKind.tooLarge;
  final next = image.version;
  if (next == null) return UpdateKind.invalid;
  final cmp = compareVersions(next, current);
  if (cmp == null) return UpdateKind.unknownVersion;
  return cmp > 0 ? UpdateKind.newer : UpdateKind.sameOrOlder;
}
