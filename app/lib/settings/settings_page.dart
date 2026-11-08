import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../api/models.dart';
import '../calibration/calibration_page.dart';
import '../core/app_prefs.dart';
import '../l10n/app_localizations.dart';
import '../ota/ota_page.dart';
import '../ui/theme.dart';
import '../ui/widgets.dart';
import 'settings_controller.dart';

/// Settings tab: Appearance (on the phone), Watering, Light gate, Air pump, Sensor, Device.
class SettingsPage extends StatefulWidget {
  const SettingsPage({
    super.key,
    required this.api,
    required this.prefs,
    this.onSaved,
  });

  final ApiClient api;
  final AppPrefs prefs;

  /// Called after a value was saved (e.g. to reload the dashboard's config).
  final VoidCallback? onSaved;

  @override
  State<SettingsPage> createState() => _SettingsPageState();
}

const _watering = [
  'moist_thr_mv',
  'moist_hyst_mv',
  'portion_ml',
  'cycle_s',
  'settle_s',
  'rise_min_mv',
  'refill_drop_mv',
  'pump_max_run_s',
  'pump_flow_mlmin',
  'pump_ramp_ms',
];
const _lightGate = [
  'light_dark_pct',
  'light_confirm',
  'light_failsafe',
  'light_dark_mv',
  'light_sat_mv',
  'fs_win_start',
  'fs_win_end',
];
const _airPump = ['air_on_min', 'air_off_min'];
const _sensor = [
  'moist_dry_mv',
  'moist_wet_mv',
  'moist_samples',
  'sens_min_mv',
  'sens_max_mv',
];

String configLabel(AppLocalizations l, String key) => switch (key) {
  'op_mode' => l.cfg_opMode,
  'moist_dry_mv' => l.cfg_moistDryMv,
  'moist_wet_mv' => l.cfg_moistWetMv,
  'moist_thr_mv' => l.cfg_moistThrMv,
  'moist_hyst_mv' => l.cfg_moistHystMv,
  'moist_samples' => l.cfg_moistSamples,
  'rise_min_mv' => l.cfg_riseMinMv,
  'refill_drop_mv' => l.cfg_refillDropMv,
  'sens_min_mv' => l.cfg_sensMinMv,
  'sens_max_mv' => l.cfg_sensMaxMv,
  'settle_s' => l.cfg_settleS,
  'cycle_s' => l.cfg_cycleS,
  'light_dark_pct' => l.cfg_lightDarkPct,
  'light_confirm' => l.cfg_lightConfirm,
  'light_failsafe' => l.cfg_lightFailsafe,
  'light_dark_mv' => l.cfg_lightDarkMv,
  'light_sat_mv' => l.cfg_lightSatMv,
  'fs_win_start' => l.cfg_fsWinStart,
  'fs_win_end' => l.cfg_fsWinEnd,
  'pump_max_run_s' => l.cfg_pumpMaxRunS,
  'pump_flow_mlmin' => l.cfg_pumpFlowMlmin,
  'portion_ml' => l.cfg_portionMl,
  'pump_ramp_ms' => l.cfg_pumpRampMs,
  'air_on_min' => l.cfg_airOnMin,
  'air_off_min' => l.cfg_airOffMin,
  _ => key,
};

String _clock(int minutes) =>
    '${(minutes ~/ 60).toString().padLeft(2, '0')}:${(minutes % 60).toString().padLeft(2, '0')}';

/// "50 ml", "30 s", "01:00" for window times, labels for enums.
String formatConfigValue(
  AppLocalizations l,
  String key,
  int value,
  String unit,
) {
  if (key == 'op_mode') return value == 1 ? l.valueModeReal : l.valueModeSim;
  if (key == 'light_failsafe') {
    return value == 1 ? l.valueFailsafeBlock : l.valueFailsafeWindow;
  }
  if (key == 'fs_win_start' || key == 'fs_win_end') return _clock(value);
  if (unit == 'count') return fmtInt(value);
  return '${fmtInt(value)} $unit';
}

class _SettingsPageState extends State<SettingsPage> {
  late final SettingsController _c = SettingsController(widget.api);

  @override
  void initState() {
    super.initState();
    _c.addListener(() => setState(() {}));
    _c.load();
  }

  @override
  void dispose() {
    _c.dispose();
    super.dispose();
  }

  Future<void> _edit(String key) async {
    final spec = _c.schema?[key];
    final current = _c.config?[key];
    if (spec == null || current == null) return;
    final saved = await showModalBottomSheet<bool>(
      context: context,
      isScrollControlled: true,
      showDragHandle: true,
      builder: (_) => _EditSheet(controller: _c, spec: spec, current: current),
    );
    if (saved == true) widget.onSaved?.call();
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    if (_c.loading && _c.config == null) {
      return const Center(child: CircularProgressIndicator());
    }
    return ListView(
      padding: const EdgeInsets.all(16),
      children: [
        Text(l.settingsTitle, style: Theme.of(context).textTheme.titleLarge),
        if (_c.restartPending) ...[
          const SizedBox(height: 16),
          AlertBanner(
            title: l.settingsRestartHint,
            body: '',
            tone: Tone.water,
            icon: Icons.restart_alt,
          ),
          const SizedBox(height: 8),
          FilledButton(onPressed: _restart, child: Text(l.settingsRestart)),
        ],
        const SizedBox(height: 24),
        _group(l.settingsAppearance, [
          Padding(
            padding: const EdgeInsets.all(12),
            child: SegmentedButton<ThemeMode>(
              showSelectedIcon: false,
              segments: [
                ButtonSegment(
                  value: ThemeMode.system,
                  label: Text(l.themeSystem),
                ),
                ButtonSegment(
                  value: ThemeMode.light,
                  label: Text(l.themeLight),
                ),
                ButtonSegment(value: ThemeMode.dark, label: Text(l.themeDark)),
              ],
              selected: {widget.prefs.themeMode},
              onSelectionChanged: (v) async {
                await widget.prefs.setThemeMode(v.first);
                if (mounted) setState(() {});
              },
            ),
          ),
        ]),
        if (_c.loadError != null) ...[
          const SizedBox(height: 24),
          AlertBanner(
            title: l.settingsLoadFailed,
            body: '',
            tone: Tone.warning,
            icon: Icons.wifi_off,
          ),
          TextButton(onPressed: _c.load, child: Text(l.commonRetry)),
        ],
        if (_c.config != null && _c.schema != null) ...[
          const SizedBox(height: 24),
          _group(l.settingsWatering, [for (final k in _watering) _row(l, k)]),
          const SizedBox(height: 24),
          _group(l.settingsLightGate, [for (final k in _lightGate) _row(l, k)]),
          const SizedBox(height: 24),
          _group(l.settingsAirPump, [for (final k in _airPump) _row(l, k)]),
          const SizedBox(height: 24),
          _group(l.settingsSensor, [
            ListTile(
              leading: const Icon(Icons.tune),
              title: Text(l.settingsCalibrate),
              trailing: const Icon(Icons.chevron_right),
              onTap: () => Navigator.of(context)
                  .push(
                    MaterialPageRoute<void>(
                      builder: (_) => CalibrationPage(api: widget.api),
                    ),
                  )
                  .then((_) => _c.load()),
            ),
            for (final k in _sensor) _row(l, k),
          ]),
          const SizedBox(height: 24),
          _group(l.settingsDevice, [
            _row(l, 'op_mode'),
            ListTile(
              leading: const Icon(Icons.restart_alt),
              title: Text(l.settingsRestart),
              onTap: _restart,
            ),
            ListTile(
              leading: const Icon(Icons.system_update_alt),
              title: Text(l.settingsFirmware),
              trailing: const Icon(Icons.chevron_right),
              onTap: () => Navigator.of(context).push(
                MaterialPageRoute<void>(
                  builder: (_) => OtaPage(api: widget.api),
                ),
              ),
            ),
          ]),
        ],
        const SizedBox(height: 24),
        _group(null, [
          ListTile(
            leading: Icon(
              Icons.link_off,
              color: AutopotColors.of(context).danger,
            ),
            title: Text(l.settingsForget),
            onTap: () => widget.prefs.setHost(null),
          ),
        ]),
      ],
    );
  }

  Future<void> _restart() async {
    final l = AppLocalizations.of(context);
    final messenger = ScaffoldMessenger.of(context);
    final ok = await _c.restart();
    messenger.showSnackBar(
      SnackBar(content: Text(ok ? l.settingsRestarting : l.actionFailed)),
    );
  }

  Widget _group(String? title, List<Widget> children) {
    final t = Theme.of(context).textTheme;
    return Column(
      crossAxisAlignment: CrossAxisAlignment.stretch,
      children: [
        if (title != null) ...[
          Text(title.toUpperCase(), style: t.labelSmall),
          const SizedBox(height: 8),
        ],
        Card(
          child: Column(
            children: [
              for (var i = 0; i < children.length; i++) ...[
                if (i > 0) const Divider(),
                children[i],
              ],
            ],
          ),
        ),
      ],
    );
  }

  Widget _row(AppLocalizations l, String key) {
    final spec = _c.schema![key];
    final value = _c.config![key];
    if (spec == null || value == null) return const SizedBox.shrink();
    return ListTile(
      title: Text(configLabel(l, key)),
      trailing: Text(
        formatConfigValue(l, key, value, spec.unit),
        style: Theme.of(context).textTheme.bodyMedium,
      ),
      onTap: () => _edit(key),
    );
  }
}

class _EditSheet extends StatefulWidget {
  const _EditSheet({
    required this.controller,
    required this.spec,
    required this.current,
  });
  final SettingsController controller;
  final ConfigFieldSpec spec;
  final int current;

  @override
  State<_EditSheet> createState() => _EditSheetState();
}

class _EditSheetState extends State<_EditSheet> {
  late final _text = TextEditingController(text: '${widget.current}');
  String? _serverError;
  bool _saving = false;

  @override
  void dispose() {
    _text.dispose();
    super.dispose();
  }

  int? get _value => int.tryParse(_text.text.trim());

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final spec = widget.spec;
    final unit = spec.unit == 'count' || spec.unit == 'enum' ? '' : spec.unit;
    final allowed = l
        .editAllowed(fmtInt(spec.min), fmtInt(spec.max), unit)
        .trim();
    final local = widget.controller.validate(spec.key, _value);
    final error = local == 'number'
        ? l.editInvalidNumber
        : local == 'range'
        ? allowed
        : _serverError;
    return Padding(
      padding: EdgeInsets.fromLTRB(
        16,
        0,
        16,
        16 + MediaQuery.of(context).viewInsets.bottom,
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          Text(
            configLabel(l, spec.key),
            style: Theme.of(context).textTheme.titleMedium,
          ),
          const SizedBox(height: 16),
          TextField(
            key: const Key('edit-value'),
            controller: _text,
            autofocus: true,
            keyboardType: const TextInputType.numberWithOptions(signed: false),
            decoration: InputDecoration(
              suffixText: unit,
              helperText: error == null ? allowed : null,
              errorText: error,
            ),
            onChanged: (_) => setState(() => _serverError = null),
          ),
          const SizedBox(height: 16),
          FilledButton(
            key: const Key('edit-save'),
            onPressed: error != null || _saving ? null : _save,
            child: Text(l.commonSave),
          ),
        ],
      ),
    );
  }

  Future<void> _save() async {
    final l = AppLocalizations.of(context);
    final navigator = Navigator.of(context);
    setState(() => _saving = true);
    try {
      final result = await widget.controller.save(widget.spec.key, _value!);
      if (result.saved) {
        navigator.pop(true);
        return;
      }
      final e =
          result.errorFor(widget.spec.key) ??
          (result.errors.isEmpty ? null : result.errors.first);
      setState(() => _serverError = l.editServerError(e?.reason ?? '?'));
    } on ApiException {
      setState(() => _serverError = l.actionFailed);
    } finally {
      if (mounted) setState(() => _saving = false);
    }
  }
}
