import 'package:flutter/material.dart';

import '../api/discovery.dart';
import '../core/app_prefs.dart';
import '../l10n/app_localizations.dart';
import '../setup/ble_driver.dart';
import '../setup/setup_page.dart';

/// No known pot: find one via mDNS, enter its address, or set up a new pot over BLE.
class ConnectPage extends StatefulWidget {
  const ConnectPage({
    super.key,
    required this.prefs,
    required this.discovery,
    required this.bleDriver,
  });

  final AppPrefs prefs;
  final PotDiscovery discovery;
  final BleSetupDriver bleDriver;

  @override
  State<ConnectPage> createState() => _ConnectPageState();
}

class _ConnectPageState extends State<ConnectPage> {
  final _manual = TextEditingController();
  bool _searching = false;
  List<DiscoveredPot> _found = const [];

  @override
  void initState() {
    super.initState();
    _search();
  }

  @override
  void dispose() {
    _manual.dispose();
    super.dispose();
  }

  Future<void> _search() async {
    setState(() => _searching = true);
    final found = await widget.discovery.discover();
    if (!mounted) return;
    setState(() {
      _found = found;
      _searching = false;
    });
  }

  void _use(String host) {
    final trimmed = host.trim();
    if (trimmed.isNotEmpty) widget.prefs.setHost(trimmed);
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final t = Theme.of(context).textTheme;
    return Scaffold(
      appBar: AppBar(title: Text(l.connectTitle)),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text(l.connectFoundTitle, style: t.titleMedium),
          const SizedBox(height: 12),
          if (_searching) ...[
            const LinearProgressIndicator(),
            const SizedBox(height: 8),
            Text(l.connectSearching, style: t.bodySmall),
          ] else if (_found.isEmpty)
            Text(l.connectNotFound, style: t.bodyMedium)
          else
            for (final pot in _found)
              Padding(
                padding: const EdgeInsets.only(bottom: 12),
                child: Card(
                  child: ListTile(
                    leading: const Icon(Icons.local_florist_outlined),
                    title: Text(pot.name),
                    subtitle: Text(pot.address),
                    trailing: const Icon(Icons.chevron_right),
                    onTap: () => _use(pot.address),
                  ),
                ),
              ),
          Align(
            alignment: Alignment.centerLeft,
            child: TextButton.icon(
              onPressed: _searching ? null : _search,
              icon: const Icon(Icons.refresh),
              label: Text(l.connectRetry),
            ),
          ),
          const SizedBox(height: 24),
          Text(l.connectManualTitle, style: t.titleMedium),
          const SizedBox(height: 12),
          TextField(
            key: const Key('manual-address'),
            controller: _manual,
            keyboardType: TextInputType.url,
            decoration: InputDecoration(
              labelText: l.connectManualLabel,
              hintText: l.connectManualHint,
            ),
            onSubmitted: _use,
          ),
          const SizedBox(height: 12),
          FilledButton(
            onPressed: () => _use(_manual.text),
            child: Text(l.connectButton),
          ),
          const SizedBox(height: 32),
          OutlinedButton.icon(
            key: const Key('open-setup'),
            icon: const Icon(Icons.bluetooth),
            label: Text(l.connectSetupNew),
            onPressed: () => Navigator.of(context).push(
              MaterialPageRoute<void>(
                builder: (_) => SetupPage(
                  driver: widget.bleDriver,
                  onDone: (host) {
                    widget.prefs.setHost(host);
                    Navigator.of(context).popUntil((r) => r.isFirst);
                  },
                ),
              ),
            ),
          ),
        ],
      ),
    );
  }
}
