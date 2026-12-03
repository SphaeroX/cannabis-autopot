import 'package:flutter/material.dart';

import '../api/api_client.dart';
import '../api/models.dart';
import '../l10n/app_localizations.dart';
import '../ui/theme.dart';
import '../ui/widgets.dart';

/// Calibration assistant: "sensor dry → take reading", "sensor wet → take reading". The pot
/// measures fresh, validates (dry above wet by ≥ 300 mV) and saves; applies after restart.
class CalibrationPage extends StatefulWidget {
  const CalibrationPage({super.key, required this.api});
  final ApiClient api;

  @override
  State<CalibrationPage> createState() => _CalibrationPageState();
}

class _CalibrationPageState extends State<CalibrationPage> {
  final Map<CalibrationPoint, CalibrationResult> _results = {};
  CalibrationPoint? _busy;
  bool _restarting = false;

  Future<void> _take(CalibrationPoint point) async {
    setState(() => _busy = point);
    try {
      final result = await widget.api.calibrate(point);
      setState(() => _results[point] = result);
    } on ApiException {
      setState(
        () => _results[point] = const CalibrationResult(
          saved: false,
          error: 'offline',
        ),
      );
    } finally {
      if (mounted) setState(() => _busy = null);
    }
  }

  String _text(AppLocalizations l, CalibrationResult r) {
    final mv = fmtInt(r.measuredMv ?? 0);
    return switch (r.error) {
      null => l.calSaved(mv),
      'dry_not_above_wet' => l.calErrDryNotAboveWet(mv),
      'span_too_small' => l.calErrSpan(mv),
      'out_of_range' => l.calErrRange(mv),
      'sensor_fault' => l.calErrSensor(mv),
      _ => l.actionFailed,
    };
  }

  Widget _step(
    AppLocalizations l,
    String title,
    String button,
    CalibrationPoint point,
  ) {
    final c = AutopotColors.of(context);
    final result = _results[point];
    return SectionCard(
      title: title,
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          FilledButton(
            key: Key('calibrate-${point.name}'),
            onPressed: _busy == null ? () => _take(point) : null,
            child: _busy == point
                ? const SizedBox.square(
                    dimension: 18,
                    child: CircularProgressIndicator(strokeWidth: 2),
                  )
                : Text(button),
          ),
          if (result != null) ...[
            const SizedBox(height: 12),
            Text(
              _text(l, result),
              style: TextStyle(color: result.saved ? c.leaf : c.danger),
            ),
          ],
        ],
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final anySaved = _results.values.any((r) => r.saved);
    return Scaffold(
      appBar: AppBar(title: Text(l.calTitle)),
      body: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          Text(l.calIntro, style: Theme.of(context).textTheme.bodyMedium),
          const SizedBox(height: 16),
          _step(l, l.calDryStep, l.calTakeDry, CalibrationPoint.dry),
          const SizedBox(height: 16),
          _step(l, l.calWetStep, l.calTakeWet, CalibrationPoint.wet),
          if (anySaved) ...[
            const SizedBox(height: 24),
            OutlinedButton.icon(
              icon: const Icon(Icons.restart_alt),
              label: Text(l.calRestart),
              onPressed: _restarting
                  ? null
                  : () async {
                      setState(() => _restarting = true);
                      final messenger = ScaffoldMessenger.of(context);
                      final ok = await widget.api.restart().catchError(
                        (_) => false,
                      );
                      messenger.showSnackBar(
                        SnackBar(
                          content: Text(
                            ok ? l.settingsRestarting : l.actionFailed,
                          ),
                        ),
                      );
                      if (mounted) setState(() => _restarting = false);
                    },
            ),
          ],
        ],
      ),
    );
  }
}
