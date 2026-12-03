import 'package:flutter/material.dart';

import '../api/models.dart';
import '../l10n/app_localizations.dart';
import '../ui/widgets.dart';

/// Simulation controls (sim mode only): time-lapse, tank, grow light, faults, refill button.
class SimPanel extends StatelessWidget {
  const SimPanel({super.key, required this.sim, required this.onChange});

  final SimState sim;
  final Future<bool> Function(SimChange change) onChange;

  static const speeds = [1, 60, 600, 3600];

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final t = Theme.of(context).textTheme;
    Widget label(String text) => Padding(
      padding: const EdgeInsets.only(top: 12, bottom: 6),
      child: Text(text, style: t.bodySmall),
    );
    return SectionCard(
      title: l.simTitle,
      tone: Tone.sim,
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.stretch,
        children: [
          label(l.simSpeed),
          SegmentedButton<int>(
            showSelectedIcon: false,
            segments: [
              for (final s in speeds)
                ButtonSegment(value: s, label: Text('×$s')),
            ],
            selected: {speeds.contains(sim.speed) ? sim.speed : 60},
            onSelectionChanged: (v) => onChange(SimChange(speed: v.first)),
          ),
          label('${l.simTank} · ${fmtInt(sim.tankMl)} ml'),
          Row(
            children: [
              Expanded(
                child: OutlinedButton(
                  onPressed: () => onChange(const SimChange(tankEmpty: true)),
                  child: Text(l.simEmptyTank),
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: OutlinedButton(
                  onPressed: () => onChange(const SimChange(tankEmpty: false)),
                  child: Text(l.simFillTank),
                ),
              ),
            ],
          ),
          label(l.simLight),
          SegmentedButton<String>(
            showSelectedIcon: false,
            segments: [
              ButtonSegment(value: 'auto', label: Text(l.simLightAuto)),
              ButtonSegment(value: 'bright', label: Text(l.simLightBright)),
              ButtonSegment(value: 'dark', label: Text(l.simLightDark)),
            ],
            selected: {sim.lightOverride},
            onSelectionChanged: (v) =>
                onChange(SimChange(lightOverride: v.first)),
          ),
          label(l.simFault),
          SegmentedButton<String>(
            showSelectedIcon: false,
            segments: [
              ButtonSegment(value: 'none', label: Text(l.simFaultNone)),
              ButtonSegment(value: 'moisture', label: Text(l.simFaultMoisture)),
              ButtonSegment(
                value: 'light_sat',
                label: Text(l.simFaultLightSat),
              ),
              ButtonSegment(
                value: 'light_open',
                label: Text(l.simFaultLightOpen),
              ),
            ],
            selected: {sim.fault},
            onSelectionChanged: (v) => onChange(SimChange(fault: v.first)),
          ),
          const SizedBox(height: 16),
          Row(
            children: [
              Expanded(
                child: OutlinedButton(
                  onPressed: () => onChange(const SimChange(soilMv: 2400)),
                  child: Text(l.simDry),
                ),
              ),
              const SizedBox(width: 12),
              Expanded(
                child: FilledButton.tonal(
                  onPressed: () => onChange(const SimChange(button: true)),
                  child: Text(l.simButton),
                ),
              ),
            ],
          ),
        ],
      ),
    );
  }
}
