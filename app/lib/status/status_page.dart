import 'package:flutter/material.dart';

import '../api/models.dart';
import '../l10n/app_localizations.dart';
import '../sim/sim_panel.dart';
import '../ui/theme.dart';
import '../ui/widgets.dart';
import 'status_controller.dart';

/// Status tab: header, alert banner, moisture card, metric tiles, sim panel, extra actions.
class StatusPage extends StatefulWidget {
  const StatusPage({
    super.key,
    required this.controller,
    required this.host,
    this.extraActions = const [],
    this.trend,
    this.autoStart = true,
  });

  final StatusController controller;
  final String host;

  /// Widgets added below the tiles (e.g. "Water now", Task 21).
  final List<Widget> extraActions;

  /// 24 h trend card (Task 20).
  final Widget? trend;

  /// Starts polling when shown (tests against a real pot drive the controller themselves).
  final bool autoStart;

  @override
  State<StatusPage> createState() => _StatusPageState();
}

class _StatusPageState extends State<StatusPage> {
  StatusController get c => widget.controller;

  @override
  void initState() {
    super.initState();
    c.addListener(_changed);
    if (widget.autoStart) c.start();
  }

  void _changed() => setState(() {});

  @override
  void dispose() {
    c.removeListener(_changed);
    c.stop();
    super.dispose();
  }

  Future<bool> _sim(SimChange change) async {
    final ok = await c.changeSim(change);
    if (!ok && mounted) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text(AppLocalizations.of(context).actionFailed)),
      );
    }
    return ok;
  }

  @override
  Widget build(BuildContext context) {
    final l = AppLocalizations.of(context);
    final s = c.status;
    if (c.loading && s == null) {
      return const Center(child: CircularProgressIndicator());
    }
    return RefreshIndicator(
      onRefresh: c.refresh,
      child: ListView(
        padding: const EdgeInsets.all(16),
        children: [
          _header(l, s),
          ..._banners(l, s),
          if (s != null) ...[
            const SizedBox(height: 16),
            _moistureCard(l, s),
            const SizedBox(height: 16),
            _tiles(l, s),
            if (widget.trend != null) ...[
              const SizedBox(height: 16),
              widget.trend!,
            ],
            if (c.sim != null) ...[
              const SizedBox(height: 16),
              SimPanel(sim: c.sim!, onChange: _sim),
            ],
            for (final a in widget.extraActions) ...[
              const SizedBox(height: 16),
              a,
            ],
            const SizedBox(height: 16),
            Text(
              l.footer(
                s.mode == PotMode.sim ? l.modeSim : l.modeReal,
                s.firmwareVersion,
                fmtDuration(Duration(seconds: s.uptimeS)),
              ),
              style: Theme.of(context).textTheme.bodySmall,
              textAlign: TextAlign.center,
            ),
          ],
        ],
      ),
    );
  }

  Widget _header(AppLocalizations l, PotStatus? s) {
    final t = Theme.of(context).textTheme;
    final String connection;
    if (c.online) {
      connection = l.statusConnected(widget.host);
    } else if (c.lastSeen != null) {
      connection = l.statusOffline(
        fmtDuration(DateTime.now().difference(c.lastSeen!)),
      );
    } else {
      connection = l.statusOfflineNever(widget.host);
    }
    final (String chip, Tone tone) = !c.online
        ? (l.chipOffline, Tone.warning)
        : switch (s?.status) {
            OverallStatus.tankEmpty => (l.chipTankEmpty, Tone.danger),
            OverallStatus.fault => (l.chipFault, Tone.danger),
            OverallStatus.watering => (l.chipWatering, Tone.water),
            _ => (l.chipNormal, Tone.leaf),
          };
    return Row(
      children: [
        Expanded(
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Text(l.appTitle, style: t.titleLarge),
              const SizedBox(height: 2),
              Text(connection, style: t.bodySmall),
            ],
          ),
        ),
        if (s?.mode == PotMode.sim) ...[
          StatusChip(label: l.chipSim, tone: Tone.sim),
          const SizedBox(width: 8),
        ],
        StatusChip(label: chip, tone: tone),
      ],
    );
  }

  List<Widget> _banners(AppLocalizations l, PotStatus? s) {
    final banners = <Widget>[];
    if (!c.online) {
      banners.add(
        AlertBanner(
          title: l.bannerOfflineTitle,
          body: l.bannerOfflineBody,
          tone: Tone.warning,
          icon: Icons.wifi_off,
        ),
      );
    } else if (s != null) {
      if (s.tankEmpty) {
        banners.add(
          AlertBanner(
            title: l.bannerTankEmptyTitle,
            body: l.bannerTankEmptyBody,
            tone: Tone.danger,
          ),
        );
      }
      if (s.moistureFault) {
        banners.add(
          AlertBanner(
            title: l.bannerMoistureFaultTitle,
            body: l.bannerMoistureFaultBody,
            tone: Tone.danger,
          ),
        );
      }
      if (s.lightSensorFault) {
        banners.add(
          AlertBanner(
            title: l.bannerLightFaultTitle,
            body: l.bannerLightFaultBody,
            tone: Tone.warning,
            icon: Icons.light_mode_outlined,
          ),
        );
      }
    }
    return [
      for (final b in banners) ...[const SizedBox(height: 16), b],
    ];
  }

  String _nextAction(AppLocalizations l, PotStatus s, int? threshold) {
    if (s.tankEmpty) return l.nextRefill;
    if (s.moistureFault) return l.nextSensor;
    if (s.wateringState == WateringState.pumping) return l.nextPumping;
    if (s.wateringState == WateringState.waiting) return l.nextWaiting;
    if (s.pendingWaterMl > 0) return l.nextPending(fmtInt(s.pendingWaterMl));
    if (threshold != null && (s.moistureMv ?? 0) > threshold) return l.nextDry;
    return l.nextFine;
  }

  Widget _moistureCard(AppLocalizations l, PotStatus s) {
    final t = Theme.of(context).textTheme;
    final cfg = c.config;
    final thr = cfg?['moist_thr_mv'];
    final dry = cfg?['moist_dry_mv'];
    final wet = cfg?['moist_wet_mv'];
    double? thresholdFraction;
    if (thr != null && dry != null && wet != null && dry > wet) {
      thresholdFraction = (dry - thr) / (dry - wet);
    }
    final pct = s.moisturePct;
    return SectionCard(
      title: l.moistureTitle,
      tone: s.tankEmpty || s.moistureFault ? Tone.danger : null,
      child: Row(
        children: [
          SizedBox.square(
            dimension: 120,
            child: Stack(
              alignment: Alignment.center,
              children: [
                MoistureRing(
                  fraction: (pct ?? 0) / 100,
                  threshold: thresholdFraction,
                ),
                Text(pct == null ? '–' : '$pct %', style: t.titleLarge),
              ],
            ),
          ),
          const SizedBox(width: 20),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(_nextAction(l, s, thr), style: t.titleMedium),
                const SizedBox(height: 8),
                Text(
                  s.moistureMv == null
                      ? l.moistureUnknown
                      : l.moistureRaw(
                          fmtInt(s.moistureMv!),
                          thr == null ? '–' : fmtInt(thr),
                        ),
                  style: t.bodySmall,
                ),
              ],
            ),
          ),
        ],
      ),
    );
  }

  Widget _tiles(AppLocalizations l, PotStatus s) {
    final sim = c.sim;
    final light = switch (s.lightGate) {
      LightGate.dark => l.lightDark,
      LightGate.failsafe => l.lightFailsafe,
      _ => l.lightBright,
    };
    final watering = switch (s.wateringState) {
      WateringState.pumping => l.wateringPumping,
      WateringState.waiting => l.wateringWaiting,
      WateringState.cooldown => l.wateringCooldown,
      _ => l.wateringIdle,
    };
    final tiles = [
      MetricTile(
        label: l.tileLight,
        value: light,
        caption: '${fmtInt(s.lightMv)} mV',
        icon: s.lightGate == LightGate.dark
            ? Icons.dark_mode_outlined
            : Icons.light_mode_outlined,
        tone: s.lightSensorFault ? Tone.warning : Tone.muted,
      ),
      MetricTile(
        label: l.tileTank,
        value: sim != null
            ? '${fmtInt(sim.tankMl)} ml'
            : (s.tankEmpty ? l.tankEmpty : l.tankOk),
        icon: Icons.water_drop_outlined,
        tone: s.tankEmpty ? Tone.danger : Tone.water,
      ),
      MetricTile(
        label: l.tileWatering,
        value: watering,
        caption: s.pendingWaterMl > 0 ? '${fmtInt(s.pendingWaterMl)} ml' : null,
        icon: Icons.opacity,
        tone: s.pumpOn ? Tone.water : Tone.muted,
      ),
      MetricTile(
        label: l.tileAirPump,
        value: s.airPumpOn ? l.on : l.off,
        icon: Icons.air,
        tone: s.airPumpOn ? Tone.water : Tone.muted,
      ),
    ];
    return LayoutBuilder(
      builder: (context, box) {
        final width = (box.maxWidth - 12) / 2;
        return Wrap(
          spacing: 12,
          runSpacing: 12,
          children: [
            for (final tile in tiles) SizedBox(width: width, child: tile),
          ],
        );
      },
    );
  }
}

/// Exposed for tests and the home shell.
Color statusAccent(BuildContext context, PotStatus? s) {
  final c = AutopotColors.of(context);
  return s?.tankEmpty == true ? c.danger : c.leaf;
}
