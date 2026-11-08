import 'package:file_picker/file_picker.dart';
import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../l10n/app_localizations.dart';
import '../ui/theme.dart';
import '../ui/widgets.dart';
import 'ota_controller.dart';

/// Picks a firmware file; null when the user cancelled.
typedef FirmwarePicker = Future<FirmwareImage?> Function();

Future<FirmwareImage?> pickFirmwareFile() async {
  // FileType.any: Android has no MIME type for .bin, a custom filter would hide it.
  final file = await FilePicker.pickFile();
  if (file == null) return null;
  return FirmwareImage(name: file.name, bytes: await file.readAsBytes());
}

/// Firmware update over Wi-Fi (Task 22), reached from Settings → Device.
class OtaPage extends StatefulWidget {
  const OtaPage({
    super.key,
    required this.api,
    this.pickFile = pickFirmwareFile,
    this.controller,
  });

  final ApiClient api;
  final FirmwarePicker pickFile;
  final OtaController? controller;

  @override
  State<OtaPage> createState() => _OtaPageState();
}

class _OtaPageState extends State<OtaPage> {
  late final OtaController _c = widget.controller ?? OtaController(widget.api);

  @override
  void initState() {
    super.initState();
    _c.addListener(_changed);
    _c.loadCurrent();
  }

  void _changed() => setState(() {});

  @override
  void dispose() {
    _c.removeListener(_changed);
    _c.dispose();
    super.dispose();
  }

  Future<void> _pick() async {
    final image = await widget.pickFile();
    if (image != null) _c.select(image);
  }

  Future<void> _install() async {
    if (!_c.needsConfirmation) {
      await _c.install();
      return;
    }
    final l = AppLocalizations.of(context);
    final ok = await showDialog<bool>(
      context: context,
      builder: (context) => AlertDialog(
        icon: Icon(
          Icons.warning_amber_rounded,
          color: AutopotColors.of(context).warning,
        ),
        title: Text(l.otaConfirmTitle),
        content: Text(
          l.otaConfirmBody(_c.currentVersion ?? '?', _c.image?.version ?? '?'),
        ),
        actions: [
          TextButton(
            key: const Key('ota-cancel'),
            onPressed: () => Navigator.of(context).pop(false),
            child: Text(l.otaCancel),
          ),
          FilledButton(
            key: const Key('ota-confirm'),
            onPressed: () => Navigator.of(context).pop(true),
            child: Text(l.otaInstallAnyway),
          ),
        ],
      ),
    );
    if (ok == true) await _c.install(force: true);
  }

  String? _kindText(AppLocalizations l) => switch (_c.kind) {
    UpdateKind.newer => l.otaNewer,
    UpdateKind.sameOrOlder => l.otaSameOrOlder,
    UpdateKind.unknownVersion => l.otaUnknownVersion,
    _ => null,
  };

  String? _errorText(AppLocalizations l) {
    if (_c.phase == OtaPhase.ready || _c.phase == OtaPhase.idle) {
      return switch (_c.kind) {
        UpdateKind.invalid => l.otaErrInvalid,
        UpdateKind.empty => l.otaErrEmpty,
        UpdateKind.tooLarge => l.otaErrTooLarge,
        _ => null,
      };
    }
    if (_c.phase != OtaPhase.failed) return null;
    return switch (_c.error) {
      'invalid_image' => l.otaErrInvalid,
      'empty_image' => l.otaErrEmpty,
      'image_too_large' => l.otaErrTooLarge,
      'needs_confirm' => l.otaErrNeedsConfirm,
      'offline' => l.otaErrOffline,
      'timeout' => l.otaErrTimeout,
      _ => l.otaErrServer,
    };
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final colors = AutopotColors.of(context);
    final t = Theme.of(context).textTheme;
    final image = _c.image;
    final busy =
        _c.phase == OtaPhase.uploading || _c.phase == OtaPhase.restarting;
    final error = _errorText(l);
    return Scaffold(
      appBar: AppBar(title: Text(l.otaTitle)),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text(
            _c.currentVersion == null
                ? l.otaCurrentUnknown
                : l.otaCurrent(_c.currentVersion!),
            style: t.titleMedium,
          ),
          const SizedBox(height: 8),
          Text(l.otaHint, style: t.bodySmall),
          const SizedBox(height: 16),
          SectionCard(
            title: l.otaPick,
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.stretch,
              children: [
                OutlinedButton.icon(
                  key: const Key('ota-pick'),
                  onPressed: busy ? null : _pick,
                  icon: const Icon(Icons.file_open_outlined),
                  label: Text(l.otaPick),
                ),
                if (image != null) ...[
                  const SizedBox(height: 12),
                  Text(
                    l.otaFile(
                      image.name,
                      (image.size / 1024).round(),
                      image.version ?? '?',
                    ),
                  ),
                  if (_kindText(l) case final text?) ...[
                    const SizedBox(height: 4),
                    Text(
                      text,
                      style: t.bodySmall?.copyWith(
                        color: _c.kind == UpdateKind.newer
                            ? colors.leaf
                            : colors.warning,
                      ),
                    ),
                  ],
                  const SizedBox(height: 12),
                  FilledButton.icon(
                    key: const Key('ota-install'),
                    onPressed: _c.canInstall ? _install : null,
                    icon: const Icon(Icons.system_update_alt),
                    label: Text(
                      _c.needsConfirmation ? l.otaInstallAnyway : l.otaInstall,
                    ),
                  ),
                ],
              ],
            ),
          ),
          const SizedBox(height: 16),
          if (_c.phase == OtaPhase.uploading) ...[
            LinearProgressIndicator(value: _c.progress),
            const SizedBox(height: 8),
            Text(l.otaUploading((_c.progress * 100).round())),
          ],
          if (_c.phase == OtaPhase.restarting) ...[
            const LinearProgressIndicator(),
            const SizedBox(height: 8),
            Text(l.otaRestarting),
          ],
          if (_c.phase == OtaPhase.done)
            Text(
              l.otaDone(_c.runningVersion ?? ''),
              key: const Key('ota-done'),
              style: TextStyle(color: colors.leaf),
            ),
          if (_c.phase == OtaPhase.rolledBack)
            Text(
              l.otaRolledBack(_c.runningVersion ?? ''),
              key: const Key('ota-rolled-back'),
              style: TextStyle(color: colors.danger),
            ),
          if (error != null)
            Text(
              error,
              key: const Key('ota-error'),
              style: TextStyle(color: colors.danger),
            ),
        ],
      ),
    );
  }
}
