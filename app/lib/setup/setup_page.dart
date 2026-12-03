import 'package:flutter/material.dart';

import '../l10n/app_localizations.dart';
import '../ui/theme.dart';
import 'ble_driver.dart';
import 'provisioning.dart';
import 'setup_controller.dart';

/// "Set up a new pot": BLE scan → form → progress → result. On success [onDone] gets the
/// pot's IP address.
class SetupPage extends StatefulWidget {
  const SetupPage({
    super.key,
    required this.driver,
    required this.onDone,
    this.statusInterval,
  });

  final BleSetupDriver driver;
  final void Function(String host) onDone;
  final Duration? statusInterval;

  @override
  State<SetupPage> createState() => _SetupPageState();
}

class _SetupPageState extends State<SetupPage> {
  late final SetupController _c = SetupController(
    widget.driver,
    statusInterval: widget.statusInterval ?? const Duration(seconds: 1),
  );
  final _pop = TextEditingController();
  final _ssid = TextEditingController();
  final _password = TextEditingController();
  final _token = TextEditingController();
  final _chat = TextEditingController();

  @override
  void initState() {
    super.initState();
    _c.addListener(() => setState(() {}));
    _c.start();
  }

  @override
  void dispose() {
    _c.dispose();
    for (final t in [_pop, _ssid, _password, _token, _chat]) {
      t.dispose();
    }
    super.dispose();
  }

  ProvisioningRequest get _request => ProvisioningRequest(
    pop: _pop.text.trim(),
    ssid: _ssid.text,
    password: _password.text,
    telegramToken: _token.text.trim().isEmpty ? null : _token.text.trim(),
    telegramChatId: _chat.text.trim().isEmpty ? null : _chat.text.trim(),
  );

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    return Scaffold(
      appBar: AppBar(title: Text(l.setupTitle)),
      body: SafeArea(
        child: Padding(
          padding: const EdgeInsets.all(16),
          child: switch (_c.phase) {
            SetupPhase.checking => const Center(
              child: CircularProgressIndicator(),
            ),
            SetupPhase.unavailable => _message(
              switch (_c.availability) {
                BleAvailability.off => l.setupBluetoothOff,
                _ => l.setupPermissionDenied,
              },
              action: FilledButton(
                onPressed: _c.start,
                child: Text(l.commonRetry),
              ),
            ),
            SetupPhase.scanning => _scanList(l),
            SetupPhase.form => _form(l),
            SetupPhase.running => _progress(l),
            SetupPhase.done => _message(
              l.setupDone(_c.result?.ipAddress ?? '?'),
              action: FilledButton(
                key: const Key('setup-open-dashboard'),
                onPressed: () =>
                    widget.onDone(_c.result?.ipAddress ?? 'autopot.local'),
                child: Text(l.setupOpenDashboard),
              ),
            ),
            SetupPhase.failed => _message(
              _errorText(l, _c.result?.error),
              danger: true,
              action: FilledButton(
                onPressed: _c.backToForm,
                child: Text(l.setupTryAgain),
              ),
            ),
          },
        ),
      ),
    );
  }

  Widget _message(String text, {Widget? action, bool danger = false}) {
    final colors = AutopotColors.of(context);
    return Center(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          Text(
            text,
            textAlign: TextAlign.center,
            style: Theme.of(context).textTheme.titleMedium
                ?.copyWith(color: danger ? colors.danger : null),
          ),
          if (action != null) ...[const SizedBox(height: 24), action],
        ],
      ),
    );
  }

  Widget _scanList(AppLocalizations l) {
    if (_c.pots.isEmpty) {
      return Column(
        children: [
          const LinearProgressIndicator(),
          const SizedBox(height: 16),
          Text(l.setupScanning),
          const SizedBox(height: 8),
          Text(l.setupNoDevices, style: Theme.of(context).textTheme.bodySmall),
        ],
      );
    }
    return ListView(
      children: [
        Text(l.setupScanning, style: Theme.of(context).textTheme.bodySmall),
        const SizedBox(height: 12),
        for (final pot in _c.pots)
          Card(
            child: ListTile(
              key: Key('pot-${pot.id}'),
              leading: const Icon(Icons.bluetooth),
              title: Text(pot.name),
              subtitle: Text('${pot.rssi} dBm'),
              trailing: const Icon(Icons.chevron_right),
              onTap: () => _c.select(pot),
            ),
          ),
      ],
    );
  }

  InputDecoration _field(
    AppLocalizations l,
    String label,
    ProvisioningField f, {
    String? help,
  }) => InputDecoration(
    labelText: label,
    helperText: help,
    errorText: _c.invalid.contains(f) ? l.setupFieldInvalid : null,
  );

  Widget _form(AppLocalizations l) {
    return ListView(
      children: [
        Text(
          _c.selected?.name ?? '',
          style: Theme.of(context).textTheme.titleLarge,
        ),
        const SizedBox(height: 16),
        TextField(
          key: const Key('setup-pop'),
          controller: _pop,
          decoration: _field(
            l,
            l.setupPopLabel,
            ProvisioningField.pop,
            help: l.setupPopHelp,
          ),
        ),
        const SizedBox(height: 12),
        TextField(
          key: const Key('setup-ssid'),
          controller: _ssid,
          decoration: _field(
            l,
            l.setupSsidLabel,
            ProvisioningField.ssid,
            help: l.setupWifiHelp,
          ),
        ),
        const SizedBox(height: 12),
        TextField(
          key: const Key('setup-password'),
          controller: _password,
          obscureText: true,
          decoration: _field(
            l,
            l.setupPasswordLabel,
            ProvisioningField.password,
          ),
        ),
        const SizedBox(height: 24),
        Text(
          l.setupTelegramTitle,
          style: Theme.of(context).textTheme.titleMedium,
        ),
        const SizedBox(height: 12),
        TextField(
          key: const Key('setup-token'),
          controller: _token,
          obscureText: true,
          decoration: _field(
            l,
            l.setupTokenLabel,
            ProvisioningField.telegramToken,
          ),
        ),
        const SizedBox(height: 12),
        TextField(
          key: const Key('setup-chat'),
          controller: _chat,
          keyboardType: TextInputType.number,
          decoration: _field(
            l,
            l.setupChatLabel,
            ProvisioningField.telegramChatId,
          ),
        ),
        const SizedBox(height: 24),
        FilledButton(
          key: const Key('setup-start'),
          onPressed: () => _c.submit(_request),
          child: Text(l.setupStart),
        ),
      ],
    );
  }

  Widget _progress(AppLocalizations l) {
    final text = switch (_c.step) {
      ProvisioningStep.wifiConfig => l.setupStepWifi,
      ProvisioningStep.telegram => l.setupStepTelegram,
      ProvisioningStep.apply => l.setupStepApply,
      ProvisioningStep.waitingForWifi ||
      ProvisioningStep.done => l.setupStepWaiting,
      _ => l.setupStepSession,
    };
    return Center(
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          const CircularProgressIndicator(),
          const SizedBox(height: 16),
          Text(text),
        ],
      ),
    );
  }

  String _errorText(AppLocalizations l, ProvisioningError? e) => switch (e) {
    ProvisioningError.wrongPop => l.setupErrorWrongPop,
    ProvisioningError.wifiAuth => l.setupErrorWifiAuth,
    ProvisioningError.wifiNotFound => l.setupErrorWifiNotFound,
    ProvisioningError.telegramRejected => l.setupErrorTelegram,
    ProvisioningError.timeout => l.setupErrorTimeout,
    _ => l.setupErrorTransport,
  };
}
